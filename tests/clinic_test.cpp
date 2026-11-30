#include "database.h"
#include "window.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDir>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QStackedWidget>
#include <QTableView>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

namespace {
void capture(QWidget &widget, const QString &name)
{
    const QString directory = qEnvironmentVariable("CLINIC_TEST_IMAGES");
    if (!directory.isEmpty())
        QVERIFY(widget.grab().save(QDir(directory).filePath(name + ".png")));
}

int patientCount(QSqlDatabase database)
{
    QSqlQuery query("SELECT COUNT(*) FROM patient", database);
    return query.next() ? query.value(0).toInt() : -1;
}
}

class ClinicTest : public QObject
{
    Q_OBJECT

private slots:
    void databaseOpenFailure();
    void loginAndPatientWorkflow();
};

void ClinicTest::databaseOpenFailure()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    ClinicDatabase database;
    QString error;
    QVERIFY(!database.open(directory.filePath("missing/clinic.sqlite"), error));
    QVERIFY(!error.isEmpty());
}

void ClinicTest::loginAndPatientWorkflow()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath("clinic.sqlite");
    ClinicDatabase database;
    QString error;
    QVERIFY2(database.open(path, error), qPrintable(error));
    const auto connection = database.connection();
    const QString author = qEnvironmentVariable("CLINIC_AUTHOR", QStringLiteral("实验测试"));
    ClinicWindow window(connection, author);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *stack = window.findChild<QStackedWidget *>();
    auto *username = window.findChild<QLineEdit *>("username");
    auto *password = window.findChild<QLineEdit *>("password");
    auto *login = window.findChild<QPushButton *>("primary");
    auto *loginStatus = window.findChild<QLabel *>("loginStatus");
    auto *patientStatus = window.findChild<QLabel *>("patientStatus");
    auto *table = window.findChild<QTableView *>("patientTable");
    auto *search = window.findChild<QLineEdit *>("patientSearch");
    auto *add = window.findChild<QPushButton *>("addPatient");
    auto *edit = window.findChild<QPushButton *>("editPatient");
    auto *remove = window.findChild<QPushButton *>("deletePatient");
    QVERIFY(stack && username && password && login && loginStatus && patientStatus
            && table && search && add && edit && remove);
    QVERIFY(!login->text().isEmpty());
    capture(window, "01-setup");
    username->setText("operator");
    password->setText("Clinic-Test-2026");
    login->click();
    QCOMPARE(stack->currentIndex(), 1);
    QCOMPARE(table->model()->rowCount(), 0);

    for (auto *button : window.findChildren<QPushButton *>()) {
        if (button->text() == QStringLiteral("退出登录"))
            button->click();
    }
    QCOMPARE(stack->currentIndex(), 0);
    password->setText("wrong-pass");
    login->click();
    QCOMPARE(stack->currentIndex(), 0);
    QCOMPARE(loginStatus->text(), QStringLiteral("用户名或密码错误。"));
    capture(window, "02-invalid-login");
    password->setText("Clinic-Test-2026");
    login->click();
    QCOMPARE(stack->currentIndex(), 1);

    const QString testName = qEnvironmentVariable("CLINIC_TEST_NAME", QStringLiteral("测试患者"));
    const QDate birthDate(1900, 1, 1);
    const QString birthDateText = birthDate.toString(Qt::ISODate);
    const QString updatedName = testName + QStringLiteral("（复诊）");
    const auto dialog = [&window] { return window.findChild<QDialog *>("patientEditor"); };
    QTimer::singleShot(0, &window, [&] {
        auto *editor = dialog();
        auto *name = editor->findChild<QLineEdit *>("patientName");
        auto *card = editor->findChild<QLineEdit *>("patientIdCard");
        auto *phone = editor->findChild<QLineEdit *>("patientPhone");
        auto *save = editor->findChild<QPushButton *>("savePatient");
        save->click();
        const bool rejectedEmptyForm = editor->isVisible();
        bool rejectedMissingBirthDate = false;
        QString missingBirthDateMessage;
        int countWithoutBirthDate = -1;
        if (rejectedEmptyForm) {
            capture(*editor, "03-required-fields");
            name->setText(testName);
            card->setText("LAB-0001");
            phone->setText("13800000001");
            save->click();
            rejectedMissingBirthDate = editor->isVisible();
            missingBirthDateMessage = editor->findChild<QLabel *>("loginStatus")->text();
            countWithoutBirthDate = patientCount(connection);
            if (rejectedMissingBirthDate) {
                editor->findChild<QDateEdit *>()->setDate(birthDate);
                capture(*editor, "04-add-form");
                save->click();
            }
        }
        if (editor->isVisible())
            editor->reject();
        QVERIFY(rejectedEmptyForm);
        QVERIFY(rejectedMissingBirthDate);
        QCOMPARE(missingBirthDateMessage, QStringLiteral("请选择出生日期。"));
        QCOMPARE(countWithoutBirthDate, 0);
    });
    add->click();
    QCOMPARE(patientCount(connection), 1);
    QCOMPARE(table->model()->rowCount(), 1);
    QCOMPARE(table->model()->index(0, PatientModel::Name).data().toString(), testName);
    QCOMPARE(table->model()->index(0, PatientModel::Dob).data().toString(), birthDateText);
    QCOMPARE(table->model()->index(0, PatientModel::Age).data().toInt(),
             QDate::currentDate().year() - birthDate.year());
    capture(window, "05-added");

    QTimer::singleShot(0, &window, [&] {
        auto *editor = dialog();
        editor->findChild<QLineEdit *>("patientName")->setText(QStringLiteral("重复证件"));
        editor->findChild<QLineEdit *>("patientIdCard")->setText("lab-0001");
        editor->findChild<QLineEdit *>("patientPhone")->setText("13800000002");
        editor->findChild<QDateEdit *>()->setDate(birthDate);
        editor->findChild<QPushButton *>("savePatient")->click();
        const bool rejected = editor->isVisible();
        if (rejected) {
            capture(*editor, "06-duplicate");
            editor->reject();
        }
        QVERIFY(rejected);
    });
    add->click();
    QCOMPARE(patientCount(connection), 1);

    search->setText("LAB-0001");
    QTest::keyClick(search, Qt::Key_Return);
    QCOMPARE(table->model()->rowCount(), 1);
    search->setText("%");
    QTest::keyClick(search, Qt::Key_Return);
    QCOMPARE(table->model()->rowCount(), 0);
    QCOMPARE(patientStatus->text(), QStringLiteral("没有匹配的患者。"));
    QVERIFY(!remove->isEnabled());
    capture(window, "07-no-results");
    search->setText(testName);
    QTest::keyClick(search, Qt::Key_Return);
    QCOMPARE(table->model()->rowCount(), 1);

    table->selectRow(0);
    QVERIFY(edit->isEnabled());
    QTimer::singleShot(0, &window, [&] {
        auto *editor = dialog();
        editor->findChild<QLineEdit *>("patientName")->setText(updatedName);
        editor->findChild<QPushButton *>("savePatient")->click();
        if (editor->isVisible())
            editor->reject();
    });
    edit->click();
    QCOMPARE(table->model()->index(0, PatientModel::Name).data().toString(), updatedName);
    ClinicDatabase independentReader;
    QVERIFY2(independentReader.open(path, error), qPrintable(error));
    QSqlQuery persisted("SELECT name, dob FROM patient", independentReader.connection());
    QVERIFY(persisted.next());
    QCOMPARE(persisted.value(0).toString(), updatedName);
    QCOMPARE(persisted.value(1).toString(), birthDateText);
    persisted.finish();
    capture(window, "08-updated");

    const QModelIndex sex = table->model()->index(0, PatientModel::Sex);
    table->setCurrentIndex(sex);
    table->edit(sex);
    auto *sexEditor = table->findChild<QComboBox *>("inlineSexEditor");
    QVERIFY(sexEditor);
    sexEditor->setCurrentText(QStringLiteral("女"));
    QTest::keyClick(sexEditor, Qt::Key_Return);
    QTRY_COMPARE(table->model()->index(0, PatientModel::Sex).data().toString(), QStringLiteral("女"));
    capture(window, "09-inline-updated");

    table->selectRow(0);
    QTimer::singleShot(0, &window, [&] {
        auto *box = window.findChild<QMessageBox *>();
        capture(*box, "10-delete-confirmation");
        box->button(QMessageBox::Cancel)->click();
    });
    remove->click();
    QCOMPARE(patientCount(connection), 1);
    QCOMPARE(table->model()->rowCount(), 1);

    QTimer::singleShot(0, &window, [&] {
        window.findChild<QMessageBox *>()->button(QMessageBox::Yes)->click();
    });
    remove->click();
    QCOMPARE(patientCount(connection), 0);
    QCOMPARE(patientCount(independentReader.connection()), 0);
    QCOMPARE(table->model()->rowCount(), 0);
    capture(window, "11-deleted");
}

QTEST_MAIN(ClinicTest)
#include "clinic_test.moc"
