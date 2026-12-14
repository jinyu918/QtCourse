#pragma once
#include <QWidget>

class QLineEdit;
class QSpinBox;
class QPushButton;
class QLabel;
class QListWidget;
class QPlainTextEdit;

class ClientWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);
private:
    QLineEdit *host;
    QSpinBox *port;
    QLineEdit *name;
    QPushButton *connectButton;
    QLabel *status;
    QListWidget *users;
    QPlainTextEdit *messages;
    QLineEdit *input;
    QPushButton *sendButton;
};
