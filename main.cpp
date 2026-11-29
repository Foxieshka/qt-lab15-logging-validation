#include <QApplication>

#include "logger.h"
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Имя и организация определяют путь QStandardPaths::AppDataLocation
    // (Windows: %APPDATA%/SKFU/LoggingValidation, Linux: ~/.local/share/...).
    QCoreApplication::setOrganizationName(QStringLiteral("SKFU"));
    QCoreApplication::setApplicationName(QStringLiteral("LoggingValidation"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0"));

    // Подмена обработчика сообщений выполняется до создания окна: все
    // последующие qDebug/qInfo/qWarning/qCritical попадут в log.txt.
    Logger::init();
    qInfo().noquote() << QStringLiteral("[APP] LoggingValidation запущено");

    MainWindow window;
    window.show();

    const int code = app.exec();

    qInfo().noquote() << QStringLiteral("[APP] завершение работы, код %1").arg(code);
    return code;
}
