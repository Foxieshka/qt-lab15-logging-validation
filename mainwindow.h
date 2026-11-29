#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>

#include "record.h"

class RecordModel;
class QCloseEvent;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTableView;

// Главное окно: форма с валидацией, таблица записей, журнал сообщений
// и демонстрация поиска намеренных дефектов через Q_ASSERT и логи.
class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void addRecord();
    void removeSelected();
    void saveToFile();
    void loadFromFile();
    void openLogFile();
    void clearJournal();
    void injectDefect();
    void fixDefect();
    void onLogMessage(const QString &line);

private:
    // Три намеренных дефекта для демонстрации отладки. Значения совпадают
    // с номером дефекта в интерфейсе (1..3), поэтому приведение enum корректно.
    enum class Defect {
        None = 0,
        NullModel = 1,
        BadIndex = 2,
        EmailTruncate = 3
    };

    void setupUi();
    void connectSignals();

    bool validateForm(QString *error);
    Record buildRecord() const;
    bool appendRecordChecked(RecordModel *model, const Record &record);
    int selectedRow() const;
    void updateCount();
    void updateDefectUi();

    void markField(QWidget *field, bool invalid);
    void clearMarks();
    void reportValidationError(const QString &field, const QString &message);
    void setStatus(const QString &text, bool error = false);
    QString recordsPath() const;
    static QString defectName(Defect defect);

    RecordModel *m_model = nullptr;

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_emailEdit = nullptr;
    QLineEdit *m_ageEdit = nullptr;
    QLineEdit *m_amountEdit = nullptr;

    QTableView *m_table = nullptr;
    QPlainTextEdit *m_journal = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_countLabel = nullptr;
    QLabel *m_defectLabel = nullptr;

    QPushButton *m_addButton = nullptr;
    QPushButton *m_removeButton = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_loadButton = nullptr;
    QPushButton *m_openLogButton = nullptr;
    QPushButton *m_clearJournalButton = nullptr;
    QPushButton *m_defectButton = nullptr;
    QPushButton *m_fixButton = nullptr;

    Defect m_defect = Defect::None;
    int m_defectNumber = 0;
};

#endif // MAINWINDOW_H
