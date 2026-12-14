#pragma once
#include "protocol.h"
#include <QHash>
#include <QObject>
#include <QStringList>

class QTcpServer;
class QTcpSocket;

class ChatServer : public QObject
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
public slots:
    void start(quint16 port);
    void stop();
signals:
    void listeningChanged(bool listening, quint16 port);
    void usersChanged(const QStringList &users);
    void logged(const QString &text);
private:
    struct Peer {
        Protocol::Decoder decoder;
        QString name;
        bool closing = false;
    };
    void acceptConnections();
    void read(QTcpSocket *socket);
    bool process(QTcpSocket *socket, const QJsonObject &message);
    void remove(QTcpSocket *socket);
    void reject(QTcpSocket *socket, const QString &reason);
    void send(QTcpSocket *socket, const QJsonObject &message);
    void broadcast(const QJsonObject &message);
    void publishUsers();
    QStringList userNames() const;
    QTcpServer *listener = nullptr;
    QHash<QTcpSocket *, Peer> peers;
    quint64 sequence = 0;
};
