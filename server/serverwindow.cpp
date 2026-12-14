#include "serverwindow.h"
#include "chatserver.h"
#include <QtWidgets>

ServerWindow::ServerWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("多用户聊天室 · 服务器"));
    resize(780, 560);
    setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 10));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    auto *title = new QLabel(QStringLiteral("聊天室服务器"));
    title->setStyleSheet("font-size:24px;font-weight:600;color:#193b59");
    layout->addWidget(title);
    auto *row = new QHBoxLayout;
    port = new QSpinBox;
    port->setRange(1024, 65535);
    port->setValue(45454);
    toggle = new QPushButton(QStringLiteral("启动服务"));
    toggle->setObjectName("serverToggle");
    status = new QLabel(QStringLiteral("已停止"));
    row->addWidget(new QLabel(QStringLiteral("监听端口")));
    row->addWidget(port);
    row->addWidget(toggle);
    row->addStretch();
    row->addWidget(status);
    layout->addLayout(row);
    auto *split = new QSplitter;
    log = new QPlainTextEdit;
    log->setObjectName("serverLog");
    log->setReadOnly(true);
    log->setMaximumBlockCount(3000);
    log->setPlaceholderText(QStringLiteral("服务器事件与消息日志"));
    users = new QListWidget;
    users->setObjectName("onlineUsers");
    users->setMinimumWidth(170);
    split->addWidget(log);
    split->addWidget(users);
    split->setStretchFactor(0, 3);
    layout->addWidget(split, 1);
    layout->addWidget(new QLabel(QStringLiteral("网络通信在独立工作线程中运行。默认端口 45454。")));
    networkThread = new QThread(this);
    worker = new ChatServer;
    worker->moveToThread(networkThread);
    connect(networkThread, &QThread::finished, worker, &QObject::deleteLater);
    connect(this, &ServerWindow::startRequested, worker, &ChatServer::start);
    connect(this, &ServerWindow::stopRequested, worker, &ChatServer::stop);
    connect(worker, &ChatServer::logged, this, [this](const QString &text) {
        log->appendPlainText(QTime::currentTime().toString("HH:mm:ss.zzz ") + text);
    });
    connect(worker, &ChatServer::usersChanged, this, [this](const QStringList &names) {
        users->clear();
        users->addItems(names);
        users->setToolTip(QStringLiteral("在线人数：%1").arg(names.size()));
    });
    connect(worker, &ChatServer::listeningChanged, this, [this](bool active, quint16 actualPort) {
        listening = active;
        toggle->setEnabled(true);
        toggle->setText(active ? QStringLiteral("停止服务") : QStringLiteral("启动服务"));
        port->setEnabled(!active);
        status->setText(active ? QStringLiteral("正在监听 :%1").arg(actualPort) : QStringLiteral("已停止"));
    });
    connect(toggle, &QPushButton::clicked, this, [this] {
        toggle->setEnabled(false);
        if (listening)
            emit stopRequested();
        else
            emit startRequested(quint16(port->value()));
    });
    networkThread->start();
}

ServerWindow::~ServerWindow()
{
    QMetaObject::invokeMethod(worker, "stop", Qt::BlockingQueuedConnection);
    networkThread->quit();
    networkThread->wait();
}
