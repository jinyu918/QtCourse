#include "protocol.h"
#include <QJsonDocument>
#include <QJsonParseError>

QByteArray Protocol::encode(const QJsonObject &message)
{
    return QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
}

bool Protocol::Decoder::feed(const QByteArray &bytes, QVector<QJsonObject> &messages)
{
    pending += bytes;
    int end = 0;
    while ((end = pending.indexOf('\n')) >= 0) {
        if (end == 0 || end > MaxFrameBytes)
            return false;
        QJsonParseError error;
        const auto document = QJsonDocument::fromJson(pending.left(end), &error);
        if (error.error != QJsonParseError::NoError || !document.isObject())
            return false;
        messages.append(document.object());
        pending.remove(0, end + 1);
    }
    return pending.size() <= MaxFrameBytes;
}
