#ifndef LOGVIEWER_H
#define LOGVIEWER_H

#include <QDialog>

class QLabel;
class QPlainTextEdit;

// Диалог просмотра файла журнала: показывает те же строки, что пишет
// qInstallMessageHandler(), и позволяет обновить содержимое.
class LogViewerDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LogViewerDialog(const QString &path, QWidget *parent = nullptr);

    QString path() const { return m_path; }

private slots:
    void refresh();
    void revealInFolder();

private:
    QString m_path;
    QLabel *m_info = nullptr;
    QPlainTextEdit *m_view = nullptr;
};

#endif // LOGVIEWER_H
