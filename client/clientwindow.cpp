#include "clientwindow.h"
#include "chatclient.h"
#include <QtWidgets>

ClientWindow::ClientWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("多用户聊天室 · 客户端"));
    resize(740, 540);
    setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 10));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    auto *title = new QLabel(QStringLiteral("多用户聊天室"));
    title->setStyleSheet("font-size:24px;font-weight:600;color:#193b59");
    layout->addWidget(title);
    auto *row = new QHBoxLayout;
    host = new QLineEdit("127.0.0.1");
    host->setMaximumWidth(140);
    port = new QSpinBox;
    port->setRange(1, 65535);
    port->setValue(45454);
    name = new QLineEdit;
    name->setObjectName("nickname");
    name->setPlaceholderText(QStringLiteral("输入昵称"));
    name->setMaxLength(32);
    connectButton = new QPushButton(QStringLiteral("连接"));
    connectButton->setObjectName("connectionToggle");
    row->addWidget(host);
    row->addWidget(port);
    row->addWidget(name);
    row->addWidget(connectButton);
    layout->addLayout(row);
    status = new QLabel(QStringLiteral("未连接"));
    status->setObjectName("connectionStatus");
    layout->addWidget(status);
    auto *split = new QSplitter;
    messages = new QPlainTextEdit;
    messages->setObjectName("messages");
    messages->setReadOnly(true);
    messages->setMaximumBlockCount(3000);
    users = new QListWidget;
    users->setObjectName("onlineUsers");
    users->setMinimumWidth(150);
    split->addWidget(messages);
    split->addWidget(users);
    split->setStretchFactor(0, 3);
    layout->addWidget(split, 1);
    auto *sendRow = new QHBoxLayout;
    input = new QLineEdit;
    input->setObjectName("messageInput");
    input->setPlaceholderText(QStringLiteral("输入消息，按 Enter 发送"));
    input->setMaxLength(2000);
    sendButton = new QPushButton(QStringLiteral("发送"));
    sendButton->setEnabled(false);
    sendRow->addWidget(input);
    sendRow->addWidget(sendButton);
    layout->addLayout(sendRow);
    input->setEnabled(false);
    networkThread = new QThread(this);
    worker = new ChatClient;
    worker->moveToThread(networkThread);
    connect(networkThread, &QThread::finished, worker, &QObject::deleteLater);
    connect(this, &ClientWindow::connectRequested, worker, &ChatClient::open);
    connect(this, &ClientWindow::disconnectRequested, worker, &ChatClient::close);
    connect(this, &ClientWindow::messageRequested, worker, &ChatClient::sendMessage);
    connect(worker, &ChatClient::stateChanged, this, [this](const QString &text, bool ready, bool active) {
        busy = active;
        status->setText(text);
        connectButton->setText(active ? QStringLiteral("断开") : QStringLiteral("连接"));
        connectButton->setEnabled(true);
        host->setEnabled(!active);
        port->setEnabled(!active);
        name->setEnabled(!active);
        input->setEnabled(ready);
        sendButton->setEnabled(ready);
        if (ready)
            input->setFocus();
    });
    connect(worker, &ChatClient::messageReceived, messages, &QPlainTextEdit::appendPlainText);
    connect(worker, &ChatClient::usersChanged, this, [this](const QStringList &names) {
        users->clear();
        users->addItems(names);
        users->setToolTip(QStringLiteral("在线人数：%1").arg(names.size()));
    });
    connect(connectButton, &QPushButton::clicked, this, [this] {
        if (!busy && (name->text().trimmed().isEmpty() || host->text().trimmed().isEmpty())) {
            status->setText(QStringLiteral("请填写服务器地址和昵称"));
            return;
        }
        connectButton->setEnabled(false);
        if (busy)
            emit disconnectRequested();
        else
            emit connectRequested(host->text(), quint16(port->value()), name->text());
    });
    const auto send = [this] {
        if (!sendButton->isEnabled() || input->text().trimmed().isEmpty())
            return;
        emit messageRequested(input->text());
        input->clear();
        input->setFocus();
    };
    connect(sendButton, &QPushButton::clicked, this, send);
    connect(input, &QLineEdit::returnPressed, this, send);
    networkThread->start();
}

ClientWindow::~ClientWindow()
{
    QMetaObject::invokeMethod(worker, "close", Qt::BlockingQueuedConnection);
    networkThread->quit();
    networkThread->wait();
}
