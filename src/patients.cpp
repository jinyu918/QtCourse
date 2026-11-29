#include "patients.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <utility>

PatientModel::PatientModel(QSqlDatabase database, QObject *parent)
    : QSqlQueryModel(parent), database(database)
{
}

bool PatientModel::refresh(const QString &keyword, QString &error)
{
    const QString term = keyword.trimmed();
    QSqlQuery query(database);
    query.prepare("SELECT id, name, id_card, sex, dob, height, weight, mobile_phone, "
                  "CAST(strftime('%Y', 'now', 'localtime') AS INTEGER) - "
                  "CAST(strftime('%Y', dob) AS INTEGER) - "
                  "(strftime('%m-%d', 'now', 'localtime') < strftime('%m-%d', dob)), created_at "
                  "FROM patient "
                  "WHERE ? = '' OR instr(name, ?) > 0 OR instr(upper(id_card), upper(?)) > 0 "
                  "OR instr(mobile_phone, ?) > 0 OR CAST(id AS TEXT) = ? "
                  "ORDER BY id DESC");
    for (int index = 0; index < 5; ++index)
        query.addBindValue(term);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }

    setQuery(std::move(query));
    const QStringList headers = {
        QStringLiteral("编号"), QStringLiteral("姓名"), QStringLiteral("证件号码"),
        QStringLiteral("性别"), QStringLiteral("出生日期"), QStringLiteral("身高（cm）"),
        QStringLiteral("体重（kg）"), QStringLiteral("手机号"), QStringLiteral("年龄"),
        QStringLiteral("建档时间")
    };
    for (int column = 0; column < headers.size(); ++column)
        setHeaderData(column, Qt::Horizontal, headers.at(column));

    if (lastError().isValid()) {
        error = lastError().text();
        return false;
    }
    error.clear();
    return true;
}
