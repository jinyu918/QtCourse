#include "window.h"
#include "patienteditor.h"
#include "sexdelegate.h"

#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QHeaderView>
#include <QMessageBox>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QTableView>
#include <QToolBar>

ClinicWindow::ClinicWindow(QSqlDatabase database, const QString &author)
    : accounts(database)
{
    setWindowTitle(QStringLiteral("诊疗信息管理"));
    resize(1120, 680);
    setMinimumSize(820, 530);
    setStyleSheet(R"(
        QWidget#shell { background: #f2f7fa; color: #183141; }
        QLabel#brand { font-size: 22px; font-weight: 700; color: #104a54; }
        QLabel#heading { font-size: 24px; font-weight: 700; color: #183141; }
        QLabel#muted { color: #536d77; }
        QLabel#loginStatus { color: #a22939; }
        QFrame#loginCard { background: white; border: 1px solid #d3e2e8; border-radius: 14px; }
        QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox {
            background: white; color: #183141; border: 1px solid #bacdd5; border-radius: 6px;
            padding: 5px 8px; min-height: 24px;
        }
        QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus { border-color: #087d80; }
        QPushButton { color: #154b53; background: #e4f1f2; border: 1px solid #c3dcde;
            border-radius: 6px; min-height: 30px; padding: 3px 12px; }
        QPushButton:hover { background: #cde8e8; }
        QPushButton:disabled { color: #6c7d83; background: #eef2f4; border-color: #dbe5e8; }
        QPushButton#primary { color: white; background: #096e72; border-color: #096e72; }
        QPushButton#primary:hover { background: #085a60; }
        QPushButton#primary:disabled { background: #6c7d83; border-color: #6c7d83; }
        QTableView { background: white; alternate-background-color: #f0f7f8; color: #183141;
            border: 1px solid #d3e2e8; gridline-color: #e7eef0; selection-background-color: #126f76;
            selection-color: white; }
        QHeaderView::section { background: #dfeef1; color: #193d49; font-weight: 600;
            padding: 8px; border: 0; border-bottom: 1px solid #bfd3d8; }
    )");

    auto *shell = new QWidget;
    shell->setObjectName("shell");
    setCentralWidget(shell);
    auto *layout = new QVBoxLayout(shell);
    layout->setContentsMargins(26, 20, 26, 16);
    layout->setSpacing(16);
    auto *brand = new QLabel(QStringLiteral("诊疗信息管理"));
    brand->setObjectName("brand");
    layout->addWidget(brand);

    pages = new QStackedWidget;
    layout->addWidget(pages, 1);
    auto *loginPage = new QWidget;
    auto *loginLayout = new QVBoxLayout(loginPage);
    auto *card = new QFrame;
    card->setObjectName("loginCard");
    card->setFixedWidth(420);
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(26, 24, 26, 18);
    cardLayout->setSpacing(14);
    loginTitle = new QLabel;
    loginTitle->setObjectName("heading");
    cardLayout->addWidget(loginTitle);
    auto *form = new QFormLayout;
    form->setVerticalSpacing(10);
    username = new QLineEdit;
    username->setObjectName("username");
    username->setMaxLength(32);
    password = new QLineEdit;
    password->setObjectName("password");
    password->setMaxLength(128);
    password->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("用户名"), username);
    form->addRow(QStringLiteral("密码"), password);
    cardLayout->addLayout(form);
    loginButton = new QPushButton;
    loginButton->setObjectName("primary");
    cardLayout->addWidget(loginButton);
    loginStatus = new QLabel;
    loginStatus->setObjectName("loginStatus");
    loginStatus->setTextFormat(Qt::PlainText);
    loginStatus->setWordWrap(true);
    loginStatus->setMinimumHeight(35);
    cardLayout->addWidget(loginStatus);
    loginLayout->addStretch();
    loginLayout->addWidget(card, 0, Qt::AlignHCenter);
    loginLayout->addStretch();
    pages->addWidget(loginPage);

    auto *patientPage = new QWidget;
    auto *patientLayout = new QVBoxLayout(patientPage);
    patientLayout->setContentsMargins(0, 0, 0, 0);
    auto *header = new QHBoxLayout;
    auto *heading = new QLabel(QStringLiteral("患者管理"));
    heading->setObjectName("heading");
    header->addWidget(heading);
    header->addStretch();
    auto *logout = new QPushButton(QStringLiteral("退出登录"));
    header->addWidget(logout);
    patientLayout->addLayout(header);
    auto *toolbar = new QToolBar;
    toolbar->setMovable(false);
    searchInput = new QLineEdit;
    searchInput->setObjectName("patientSearch");
    searchInput->setPlaceholderText(QStringLiteral("姓名、编号、证件号码或手机号"));
    searchInput->setMinimumWidth(260);
    auto *searchButton = new QPushButton(QStringLiteral("查询"));
    searchButton->setObjectName("searchButton");
    auto *resetButton = new QPushButton(QStringLiteral("重置"));
    resetButton->setObjectName("resetButton");
    toolbar->addWidget(searchInput);
    toolbar->addWidget(searchButton);
    toolbar->addWidget(resetButton);
    toolbar->addSeparator();
    auto *addButton = new QPushButton(QStringLiteral("新增"));
    addButton->setObjectName("addPatient");
    auto *editButton = new QPushButton(QStringLiteral("修改"));
    editButton->setObjectName("editPatient");
    auto *deleteButton = new QPushButton(QStringLiteral("删除"));
    deleteButton->setObjectName("deletePatient");
    toolbar->addWidget(addButton);
    toolbar->addWidget(editButton);
    toolbar->addWidget(deleteButton);
    patientLayout->addWidget(toolbar);

    patients = new PatientModel(database, this);
    patientTable = new QTableView;
    patientTable->setObjectName("patientTable");
    patientTable->setModel(patients);
    patientTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    patientTable->setSelectionMode(QAbstractItemView::SingleSelection);
    patientTable->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    patientTable->setItemDelegateForColumn(PatientModel::Sex, new SexDelegate(patientTable));
    patientTable->setAlternatingRowColors(true);
    patientTable->verticalHeader()->hide();
    patientTable->verticalHeader()->setDefaultSectionSize(34);
    patientTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    patientTable->horizontalHeader()->setStretchLastSection(true);
    patientLayout->addWidget(patientTable, 1);
    patientStatus = new QLabel;
    patientStatus->setObjectName("patientStatus");
    patientStatus->setTextFormat(Qt::PlainText);
    patientStatus->setWordWrap(true);
    patientLayout->addWidget(patientStatus);
    pages->addWidget(patientPage);

    const auto updateActions = [this, editButton, deleteButton] {
        const bool selected = patientTable->selectionModel()->hasSelection();
        editButton->setEnabled(selected);
        deleteButton->setEnabled(selected);
    };
    connect(patientTable->selectionModel(), &QItemSelectionModel::selectionChanged, this, updateActions);
    connect(patients, &QAbstractItemModel::modelReset, this, updateActions);
    updateActions();
    connect(addButton, &QPushButton::clicked, this, [this] { editPatient({}); });
    connect(editButton, &QPushButton::clicked, this, [this] { editPatient(patientTable->currentIndex()); });
    connect(deleteButton, &QPushButton::clicked, this, &ClinicWindow::deletePatient);
    connect(patients, &PatientModel::inlineEditFinished, this, [this](const QString &error) {
        if (error.isEmpty())
            refreshPatients(QStringLiteral("性别已更新。"));
        else
            patientStatus->setText(QStringLiteral("修改失败：%1").arg(error));
    }, Qt::QueuedConnection);

    const auto applySearch = [this] {
        activeSearch = searchInput->text().trimmed();
        refreshPatients();
    };
    connect(searchInput, &QLineEdit::returnPressed, this, applySearch);
    connect(searchButton, &QPushButton::clicked, this, applySearch);
    connect(resetButton, &QPushButton::clicked, this, [this, applySearch] {
        searchInput->clear();
        applySearch();
    });

    auto *footer = new QLabel(QStringLiteral("开发者  %1").arg(author));
    footer->setTextFormat(Qt::PlainText);
    footer->setObjectName("muted");
    layout->addWidget(footer);

    connect(loginButton, &QPushButton::clicked, this, &ClinicWindow::submitLogin);
    connect(password, &QLineEdit::returnPressed, this, &ClinicWindow::submitLogin);
    connect(username, &QLineEdit::returnPressed, password, qOverload<>(&QLineEdit::setFocus));
    connect(logout, &QPushButton::clicked, this, &ClinicWindow::showLogin);
    showLogin();
}

void ClinicWindow::showLogin()
{
    pages->setCurrentIndex(0);
    password->clear();
    QString error;
    loginButton->setEnabled(accounts.needsSetup(setupRequired, error));
    loginTitle->setText(setupRequired ? QStringLiteral("设置初始账号") : QStringLiteral("账号登录"));
    loginButton->setText(setupRequired ? QStringLiteral("创建并登录") : QStringLiteral("登录"));
    password->setPlaceholderText(setupRequired ? QStringLiteral("至少 8 个字符") : QString());
    loginStatus->setText(error);
    username->setFocus();
}

void ClinicWindow::submitLogin()
{
    if (!loginButton->isEnabled())
        return;

    const QString user = username->text();
    const QString secret = password->text();
    QString error;
    if (setupRequired && !accounts.createFirst(user, secret, error)) {
        loginStatus->setText(error);
        return;
    }
    setupRequired = false;

    const auto result = accounts.authenticate(user, secret, error);
    password->clear();
    if (result == Accounts::Login::Accepted) {
        loginStatus->clear();
        searchInput->clear();
        activeSearch.clear();
        refreshPatients();
        pages->setCurrentIndex(1);
        return;
    }
    loginStatus->setText(result == Accounts::Login::Rejected
                         ? QStringLiteral("用户名或密码错误。") : error);
    password->setFocus();
}

void ClinicWindow::refreshPatients(const QString &notice)
{
    QString error;
    if (!patients->refresh(activeSearch, error)) {
        patients->clear();
        patientStatus->setText(QStringLiteral("查询失败：%1").arg(error));
        return;
    }
    const QString state = patients->rowCount() > 0 ? QStringLiteral("查询完成。")
        : activeSearch.isEmpty() ? QStringLiteral("暂无患者记录。") : QStringLiteral("没有匹配的患者。");
    patientStatus->setText(notice.isEmpty() ? state
        : patients->rowCount() > 0 ? notice : notice + " " + state);
}

void ClinicWindow::editPatient(const QModelIndex &row)
{
    const bool editing = row.isValid();
    PatientEditor editor(*patients, row, this);
    if (editor.exec() == QDialog::Accepted)
        refreshPatients(editing ? QStringLiteral("患者资料已更新。") : QStringLiteral("患者已建档。"));
}

void ClinicWindow::deletePatient()
{
    const QModelIndex row = patientTable->currentIndex();
    if (!row.isValid())
        return;

    const auto id = row.sibling(row.row(), PatientModel::Id).data().toLongLong();
    const QString name = row.sibling(row.row(), PatientModel::Name).data().toString();
    QMessageBox confirmation(QMessageBox::Question, QStringLiteral("确认删除"),
        QStringLiteral("删除患者「%1」（编号 %2）？").arg(name).arg(id),
        QMessageBox::Yes | QMessageBox::Cancel, this);
    confirmation.setTextFormat(Qt::PlainText);
    confirmation.setDefaultButton(QMessageBox::Cancel);
    confirmation.button(QMessageBox::Yes)->setText(QStringLiteral("删除"));
    confirmation.button(QMessageBox::Cancel)->setText(QStringLiteral("取消"));
    if (confirmation.exec() != QMessageBox::Yes)
        return;

    QString error;
    if (!patients->remove(id, error)) {
        patientStatus->setText(QStringLiteral("删除失败：%1").arg(error));
        return;
    }
    refreshPatients(QStringLiteral("患者已删除。"));
}
