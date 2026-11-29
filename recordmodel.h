#ifndef RECORDMODEL_H
#define RECORDMODEL_H

#include <QAbstractTableModel>
#include <QVector>

#include "record.h"

// Модель таблицы записей. В критических методах расставлены Q_ASSERT:
// индекс, пришедший от представления, обязан быть валидным.
class RecordModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    explicit RecordModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void appendRecord(const Record &record);
    bool removeRecord(int row);
    void setRecords(const QVector<Record> &records);

    const QVector<Record> &records() const { return m_records; }
    const Record &recordAt(int row) const;

private:
    QVector<Record> m_records;
};

#endif // RECORDMODEL_H
