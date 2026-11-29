#pragma once

#include <QSqlDatabase>

class ClinicDatabase
{
public:
    ClinicDatabase();
    ~ClinicDatabase();
    ClinicDatabase(const ClinicDatabase &) = delete;
    ClinicDatabase &operator=(const ClinicDatabase &) = delete;

    bool open(const QString &path, QString &error);
    QSqlDatabase connection() const;

private:
    QSqlDatabase database;
};
