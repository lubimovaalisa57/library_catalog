#pragma once

#include <QDialog>
#include "book.h"

namespace Ui {
class BookDialog;
}

class BookDialog : public QDialog
{
    Q_OBJECT

public:
    explicit BookDialog(QWidget *parent = nullptr);
    ~BookDialog();

    void setBook(const Book &book);
    Book getBook() const;

private slots:
    void onSaveClicked();
    void validateFields();

private:
    void setupValidators();

    Ui::BookDialog *ui;
};