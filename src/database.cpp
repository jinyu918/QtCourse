#include "database.h"

#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

ClinicDatabase::ClinicDatabase()
    : database(QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString()))
{
    database.setConnectOptions("QSQLITE_BUSY_TIMEOUT=3000");
}

ClinicDatabase::~ClinicDatabase()
{
    const QString name = database.connectionName();
    database = QSqlDatabase();
    QSqlDatabase::removeDatabase(name);
}

bool ClinicDatabase::open(const QString &path, QString &error)
{
    error.clear();
    database.setDatabaseName(path);
    if (!database.open()) {
        error = database.lastError().text();
        return false;
    }

    QFile schema(":/clinic/schema.sql");
    if (!schema.open(QIODevice::ReadOnly)) {
        error = schema.errorString();
        return false;
    }

    if (!database.transaction()) {
        error = database.lastError().text();
        return false;
    }
    QSqlQuery query(database);
    const QStringList statements = QString::fromUtf8(schema.readAll()).split(';');
    for (const QString &statement : statements) {
        if (!statement.trimmed().isEmpty() && !query.exec(statement)) {
            error = query.lastError().text();
            database.rollback();
            return false;
        }
    }
    if (!database.commit()) {
        error = database.lastError().text();
        database.rollback();
        return false;
    }
    return true;
}

QSqlDatabase ClinicDatabase::connection() const
{
    return database;
}
