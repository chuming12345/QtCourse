#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QTcpServer>
#include <QThreadPool>
#include <QSemaphore>
#include <QMutex>
#include <QMap>
#include <QJsonObject>
#include <QQueue>

class QThread;
class ClientWorker;

// 服务器：负责监听、为每个客户端分配线程、维护用户列表、解析并转发 JSON 消息
class ChatServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer();

    bool start(quint16 port);
    void stopServer();
    int  onlineCount() const;

signals:
    void logMessage(const QString &msg);
    void userListChanged(const QStringList &users);

protected:
    void incomingConnection(qintptr handle) override;

private slots:
    void onJsonReceived(int id, const QJsonObject &obj);
    void onPeerDisconnected(int id);
    void onWorkerLog(const QString &text);

private:
    struct ClientInfo {
        ClientWorker *worker = nullptr;
        QThread      *thread = nullptr;
        QString       name;
    };

    void broadcast(const QJsonObject &obj, int exceptId = -1); // 广播（可排除某客户端）
    void sendTo(int id, const QJsonObject &obj);
    void sendToUser(const QString &user, const QJsonObject &obj);
    QStringList userNames() const;
    void notifyUserList();
    void cleanupClient(int id);

    QMap<int, ClientInfo> m_clients;   // id -> 客户端信息
    mutable QMutex        m_mutex;     // 保护共享用户表（线程同步）
    QSemaphore            m_sem;       // 信号量：限制最大并发连接数
    QThreadPool           m_pool;      // 线程池：执行异步日志任务
    QStringList           m_logBuffer; // 日志缓冲（由 m_mutex 保护）
    int                   m_nextId = 1;
};

#endif // CHATSERVER_H
