#pragma once

#include <QDate>
#include <QSqlDatabase>
#include <QSqlQueryModel>

struct PatientEntry
{
    QString name;
    QString idCard;
    QString sex;
    QDate dob;
    double height;
    double weight;
    QString phone;
};

class PatientModel : public QSqlQueryModel
{
    Q_OBJECT

public:
    enum Column { Id, Name, IdCard, Sex, Dob, Height, Weight, Phone, Age, CreatedAt };

    explicit PatientModel(QSqlDatabase database, QObject *parent = nullptr);
    bool refresh(const QString &keyword, QString &error);
    bool save(qlonglong id, const PatientEntry &entry, QString &error);
    bool remove(qlonglong id, QString &error);
    static QStringList sexOptions();
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;

signals:
    void inlineEditFinished(const QString &error);

private:
    QSqlDatabase database;
};
