#include "patienteditor.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

namespace {
const QDate unselectedBirthDate(1899, 12, 31);
}

PatientEditor::PatientEditor(PatientModel &model, const QModelIndex &row, QWidget *parent)
    : QDialog(parent), model(model),
      id(row.isValid() ? row.sibling(row.row(), PatientModel::Id).data().toLongLong() : 0)
{
    setObjectName("patientEditor");
    setWindowTitle(id ? QStringLiteral("修改患者 · 编号 %1").arg(id) : QStringLiteral("新增患者"));
    setMinimumWidth(440);
    auto *form = new QFormLayout(this);
    form->setContentsMargins(22, 20, 22, 20);
    form->setVerticalSpacing(10);

    name = new QLineEdit;
    name->setObjectName("patientName");
    name->setMaxLength(40);
    idCard = new QLineEdit;
    idCard->setObjectName("patientIdCard");
    idCard->setMaxLength(20);
    sex = new QComboBox;
    sex->addItems(PatientModel::sexOptions());
    dob = new QDateEdit(unselectedBirthDate);
    dob->setDisplayFormat("yyyy-MM-dd");
    dob->setCalendarPopup(true);
    dob->setDateRange(unselectedBirthDate, QDate::currentDate());
    dob->setSpecialValueText(QStringLiteral("请选择日期"));
    height = new QDoubleSpinBox;
    height->setRange(0, 300);
    height->setDecimals(1);
    height->setSpecialValueText(QStringLiteral("未填写"));
    weight = new QDoubleSpinBox;
    weight->setRange(0, 750);
    weight->setDecimals(1);
    weight->setSpecialValueText(QStringLiteral("未填写"));
    phone = new QLineEdit;
    phone->setObjectName("patientPhone");
    phone->setMaxLength(20);
    form->addRow(QStringLiteral("姓名 *"), name);
    form->addRow(QStringLiteral("证件号码 *"), idCard);
    form->addRow(QStringLiteral("性别"), sex);
    form->addRow(QStringLiteral("出生日期 *"), dob);
    form->addRow(QStringLiteral("身高（cm）"), height);
    form->addRow(QStringLiteral("体重（kg）"), weight);
    form->addRow(QStringLiteral("手机号 *"), phone);

    if (id) {
        const auto value = [&row](int column) {
            return row.sibling(row.row(), column).data();
        };
        name->setText(value(PatientModel::Name).toString());
        idCard->setText(value(PatientModel::IdCard).toString());
        sex->setCurrentText(value(PatientModel::Sex).toString());
        dob->setDate(QDate::fromString(value(PatientModel::Dob).toString(), Qt::ISODate));
        height->setValue(value(PatientModel::Height).toDouble());
        weight->setValue(value(PatientModel::Weight).toDouble());
        phone->setText(value(PatientModel::Phone).toString());
    }

    feedback = new QLabel;
    feedback->setObjectName("loginStatus");
    feedback->setTextFormat(Qt::PlainText);
    feedback->setWordWrap(true);
    form->addRow(feedback);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("保存"));
    buttons->button(QDialogButtonBox::Save)->setObjectName("savePatient");
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted, this, &PatientEditor::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    form->addRow(buttons);
}

void PatientEditor::accept()
{
    const QDate birthDate = dob->date() == unselectedBirthDate ? QDate() : dob->date();
    const PatientEntry entry{name->text(), idCard->text(), sex->currentText(), birthDate,
                             height->value(), weight->value(), phone->text()};
    QString error;
    if (!model.save(id, entry, error)) {
        feedback->setText(error);
        return;
    }
    QDialog::accept();
}
