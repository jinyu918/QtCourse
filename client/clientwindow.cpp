#include "clientwindow.h"
#include <QtWidgets>

ClientWindow::ClientWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("多用户聊天室 · 客户端"));
    resize(740, 540);
    auto *layout = new QVBoxLayout(this);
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
    name->setPlaceholderText(QStringLiteral("输入昵称"));
    name->setMaxLength(32);
    connectButton = new QPushButton(QStringLiteral("连接"));
    row->addWidget(host);
    row->addWidget(port);
    row->addWidget(name);
    row->addWidget(connectButton);
    layout->addLayout(row);
    status = new QLabel(QStringLiteral("未连接"));
    layout->addWidget(status);
    auto *split = new QSplitter;
    messages = new QPlainTextEdit;
    messages->setReadOnly(true);
    messages->setMaximumBlockCount(3000);
    users = new QListWidget;
    users->setMinimumWidth(150);
    split->addWidget(messages);
    split->addWidget(users);
    split->setStretchFactor(0, 3);
    layout->addWidget(split);
    auto *sendRow = new QHBoxLayout;
    input = new QLineEdit;
    input->setPlaceholderText(QStringLiteral("输入消息，按 Enter 发送"));
    input->setMaxLength(2000);
    sendButton = new QPushButton(QStringLiteral("发送"));
    sendButton->setEnabled(false);
    sendRow->addWidget(input);
    sendRow->addWidget(sendButton);
    layout->addLayout(sendRow);
}
