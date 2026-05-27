#include <QApplication>
#include <QMessageBox>
#include "mainwindow.h"
#include "databasemanager.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("BMSTU");
    QCoreApplication::setApplicationName("LibraryCatalog");

    DatabaseManager db;
    if (!db.open()) {
        QMessageBox::critical(nullptr, QObject::tr("Ошибка"),
                              QObject::tr("Не удалось открыть базу данных:\n%1")
                                  .arg(db.lastError()));
        return 1;
    }

    MainWindow w(&db);
    w.show();
    return app.exec();
}