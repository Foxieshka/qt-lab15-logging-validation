#ifndef INVARIANTS_H
#define INVARIANTS_H

#include <QtGlobal>

// Проверка инварианта в критическом месте программы.
//
// В Debug-сборке дополнительно срабатывает Q_ASSERT_X (останавливает программу
// и показывает условие, файл и строку). В Release-сборке Q_ASSERT_X отключён,
// поэтому остаются диагностика qCritical() и возврат false: вызывающий код
// обязан корректно завершить операцию, не роняя приложение.
bool lvCheckX(bool condition, const char *where, const char *what,
              const char *file, int line);

#define LV_ASSERT_X(condition, where, what) \
    lvCheckX((condition), (where), (what), __FILE__, __LINE__)

#endif // INVARIANTS_H
