#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QWidget>
#include <QStringList>

class QLineEdit;
class QPushButton;
class QLabel;
class QTextEdit;
class QListWidget;
class ChatServer;

class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);
    void autoStart(quint16 port);   // 辅助调试：命令行自动启动监听

private slots:
    void onStartStop();
    void appendLog(const QString &text);
    void updateUsers(const QStringList &users);

private:
    QLineEdit  *m_portEdit = nullptr;
    QPushButton *m_startBtn = nullptr;
    QLabel     *m_status = nullptr;
    QLabel     *m_count = nullptr;
    QTextEdit  *m_log = nullptr;
    QListWidget *m_userList = nullptr;
    ChatServer *m_server = nullptr;
};

#endif // SERVERWINDOW_H
