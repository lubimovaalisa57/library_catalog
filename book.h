#pragma once

#include <QString>

struct Book {
    int id = -1;
    QString title;
    QString author;
    int year = 0;
    QString isbn;
    QString genre;
    QString status = "to_read";
    int rating = 0;
    int pages = 0;
    QString notes;
};