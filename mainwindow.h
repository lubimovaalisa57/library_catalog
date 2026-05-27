#pragma once

#include <QMainWindow>
#include <QVariantMap>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
class QSqlTableModel;
class QSortFilterProxyModel;
class QThread;
QT_END_NAMESPACE

class DatabaseManager;
class OpenLibraryClient;
class StatisticsWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(DatabaseManager *db, QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onAddBook();
    void onEditBook();
    void onRemoveBook();
    void onSearchTextChanged(const QString &text);
    void onStatusFilterChanged(int index);
    void onImportJson();
    void onExportJson();
    void onFetchByIsbn();
    void onAddFromFetch();
    void onFetchFinished(const QVariantMap &data);
    void onFetchFailed(const QString &message);
    void onRefreshStats();
    void onToggleTheme();

private:
    void setupMenuAndToolbar();
    void setupTableModel();
    void setupStatisticsTab();
    void setupNetworkThread();
    void updateStatusBar();
    void refreshTable();
    void applyTheme();

    Ui::MainWindow *ui;
    DatabaseManager *m_db;
    QSqlTableModel *m_model;
    QSortFilterProxyModel *m_proxy;
    StatisticsWidget *m_stats;
    QThread *m_networkThread;
    OpenLibraryClient *m_client;
    QVariantMap m_lastFetchedData;
    bool m_isDarkTheme = false;
};