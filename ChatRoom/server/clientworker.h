#ifndef CLIENTWORKER_H
#define CLIENTWORKER_H

#include <QObject>
#include <QTcpSocket>
#include <QJsonObject>

// 每个客户端连接对应一个工作对象，被 moveToThread() 移到独立线程中执行
class ClientWorker : public QObject
{
    Q_OBJECT
public:
    explicit ClientWorker(qintptr descriptor, int id, QObject *parent = nullptr);

public slots:
    void init();                          // 在所属线程内创建 socket 并绑定描述符
    void sendJson(const QJsonObject &obj); // 向本客户端发送数据（线程内执行）
    void forceClose();                    // 强制断开

signals:
    void jsonReceived(int id, const QJsonObject &obj);
    void peerDisconnected(int id);
    void log(const QString &text);

private slots:
    void onReadyRead();
    void onDisconnected();
    void onError(QAbstractSocket::SocketError err);

private:
    qintptr m_descriptor;
    int m_id;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
};

#endif // CLIENTWORKER_H
