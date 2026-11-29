#include "mainwindow.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCloseEvent>
#include <QColor>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDoubleValidator>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIntValidator>
#include <QItemSelectionModel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QStyle>
#include <QTableView>
#include <QVBoxLayout>

#include "invariants.h"
#include "logger.h"
#include "logviewer.h"
#include "recordmodel.h"

namespace {

// Единый светлый вид на Windows, Linux и macOS: стиль Fusion и явная палитра
// не зависят от системной темы, поэтому скриншоты и отчёт воспроизводимы.
void applyApplicationTheme()
{
    qApp->setStyle(QStringLiteral("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(0xF4, 0xF6, 0xF9));
    palette.setColor(QPalette::WindowText, QColor(0x1F, 0x24, 0x2B));
    palette.setColor(QPalette::Base, QColor(0xFF, 0xFF, 0xFF));
    palette.setColor(QPalette::AlternateBase, QColor(0xEE, 0xF3, 0xF9));
    palette.setColor(QPalette::Text, QColor(0x1F, 0x24, 0x2B));
    palette.setColor(QPalette::Button, QColor(0xE7, 0xEB, 0xF0));
    palette.setColor(QPalette::ButtonText, QColor(0x1F, 0x24, 0x2B));
    palette.setColor(QPalette::Highlight, QColor(0x2F, 0x6F, 0xD1));
    palette.setColor(QPalette::HighlightedText, QColor(0xFF, 0xFF, 0xFF));
    palette.setColor(QPalette::ToolTipBase, QColor(0xFF, 0xFF, 0xE6));
    palette.setColor(QPalette::ToolTipText, QColor(0x1F, 0x24, 0x2B));
    qApp->setPalette(palette);
}

// Ввод суммы допускает запятую (русская локаль QDoubleValidator), а также
// точку и пробелы-разделители групп — для устойчивости к копированию из таблиц.
double parseAmount(const QString &text, bool *ok)
{
    QString normalized = text.trimmed();
    normalized.remove(QChar(0x00A0));
    normalized.remove(QChar(0x202F));
    normalized.remove(QLatin1Char(' '));
    normalized.replace(QLatin1Char(','), QLatin1Char('.'));
    return QLocale::c().toDouble(normalized, ok);
}

QString formatAmount(double value)
{
    return QLocale(QLocale::Russian, QLocale::Russia).toString(value, 'f', 2);
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
    , m_model(new RecordModel(this))
{
    applyApplicationTheme();
    setupUi();
    connectSignals();

    updateCount();
    updateDefectUi();
    setStatus(QStringLiteral("Готово. Заполните форму и нажмите «Добавить запись»."));

    qInfo().noquote() << QStringLiteral("[INIT] окно создано, модель записей готова");
    if (QFileInfo::exists(recordsPath())) {
        loadFromFile();
    } else {
        qInfo().noquote() << QStringLiteral("[OPEN] файл записей ещё не создан: %1")
                                 .arg(QDir::toNativeSeparators(recordsPath()));
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    setObjectName(QStringLiteral("MainWindow"));
    setWindowTitle(QStringLiteral("Логирование и валидация — лабораторная работа №15 (Qt 6)"));
    resize(1180, 820);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 10);
    root->setSpacing(10);

    auto *top = new QHBoxLayout;
    top->setSpacing(12);

    // ------------------------------------------------------------- форма
    auto *formGroup = new QGroupBox(QStringLiteral("Новая запись"), this);
    formGroup->setMinimumWidth(430);
    formGroup->setMaximumWidth(470);

    auto *form = new QFormLayout(formGroup);
    form->setContentsMargins(14, 18, 14, 12);
    form->setSpacing(8);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_nameEdit = new QLineEdit(formGroup);
    m_nameEdit->setObjectName(QStringLiteral("nameEdit"));
    m_nameEdit->setPlaceholderText(QStringLiteral("Иванов Пётр"));
    m_nameEdit->setClearButtonEnabled(true);
    m_nameEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("^[\\p{L}][\\p{L} \\-]{1,39}$")), m_nameEdit));
    m_nameEdit->setToolTip(QStringLiteral("Обязательное поле: 2–40 букв, пробел или дефис."));

    m_emailEdit = new QLineEdit(formGroup);
    m_emailEdit->setObjectName(QStringLiteral("emailEdit"));
    m_emailEdit->setPlaceholderText(QStringLiteral("student@example.com"));
    m_emailEdit->setClearButtonEnabled(true);
    m_emailEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(
            QStringLiteral("^[A-Za-z0-9._%+\\-]+@[A-Za-z0-9.\\-]+\\.[A-Za-z]{2,}$")),
        m_emailEdit));
    m_emailEdit->setToolTip(
        QStringLiteral("Формат имя@домен.зона, проверяется QRegularExpressionValidator."));

    m_ageEdit = new QLineEdit(formGroup);
    m_ageEdit->setObjectName(QStringLiteral("ageEdit"));
    m_ageEdit->setPlaceholderText(QStringLiteral("14–99"));
    m_ageEdit->setValidator(new QIntValidator(14, 99, m_ageEdit));
    m_ageEdit->setToolTip(QStringLiteral("Целое число от 14 до 99 (QIntValidator)."));

    m_amountEdit = new QLineEdit(formGroup);
    m_amountEdit->setObjectName(QStringLiteral("amountEdit"));
    m_amountEdit->setPlaceholderText(QStringLiteral("1250,50"));
    auto *amountValidator = new QDoubleValidator(0.01, 1000000.0, 2, m_amountEdit);
    amountValidator->setNotation(QDoubleValidator::StandardNotation);
    amountValidator->setLocale(QLocale(QLocale::Russian, QLocale::Russia));
    m_amountEdit->setValidator(amountValidator);
    m_amountEdit->setToolTip(
        QStringLiteral("Сумма от 0,01 до 1 000 000,00 с двумя знаками после запятой "
                       "(QDoubleValidator)."));

    form->addRow(QStringLiteral("Имя *"), m_nameEdit);
    form->addRow(QStringLiteral("Email *"), m_emailEdit);
    form->addRow(QStringLiteral("Возраст *"), m_ageEdit);
    form->addRow(QStringLiteral("Сумма, ₽ *"), m_amountEdit);

    auto *hint = new QLabel(
        QStringLiteral("Имя обязательно. Email проверяется регулярным выражением, "
                       "возраст — QIntValidator (14–99), сумма — QDoubleValidator "
                       "(0,01–1 000 000,00). Недопустимые символы в поля не вводятся."),
        formGroup);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color:#555; font-size:11px;"));
    form->addRow(hint);

    m_addButton = new QPushButton(QStringLiteral("Добавить запись"), formGroup);
    m_addButton->setObjectName(QStringLiteral("addRecordButton"));
    m_addButton->setMinimumHeight(32);
    m_addButton->setDefault(true);
    form->addRow(m_addButton);

    top->addWidget(formGroup);

    // ----------------------------------------------------------- таблица
    auto *tableGroup =
        new QGroupBox(QStringLiteral("Записи (QAbstractTableModel)"), this);
    auto *tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(10, 14, 10, 10);
    tableLayout->setSpacing(8);

    m_table = new QTableView(tableGroup);
    m_table->setObjectName(QStringLiteral("recordsTable"));
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setWordWrap(false);
    m_table->setTextElideMode(Qt::ElideRight);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(28);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->setColumnWidth(0, 190);
    m_table->setColumnWidth(2, 90);
    m_table->setColumnWidth(3, 130);
    tableLayout->addWidget(m_table, 1);

    auto *tableButtons = new QHBoxLayout;
    m_removeButton = new QPushButton(QStringLiteral("Удалить выбранную"), tableGroup);
    m_removeButton->setObjectName(QStringLiteral("removeRecordButton"));
    m_countLabel = new QLabel(QStringLiteral("Записей: 0"), tableGroup);
    m_countLabel->setStyleSheet(QStringLiteral("color:#444;"));
    tableButtons->addWidget(m_removeButton);
    tableButtons->addStretch(1);
    tableButtons->addWidget(m_countLabel);
    tableLayout->addLayout(tableButtons);

    top->addWidget(tableGroup, 1);
    root->addLayout(top, 1);

    // ------------------------------------------- демонстрация отладки
    auto *debugGroup =
        new QGroupBox(QStringLiteral("Демонстрация отладки: Q_ASSERT и журнал"), this);
    auto *debugLayout = new QHBoxLayout(debugGroup);
    debugLayout->setContentsMargins(12, 14, 12, 10);
    debugLayout->setSpacing(10);

    auto *debugHint = new QLabel(
        QStringLiteral("«Внести ошибку» включает один из трёх намеренных дефектов. "
                       "Выполните действие из подсказки — сработают проверка инварианта "
                       "и запись qCritical() в журнал; «Исправить» возвращает корректный код."),
        debugGroup);
    debugHint->setWordWrap(true);
    debugHint->setMinimumWidth(520);

    m_defectLabel = new QLabel(QStringLiteral("Дефект не внесён"), debugGroup);
    m_defectLabel->setObjectName(QStringLiteral("defectLabel"));
    m_defectLabel->setMinimumWidth(240);

    m_defectButton = new QPushButton(QStringLiteral("Внести ошибку"), debugGroup);
    m_defectButton->setObjectName(QStringLiteral("injectDefectButton"));
    m_fixButton = new QPushButton(QStringLiteral("Исправить"), debugGroup);
    m_fixButton->setObjectName(QStringLiteral("fixDefectButton"));

    debugLayout->addWidget(debugHint, 1);
    debugLayout->addWidget(m_defectLabel);
    debugLayout->addWidget(m_defectButton);
    debugLayout->addWidget(m_fixButton);
    root->addWidget(debugGroup);

    // ------------------------------------------------------------ журнал
    auto *journalGroup =
        new QGroupBox(QStringLiteral("Журнал qDebug() — те же строки пишутся в log.txt"), this);
    auto *journalLayout = new QVBoxLayout(journalGroup);
    journalLayout->setContentsMargins(10, 14, 10, 10);
    journalLayout->setSpacing(8);

    m_journal = new QPlainTextEdit(journalGroup);
    m_journal->setObjectName(QStringLiteral("logView"));
    m_journal->setReadOnly(true);
    m_journal->setMaximumBlockCount(3000);
    QFont mono(QStringLiteral("Consolas"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(9);
    m_journal->setFont(mono);
    m_journal->setMinimumHeight(170);
    journalLayout->addWidget(m_journal, 1);

    auto *journalButtons = new QHBoxLayout;
    m_saveButton = new QPushButton(QStringLiteral("Сохранить в файл"), journalGroup);
    m_saveButton->setObjectName(QStringLiteral("saveButton"));
    m_loadButton = new QPushButton(QStringLiteral("Загрузить из файла"), journalGroup);
    m_loadButton->setObjectName(QStringLiteral("loadButton"));
    m_openLogButton = new QPushButton(QStringLiteral("Открыть лог-файл"), journalGroup);
    m_openLogButton->setObjectName(QStringLiteral("openLogButton"));
    m_clearJournalButton = new QPushButton(QStringLiteral("Очистить журнал"), journalGroup);
    m_clearJournalButton->setObjectName(QStringLiteral("clearJournalButton"));
    journalButtons->addWidget(m_saveButton);
    journalButtons->addWidget(m_loadButton);
    journalButtons->addWidget(m_openLogButton);
    journalButtons->addStretch(1);
    journalButtons->addWidget(m_clearJournalButton);
    journalLayout->addLayout(journalButtons);

    root->addWidget(journalGroup, 1);

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("statusLabel"));
    m_status->setMinimumHeight(24);
    m_status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    root->addWidget(m_status);

    // Подсветка полей, не прошедших проверку, и строк таблицы.
    setStyleSheet(QStringLiteral(
        "QLineEdit[invalid=\"true\"] { border: 1px solid #c0392b; background-color: #fdecea;"
        " color: #7b1e12; }"
        "QTableView { selection-background-color: #cfe3ff; selection-color: #10233f; }"));

    setTabOrder(m_nameEdit, m_emailEdit);
    setTabOrder(m_emailEdit, m_ageEdit);
    setTabOrder(m_ageEdit, m_amountEdit);
    setTabOrder(m_amountEdit, m_addButton);
}

void MainWindow::connectSignals()
{
    connect(m_addButton, &QPushButton::clicked, this, &MainWindow::addRecord);
    connect(m_removeButton, &QPushButton::clicked, this, &MainWindow::removeSelected);
    connect(m_saveButton, &QPushButton::clicked, this, &MainWindow::saveToFile);
    connect(m_loadButton, &QPushButton::clicked, this, &MainWindow::loadFromFile);
    connect(m_openLogButton, &QPushButton::clicked, this, &MainWindow::openLogFile);
    connect(m_clearJournalButton, &QPushButton::clicked, this, &MainWindow::clearJournal);
    connect(m_defectButton, &QPushButton::clicked, this, &MainWindow::injectDefect);
    connect(m_fixButton, &QPushButton::clicked, this, &MainWindow::fixDefect);

    // Сообщения обработчика могут приходить из любого потока, поэтому
    // соединение явно ставится в очередь цикла событий главного потока.
    connect(Logger::instance(), &Logger::messageLogged, this, &MainWindow::onLogMessage,
            Qt::QueuedConnection);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    qInfo().noquote() << QStringLiteral("[CLOSE] окно закрыто, записей в модели: %1")
                             .arg(m_model->rowCount());
    QWidget::closeEvent(event);
}

bool MainWindow::validateForm(QString *error)
{
    clearMarks();
    bool valid = true;
    int errors = 0;

    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        markField(m_nameEdit, true);
        reportValidationError(QStringLiteral("Имя"),
                              QStringLiteral("обязательное поле не заполнено"));
        valid = false;
        ++errors;
    } else if (!m_nameEdit->hasAcceptableInput()) {
        markField(m_nameEdit, true);
        reportValidationError(QStringLiteral("Имя"),
                              QStringLiteral("допустимы буквы, пробел и дефис, длина 2–40"));
        valid = false;
        ++errors;
    }

    if (m_emailEdit->text().trimmed().isEmpty()) {
        markField(m_emailEdit, true);
        reportValidationError(QStringLiteral("Email"),
                              QStringLiteral("обязательное поле не заполнено"));
        valid = false;
        ++errors;
    } else if (!m_emailEdit->hasAcceptableInput()) {
        markField(m_emailEdit, true);
        reportValidationError(QStringLiteral("Email"),
                              QStringLiteral("не соответствует шаблону имя@домен.зона"));
        valid = false;
        ++errors;
    }

    if (m_ageEdit->text().trimmed().isEmpty()) {
        markField(m_ageEdit, true);
        reportValidationError(QStringLiteral("Возраст"),
                              QStringLiteral("обязательное поле не заполнено"));
        valid = false;
        ++errors;
    } else if (!m_ageEdit->hasAcceptableInput()) {
        markField(m_ageEdit, true);
        reportValidationError(QStringLiteral("Возраст"),
                              QStringLiteral("целое число в диапазоне 14–99"));
        valid = false;
        ++errors;
    }

    if (m_amountEdit->text().trimmed().isEmpty()) {
        markField(m_amountEdit, true);
        reportValidationError(QStringLiteral("Сумма"),
                              QStringLiteral("обязательное поле не заполнено"));
        valid = false;
        ++errors;
    } else if (!m_amountEdit->hasAcceptableInput()) {
        markField(m_amountEdit, true);
        reportValidationError(
            QStringLiteral("Сумма"),
            QStringLiteral("число в диапазоне 0,01–1 000 000,00 с двумя знаками после запятой"));
        valid = false;
        ++errors;
    }

    if (!valid)
        qWarning().noquote() << QStringLiteral("[VALID] форма не прошла проверку, полей с ошибками: %1")
                                    .arg(errors);

    if (!valid && error)
        *error = QStringLiteral("проверьте выделенные поля");
    return valid;
}

Record MainWindow::buildRecord() const
{
    Record record;
    record.name = m_nameEdit->text().trimmed();
    record.email = m_emailEdit->text().trimmed();
    record.age = m_ageEdit->text().toInt();

    bool ok = false;
    record.amount = parseAmount(m_amountEdit->text(), &ok);
    if (!ok)
        record.amount = 0.0;
    return record;
}

bool MainWindow::appendRecordChecked(RecordModel *model, const Record &record)
{
    if (!LV_ASSERT_X(model != nullptr, "MainWindow::appendRecordChecked",
                     "модель записей не должна быть nullptr"))
        return false;

    model->appendRecord(record);
    return true;
}

void MainWindow::addRecord()
{
    Q_ASSERT(m_model != nullptr); // инвариант: модель создана в конструкторе

    QString error;
    if (!validateForm(&error)) {
        qWarning().noquote() << QStringLiteral("[ADD] запись не добавлена: %1").arg(error);
        setStatus(QStringLiteral("Запись не добавлена: %1").arg(error), true);
        return;
    }

    Record record = buildRecord();
    const QString typedEmail = m_emailEdit->text().trimmed();

    if (m_defect == Defect::EmailTruncate) {
        // Намеренный дефект №3: строка обрезается при «копировании» в модель.
        record.email.chop(1);
    }

    if (!LV_ASSERT_X(record.email == typedEmail, "MainWindow::addRecord",
                     "email в модели должен совпадать с проверенным значением формы")) {
        setStatus(QStringLiteral("Внутренняя ошибка: данные искажены, запись не добавлена"), true);
        return;
    }

    RecordModel *target = (m_defect == Defect::NullModel) ? nullptr : m_model;
    if (!appendRecordChecked(target, record)) {
        setStatus(QStringLiteral("Внутренняя ошибка: модель записей недоступна"), true);
        return;
    }

    updateCount();
    qInfo().noquote() << QStringLiteral("[ADD] запись добавлена: %1 <%2>, возраст %3, сумма %4")
                             .arg(record.name, record.email)
                             .arg(record.age)
                             .arg(formatAmount(record.amount));
    setStatus(QStringLiteral("Запись «%1» добавлена, всего записей: %2")
                  .arg(record.name)
                  .arg(m_model->rowCount()));

    m_table->selectRow(m_model->rowCount() - 1);
    m_table->scrollToBottom();
    m_nameEdit->clear();
    m_emailEdit->clear();
    m_ageEdit->clear();
    m_amountEdit->clear();
    m_nameEdit->setFocus();
}

void MainWindow::removeSelected()
{
    Q_ASSERT(m_model != nullptr);

    int row = selectedRow();
    if (row < 0) {
        qWarning().noquote() << QStringLiteral("[DEL] строка не выбрана");
        setStatus(QStringLiteral("Сначала выберите запись в таблице"), true);
        return;
    }

    if (m_defect == Defect::BadIndex)
        row += 1; // Намеренный дефект №2: смещение индекса на единицу.

    if (!LV_ASSERT_X(row >= 0 && row < m_model->rowCount(), "MainWindow::removeSelected",
                     "индекс строки должен попадать в диапазон модели")) {
        setStatus(QStringLiteral("Удаление отменено: индекс строки вне диапазона модели"), true);
        return;
    }

    const QString name = m_model->recordAt(row).name;
    m_model->removeRecord(row);
    updateCount();
    qInfo().noquote() << QStringLiteral("[DEL] запись удалена: %1 (строка %2)").arg(name).arg(row);
    setStatus(QStringLiteral("Запись «%1» удалена, осталось записей: %2")
                  .arg(name)
                  .arg(m_model->rowCount()));

    if (m_model->rowCount() > 0)
        m_table->selectRow(qMin(row, m_model->rowCount() - 1));
}

void MainWindow::saveToFile()
{
    Q_ASSERT(m_model != nullptr);

    if (m_model->rowCount() == 0) {
        qWarning().noquote() << QStringLiteral("[SAVE] нечего сохранять: таблица пуста");
        setStatus(QStringLiteral("Нечего сохранять: таблица пуста"), true);
        return;
    }

    QJsonArray records;
    for (const Record &record : m_model->records()) {
        QJsonObject object;
        object.insert(QStringLiteral("name"), record.name);
        object.insert(QStringLiteral("email"), record.email);
        object.insert(QStringLiteral("age"), record.age);
        object.insert(QStringLiteral("amount"), record.amount);
        records.append(object);
    }

    QJsonObject root;
    root.insert(QStringLiteral("application"), QStringLiteral("LoggingValidation"));
    root.insert(QStringLiteral("savedAt"),
                QDateTime::currentDateTime().toString(Qt::ISODate));
    root.insert(QStringLiteral("records"), records);

    const QString path = recordsPath();
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qCritical().noquote() << QStringLiteral("[SAVE] не удалось открыть %1: %2")
                                     .arg(QDir::toNativeSeparators(path), file.errorString());
        setStatus(QStringLiteral("Ошибка сохранения: %1").arg(file.errorString()), true);
        return;
    }

    const QByteArray payload = QJsonDocument(root).toJson(QJsonDocument::Indented);
    const qint64 written = file.write(payload);
    file.close();
    if (written != payload.size()) {
        qCritical().noquote() << QStringLiteral("[SAVE] запись в %1 выполнена не полностью")
                                     .arg(QDir::toNativeSeparators(path));
        setStatus(QStringLiteral("Ошибка сохранения: файл записан не полностью"), true);
        return;
    }

    qInfo().noquote() << QStringLiteral("[SAVE] сохранено записей: %1 в %2")
                             .arg(m_model->rowCount())
                             .arg(QDir::toNativeSeparators(path));
    setStatus(QStringLiteral("Сохранено записей: %1").arg(m_model->rowCount()));
}

void MainWindow::loadFromFile()
{
    Q_ASSERT(m_model != nullptr);

    const QString path = recordsPath();
    QFile file(path);
    if (!file.exists()) {
        qWarning().noquote() << QStringLiteral("[OPEN] файл записей не найден: %1")
                                    .arg(QDir::toNativeSeparators(path));
        setStatus(QStringLiteral("Файл записей ещё не создан — сначала сохраните данные"), true);
        return;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical().noquote() << QStringLiteral("[OPEN] не удалось открыть %1: %2")
                                     .arg(QDir::toNativeSeparators(path), file.errorString());
        setStatus(QStringLiteral("Не удалось открыть файл записей"), true);
        return;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        qCritical().noquote()
            << QStringLiteral("[OPEN] повреждён JSON %1: %2 (позиция %3)")
                   .arg(QDir::toNativeSeparators(path), parseError.errorString())
                   .arg(parseError.offset);
        setStatus(QStringLiteral("Файл записей повреждён — данные не загружены"), true);
        return;
    }

    const QJsonArray array = document.object().value(QStringLiteral("records")).toArray();
    QVector<Record> records;
    records.reserve(array.size());
    for (const QJsonValue &value : array) {
        const QJsonObject object = value.toObject();
        Record record;
        record.name = object.value(QStringLiteral("name")).toString();
        record.email = object.value(QStringLiteral("email")).toString();
        record.age = object.value(QStringLiteral("age")).toInt();
        record.amount = object.value(QStringLiteral("amount")).toDouble();
        records.append(record);
    }

    m_model->setRecords(records);
    updateCount();
    if (m_model->rowCount() > 0)
        m_table->selectRow(0);

    qInfo().noquote() << QStringLiteral("[OPEN] загружено записей: %1 из %2")
                             .arg(records.size())
                             .arg(QDir::toNativeSeparators(path));
    setStatus(QStringLiteral("Загружено записей: %1").arg(records.size()));
}

void MainWindow::openLogFile()
{
    qInfo().noquote() << QStringLiteral("[LOGVIEW] открытие файла журнала: %1")
                             .arg(QDir::toNativeSeparators(Logger::filePath()));
    LogViewerDialog dialog(Logger::filePath(), this);
    dialog.exec();
    qInfo().noquote() << QStringLiteral("[LOGVIEW] просмотр журнала закрыт");
}

void MainWindow::clearJournal()
{
    m_journal->clear();
    qInfo().noquote()
        << QStringLiteral("[UI] журнал в окне очищен; файл log.txt не изменяется");
}

void MainWindow::injectDefect()
{
    const int number = (m_defectNumber % 3) + 1;
    m_defectNumber = number;
    m_defect = static_cast<Defect>(number);

    updateDefectUi();
    qWarning().noquote() << QStringLiteral("[DEFECT] внесён дефект %1/3: %2")
                                .arg(number)
                                .arg(defectName(m_defect));

    QString action;
    switch (m_defect) {
    case Defect::NullModel:
        action = QStringLiteral("нажмите «Добавить запись»");
        break;
    case Defect::BadIndex:
        action = QStringLiteral("выберите последнюю строку и нажмите «Удалить выбранную»");
        break;
    case Defect::EmailTruncate:
        action = QStringLiteral("нажмите «Добавить запись»");
        break;
    case Defect::None:
        break;
    }

    setStatus(QStringLiteral("Внесён дефект «%1». Чтобы поймать его: %2.")
                  .arg(defectName(m_defect), action),
              true);
}

void MainWindow::fixDefect()
{
    if (m_defect == Defect::None) {
        qInfo().noquote() << QStringLiteral("[FIX] активных дефектов нет");
        return;
    }

    const QString name = defectName(m_defect);
    m_defect = Defect::None;
    m_defectNumber = 0;
    updateDefectUi();
    qInfo().noquote() << QStringLiteral("[FIX] дефект «%1» устранён, инварианты восстановлены")
                             .arg(name);
    setStatus(QStringLiteral("Дефект «%1» устранён — повторите действие").arg(name));
}

void MainWindow::onLogMessage(const QString &line)
{
    m_journal->appendPlainText(line);
}

int MainWindow::selectedRow() const
{
    if (!m_table || !m_table->selectionModel())
        return -1;
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return -1;
    return rows.first().row();
}

void MainWindow::updateCount()
{
    m_countLabel->setText(QStringLiteral("Записей: %1").arg(m_model->rowCount()));
}

void MainWindow::updateDefectUi()
{
    const bool active = m_defect != Defect::None;
    m_fixButton->setEnabled(active);

    if (active) {
        m_defectLabel->setText(
            QStringLiteral("Дефект %1/3: %2").arg(m_defectNumber).arg(defectName(m_defect)));
        m_defectLabel->setStyleSheet(QStringLiteral("color:#a11; font-weight:bold;"));
    } else {
        m_defectLabel->setText(QStringLiteral("Дефект не внесён"));
        m_defectLabel->setStyleSheet(QStringLiteral("color:#1a5e20;"));
    }
}

void MainWindow::markField(QWidget *field, bool invalid)
{
    if (!field)
        return;
    field->setProperty("invalid", invalid);
    field->style()->unpolish(field);
    field->style()->polish(field);
}

void MainWindow::clearMarks()
{
    const QList<QLineEdit *> fields{m_nameEdit, m_emailEdit, m_ageEdit, m_amountEdit};
    for (QLineEdit *field : fields)
        markField(field, false);
}

void MainWindow::reportValidationError(const QString &field, const QString &message)
{
    qWarning().noquote() << QStringLiteral("[VALID] %1: %2").arg(field, message);
    setStatus(QStringLiteral("Ошибка ввода — %1: %2").arg(field, message), true);
}

void MainWindow::setStatus(const QString &text, bool error)
{
    m_status->setText(text);
    m_status->setStyleSheet(error ? QStringLiteral("color:#a11; font-weight:bold;")
                                  : QStringLiteral("color:#1a5e20;"));
}

QString MainWindow::recordsPath() const
{
    return Logger::dataDir() + QStringLiteral("/records.json");
}

QString MainWindow::defectName(Defect defect)
{
    switch (defect) {
    case Defect::None:
        return QStringLiteral("нет");
    case Defect::NullModel:
        return QStringLiteral("нулевая модель");
    case Defect::BadIndex:
        return QStringLiteral("смещённый индекс");
    case Defect::EmailTruncate:
        return QStringLiteral("искажение email");
    }
    return QStringLiteral("неизвестный");
}
