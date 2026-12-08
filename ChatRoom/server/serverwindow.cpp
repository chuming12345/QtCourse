#include "serverwindow.h"
#include "chatserver.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QListWidget>
#include <QIntValidator>
#include <QFont>

ServerWindow::ServerWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("聊天室服务器 - 多线程");
    resize(760, 560);
    QFont font("Microsoft YaHei", 11);
    setFont(font);

    m_server = new ChatServer(this);

    // 顶部：端口 + 启动/停止 + 状态
    m_portEdit = new QLineEdit("8888");
    m_portEdit->setValidator(new QIntValidator(1, 65535, this));
    m_portEdit->setFixedWidth(90);
    m_startBtn = new QPushButton("启动服务器");
    m_status = new QLabel("状态：未启动");
    m_count = new QLabel("在线：0");

    QHBoxLayout *top = new QHBoxLayout;
    top->addWidget(new QLabel("端口："));
    top->addWidget(m_portEdit);
    top->addWidget(m_startBtn);
    top->addStretch();
    top->addWidget(m_status);
    top->addWidget(m_count);

    // 左侧：在线用户列表
    QGroupBox *userBox = new QGroupBox("在线用户");
    m_userList = new QListWidget;
    QVBoxLayout *userLay = new QVBoxLayout(userBox);
    userLay->addWidget(m_userList);

    // 右侧：运行日志
    QGroupBox *logBox = new QGroupBox("运行日志");
    m_log = new QTextEdit;
    m_log->setReadOnly(true);
    QVBoxLayout *logLay = new QVBoxLayout(logBox);
    logLay->addWidget(m_log);

    QHBoxLayout *mid = new QHBoxLayout;
    mid->addWidget(userBox, 1);
    mid->addWidget(logBox, 3);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->addLayout(top);
    main->addLayout(mid, 1);

    connect(m_startBtn, &QPushButton::clicked, this, &ServerWindow::onStartStop);
    connect(m_server, &ChatServer::logMessage, this, &ServerWindow::appendLog);
    connect(m_server, &ChatServer::userListChanged, this, &ServerWindow::updateUsers);

    appendLog("服务器就绪，请设置端口并点击“启动服务器”。");
    appendLog(qApp->applicationVersion());
}

void ServerWindow::autoStart(quint16 port)
{
    m_portEdit->setText(QString::number(port));
    if (m_server->start(port)) {
        m_startBtn->setText("停止服务器");
        m_status->setText("状态：运行中");
    }
}

void ServerWindow::onStartStop()
{
    if (m_server->isListening()) {
        m_server->stopServer();
        m_startBtn->setText("启动服务器");
        m_status->setText("状态：已停止");
        m_count->setText("在线：0");
        m_userList->clear();
    } else {
        bool ok = false;
        quint16 port = m_portEdit->text().toUShort(&ok);
        if (!ok || port == 0) {
            appendLog("端口不合法，请输入 1~65535。");
            return;
        }
        if (m_server->start(port)) {
            m_startBtn->setText("停止服务器");
            m_status->setText("状态：运行中");
        }
    }
}

void ServerWindow::appendLog(const QString &text)
{
    m_log->append(text);
}

void ServerWindow::updateUsers(const QStringList &users)
{
    m_userList->clear();
    m_userList->addItems(users);
    m_count->setText(QString("在线：%1").arg(users.size()));
}
