#include "clientworker.h"
#include <QJsonDocument>
#include <QJsonParseError>
#include <QThread>

ClientWorker::ClientWorker(qintptr descriptor, int id, QObject *parent)
    : QObject(parent), m_descriptor(descriptor), m_id(id)
{
}

// 该方法在 worker 线程内被调用：socket 必须在使用它的线程中创建
void ClientWorker::init()
{
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWorker::onDisconnected);
    connect(m_socket, SIGNAL(error(QAbstractSocket::SocketError)),
            this, SLOT(onError(QAbstractSocket::SocketError)));

    if (!m_socket->setSocketDescriptor(m_descriptor)) {
        emit log(QString("客户端 %1 设置描述符失败：%2").arg(m_id).arg(m_socket->errorString()));
        emit peerDisconnected(m_id);
        return;
    }
    emit log(QString("客户端 %1 接入，线程 0x%2")
             .arg(m_id).arg(quintptr(QThread::currentThreadId()), 0, 16));
}

// 按“行”读取：以 \n 作为一条完整 JSON 消息的分隔符，解决 TCP 粘包问题
void ClientWorker::onReadyRead()
{
    m_buffer += m_socket->readAll();
    int pos;
    while ((pos = m_buffer.indexOf('\n')) >= 0) {
        QByteArray line = m_buffer.left(pos);
        m_buffer.remove(0, pos + 1);
        if (line.isEmpty())
            continue;
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            emit log(QString("客户端 %1 收到非法 JSON：%2").arg(m_id).arg(QString::fromUtf8(line)));
            continue;
        }
        emit jsonReceived(m_id, doc.object());
    }
}

void ClientWorker::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
    m_socket->write(data);
    m_socket->flush();
}

void ClientWorker::forceClose()
{
    if (m_socket)
        m_socket->disconnectFromHost();
}

void ClientWorker::onDisconnected()
{
    emit peerDisconnected(m_id);
}

void ClientWorker::onError(QAbstractSocket::SocketError err)
{
    Q_UNUSED(err)
    if (m_socket)
        emit log(QString("客户端 %1 socket 错误：%2").arg(m_id).arg(m_socket->errorString()));
}
