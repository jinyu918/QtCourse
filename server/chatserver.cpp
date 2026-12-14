#include "chatserver.h"
#include <QDateTime>
#include <QJsonArray>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>
#include <QTimer>

ChatServer::ChatServer(QObject *parent) : QObject(parent) {}

void ChatServer::start(quint16 port)
{
    if (!listener) {
        listener = new QTcpServer(this);
        connect(listener, &QTcpServer::newConnection, this, &ChatServer::acceptConnections);
    }
    if (listener->isListening())
        return;
    if (!listener->listen(QHostAddress::AnyIPv4, port)) {
        emit logged(QStringLiteral("监听失败：%1").arg(listener->errorString()));
        emit listeningChanged(false, 0);
        return;
    }
    emit logged(QStringLiteral("服务启动 port=%1 thread=%2")
                .arg(listener->serverPort()).arg(quintptr(QThread::currentThreadId())));
    emit listeningChanged(true, listener->serverPort());
}

void ChatServer::stop()
{
    if (!listener)
        return;
    listener->close();
    const auto sockets = peers.keys();
    peers.clear();
    for (auto *socket : sockets) {
        socket->disconnect(this);
        socket->abort();
        socket->deleteLater();
    }
    emit usersChanged({});
    emit listeningChanged(false, 0);
    emit logged(QStringLiteral("服务停止，所有连接已关闭"));
}

void ChatServer::acceptConnections()
{
    while (listener->hasPendingConnections()) {
        auto *socket = listener->nextPendingConnection();
        if (peers.size() >= 64) {
            socket->abort();
            socket->deleteLater();
            emit logged(QStringLiteral("拒绝连接：已达到64个连接上限"));
            continue;
        }
        socket->setReadBufferSize(Protocol::MaxFrameBytes * 2);
        peers.insert(socket, Peer{});
        emit logged(QStringLiteral("连接建立 peer=%1:%2")
                    .arg(socket->peerAddress().toString()).arg(socket->peerPort()));
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { read(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] { remove(socket); });
        QTimer::singleShot(10000, socket, [this, socket] {
            if (peers.contains(socket) && peers.value(socket).name.isEmpty())
                reject(socket, QStringLiteral("登录超时"));
        });
    }
}

void ChatServer::read(QTcpSocket *socket)
{
    while (peers.contains(socket) && !peers.value(socket).closing && socket->bytesAvailable()) {
        QVector<QJsonObject> messages;
        if (!peers[socket].decoder.feed(socket->read(Protocol::MaxFrameBytes), messages)) {
            reject(socket, QStringLiteral("无效JSON或消息过长"));
            return;
        }
        for (const auto &message : messages) {
            if (!process(socket, message))
                return;
        }
    }
}

bool ChatServer::process(QTcpSocket *socket, const QJsonObject &message)
{
    if (!peers.contains(socket) || peers.value(socket).closing)
        return false;
    const auto type = message.value("type").toString();
    if (type == "join" && peers.value(socket).name.isEmpty()) {
        const auto name = message.value("name").toString().trimmed();
        bool valid = !name.isEmpty() && name.size() <= 32;
        for (const auto ch : name)
            valid = valid && !ch.isNull() && ch.isPrint();
        if (!valid || userNames().contains(name)) {
            reject(socket, QStringLiteral("昵称为空、无效或已被使用"));
            return false;
        }
        peers[socket].name = name;
        send(socket, {{"type", "welcome"}, {"name", name}});
        emit logged(QStringLiteral("用户加入 name=%1 online=%2").arg(name).arg(userNames().size()));
        publishUsers();
        return true;
    }
    if (type == "chat" && !peers.value(socket).name.isEmpty()) {
        const auto text = message.value("text").toString();
        if (text.trimmed().isEmpty() || text.size() > Protocol::MaxMessageLength) {
            reject(socket, QStringLiteral("消息为空或超过2000个字符"));
            return false;
        }
        const auto name = peers.value(socket).name;
        const auto id = QString::number(++sequence);
        broadcast({{"type", "chat"}, {"name", name}, {"text", text}, {"id", id},
                   {"time", QDateTime::currentDateTime().toString("HH:mm:ss")}});
        emit logged(QStringLiteral("广播 id=%1 from=%2 recipients=%3 text=%4")
                    .arg(id, name).arg(userNames().size()).arg(text));
        return true;
    }
    if (type == "leave" && !peers.value(socket).name.isEmpty()) {
        socket->disconnectFromHost();
        return false;
    }
    reject(socket, QStringLiteral("消息类型或登录状态错误"));
    return false;
}

void ChatServer::remove(QTcpSocket *socket)
{
    const auto peer = peers.take(socket);
    socket->deleteLater();
    if (!peer.name.isEmpty()) {
        emit logged(QStringLiteral("用户退出 name=%1 online=%2").arg(peer.name).arg(userNames().size()));
        publishUsers();
    }
}

void ChatServer::reject(QTcpSocket *socket, const QString &reason)
{
    if (!peers.contains(socket) || peers.value(socket).closing)
        return;
    send(socket, {{"type", "error"}, {"message", reason}});
    peers[socket].closing = true;
    emit logged(QStringLiteral("拒绝消息 peer=%1:%2 reason=%3")
                .arg(socket->peerAddress().toString()).arg(socket->peerPort()).arg(reason));
    socket->disconnectFromHost();
    QTimer::singleShot(1000, socket, &QTcpSocket::abort);
}

void ChatServer::send(QTcpSocket *socket, const QJsonObject &message)
{
    if (socket->state() != QAbstractSocket::ConnectedState)
        return;
    if (socket->bytesToWrite() > 256 * 1024) {
        emit logged(QStringLiteral("断开慢速连接：发送队列超过256KB"));
        QTimer::singleShot(0, socket, &QTcpSocket::abort);
        return;
    }
    socket->write(Protocol::encode(message));
}

void ChatServer::broadcast(const QJsonObject &message)
{
    const auto sockets = peers.keys();
    for (auto *socket : sockets) {
        if (peers.contains(socket) && !peers.value(socket).name.isEmpty() && !peers.value(socket).closing)
            send(socket, message);
    }
}

QStringList ChatServer::userNames() const
{
    QStringList names;
    for (const auto &peer : peers) {
        if (!peer.name.isEmpty() && !peer.closing)
            names.append(peer.name);
    }
    names.sort();
    return names;
}

void ChatServer::publishUsers()
{
    const auto names = userNames();
    broadcast({{"type", "users"}, {"names", QJsonArray::fromStringList(names)}});
    emit usersChanged(names);
}
