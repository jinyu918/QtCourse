#pragma once
#include <QWidget>

class QSpinBox;
class QPushButton;
class QLabel;
class QListWidget;
class QPlainTextEdit;

class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);
private:
    QSpinBox *port;
    QPushButton *toggle;
    QLabel *status;
    QListWidget *users;
    QPlainTextEdit *log;
};
