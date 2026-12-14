#pragma once
#include <QByteArray>
#include <QJsonObject>
#include <QVector>

namespace Protocol {
constexpr int MaxFrameBytes = 16384;
constexpr int MaxMessageLength = 2000;
QByteArray encode(const QJsonObject &message);

class Decoder
{
public:
    bool feed(const QByteArray &bytes, QVector<QJsonObject> &messages);
private:
    QByteArray pending;
};
}
