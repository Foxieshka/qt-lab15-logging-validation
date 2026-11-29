#include "logviewer.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextCursor>
#include <QUrl>
#include <QVBoxLayout>

LogViewerDialog::LogViewerDialog(const QString &path, QWidget *parent)
    : QDialog(parent)
    , m_path(path)
{
    setObjectName(QStringLiteral("logViewerDialog"));
    setWindowTitle(QStringLiteral("Журнал приложения — log.txt"));
    resize(920, 620);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 10);
    layout->setSpacing(8);

    auto *title = new QLabel(QStringLiteral("Содержимое файла журнала:"), this);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    title->setFont(titleFont);
    layout->addWidget(title);

    auto *pathLabel = new QLabel(QDir::toNativeSeparators(m_path), this);
    pathLabel->setWordWrap(true);
    pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    pathLabel->setStyleSheet(QStringLiteral("color:#3a3a3a;"));
    layout->addWidget(pathLabel);

    m_view = new QPlainTextEdit(this);
    m_view->setObjectName(QStringLiteral("logFileView"));
    m_view->setReadOnly(true);
    m_view->setLineWrapMode(QPlainTextEdit::NoWrap);
    QFont mono(QStringLiteral("Consolas"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(9);
    m_view->setFont(mono);
    layout->addWidget(m_view, 1);

    m_info = new QLabel(this);
    m_info->setStyleSheet(QStringLiteral("color:#555;"));
    layout->addWidget(m_info);

    auto *buttons = new QHBoxLayout;
    auto *refreshButton = new QPushButton(QStringLiteral("Обновить"), this);
    refreshButton->setObjectName(QStringLiteral("refreshLogButton"));
    auto *revealButton =
        new QPushButton(QStringLiteral("Показать в папке"), this);
    auto *closeButton = new QPushButton(QStringLiteral("Закрыть"), this);
    closeButton->setObjectName(QStringLiteral("closeLogButton"));
    closeButton->setDefault(true);

    buttons->addWidget(refreshButton);
    buttons->addWidget(revealButton);
    buttons->addStretch(1);
    buttons->addWidget(closeButton);
    layout->addLayout(buttons);

    connect(refreshButton, &QPushButton::clicked, this, &LogViewerDialog::refresh);
    connect(revealButton, &QPushButton::clicked, this, &LogViewerDialog::revealInFolder);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    refresh();
}

void LogViewerDialog::refresh()
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_view->setPlainText(QStringLiteral("Не удалось открыть файл журнала:\n%1\n\n%2")
                                 .arg(QDir::toNativeSeparators(m_path), file.errorString()));
        m_info->setText(QStringLiteral("Файл недоступен"));
        return;
    }

    const QString content = QString::fromUtf8(file.readAll());
    file.close();
    m_view->setPlainText(content);
    m_view->moveCursor(QTextCursor::End);

    const QFileInfo info(m_path);
    m_info->setText(QStringLiteral("Строк: %1 · Размер: %2 байт · Изменён: %3")
                        .arg(content.count(QLatin1Char('\n')))
                        .arg(info.size())
                        .arg(info.lastModified().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))));
}

void LogViewerDialog::revealInFolder()
{
    const QString folder = QFileInfo(m_path).absolutePath();
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(folder)))
        qWarning().noquote() << QStringLiteral("[LOGVIEW] не удалось открыть папку: %1")
                                    .arg(QDir::toNativeSeparators(folder));
}
