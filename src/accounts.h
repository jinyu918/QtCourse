#pragma once

#include <QSqlDatabase>

class Accounts
{
public:
    enum class Login { Accepted, Rejected, Failed };

    explicit Accounts(QSqlDatabase database);
    bool needsSetup(bool &required, QString &error) const;
    bool createFirst(const QString &username, const QString &password, QString &error) const;
    Login authenticate(const QString &username, const QString &password, QString &error) const;

private:
    QSqlDatabase database;
};
