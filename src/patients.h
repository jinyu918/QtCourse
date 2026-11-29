#pragma once

#include <QSqlDatabase>
#include <QSqlQueryModel>

class PatientModel : public QSqlQueryModel
{
public:
    enum Column { Id, Name, IdCard, Sex, Dob, Height, Weight, Phone, Age, CreatedAt };

    explicit PatientModel(QSqlDatabase database, QObject *parent = nullptr);
    bool refresh(const QString &keyword, QString &error);

private:
    QSqlDatabase database;
};
