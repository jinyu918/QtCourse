#include "serverwindow.h"
#include <QtWidgets>

ServerWindow::ServerWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("多用户聊天室 · 服务器"));
    resize(780, 560);
    auto *layout = new QVBoxLayout(this);
    auto *title = new QLabel(QStringLiteral("聊天室服务器"));
    title->setStyleSheet("font-size:24px;font-weight:600;color:#193b59");
    layout->addWidget(title);
    auto *row = new QHBoxLayout;
    port = new QSpinBox;
    port->setRange(1024, 65535);
    port->setValue(45454);
    toggle = new QPushButton(QStringLiteral("启动服务"));
    status = new QLabel(QStringLiteral("已停止"));
    row->addWidget(new QLabel(QStringLiteral("监听端口")));
    row->addWidget(port);
    row->addWidget(toggle);
    row->addStretch();
    row->addWidget(status);
    layout->addLayout(row);
    auto *split = new QSplitter;
    log = new QPlainTextEdit;
    log->setReadOnly(true);
    log->setMaximumBlockCount(3000);
    log->setPlaceholderText(QStringLiteral("服务器事件与消息日志"));
    users = new QListWidget;
    users->setMinimumWidth(170);
    split->addWidget(log);
    split->addWidget(users);
    split->setStretchFactor(0, 3);
    layout->addWidget(split);
    layout->addWidget(new QLabel(QStringLiteral("网络通信在独立工作线程中运行。默认端口 45454。")));
}
