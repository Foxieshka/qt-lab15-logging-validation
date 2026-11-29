#include "recordmodel.h"

#include <QLocale>

RecordModel::RecordModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int RecordModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return int(m_records.size());
}

int RecordModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return 4;
}

QVariant RecordModel::data(const QModelIndex &index, int role) const
{
    // Инвариант модели: представление обязано передавать существующий индекс.
    Q_ASSERT(index.isValid());
    Q_ASSERT(index.row() >= 0 && index.row() < m_records.size());

    if (!index.isValid() || index.row() < 0 || index.row() >= m_records.size())
        return QVariant();

    const Record &record = m_records.at(index.row());

    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        switch (index.column()) {
        case 0:
            return record.name;
        case 1:
            return record.email;
        case 2:
            return record.age;
        case 3:
            return QLocale(QLocale::Russian, QLocale::Russia).toString(record.amount, 'f', 2);
        default:
            return QVariant();
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (index.column() == 2 || index.column() == 3)
            return int(Qt::AlignRight | Qt::AlignVCenter);
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    }

    if (role == Qt::ToolTipRole) {
        return QStringLiteral("%1 <%2>\nВозраст: %3\nСумма: %4 ₽")
            .arg(record.name, record.email)
            .arg(record.age)
            .arg(QLocale(QLocale::Russian, QLocale::Russia).toString(record.amount, 'f', 2));
    }

    return QVariant();
}

QVariant RecordModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole)
        return QAbstractTableModel::headerData(section, orientation, role);

    if (orientation == Qt::Horizontal) {
        switch (section) {
        case 0:
            return QStringLiteral("Имя");
        case 1:
            return QStringLiteral("Email");
        case 2:
            return QStringLiteral("Возраст");
        case 3:
            return QStringLiteral("Сумма, ₽");
        default:
            return QVariant();
        }
    }

    return section + 1;
}

void RecordModel::appendRecord(const Record &record)
{
    const int row = int(m_records.size());
    beginInsertRows(QModelIndex(), row, row);
    m_records.append(record);
    endInsertRows();
}

bool RecordModel::removeRecord(int row)
{
    Q_ASSERT(row >= 0 && row < m_records.size());
    if (row < 0 || row >= m_records.size())
        return false;

    beginRemoveRows(QModelIndex(), row, row);
    m_records.removeAt(row);
    endRemoveRows();
    return true;
}

void RecordModel::setRecords(const QVector<Record> &records)
{
    beginResetModel();
    m_records = records;
    endResetModel();
}

const Record &RecordModel::recordAt(int row) const
{
    Q_ASSERT(row >= 0 && row < m_records.size());
    return m_records.at(row);
}
