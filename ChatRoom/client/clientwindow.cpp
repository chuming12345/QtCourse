#include "clientwindow.h"
#include <QApplication>
#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QTextBrowser>
#include <QListWidget>
#include <QComboBox>
#include <QMessageBox>
#include <QIntValidator>
#include <QFont>
#include <QDateTime>
#include <QListWidgetItem>

ClientWindow::ClientWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("多线程聊天室客户端 - 邬婧文 2024414300230");
    resize(860, 600);
    setFont(QFont("Microsoft YaHei", 11));
    m_socket = new QTcpSocket(this);

    // 连接区
    m_hostEdit = new QLineEdit("127.0.0.1");
    m_portEdit = new QLineEdit("8888");
    m_portEdit->setValidator(new QIntValidator(1, 65535, this));
    m_userEdit = new QLineEdit("游客");
    m_connBtn = new QPushButton("连接");
    m_status = new QLabel("未连接");
    QHBoxLayout *connLay = new QHBoxLayout;
    connLay->addWidget(new QLabel("服务器："));
    connLay->addWidget(m_hostEdit);
    connLay->addWidget(new QLabel("端口："));
    connLay->addWidget(m_portEdit);
    connLay->addWidget(new QLabel("昵称："));
    connLay->addWidget(m_userEdit);
    connLay->addWidget(m_connBtn);
    connLay->addStretch();
    connLay->addWidget(m_status);

    // 聊天区
    m_chat = new QTextBrowser;
    m_chat->setOpenExternalLinks(true);

    // 在线用户 + 私聊目标
    QGroupBox *userBox = new QGroupBox("在线用户（双击可私聊）");
    m_userList = new QListWidget;
    QVBoxLayout *userLay = new QVBoxLayout(userBox);
    userLay->addWidget(m_userList);

    // 输入区
    m_targetBox = new QComboBox;
    m_targetBox->addItem("所有人（广播）", "all");
    m_input = new QLineEdit;
    m_input->setPlaceholderText("输入消息，回车发送；双击右侧用户可私聊");
    m_sendBtn = new QPushButton("发送");
    QHBoxLayout *inputLay = new QHBoxLayout;
    inputLay->addWidget(new QLabel("发送给："));
    inputLay->addWidget(m_targetBox);
    inputLay->addWidget(m_input, 1);
    inputLay->addWidget(m_sendBtn);

    QHBoxLayout *mid = new QHBoxLayout;
    mid->addWidget(m_chat, 3);
    mid->addWidget(userBox, 1);

    QVBoxLayout *mainLay = new QVBoxLayout(this);
    mainLay->addLayout(connLay);
    mainLay->addLayout(mid, 1);
    mainLay->addLayout(inputLay);

    connect(m_connBtn, &QPushButton::clicked, this, &ClientWindow::onConnect);
    connect(m_sendBtn, &QPushButton::clicked, this, &ClientWindow::onSend);
    connect(m_input, &QLineEdit::returnPressed, this, &ClientWindow::onSend);
    connect(m_socket, &QTcpSocket::connected, this, &ClientWindow::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWindow::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWindow::onReadyRead);
    connect(m_socket, SIGNAL(error(QAbstractSocket::SocketError)),
            this, SLOT(onSocketError()));
    connect(m_userList, &QListWidget::itemClicked, this, &ClientWindow::onUserClicked);

    appendChat("【提示】先启动服务器，再填写昵称点击连接。", "#888888");
}

void ClientWindow::onConnect()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->disconnectFromHost();
        return;
    }
    m_name = m_userEdit->text().trimmed();
    if (m_name.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入昵称！");
        return;
    }
    m_loggedIn = false;
    m_socket->abort();
    m_socket->connectToHost(m_hostEdit->text().trimmed(), m_portEdit->text().toUShort());
    m_status->setText("正在连接...");
}

void ClientWindow::onConnected()
{
    m_status->setText("已连接到服务器");
    m_connBtn->setText("断开");
    // 连接成功后发送 login 指令（JSON）
    QJsonObject obj;
    obj.insert("type", "login");
    obj.insert("user", m_name);
    m_socket->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
    appendChat("【系统】已连接服务器。", "#2b8a3e");
}

void ClientWindow::onSend()
{
    const QString text = m_input->text().trimmed();
    if (text.isEmpty())
        return;
    if (m_socket->state() != QAbstractSocket::ConnectedState) {
        QMessageBox::information(this, "提示", "尚未连接服务器！");
        return;
    }
    // to=all 表示广播，否则为私聊目标昵称
    const QString to = m_targetBox->currentData().toString();
    QJsonObject obj;
    obj.insert("type", "chat");
    obj.insert("to", to);
    obj.insert("text", text);
    m_socket->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n');
    m_input->clear();
}

void ClientWindow::onReadyRead()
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
        if (err.error != QJsonParseError::NoError || !doc.isObject())
            continue;
        handleJson(doc.object());
    }
}

// 客户端 JSON 解析：区分 login_ack / chat / private / system / users
void ClientWindow::handleJson(const QJsonObject &obj)
{
    const QString type = obj.value("type").toString();

    if (type == "login_ack") {
        if (!m_loggedIn) {
            m_loggedIn = true;
            m_name = obj.value("user").toString();
            appendChat(QString("【系统】登录成功，你的昵称：%1").arg(m_name), "#2b8a3e");
        }
    } else if (type == "chat") {
        const QString from = obj.value("from").toString();
        const QString text = obj.value("text").toString();
        const QString time = obj.value("time").toString();
        appendChat(QString("[%1] %2：%3").arg(time, from, text),
                   from == m_name ? "#1c7ed6" : "#333333");
    } else if (type == "private") {
        const QString from = obj.value("from").toString();
        const QString text = obj.value("text").toString();
        appendChat(QString("【私聊】%2：%3").arg(from, text), "#e8590c");
    } else if (type == "system") {
        appendChat(obj.value("text").toString(), "#868e96");
    } else if (type == "users") {
        // 用户列表处理：刷新列表并同步私聊下拉框
        QStringList users;
        QJsonArray arr = obj.value("users").toArray();
        for (const QJsonValue &v : arr)
            users << v.toString();
        const QString current = m_targetBox->currentText();
        m_userList->clear();
        m_userList->addItems(users);
        m_targetBox->clear();
        m_targetBox->addItem("所有人（广播）", "all");
        for (const QString &u : users) {
            if (u != m_name)
                m_targetBox->addItem(u, u);
        }
        int idx = m_targetBox->findText(current);
        if (idx >= 0)
            m_targetBox->setCurrentIndex(idx);
    }
}

void ClientWindow::onUserClicked(QListWidgetItem *item)
{
    if (!item)
        return;
    const QString user = item->text();
    if (user == m_name)
        return;
    int idx = m_targetBox->findData(user);
    if (idx >= 0)
        m_targetBox->setCurrentIndex(idx);
    m_input->setFocus();
}

void ClientWindow::onDisconnected()
{
    m_loggedIn = false;
    m_status->setText("已断开");
    m_connBtn->setText("连接");
    m_userList->clear();
    m_targetBox->clear();
    m_targetBox->addItem("所有人（广播）", "all");
    appendChat("【系统】与服务器断开连接。", "#e03131");
}

void ClientWindow::onSocketError()
{
    appendChat("【错误】" + m_socket->errorString(), "#e03131");
    m_status->setText("连接失败");
}

void ClientWindow::appendChat(const QString &text, const QString &color)
{
    m_chat->append(QString("<span style='color:%1;'>%2</span>").arg(color, text.toHtmlEscaped()));
}
