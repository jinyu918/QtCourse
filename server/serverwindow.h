#pragma once
#include <QWidget>

class QSpinBox;
class QPushButton;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QThread;
class ChatServer;

class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow() override;
signals:
    void startRequested(quint16 port);
    void stopRequested();
private:
    QThread *networkThread;
    ChatServer *worker;
    bool listening = false;
    QSpinBox *port;
    QPushButton *toggle;
    QLabel *status;
    QListWidget *users;
    QPlainTextEdit *log;
};
