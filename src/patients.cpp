#include "patients.h"

#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <cmath>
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
                  "WHERE COALESCE(?, '') = '' OR instr(name, ?) > 0 OR instr(upper(id_card), upper(?)) > 0 "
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

QStringList PatientModel::sexOptions()
{
    return {QStringLiteral("未说明"), QStringLiteral("男"), QStringLiteral("女")};
}

bool PatientModel::save(qlonglong id, const PatientEntry &entry, QString &error)
{
    const QString name = entry.name.trimmed();
    const QString idCard = entry.idCard.trimmed().toUpper();
    const QString phone = entry.phone.trimmed();
    if (name.isEmpty() || idCard.isEmpty() || phone.isEmpty()) {
        error = QStringLiteral("姓名、证件号码和手机号必须填写。");
        return false;
    }

    static const QRegularExpression phonePattern(R"(^\+?[0-9]{5,19}$)");
    if (name.size() > 40 || idCard.size() > 20 || !phonePattern.match(phone).hasMatch()) {
        error = QStringLiteral("请检查姓名和证件号码长度，以及手机号格式。");
        return false;
    }
    if (!entry.dob.isValid()) {
        error = QStringLiteral("请选择出生日期。");
        return false;
    }
    if (!sexOptions().contains(entry.sex)
        || entry.dob < QDate(1900, 1, 1) || entry.dob > QDate::currentDate()
        || !std::isfinite(entry.height) || entry.height < 0 || entry.height > 300
        || !std::isfinite(entry.weight) || entry.weight < 0 || entry.weight > 750) {
        error = QStringLiteral("请检查性别、出生日期、身高和体重。");
        return false;
    }

    QSqlQuery query(database);
    query.prepare(id ? "UPDATE patient SET name = ?, id_card = ?, sex = ?, dob = ?, "
                       "height = ?, weight = ?, mobile_phone = ? WHERE id = ?"
                     : "INSERT INTO patient(name, id_card, sex, dob, height, weight, mobile_phone) "
                       "VALUES (?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(name);
    query.addBindValue(idCard);
    query.addBindValue(entry.sex);
    query.addBindValue(entry.dob.toString(Qt::ISODate));
    query.addBindValue(entry.height);
    query.addBindValue(entry.weight);
    query.addBindValue(phone);
    if (id)
        query.addBindValue(id);

    if (!query.exec()) {
        const QSqlError sqlError = query.lastError();
        error = sqlError.databaseText().contains("patient.id_card")
            ? QStringLiteral("该证件号码已存在。") : sqlError.text();
        return false;
    }
    if (query.numRowsAffected() != 1) {
        error = QStringLiteral("该患者记录已不存在，请刷新后重试。");
        return false;
    }
    error.clear();
    return true;
}

bool PatientModel::remove(qlonglong id, QString &error)
{
    QSqlQuery query(database);
    query.prepare("DELETE FROM patient WHERE id = ?");
    query.addBindValue(id);
    if (!query.exec()) {
        error = query.lastError().text();
        return false;
    }
    if (query.numRowsAffected() != 1) {
        error = QStringLiteral("该患者记录已不存在，请刷新后重试。");
        return false;
    }
    error.clear();
    return true;
}

Qt::ItemFlags PatientModel::flags(const QModelIndex &index) const
{
    const Qt::ItemFlags base = QSqlQueryModel::flags(index);
    return index.isValid() && index.column() == Sex ? base | Qt::ItemIsEditable : base;
}

bool PatientModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.column() != Sex || role != Qt::EditRole
        || !sexOptions().contains(value.toString()))
        return false;
    if (index.data() == value)
        return true;

    QSqlQuery query(database);
    query.prepare("UPDATE patient SET sex = ? WHERE id = ?");
    query.addBindValue(value);
    query.addBindValue(index.sibling(index.row(), Id).data());
    if (!query.exec()) {
        emit inlineEditFinished(query.lastError().text());
        return false;
    }
    if (query.numRowsAffected() != 1) {
        emit inlineEditFinished(QStringLiteral("该患者记录已不存在，请刷新后重试。"));
        return false;
    }
    emit inlineEditFinished(QString());
    return true;
}
