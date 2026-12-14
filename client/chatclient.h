#pragma once
#include "protocol.h"
#include <QObject>
#include <QStringList>

class QTcpSocket;
class QTimer;

class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);
public slots:
    void open(const QString &host, quint16 port, const QString &name);
    void close();
    void sendMessage(const QString &text);
signals:
    void stateChanged(const QString &description, bool ready, bool busy);
    void usersChanged(const QStringList &users);
    void messageReceived(const QString &text);
private:
    void read();
    void fail(const QString &reason);
    QTcpSocket *socket = nullptr;
    QTimer *timeout = nullptr;
    Protocol::Decoder decoder;
    QString nickname;
    bool ready = false;
};
