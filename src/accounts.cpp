#include "accounts.h"

#include <QtNetwork/qpassworddigestor.h>
#include <QRandomGenerator>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
QByteArray passwordHash(const QString &password, const QByteArray &salt)
{
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, password.toUtf8(),
                                             salt, 600000, 32);
}
}

Accounts::Accounts(QSqlDatabase database) : database(database)
{
}

bool Accounts::needsSetup(bool &required, QString &error) const
{
    QSqlQuery query(database);
    if (!query.exec("SELECT EXISTS(SELECT 1 FROM app_user)") || !query.next()) {
        error = query.lastError().text();
        return false;
    }
    required = !query.value(0).toBool();
    return true;
}

bool Accounts::createFirst(const QString &username, const QString &password, QString &error) const
{
    if (username.trimmed().isEmpty() || username.trimmed().size() > 32
        || password.size() < 8 || password.size() > 128) {
        error = QStringLiteral("用户名需包含 1–32 个字符，密码需包含 8–128 个字符。");
        return false;
    }

    QByteArray salt(16, Qt::Uninitialized);
    for (char &byte : salt)
        byte = static_cast<char>(QRandomGenerator::system()->bounded(256));

    QSqlQuery query(database);
    query.prepare("INSERT INTO app_user(username, password_hash, salt) "
                  "SELECT ?, ?, ? WHERE NOT EXISTS (SELECT 1 FROM app_user)");
    query.addBindValue(username.trimmed());
    query.addBindValue(passwordHash(password, salt));
    query.addBindValue(salt);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() != 1) {
        error = QStringLiteral("初始化账号已存在，请返回登录。");
        return false;
    }
    return true;
}

Accounts::Login Accounts::authenticate(const QString &username, const QString &password,
                                       QString &error) const
{
    QSqlQuery query(database);
    query.prepare("SELECT password_hash, salt FROM app_user WHERE username = ?");
    query.addBindValue(username.trimmed());
    if (!query.exec()) {
        error = query.lastError().text();
        return Login::Failed;
    }

    const bool exists = query.next();
    if (query.lastError().isValid()) {
        error = query.lastError().text();
        return Login::Failed;
    }
    const QByteArray salt = exists ? query.value(1).toByteArray() : QByteArray(16, '\0');
    const QByteArray expected = exists ? query.value(0).toByteArray() : QByteArray(32, '\0');
    const QByteArray actual = passwordHash(password, salt);
    if (expected.size() != actual.size())
        return Login::Rejected;
    unsigned char difference = 0;
    for (int index = 0; index < actual.size(); ++index)
        difference |= static_cast<unsigned char>(actual.at(index) ^ expected.at(index));
    return exists && difference == 0 ? Login::Accepted : Login::Rejected;
}
