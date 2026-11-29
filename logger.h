#ifndef LOGGER_H
#define LOGGER_H

#include <QObject>
#include <QString>
#include <QtGlobal>

// Приёмник сообщений Qt: устанавливает qInstallMessageHandler(), пишет журнал
// в файл и транслирует отформатированные строки в окно приложения.
//
// Формат строки: [дд.ММ.гггг чч:мм:сс.ззз] [УРОВЕНЬ] текст
class Logger : public QObject
{
    Q_OBJECT

public:
    static Logger *instance();

    // Идемпотентная инициализация: выбирает каталог данных, открывает log.txt
    // и подменяет обработчик сообщений Qt.
    static void init();

    static QString dataDir();
    static QString filePath();

signals:
    // Сигнал испускается из обработчика сообщений; в окно он приходит
    // через соединение Qt::QueuedConnection.
    void messageLogged(const QString &line);

private:
    explicit Logger(QObject *parent = nullptr);

    static void messageHandler(QtMsgType type, const QMessageLogContext &context,
                               const QString &text);
};

#endif // LOGGER_H
