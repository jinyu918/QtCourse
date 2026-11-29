#pragma once

#include "accounts.h"
#include "patients.h"

#include <QMainWindow>

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableView;

class ClinicWindow : public QMainWindow
{
public:
    ClinicWindow(QSqlDatabase database, const QString &author);

private:
    void showLogin();
    void submitLogin();
    void refreshPatients();

    Accounts accounts;
    bool setupRequired = false;
    QStackedWidget *pages;
    QLabel *loginTitle;
    QLabel *loginStatus;
    QLineEdit *username;
    QLineEdit *password;
    QPushButton *loginButton;
    PatientModel *patients;
    QTableView *patientTable;
    QLineEdit *searchInput;
    QLabel *patientStatus;
    QString activeSearch;
};
