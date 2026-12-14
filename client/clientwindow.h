#pragma once
#include <QWidget>

class QLineEdit;
class QSpinBox;
class QPushButton;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QThread;
class ChatClient;

class ClientWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);
    ~ClientWindow() override;
signals:
    void connectRequested(const QString &host, quint16 port, const QString &name);
    void disconnectRequested();
    void messageRequested(const QString &text);
private:
    QThread *networkThread;
    ChatClient *worker;
    bool busy = false;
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
