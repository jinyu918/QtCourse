#pragma once

#include "patients.h"

#include <QDialog>

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;

class PatientEditor : public QDialog
{
public:
    PatientEditor(PatientModel &model, const QModelIndex &row, QWidget *parent);
    void accept() override;

private:
    PatientModel &model;
    qlonglong id;
    QLineEdit *name;
    QLineEdit *idCard;
    QComboBox *sex;
    QDateEdit *dob;
    QDoubleSpinBox *height;
    QDoubleSpinBox *weight;
    QLineEdit *phone;
    QLabel *feedback;
};
