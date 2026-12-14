#include <QtTest>
#include "protocol.h"
#include "chatserver.h"
#include "chatclient.h"
#include <QTcpSocket>
#include <QThread>
#include <QJsonArray>
#include <memory>

class ClientHarness
{
public:
    QThread thread;
    ChatClient *client = new ChatClient;
    QSignalSpy states{client, &ChatClient::stateChanged};
    QSignalSpy lists{client, &ChatClient::usersChanged};
    QSignalSpy messages{client, &ChatClient::messageReceived};
    ClientHarness()
    {
        client->moveToThread(&thread);
        QObject::connect(&thread, &QThread::finished, client, &QObject::deleteLater);
        thread.start();
    }
    ~ClientHarness()
    {
        QMetaObject::invokeMethod(client, "close", Qt::BlockingQueuedConnection);
        thread.quit();
        thread.wait();
    }
    void open(quint16 port, const QString &name)
    {
        QMetaObject::invokeMethod(client, "open", Qt::QueuedConnection,
                                  Q_ARG(QString, "127.0.0.1"), Q_ARG(quint16, port), Q_ARG(QString, name));
    }
    bool ready() const { return !states.isEmpty() && states.last().at(1).toBool(); }
    bool idle() const { return !states.isEmpty() && !states.last().at(2).toBool(); }
};

class Peer : public QObject
{
public:
    QTcpSocket socket;
    Protocol::Decoder decoder;
    QVector<QJsonObject> received;
    Peer()
    {
        connect(&socket, &QTcpSocket::readyRead, this, [this] {
            QVERIFY(decoder.feed(socket.readAll(), received));
        });
    }
    void join(quint16 port, const QString &name)
    {
        socket.connectToHost(QHostAddress::LocalHost, port);
        QVERIFY(socket.waitForConnected(2000));
        socket.write(Protocol::encode({{"type", "join"}, {"name", name}}));
    }
    QStringList users() const
    {
        for (int i = received.size() - 1; i >= 0; --i) {
            if (received.at(i).value("type") == "users") {
                QStringList names;
                for (const auto &name : received.at(i).value("names").toArray())
                    names.append(name.toString());
                return names;
            }
        }
        return {};
    }
    int chats() const
    {
        int count = 0;
        for (const auto &message : received)
            count += message.value("type") == "chat";
        return count;
    }
};

class ChatTest : public QObject
{
    Q_OBJECT
    QThread thread;
    ChatServer *server = nullptr;
    quint16 port = 0;
private slots:
    void init()
    {
        server = new ChatServer;
        server->moveToThread(&thread);
        connect(&thread, &QThread::finished, server, &QObject::deleteLater);
        thread.start();
        QSignalSpy spy(server, &ChatServer::listeningChanged);
        QVERIFY(QMetaObject::invokeMethod(server, "start", Qt::QueuedConnection, Q_ARG(quint16, 0)));
        QTRY_COMPARE(spy.size(), 1);
        QVERIFY(spy.first().at(0).toBool());
        port = quint16(spy.first().at(1).toUInt());
    }
    void cleanup()
    {
        QMetaObject::invokeMethod(server, "stop", Qt::BlockingQueuedConnection);
        thread.quit();
        QVERIFY(thread.wait(3000));
    }
    void threeClientsBroadcastAndLeave()
    {
        Peer a, b, c;
        a.join(port, "alice");
        b.join(port, "bob");
        c.join(port, "carol");
        const QStringList names{"alice", "bob", "carol"};
        QTRY_COMPARE(a.users(), names);
        QTRY_COMPARE(b.users(), names);
        QTRY_COMPARE(c.users(), names);
        a.socket.write(Protocol::encode({{"type", "chat"}, {"text", "hello everyone"}}));
        QTRY_COMPARE(a.chats(), 1);
        QTRY_COMPARE(b.chats(), 1);
        QTRY_COMPARE(c.chats(), 1);
        b.socket.write(Protocol::encode({{"type", "leave"}}));
        QTRY_COMPARE(b.socket.state(), QAbstractSocket::UnconnectedState);
        QTRY_COMPARE(a.users(), (QStringList{"alice", "carol"}));
        QTRY_COMPARE(c.users(), a.users());
        c.socket.abort();
        QTRY_COMPARE(a.users(), (QStringList{"alice"}));
    }
    void rejectsDuplicateAndMalformedWithoutAffectingOthers()
    {
        Peer a, duplicate, malformed;
        a.join(port, "alice");
        QTRY_COMPARE(a.users().size(), 1);
        duplicate.join(port, "alice");
        QTRY_COMPARE(duplicate.socket.state(), QAbstractSocket::UnconnectedState);
        QVERIFY(!duplicate.received.isEmpty());
        QCOMPARE(duplicate.received.first().value("type").toString(), QString("error"));
        malformed.join(port, "bob");
        QTRY_COMPARE(a.users().size(), 2);
        malformed.socket.write("{broken}\n");
        QTRY_COMPARE(malformed.socket.state(), QAbstractSocket::UnconnectedState);
        QTRY_COMPARE(a.users(), (QStringList{"alice"}));
        a.socket.write(Protocol::encode({{"type", "chat"}, {"text", "still alive"}}));
        QTRY_COMPARE(a.chats(), 1);
    }
    void clientRoundTripAndConnectionFailure()
    {
        ClientHarness a, b;
        a.open(port, "alice");
        b.open(port, "bob");
        QTRY_VERIFY(a.ready());
        QTRY_VERIFY(b.ready());
        QTRY_COMPARE(a.lists.last().at(0).toStringList().size(), 2);
        QMetaObject::invokeMethod(a.client, "sendMessage", Qt::QueuedConnection, Q_ARG(QString, "hello"));
        QTRY_COMPARE(a.messages.size(), 1);
        QTRY_COMPARE(b.messages.size(), 1);
        QVERIFY(a.messages.first().at(0).toString().endsWith("alice：hello"));
        QMetaObject::invokeMethod(a.client, "close", Qt::QueuedConnection);
        QTRY_VERIFY(a.idle());
        QTRY_COMPARE(b.lists.last().at(0).toStringList(), (QStringList{"bob"}));
        QMetaObject::invokeMethod(server, "stop", Qt::BlockingQueuedConnection);
        QTRY_VERIFY(b.idle());
        a.messages.clear();
        a.open(port, "alice");
        QTRY_VERIFY(a.idle());
        QTRY_VERIFY(!a.messages.isEmpty());
        QVERIFY(!a.ready());
    }
    void rapidMessagesReachEveryClientExactlyOnce()
    {
        Peer a, b, c;
        a.join(port, "alice");
        b.join(port, "bob");
        c.join(port, "carol");
        QTRY_COMPARE(c.users().size(), 3);
        const QList<Peer *> peers{&a, &b, &c};
        for (int n = 0; n < 50; ++n) {
            for (int i = 0; i < peers.size(); ++i)
                peers.at(i)->socket.write(Protocol::encode({{"type", "chat"},
                    {"text", QString("burst-%1-%2").arg(i).arg(n)}}));
        }
        for (auto *peer : peers) {
            QTRY_COMPARE(peer->chats(), 150);
            QSet<QString> ids, texts;
            for (const auto &message : peer->received) {
                if (message.value("type") == "chat") {
                    ids.insert(message.value("id").toString());
                    texts.insert(message.value("text").toString());
                }
            }
            QCOMPARE(ids.size(), 150);
            QCOMPARE(texts.size(), 150);
        }
    }
    void serverRestartAndClientReconnect()
    {
        ClientHarness client;
        client.open(port, "alice");
        QTRY_VERIFY(client.ready());
        QMetaObject::invokeMethod(server, "stop", Qt::BlockingQueuedConnection);
        QTRY_VERIFY(client.idle());
        QSignalSpy spy(server, &ChatServer::listeningChanged);
        QMetaObject::invokeMethod(server, "start", Qt::QueuedConnection, Q_ARG(quint16, port));
        QTRY_COMPARE(spy.size(), 1);
        QVERIFY(spy.first().at(0).toBool());
        client.open(port, "alice");
        QTRY_VERIFY(client.ready());
        client.messages.clear();
        QMetaObject::invokeMethod(client.client, "sendMessage", Qt::QueuedConnection,
                                  Q_ARG(QString, "after restart"));
        QTRY_VERIFY(!client.messages.isEmpty());
        QVERIFY(client.messages.last().at(0).toString().endsWith("alice：after restart"));
        QTRY_COMPARE(client.lists.last().at(0).toStringList(), (QStringList{"alice"}));
    }
    void fragmentedNetworkFrameAndInvalidState()
    {
        Peer a, invalid;
        a.join(port, "alice");
        QTRY_COMPARE(a.users().size(), 1);
        const auto data = Protocol::encode({{"type", "chat"}, {"text", "split"}});
        a.socket.write(data.left(5));
        a.socket.flush();
        QTest::qWait(30);
        QCOMPARE(a.chats(), 0);
        a.socket.write(data.mid(5) + Protocol::encode({{"type", "chat"}, {"text", "next"}}));
        QTRY_COMPARE(a.chats(), 2);
        invalid.socket.connectToHost(QHostAddress::LocalHost, port);
        QVERIFY(invalid.socket.waitForConnected(2000));
        invalid.socket.write(Protocol::encode({{"type", "chat"}, {"text", "without login"}}));
        QTRY_COMPARE(invalid.socket.state(), QAbstractSocket::UnconnectedState);
        a.socket.write(Protocol::encode({{"type", "chat"}, {"text", "still alive"}}));
        QTRY_COMPARE(a.chats(), 3);
    }
    void occupiedPortReportsFailure()
    {
        QThread otherThread;
        auto *other = new ChatServer;
        other->moveToThread(&otherThread);
        connect(&otherThread, &QThread::finished, other, &QObject::deleteLater);
        otherThread.start();
        QSignalSpy spy(other, &ChatServer::listeningChanged);
        QMetaObject::invokeMethod(other, "start", Qt::QueuedConnection, Q_ARG(quint16, port));
        QTRY_COMPARE(spy.size(), 1);
        const bool active = spy.first().at(0).toBool();
        QMetaObject::invokeMethod(other, "stop", Qt::BlockingQueuedConnection);
        otherThread.quit();
        QVERIFY(otherThread.wait(3000));
        QVERIFY(!active);
    }
    void fragmentedAndCoalescedFrames()
    {
        Protocol::Decoder decoder;
        QVector<QJsonObject> messages;
        const QJsonObject first{{"type", "chat"}, {"text", QStringLiteral("你好\n第二行")}};
        const QJsonObject second{{"type", "join"}, {"name", "test-user"}};
        const auto data = Protocol::encode(first) + Protocol::encode(second);
        QVERIFY(decoder.feed(data.left(7), messages));
        QVERIFY(messages.isEmpty());
        QVERIFY(decoder.feed(data.mid(7), messages));
        QCOMPARE(messages.size(), 2);
        QCOMPARE(messages.at(0), first);
        QCOMPARE(messages.at(1), second);
    }
    void rejectsInvalidFrames_data()
    {
        QTest::addColumn<QByteArray>("data");
        QTest::newRow("invalid-json") << QByteArray("{broken}\n");
        QTest::newRow("array") << QByteArray("[]\n");
        QTest::newRow("empty") << QByteArray("\n");
        QTest::newRow("oversized") << QByteArray(Protocol::MaxFrameBytes + 1, 'x');
        QTest::newRow("oversized-complete") << (QByteArray(Protocol::MaxFrameBytes + 1, 'x') + '\n');
    }
    void rejectsInvalidFrames()
    {
        QFETCH(QByteArray, data);
        Protocol::Decoder decoder;
        QVector<QJsonObject> messages;
        QVERIFY(!decoder.feed(data, messages));
        QVERIFY(messages.isEmpty());
    }
};

QTEST_MAIN(ChatTest)
#include "chat_test.moc"
