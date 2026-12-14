#include <QtTest>
#include "protocol.h"

class ChatTest : public QObject
{
    Q_OBJECT
private slots:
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
