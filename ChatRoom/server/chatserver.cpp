#include "chatserver.h"
#include "clientworker.h"
#include <QThread>
#include <QJsonArray>
#include <QJsonDocument>
#include <QDateTime>
#include <QRunnable>
#include <QMutexLocker>

// 线程池任务：异步写日志，避免日志 IO 阻塞网络线程
class LogTask : public QRunnable
{
public:
    explicit LogTask(ChatServer *server, const QString &text, QMutex *m, QStringList *buf)
        : m_server(server), m_text(text), m_mutex(m), m_buf(buf) {}
    void run() override {
        const QString line = QDateTime::currentDateTime().toString("hh:mm:ss") + "  " + m_text;
        {
            QMutexLocker locker(m_mutex);
            m_buf->append(line);
        }
        QMetaObject::invokeMethod(m_server, "logMessage", Qt::QueuedConnection,
                                  Q_ARG(QString, line));
    }
private:
    ChatServer *m_server;
    QString m_text;
    QMutex *m_mutex;
    QStringList *m_buf;
};

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent), m_sem(30)   // 信号量初值 30：最多 30 个并发客户端
{
    m_pool.setMaxThreadCount(4);
}

ChatServer::~ChatServer()
{
    stopServer();
}

bool ChatServer::start(quint16 port)
{
    if (isListening())
        return true;
    if (!listen(QHostAddress::Any, port)) {
        emit logMessage("服务器启动失败：" + errorString());
        return false;
    }
    emit logMessage(QString("服务器已启动，监听端口 %1（最大并发 %2）").arg(port).arg(30));
    return true;
}

void ChatServer::stopServer()
{
    if (isListening())
        close();
    QList<int> ids = m_clients.keys();
    for (int id : ids)
        cleanupClient(id);
    while (m_sem.available() < 30)
        m_sem.release();
    emit logMessage("服务器已停止");
}

int ChatServer::onlineCount() const
{
    QMutexLocker locker(&m_mutex);
    return m_clients.size();
}

// 重写 incomingConnection：为每个连接分配独立线程（moveToThread 方式）
void ChatServer::incomingConnection(qintptr handle)
{
    if (!m_sem.tryAcquire()) {   // 超过并发上限则拒绝
        emit logMessage("并发已达上限，拒绝一个新连接");
        return;
    }

    int id = m_nextId++;
    QThread *thread = new QThread(this);
    ClientWorker *worker = new ClientWorker(handle, id); // 无父对象，由线程接管
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, &ClientWorker::init);
    connect(worker, &ClientWorker::jsonReceived, this, &ChatServer::onJsonReceived);
    connect(worker, &ClientWorker::peerDisconnected, this, &ChatServer::onPeerDisconnected);
    connect(worker, &ClientWorker::log, this, &ChatServer::onWorkerLog);
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);

    {
        QMutexLocker locker(&m_mutex);
        ClientInfo info;
        info.worker = worker;
        info.thread = thread;
        m_clients.insert(id, info);
    }
    thread->start();
}

// 处理客户端发来的 JSON 指令
void ChatServer::onJsonReceived(int id, const QJsonObject &obj)
{
    const QString type = obj.value("type").toString();

    if (type == "login") {
        QString name = obj.value("user").toString().trimmed();
        if (name.isEmpty())
            return;
        {
            QMutexLocker locker(&m_mutex);
            if (m_clients.contains(id))
                m_clients[id].name = name;
            if (userNames().contains(name))   // 用户名重复检测
                name = QString("%1_%2").arg(name).arg(id);
            if (m_clients.contains(id))
                m_clients[id].name = name;
        }
        QJsonObject ack;
        ack.insert("type", "login_ack");
        ack.insert("user", name);
        sendTo(id, ack);
        emit logMessage(QString("客户端 %1 登录，昵称：%2").arg(id).arg(name));

        QJsonObject sys;
        sys.insert("type", "system");
        sys.insert("text", QString("【系统】%1 加入了聊天室").arg(name));
        broadcast(sys);
        notifyUserList();

    } else if (type == "chat") {
        QString from, to, text;
        {
            QMutexLocker locker(&m_mutex);
            if (m_clients.contains(id))
                from = m_clients.value(id).name;
        }
        to   = obj.value("to").toString();
        text = obj.value("text").toString().trimmed();
        if (text.isEmpty())
            return;

        if (to.isEmpty() || to == "all") {   // 广播
            QJsonObject msg;
            msg.insert("type", "chat");
            msg.insert("from", from);
            msg.insert("text", text);
            msg.insert("time", QDateTime::currentDateTime().toString("hh:mm:ss"));
            broadcast(msg);
            emit logMessage(QString("广播 %1：%2").arg(from, text));
        } else {                             // 私聊（选做）：服务器中转
            QJsonObject msg;
            msg.insert("type", "private");
            msg.insert("from", from);
            msg.insert("to", to);
            msg.insert("text", text);
            msg.insert("time", QDateTime::currentDateTime().toString("hh:mm:ss"));
            sendToUser(to, msg);
            sendTo(id, msg);
            emit logMessage(QString("私聊 %1 -> %2：%3").arg(from, to, text));
        }
    }
}

void ChatServer::onPeerDisconnected(int id)
{
    QString name;
    {
        QMutexLocker locker(&m_mutex);
        if (m_clients.contains(id)) {
            name = m_clients.value(id).name;
            m_clients.remove(id);
        }
    }
    m_sem.release();   // 归还信号量许可

    if (!name.isEmpty()) {
        QJsonObject sys;
        sys.insert("type", "system");
        sys.insert("text", QString("【系统】%1 离开了聊天室").arg(name));
        broadcast(sys);
        notifyUserList();
        emit logMessage(QString("客户端 %1（%2）断开，当前在线 %3")
                        .arg(id).arg(name).arg(onlineCount()));
    }
    cleanupClient(id);
}

void ChatServer::cleanupClient(int id)
{
    ClientInfo info;
    {
        QMutexLocker locker(&m_mutex);
        if (!m_clients.contains(id))
            return;
        info = m_clients.take(id);
    }
    if (info.worker) {
        QMetaObject::invokeMethod(info.worker, "forceClose", Qt::QueuedConnection);
    }
    if (info.thread) {
        info.thread->quit();
        info.thread->wait(1000);
    }
}

void ChatServer::broadcast(const QJsonObject &obj, int exceptId)
{
    QMutexLocker locker(&m_mutex);
    for (auto it = m_clients.constBegin(); it != m_clients.constEnd(); ++it) {
        if (it.key() == exceptId)
            continue;
        if (it.value().worker)
            QMetaObject::invokeMethod(it.value().worker, "sendJson",
                                      Qt::QueuedConnection, Q_ARG(QJsonObject, obj));
    }
}

void ChatServer::sendTo(int id, const QJsonObject &obj)
{
    QMutexLocker locker(&m_mutex);
    if (m_clients.contains(id) && m_clients.value(id).worker)
        QMetaObject::invokeMethod(m_clients.value(id).worker, "sendJson",
                                  Qt::QueuedConnection, Q_ARG(QJsonObject, obj));
}

void ChatServer::sendToUser(const QString &user, const QJsonObject &obj)
{
    QMutexLocker locker(&m_mutex);
    for (auto it = m_clients.constBegin(); it != m_clients.constEnd(); ++it) {
        if (it.value().name == user && it.value().worker)
            QMetaObject::invokeMethod(it.value().worker, "sendJson",
                                      Qt::QueuedConnection, Q_ARG(QJsonObject, obj));
    }
}

QStringList ChatServer::userNames() const
{
    // 调用者需已持有 m_mutex，此处直接读取（非递归锁场景）
    QStringList names;
    for (auto it = m_clients.constBegin(); it != m_clients.constEnd(); ++it) {
        if (!it.value().name.isEmpty())
            names << it.value().name;
    }
    names.sort();
    return names;
}

void ChatServer::notifyUserList()
{
    QStringList names;
    {
        QMutexLocker locker(&m_mutex);
        names = userNames();
    }
    QJsonArray arr;
    for (const QString &n : names)
        arr.append(n);
    QJsonObject obj;
    obj.insert("type", "users");
    obj.insert("users", arr);
    broadcast(obj);
    emit userListChanged(names);
}

void ChatServer::onWorkerLog(const QString &text)
{
    m_pool.start(new LogTask(this, text, &m_mutex, &m_logBuffer));
}
