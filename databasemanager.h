#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QMap>
#include <optional>
#include "book.h"

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool open();
    QString lastError() const { return m_lastError; }
    QSqlDatabase database() const { return m_db; }

    int addBook(const Book &b);
    bool updateBook(const Book &b);
    bool removeBook(int id);
    std::optional<Book> getBookById(int id);
    bool existsByIsbn(const QString &isbn);
    QMap<QString, int> countByStatus();
    QMap<int, int> countByYear();
    QMap<QString, int> countByGenre();  // НОВЫЙ МЕТОД

private:
    bool createSchemaIfNeeded();

    QSqlDatabase m_db;
    QString m_lastError;
};