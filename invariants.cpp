#include "invariants.h"

#include <QDebug>
#include <QFileInfo>

bool lvCheckX(bool condition, const char *where, const char *what,
              const char *file, int line)
{
    if (condition)
        return true;

    const QString source = QStringLiteral("%1:%2")
                               .arg(QFileInfo(QString::fromUtf8(file)).fileName())
                               .arg(line);
    qCritical().noquote()
        << QStringLiteral("ASSERT failure in %1: \"%2\", файл %3")
               .arg(QString::fromLatin1(where), QString::fromUtf8(what), source);

    // В Debug-сборке (без QT_NO_DEBUG) здесь произойдёт остановка с сообщением
    // Q_ASSERT_X. В Release макрос раскрывается в QT_NOOP(), и управление
    // возвращается вызывающему коду — операция будет отменена с записью в лог.
    Q_ASSERT_X(condition, where, what);

    return false;
}
