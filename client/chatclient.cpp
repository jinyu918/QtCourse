#include "chatclient.h"
#include <QJsonArray>
#include <QTcpSocket>
#include <QTimer>

ChatClient::ChatClient(QObject *parent) : QObject(parent) {}

void ChatClient::open(const QString &host, quint16 port, const QString &name)
{
    if (!socket) {
        socket = new QTcpSocket(this);
        socket->setReadBufferSize(Protocol::MaxFrameBytes * 2);
        timeout = new QTimer(this);
        timeout->setSingleShot(true);
        connect(timeout, &QTimer::timeout, this, [this] { fail(QStringLiteral("连接或登录超时")); });
        connect(socket, &QTcpSocket::connected, this, [this] {
            socket->write(Protocol::encode({{"type", "join"}, {"name", nickname}}));
            emit stateChanged(QStringLiteral("已连接，正在登录…"), false, true);
        });
        connect(socket, &QTcpSocket::readyRead, this, &ChatClient::read);
        connect(socket, &QTcpSocket::disconnected, this, [this] {
            timeout->stop();
            ready = false;
            emit usersChanged({});
            emit stateChanged(QStringLiteral("连接已断开，可重新连接"), false, false);
        });
        connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
                this, [this](QAbstractSocket::SocketError) { fail(socket->errorString()); },
                Qt::QueuedConnection);
    }
    if (socket->state() != QAbstractSocket::UnconnectedState)
        return;
    decoder = Protocol::Decoder{};
    nickname = name.trimmed();
    ready = false;
    emit usersChanged({});
    emit stateChanged(QStringLiteral("正在连接…"), false, true);
    timeout->start(10000);
    socket->connectToHost(host.trimmed(), port);
}

void ChatClient::close()
{
    if (!socket)
        return;
    timeout->stop();
    if (ready)
        socket->write(Protocol::encode({{"type", "leave"}}));
    ready = false;
    socket->abort();
    emit usersChanged({});
    emit stateChanged(QStringLiteral("已退出聊天室"), false, false);
}

void ChatClient::sendMessage(const QString &text)
{
    if (!ready || text.trimmed().isEmpty() || text.size() > Protocol::MaxMessageLength)
        return;
    if (socket->bytesToWrite() > 256 * 1024) {
        fail(QStringLiteral("发送队列已满，请重新连接"));
        return;
    }
    socket->write(Protocol::encode({{"type", "chat"}, {"text", text}}));
}

void ChatClient::read()
{
    while (socket->bytesAvailable()) {
        QVector<QJsonObject> messages;
        if (!decoder.feed(socket->read(Protocol::MaxFrameBytes), messages)) {
            fail(QStringLiteral("服务器返回无效消息"));
            return;
        }
        for (const auto &message : messages) {
            const auto type = message.value("type").toString();
            if (type == "error") {
                fail(message.value("message").toString());
                return;
            }
            if (type == "welcome" && !ready && message.value("name").toString() == nickname) {
                ready = true;
                timeout->stop();
                emit stateChanged(QStringLiteral("已加入聊天室：%1").arg(nickname), true, true);
            } else if (type == "users" && ready && message.value("names").isArray()) {
                QStringList names;
                for (const auto &name : message.value("names").toArray()) {
                    if (!name.isString()) {
                        fail(QStringLiteral("服务器用户列表格式错误"));
                        return;
                    }
                    names.append(name.toString());
                }
                emit usersChanged(names);
            } else if (type == "chat" && ready && message.value("name").isString()
                       && message.value("text").isString() && message.value("time").isString()) {
                emit messageReceived(QStringLiteral("[%1] %2：%3")
                                     .arg(message.value("time").toString(),
                                          message.value("name").toString(), message.value("text").toString()));
            } else {
                fail(QStringLiteral("服务器消息类型或状态错误"));
                return;
            }
        }
    }
}

void ChatClient::fail(const QString &reason)
{
    close();
    emit messageReceived(QStringLiteral("[系统] %1").arg(reason));
    emit stateChanged(QStringLiteral("连接失败或中断：%1").arg(reason), false, false);
}
