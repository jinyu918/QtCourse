#include <QtTest>
#include "protocol.h"
#include "chatserver.h"
#include "chatclient.h"
#include "serverwindow.h"
#include "clientwindow.h"
#include <QtWidgets>
#include <QTcpSocket>
#include <QThread>
#include <QJsonArray>

class ClientEvents : public QObject
{
    Q_OBJECT
signals:
    void stateChanged(const QString &description, bool ready, bool busy);
    void usersChanged(const QStringList &users);
    void messageReceived(const QString &text);
};

class ServerEvents : public QObject
{
    Q_OBJECT
signals:
    void listeningChanged(bool listening, quint16 port);
};

class ClientHarness
{
public:
    QThread thread;
    ChatClient *client = new ChatClient;
    ClientEvents events;
    QSignalSpy states{&events, &ClientEvents::stateChanged};
    QSignalSpy lists{&events, &ClientEvents::usersChanged};
    QSignalSpy messages{&events, &ClientEvents::messageReceived};
    ClientHarness()
    {
        client->moveToThread(&thread);
        QObject::connect(client, &ChatClient::stateChanged, &events, &ClientEvents::stateChanged, Qt::QueuedConnection);
        QObject::connect(client, &ChatClient::usersChanged, &events, &ClientEvents::usersChanged, Qt::QueuedConnection);
        QObject::connect(client, &ChatClient::messageReceived, &events, &ClientEvents::messageReceived, Qt::QueuedConnection);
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
    ServerEvents *serverEvents = nullptr;
    quint16 port = 0;
private slots:
    void init()
    {
        server = new ChatServer;
        serverEvents = new ServerEvents;
        server->moveToThread(&thread);
        connect(server, &ChatServer::listeningChanged, serverEvents, &ServerEvents::listeningChanged, Qt::QueuedConnection);
        connect(&thread, &QThread::finished, server, &QObject::deleteLater);
        thread.start();
        QSignalSpy spy(serverEvents, &ServerEvents::listeningChanged);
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
        delete serverEvents;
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
        QSignalSpy spy(serverEvents, &ServerEvents::listeningChanged);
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
        ServerEvents events;
        auto *other = new ChatServer;
        other->moveToThread(&otherThread);
        connect(&otherThread, &QThread::finished, other, &QObject::deleteLater);
        otherThread.start();
        connect(other, &ChatServer::listeningChanged, &events, &ServerEvents::listeningChanged, Qt::QueuedConnection);
        QSignalSpy spy(&events, &ServerEvents::listeningChanged);
        QMetaObject::invokeMethod(other, "start", Qt::QueuedConnection, Q_ARG(quint16, port));
        QTRY_COMPARE(spy.size(), 1);
        const bool active = spy.first().at(0).toBool();
        QMetaObject::invokeMethod(other, "stop", Qt::BlockingQueuedConnection);
        otherThread.quit();
        QVERIFY(otherThread.wait(3000));
        QVERIFY(!active);
    }
    void widgetWorkflow()
    {
        ServerWindow serverWindow;
        ClientWindow a, b, c;
        serverWindow.show();
        a.show();
        b.show();
        c.show();
        auto *toggle = serverWindow.findChild<QPushButton *>("serverToggle");
        auto *serverPort = serverWindow.findChild<QSpinBox *>();
        serverPort->setValue(port);
        QMetaObject::invokeMethod(server, "stop", Qt::BlockingQueuedConnection);
        const auto capture = [](QWidget &window, const QString &file) {
            const auto directory = qEnvironmentVariable("CHAT_CAPTURE_DIR");
            if (!directory.isEmpty()) {
                QDir().mkpath(directory);
                QVERIFY(window.grab().save(directory + "/" + file + ".png"));
            }
        };
        capture(serverWindow, "01-server-interface");
        capture(a, "02-client-interface");
        QTest::mouseClick(toggle, Qt::LeftButton);
        QTRY_COMPARE(toggle->text(), QStringLiteral("停止服务"));
        const QList<ClientWindow *> clients{&a, &b, &c};
        const QStringList names{QStringLiteral("马锦润"), "2024414300220", QStringLiteral("测试用户三")};
        for (int i = 0; i < clients.size(); ++i) {
            auto *client = clients.at(i);
            client->findChild<QSpinBox *>()->setValue(port);
            client->findChild<QLineEdit *>("nickname")->setText(names.at(i));
            QTest::mouseClick(client->findChild<QPushButton *>("connectionToggle"), Qt::LeftButton);
            QTRY_VERIFY(client->findChild<QLineEdit *>("messageInput")->isEnabled());
        }
        for (auto *client : clients)
            QTRY_COMPARE(client->findChild<QListWidget *>("onlineUsers")->count(), 3);
        capture(serverWindow, "03-server-three-users");
        auto *input = a.findChild<QLineEdit *>("messageInput");
        input->setText(QStringLiteral("大家好，我是马锦润，学号2024414300220。"));
        QTest::keyClick(input, Qt::Key_Return);
        for (auto *client : clients)
            QTRY_VERIFY(client->findChild<QPlainTextEdit *>("messages")->toPlainText().contains(QStringLiteral("学号2024414300220")));
        capture(a, "04-client-broadcast");
        capture(b, "05-client-receive");
        capture(c, "06-client-third");
        QTest::mouseClick(b.findChild<QPushButton *>("connectionToggle"), Qt::LeftButton);
        QTRY_COMPARE(a.findChild<QListWidget *>("onlineUsers")->count(), 2);
        capture(a, "07-user-leave");
        capture(serverWindow, "08-server-log");
        QTest::mouseClick(toggle, Qt::LeftButton);
        QTRY_VERIFY(!a.findChild<QLineEdit *>("messageInput")->isEnabled());
        QTRY_COMPARE(a.findChild<QListWidget *>("onlineUsers")->count(), 0);
        capture(a, "09-server-disconnected");
        QTest::mouseClick(toggle, Qt::LeftButton);
        QTRY_COMPARE(toggle->text(), QStringLiteral("停止服务"));
        QTest::mouseClick(a.findChild<QPushButton *>("connectionToggle"), Qt::LeftButton);
        QTRY_VERIFY(a.findChild<QLineEdit *>("messageInput")->isEnabled());
        QTRY_COMPARE(a.findChild<QListWidget *>("onlineUsers")->count(), 1);
        capture(a, "10-reconnected");
        const auto directory = qEnvironmentVariable("CHAT_CAPTURE_DIR");
        if (!directory.isEmpty()) {
            QFile file(directory + "/server-events.txt");
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(serverWindow.findChild<QPlainTextEdit *>("serverLog")->toPlainText().toUtf8());
        }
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
