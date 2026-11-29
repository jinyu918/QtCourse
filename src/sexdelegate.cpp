#include "sexdelegate.h"
#include "patients.h"

#include <QComboBox>

QWidget *SexDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                  const QModelIndex &) const
{
    auto *choices = new QComboBox(parent);
    choices->setObjectName("inlineSexEditor");
    choices->addItems(PatientModel::sexOptions());
    return choices;
}

void SexDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    static_cast<QComboBox *>(editor)->setCurrentText(index.data().toString());
}

void SexDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                              const QModelIndex &index) const
{
    model->setData(index, static_cast<QComboBox *>(editor)->currentText(), Qt::EditRole);
}
