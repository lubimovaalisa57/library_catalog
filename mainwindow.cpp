#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "databasemanager.h"
#include "openlibraryclient.h"
#include "statisticswidget.h"
#include "bookdialog.h"
#include "book.h"

#include <QSqlTableModel>
#include <QSortFilterProxyModel>
#include <QThread>
#include <QMessageBox>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QSettings>
#include <QSqlQuery>
#include <QStatusBar>
#include <QDate>
#include <QRegularExpression>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QAction>
#include <QPushButton>
#include <QLabel>
#include <QTabWidget>
#include <QDebug>
#include <QApplication>
#include <QDebug>
#include <QButtonGroup>

MainWindow::MainWindow(DatabaseManager *db, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_db(db)
    , m_model(nullptr)
    , m_proxy(nullptr)
    , m_stats(nullptr)
    , m_networkThread(nullptr)
    , m_client(nullptr)
{
    ui->setupUi(this);
    setupMenuAndToolbar();
    setupTableModel();
    setupStatisticsTab();
    setupNetworkThread();

    QSettings settings;
    restoreGeometry(settings.value("geometry").toByteArray());

    connect(ui->fetchButton, &QPushButton::clicked, this, &MainWindow::onFetchByIsbn);
    connect(ui->addFromFetchButton, &QPushButton::clicked, this, &MainWindow::onAddFromFetch);

    updateStatusBar();
}

MainWindow::~MainWindow()
{
    QSettings settings;
    settings.setValue("geometry", saveGeometry());

    if (m_networkThread) {
        m_networkThread->quit();
        m_networkThread->wait();
    }
    delete ui;
}

void MainWindow::setupMenuAndToolbar()
{
    // Подключаем действия из меню
    connect(ui->actionImportJson, &QAction::triggered, this, &MainWindow::onImportJson);
    connect(ui->actionExportJson, &QAction::triggered, this, &MainWindow::onExportJson);
    connect(ui->actionExit, &QAction::triggered, this, &QWidget::close);
    connect(ui->actionAddBook, &QAction::triggered, this, &MainWindow::onAddBook);
    connect(ui->actionEditBook, &QAction::triggered, this, &MainWindow::onEditBook);
    connect(ui->actionRemoveBook, &QAction::triggered, this, &MainWindow::onRemoveBook);
    connect(ui->actionRefreshStats, &QAction::triggered, this, &MainWindow::onRefreshStats);
    connect(ui->actionAbout, &QAction::triggered, this, [this]() {
        QMessageBox::about(this, tr("О программе"),
                           tr("Каталог электронной библиотеки\n"
                              "Версия 1.0\n"
                              "Разработано для МГТУ им. Н.Э. Баумана\n\n"
                              "Творческая часть:\n"
                              "• Светлая/тёмная тема\n"
                              "• Расширенная статистика (3 вида графиков)"));
    });

    // Добавляем переключатель темы в меню Вид (menu_3 из .ui файла)
    QAction *themeAction = new QAction(tr("Тёмная тема"), this);
    themeAction->setCheckable(true);
    connect(themeAction, &QAction::toggled, this, &MainWindow::onToggleTheme);
    ui->menu_3->addAction(themeAction);

    // Восстанавливаем последний фильтр
    QSettings settings;
    int lastFilter = settings.value("statusFilter", 0).toInt();
    ui->statusFilterCombo->setCurrentIndex(lastFilter);
}

void MainWindow::onToggleTheme()
{
    m_isDarkTheme = !m_isDarkTheme;
    applyTheme();
}

void MainWindow::applyTheme()
{
    if (m_isDarkTheme) {
        QString darkStyle = R"(
            QMainWindow, QDialog {
                background-color: #2d2d2d;
                color: #ffffff;
            }
            QTableView {
                background-color: #3c3c3c;
                alternate-background-color: #2d2d2d;
                color: #ffffff;
                gridline-color: #555555;
            }
            QHeaderView::section {
                background-color: #4a4a4a;
                color: #ffffff;
                padding: 4px;
            }
            QPushButton {
                background-color: #5a5a5a;
                color: #ffffff;
                border: 1px solid #6a6a6a;
                border-radius: 4px;
                padding: 6px;
            }
            QPushButton:hover {
                background-color: #6a6a6a;
            }
            QLineEdit, QComboBox, QSpinBox, QPlainTextEdit {
                background-color: #3c3c3c;
                color: #ffffff;
                border: 1px solid #555555;
                border-radius: 3px;
            }
            QTabWidget::pane {
                background-color: #2d2d2d;
                border: 1px solid #555555;
            }
            QTabBar::tab {
                background-color: #3c3c3c;
                color: #ffffff;
                padding: 6px;
            }
            QTabBar::tab:selected {
                background-color: #5a5a5a;
            }
            QMenuBar {
                background-color: #3c3c3c;
                color: #ffffff;
            }
            QMenu {
                background-color: #3c3c3c;
                color: #ffffff;
            }
            QMenu::item:selected {
                background-color: #5a5a5a;
            }
            QStatusBar {
                background-color: #3c3c3c;
                color: #ffffff;
            }
            QLabel {
                color: #ffffff;
            }
        )";
        qApp->setStyleSheet(darkStyle);
    } else {
        qApp->setStyleSheet("");
    }

    if (m_stats) {
        m_stats->update();
    }
}

void MainWindow::setupTableModel()
{
    m_model = new QSqlTableModel(this, m_db->database());
    m_model->setTable("books");
    m_model->setEditStrategy(QSqlTableModel::OnFieldChange);
    m_model->select();

    m_model->setHeaderData(1, Qt::Horizontal, tr("Название"));
    m_model->setHeaderData(2, Qt::Horizontal, tr("Автор"));
    m_model->setHeaderData(3, Qt::Horizontal, tr("Год"));
    m_model->setHeaderData(4, Qt::Horizontal, tr("ISBN"));
    m_model->setHeaderData(5, Qt::Horizontal, tr("Жанр"));
    m_model->setHeaderData(6, Qt::Horizontal, tr("Статус"));
    m_model->setHeaderData(7, Qt::Horizontal, tr("Рейтинг"));
    m_model->setHeaderData(8, Qt::Horizontal, tr("Страниц"));
    m_model->setHeaderData(9, Qt::Horizontal, tr("Заметки"));

    ui->tableView->setColumnHidden(0, true);

    m_proxy = new QSortFilterProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterKeyColumn(-1);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);

    ui->tableView->setModel(m_proxy);
    ui->tableView->setSortingEnabled(true);
    ui->tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableView->setSelectionMode(QAbstractItemView::SingleSelection);

    connect(ui->searchLineEdit, &QLineEdit::textChanged,
            this, &MainWindow::onSearchTextChanged);
    connect(ui->statusFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onStatusFilterChanged);
}

void MainWindow::setupStatisticsTab()
{
    // Очищаем существующий layout если есть
    QLayout *oldLayout = ui->statisticsTab_2->layout();
    if (oldLayout) {
        delete oldLayout;
    }

    QVBoxLayout *layout = new QVBoxLayout(ui->statisticsTab_2);

    // Кнопки для переключения графиков
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *btnBar = new QPushButton("По годам");
    QPushButton *btnPie = new QPushButton("По жанрам");
    QPushButton *btnHeat = new QPushButton("Активность");

    // Убираем фокус с кнопок (чтобы не было синего контура)
    btnBar->setFocusPolicy(Qt::NoFocus);
    btnPie->setFocusPolicy(Qt::NoFocus);
    btnHeat->setFocusPolicy(Qt::NoFocus);

    // Делаем кнопки checkable
    btnBar->setCheckable(true);
    btnPie->setCheckable(true);
    btnHeat->setCheckable(true);

    // По умолчанию выбрана кнопка "По годам"
    btnBar->setChecked(true);

    btnBar->setToolTip("Столбчатая диаграмма: количество книг по годам");
    btnPie->setToolTip("Круговая диаграмма: распределение по жанрам");
    btnHeat->setToolTip("Тепловая карта: активность чтения по дням");

    buttonLayout->addWidget(btnBar);
    buttonLayout->addWidget(btnPie);
    buttonLayout->addWidget(btnHeat);

    m_stats = new StatisticsWidget();

    layout->addLayout(buttonLayout);
    layout->addWidget(m_stats);

    // Подключаем кнопки напрямую (без QOverload)
    connect(btnBar, &QPushButton::clicked, [this, btnBar, btnPie, btnHeat]() {
        btnBar->setChecked(true);
        btnPie->setChecked(false);
        btnHeat->setChecked(false);
        m_stats->setChartType(0);
        m_stats->setYearCounts(m_db->countByYear());

        // Сбрасываем фокус
        btnBar->clearFocus();
        btnPie->clearFocus();
        btnHeat->clearFocus();
    });

    connect(btnPie, &QPushButton::clicked, [this, btnBar, btnPie, btnHeat]() {
        btnBar->setChecked(false);
        btnPie->setChecked(true);
        btnHeat->setChecked(false);
        m_stats->setChartType(1);
        m_stats->setGenreCounts(m_db->countByGenre());

        // Сбрасываем фокус
        btnBar->clearFocus();
        btnPie->clearFocus();
        btnHeat->clearFocus();
    });

    connect(btnHeat, &QPushButton::clicked, [this, btnBar, btnPie, btnHeat]() {
        btnBar->setChecked(false);
        btnPie->setChecked(false);
        btnHeat->setChecked(true);
        m_stats->setChartType(2);
        m_stats->update();

        // Сбрасываем фокус
        btnBar->clearFocus();
        btnPie->clearFocus();
        btnHeat->clearFocus();
    });

    // Инициализируем начальные данные
    onRefreshStats();
}

void MainWindow::setupNetworkThread()
{
    m_networkThread = new QThread(this);
    m_client = new OpenLibraryClient();
    m_client->moveToThread(m_networkThread);

    connect(m_networkThread, &QThread::finished, m_client, &QObject::deleteLater);
    connect(m_client, &OpenLibraryClient::finished, this, &MainWindow::onFetchFinished);
    connect(m_client, &OpenLibraryClient::failed, this, &MainWindow::onFetchFailed);

    m_networkThread->start();
}

void MainWindow::updateStatusBar()
{
    int rowCount = m_model->rowCount();
    statusBar()->showMessage(tr("Всего книг: %1").arg(rowCount), 3000);
}

void MainWindow::refreshTable()
{
    m_model->select();
    updateStatusBar();
    onRefreshStats();
}

void MainWindow::onAddBook()
{
    BookDialog dialog(this);
    dialog.setWindowTitle(tr("Новая книга"));

    if (dialog.exec() == QDialog::Accepted) {
        Book b = dialog.getBook();
        int id = m_db->addBook(b);
        if (id > 0) {
            refreshTable();
        } else {
            QMessageBox::warning(this, tr("Ошибка"),
                                 tr("Не удалось добавить книгу"));
        }
    }
}

void MainWindow::onEditBook()
{
    QModelIndexList selected = ui->tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, tr("Информация"),
                                 tr("Выберите книгу для редактирования"));
        return;
    }

    QModelIndex sourceIndex = m_proxy->mapToSource(selected.first());
    int row = sourceIndex.row();
    int id = m_model->data(m_model->index(row, 0)).toInt();

    std::optional<Book> optBook = m_db->getBookById(id);
    if (!optBook.has_value()) {
        QMessageBox::warning(this, tr("Ошибка"),
                             tr("Книга не найдена"));
        return;
    }

    BookDialog dialog(this);
    dialog.setWindowTitle(tr("Редактирование книги"));
    dialog.setBook(optBook.value());

    if (dialog.exec() == QDialog::Accepted) {
        Book b = dialog.getBook();
        b.id = id;
        if (m_db->updateBook(b)) {
            refreshTable();
        } else {
            QMessageBox::warning(this, tr("Ошибка"),
                                 tr("Не удалось обновить книгу"));
        }
    }
}

void MainWindow::onRemoveBook()
{
    QModelIndexList selected = ui->tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, tr("Информация"),
                                 tr("Выберите книгу для удаления"));
        return;
    }

    QModelIndex sourceIndex = m_proxy->mapToSource(selected.first());
    int row = sourceIndex.row();
    QString title = m_model->data(m_model->index(row, 1)).toString();

    QMessageBox::StandardButton reply = QMessageBox::question(
        this, tr("Подтверждение"),
        tr("Удалить книгу \"%1\"?").arg(title),
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        int id = m_model->data(m_model->index(row, 0)).toInt();
        if (m_db->removeBook(id)) {
            refreshTable();
        } else {
            QMessageBox::warning(this, tr("Ошибка"),
                                 tr("Не удалось удалить книгу"));
        }
    }
}

void MainWindow::onSearchTextChanged(const QString &text)
{
    m_proxy->setFilterFixedString(text);
}

void MainWindow::onStatusFilterChanged(int index)
{
    QSettings settings;
    settings.setValue("statusFilter", index);

    QString status;
    switch (index) {
    case 1: status = "to_read"; break;
    case 2: status = "reading"; break;
    case 3: status = "done"; break;
    default: status.clear(); break;
    }

    if (status.isEmpty()) {
        m_proxy->setFilterRegularExpression(QRegularExpression());
    } else {
        m_proxy->setFilterRegularExpression(QRegularExpression(status, QRegularExpression::CaseInsensitiveOption));
        m_proxy->setFilterKeyColumn(6);
    }
}

void MainWindow::onImportJson()
{
    QSettings settings;
    QString lastDir = settings.value("lastImportDir").toString();

    QString fileName = QFileDialog::getOpenFileName(
        this, tr("Импорт из JSON"), lastDir,
        tr("JSON файлы (*.json);;Все файлы (*)"));

    if (fileName.isEmpty())
        return;

    settings.setValue("lastImportDir", QFileInfo(fileName).absolutePath());

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Ошибка"),
                             tr("Не удалось открыть файл: %1").arg(file.errorString()));
        return;
    }

    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        QMessageBox::warning(this, tr("Ошибка"),
                             tr("Невалидный JSON файл"));
        return;
    }

    if (!doc.isArray()) {
        QMessageBox::warning(this, tr("Ошибка"),
                             tr("JSON должен содержать массив книг"));
        return;
    }

    QSqlDatabase db = m_db->database();
    db.transaction();

    int added = 0;
    int skipped = 0;

    for (const QJsonValue &val : doc.array()) {
        if (!val.isObject())
            continue;

        QJsonObject obj = val.toObject();
        if (!obj.contains("title") || !obj.contains("author")) {
            skipped++;
            continue;
        }

        Book b;
        b.title = obj["title"].toString();
        b.author = obj["author"].toString();
        b.year = obj["year"].toInt();
        b.isbn = obj["isbn"].toString();
        b.genre = obj["genre"].toString();
        b.status = obj["status"].toString();
        if (b.status.isEmpty())
            b.status = "to_read";
        b.rating = obj["rating"].toInt();
        b.pages = obj["pages"].toInt();
        b.notes = obj["notes"].toString();

        if (!b.isbn.isEmpty() && m_db->existsByIsbn(b.isbn)) {
            skipped++;
            continue;
        }

        if (m_db->addBook(b) > 0) {
            added++;
        } else {
            db.rollback();
            QMessageBox::warning(this, tr("Ошибка"),
                                 tr("Ошибка при добавлении книги"));
            return;
        }
    }

    db.commit();
    refreshTable();
    statusBar()->showMessage(tr("Импортировано: %1, пропущено: %2")
                                 .arg(added).arg(skipped), 5000);
}

void MainWindow::onExportJson()
{
    QSettings settings;
    QString lastDir = settings.value("lastExportDir").toString();

    QString fileName = QFileDialog::getSaveFileName(
        this, tr("Экспорт в JSON"), lastDir,
        tr("JSON файлы (*.json);;Все файлы (*)"));

    if (fileName.isEmpty())
        return;

    settings.setValue("lastExportDir", QFileInfo(fileName).absolutePath());

    QSqlQuery q(m_db->database());
    q.exec("SELECT title, author, year, isbn, genre, status, rating, pages, notes FROM books");

    QJsonArray booksArray;
    while (q.next()) {
        QJsonObject obj;
        obj["title"] = q.value(0).toString();
        obj["author"] = q.value(1).toString();
        obj["year"] = q.value(2).toInt();
        obj["isbn"] = q.value(3).toString();
        obj["genre"] = q.value(4).toString();
        obj["status"] = q.value(5).toString();
        obj["rating"] = q.value(6).toInt();
        obj["pages"] = q.value(7).toInt();
        obj["notes"] = q.value(8).toString();
        booksArray.append(obj);
    }

    QJsonDocument doc(booksArray);
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, tr("Ошибка"),
                             tr("Не удалось создать файл: %1").arg(file.errorString()));
        return;
    }

    file.write(doc.toJson());
    file.close();
    statusBar()->showMessage(tr("Экспортировано книг: %1").arg(booksArray.size()), 3000);
}

void MainWindow::onFetchByIsbn()
{
    QString isbn = ui->isbnLineEdit->text().trimmed();
    isbn.remove('-');
    if (isbn.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"),
                             tr("Введите ISBN"));
        return;
    }

    ui->fetchButton->setEnabled(false);
    ui->addFromFetchButton->setEnabled(false);
    statusBar()->showMessage(tr("Загрузка данных с OpenLibrary..."));

    QMetaObject::invokeMethod(m_client, "fetchByIsbn",
                              Qt::QueuedConnection,
                              Q_ARG(QString, isbn));
}

void MainWindow::onAddFromFetch()
{
    if (m_lastFetchedData.isEmpty())
        return;

    QString isbn = m_lastFetchedData["isbn"].toString();
    if (m_db->existsByIsbn(isbn)) {
        QMessageBox::warning(this, tr("Ошибка"),
                             tr("Книга с ISBN %1 уже существует в библиотеке").arg(isbn));
        return;
    }

    Book b;
    b.title = m_lastFetchedData["title"].toString();
    b.author = m_lastFetchedData["author"].toString();
    b.year = m_lastFetchedData["year"].toInt();
    b.isbn = isbn;
    b.genre = m_lastFetchedData["genre"].toString();
    b.pages = m_lastFetchedData["pages"].toInt();
    b.status = "to_read";

    int id = m_db->addBook(b);
    if (id > 0) {
        refreshTable();
        ui->tabWidget->setCurrentIndex(0);
        statusBar()->showMessage(tr("Книга добавлена"), 3000);
        ui->addFromFetchButton->setEnabled(false);
        ui->isbnLineEdit->clear();
        ui->fetchedTitleLabel->setText("—");
        ui->fetchedAuthorLabel->setText("—");
        ui->fetchedYearLabel->setText("—");
        ui->fetchedPagesLabel->setText("—");
        ui->fetchedIsbnLabel->setText("—");
        m_lastFetchedData.clear();
    } else {
        QMessageBox::warning(this, tr("Ошибка"),
                             tr("Не удалось добавить книгу"));
    }
}

void MainWindow::onFetchFinished(const QVariantMap &data)
{
    ui->fetchButton->setEnabled(true);
    statusBar()->showMessage(tr("Загрузка завершена"), 3000);

    ui->fetchedTitleLabel->setText(data["title"].toString());
    ui->fetchedAuthorLabel->setText(data["author"].toString());
    ui->fetchedYearLabel->setText(data["year"].toInt() > 0 ?
                                      QString::number(data["year"].toInt()) : "—");
    ui->fetchedPagesLabel->setText(data["pages"].toInt() > 0 ?
                                       QString::number(data["pages"].toInt()) : "—");
    ui->fetchedIsbnLabel->setText(data["isbn"].toString());

    m_lastFetchedData = data;
    ui->addFromFetchButton->setEnabled(true);
}

void MainWindow::onFetchFailed(const QString &message)
{
    ui->fetchButton->setEnabled(true);
    ui->addFromFetchButton->setEnabled(false);
    statusBar()->clearMessage();
    QMessageBox::warning(this, tr("Ошибка загрузки"),
                         tr("Не удалось получить данные:\n%1").arg(message));
}

void MainWindow::onRefreshStats()
{
    qDebug() << "=== onRefreshStats ===";
    if (m_stats) {
        QMap<int, int> years = m_db->countByYear();
        QMap<QString, int> genres = m_db->countByGenre();
        qDebug() << "Years count:" << years.size() << "Genres count:" << genres.size();
        m_stats->setYearCounts(years);
        m_stats->setGenreCounts(genres);
    } else {
        qDebug() << "m_stats is NULL!";
    }
}