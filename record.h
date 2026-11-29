#ifndef RECORD_H
#define RECORD_H

#include <QString>

// Одна запись таблицы: данные, прошедшие валидацию формы.
struct Record
{
    QString name;
    QString email;
    int age = 0;
    double amount = 0.0;
};

#endif // RECORD_H
