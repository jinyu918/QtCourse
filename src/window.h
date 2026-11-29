#pragma once

#include "accounts.h"

#include <QMainWindow>

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

class ClinicWindow : public QMainWindow
{
public:
    ClinicWindow(QSqlDatabase database, const QString &author);

private:
    void showLogin();
    void submitLogin();

    Accounts accounts;
    bool setupRequired = false;
    QStackedWidget *pages;
    QLabel *loginTitle;
    QLabel *loginStatus;
    QLineEdit *username;
    QLineEdit *password;
    QPushButton *loginButton;
    QVBoxLayout *patientLayout;
};
