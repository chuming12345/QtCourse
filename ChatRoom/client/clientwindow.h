#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QWidget>
#include <QStringList>

class QTcpSocket;
class QLineEdit;
class QPushButton;
class QLabel;
class QTextBrowser;
class QListWidget;
class QListWidgetItem;
class QComboBox;

class ClientWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);

private slots:
    void onConnect();                 // 连接 / 断开
    void onSend();                    // 发送消息
    void onReadyRead();               // 读取服务器数据
    void onConnected();               // 连接成功 -> 发送 login
    void onDisconnected();            // 断开处理
    void onSocketError();             // 错误处理
    void onUserClicked(QListWidgetItem *item); // 选择私聊对象

private:
    void appendChat(const QString &text, const QString &color = "#333333");
    void handleJson(const class QJsonObject &obj);

    QTcpSocket *m_socket = nullptr;
    QLineEdit  *m_hostEdit = nullptr;
    QLineEdit  *m_portEdit = nullptr;
    QLineEdit  *m_userEdit = nullptr;
    QPushButton *m_connBtn = nullptr;
    QLabel     *m_status = nullptr;
    QTextBrowser *m_chat = nullptr;
    QLineEdit  *m_input = nullptr;
    QPushButton *m_sendBtn = nullptr;
    QListWidget *m_userList = nullptr;
    QComboBox  *m_targetBox = nullptr;
    QString     m_name;
    QByteArray  m_buffer;
    bool        m_loggedIn = false;
};

#endif // CLIENTWINDOW_H
