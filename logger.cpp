#include "logger.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QStandardPaths>

#include <cstdio>
#include <cstdlib>

namespace {

QMutex g_initMutex;
QMutex g_writeMutex;
QFile g_logFile;
QString g_dataDir;
QString g_filePath;
bool g_initialized = false;
bool g_fallbackUsed = false;

QString levelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return QStringLiteral("DEBUG");
    case QtInfoMsg:
        return QStringLiteral("INFO");
    case QtWarningMsg:
        return QStringLiteral("WARNING");
    case QtCriticalMsg:
        return QStringLiteral("CRITICAL");
    case QtFatalMsg:
        return QStringLiteral("FATAL");
    }
    return QStringLiteral("UNKNOWN");
}

// Проверка «каталог действительно доступен для записи»: mkpath() сам по себе
// не гарантирует прав (например, в песочнице или при чужих ACL).
bool directoryIsWritable(const QString &dir)
{
    QFile probe(dir + QStringLiteral("/.write_probe"));
    if (!probe.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    probe.close();
    probe.remove();
    return true;
}

// Дд.ММ.гггг чч:мм:сс.ззз [УРОВЕНЬ] текст (файл:строка для предупреждений).
QString formatMessage(QtMsgType type, const QMessageLogContext &context, const QString &text)
{
    const QString stamp =
        QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss.zzz"));
    QString line = QStringLiteral("[%1] [%2] %3").arg(stamp, levelName(type), text);
    if ((type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg)
        && context.file && *context.file) {
        line += QStringLiteral(" (%1:%2)")
                    .arg(QFileInfo(QString::fromUtf8(context.file)).fileName())
                    .arg(context.line);
    }
    return line;
}

} // namespace

Logger::Logger(QObject *parent)
    : QObject(parent)
{
}

Logger *Logger::instance()
{
    static Logger logger;
    return &logger;
}

void Logger::init()
{
    QMutexLocker initLock(&g_initMutex);
    if (g_initialized)
        return;

    // Приёмник сигналов должен существовать до первого сообщения.
    instance();

    // 1. Явное переопределение для демонстрации и автотестов.
    QString dir = qEnvironmentVariable("APP_DATA_DIR");

    // 2. Штатный кроссплатформенный каталог: Windows %APPDATA%,
    //    Linux ~/.local/share, macOS ~/Library/Application Support.
    if (dir.isEmpty())
        dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);

    // 3. Запасной вариант — папка рядом с исполняемым файлом.
    if (dir.isEmpty())
        dir = QCoreApplication::applicationDirPath() + QStringLiteral("/data");

    dir = QDir::cleanPath(dir);
    if (!QDir().mkpath(dir) || !directoryIsWritable(dir)) {
        g_fallbackUsed = true;
        dir = QDir::cleanPath(QCoreApplication::applicationDirPath() + QStringLiteral("/data"));
        QDir().mkpath(dir);
    }

    g_dataDir = dir;
    g_filePath = dir + QStringLiteral("/log.txt");

    g_logFile.setFileName(g_filePath);
    if (!g_logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        std::fprintf(stderr, "[LOGGER] cannot open %s\n", qPrintable(g_filePath));
        g_logFile.setFileName(QString());
    }

    g_initialized = true;
    qInstallMessageHandler(&Logger::messageHandler);

    qInfo().noquote()
        << QStringLiteral("[LOG] старт сессии, журнал пишется в файл: %1")
               .arg(QDir::toNativeSeparators(g_filePath));
    if (g_fallbackUsed) {
        qWarning().noquote()
            << QStringLiteral("[LOG] каталог QStandardPaths недоступен для записи, "
                              "используется локальный fallback: %1")
                   .arg(QDir::toNativeSeparators(g_dataDir));
    }
    qInfo().noquote()
        << QStringLiteral("[LOG] каталог данных приложения: %1")
               .arg(QDir::toNativeSeparators(g_dataDir));
}

QString Logger::dataDir()
{
    init();
    return g_dataDir;
}

QString Logger::filePath()
{
    init();
    return g_filePath;
}

void Logger::messageHandler(QtMsgType type, const QMessageLogContext &context,
                            const QString &text)
{
    const QString line = formatMessage(type, context, text);

    {
        QMutexLocker writeLock(&g_writeMutex);
        if (g_logFile.isOpen()) {
            g_logFile.write(line.toUtf8());
            g_logFile.write("\n", 1);
            g_logFile.flush();
        }
    }

    // Дублирование в stderr: журнал виден в консоли и в Qt Creator
    // (Application Output) даже при перенаправлении в файл.
    const QByteArray consoleLine = line.toUtf8() + '\n';
    std::fwrite(consoleLine.constData(), 1, size_t(consoleLine.size()), stderr);
    std::fflush(stderr);

    if (Logger *logger = instance())
        emit logger->messageLogged(line);

    // qFatal по умолчанию завершает процесс — сохраняем это поведение,
    // но только после записи сообщения в файл.
    if (type == QtFatalMsg)
        std::abort();
}
