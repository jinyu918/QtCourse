#include "database.h"
#include "window.h"

#include <QApplication>
#include <QDir>
#include <QSettings>
#include <QMessageBox>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("ClinicLab3");

    const QString dataDirectory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QString databasePath = qEnvironmentVariable("CLINIC_DB");
    if (databasePath.isEmpty()) {
        if (dataDirectory.isEmpty() || !QDir().mkpath(dataDirectory)) {
            QMessageBox::critical(nullptr, QStringLiteral("数据库连接失败"),
                                  QStringLiteral("无法创建应用数据目录。"));
            return 1;
        }
        databasePath = QDir(dataDirectory).filePath("clinic.sqlite");
    }

    ClinicDatabase database;
    QString error;
    if (!database.open(databasePath, error)) {
        QMessageBox::critical(nullptr, QStringLiteral("数据库连接失败"),
                              QStringLiteral("%1\n%2").arg(QDir::toNativeSeparators(databasePath), error));
        return 1;
    }

    QSettings settings(QDir(QCoreApplication::applicationDirPath()).filePath("author.ini"), QSettings::IniFormat);
    const QString author = qEnvironmentVariable("CLINIC_AUTHOR",
        settings.value("author", QStringLiteral("请设置 author.ini")).toString());
    ClinicWindow window(database.connection(), author);
    window.show();
    return app.exec();
}
