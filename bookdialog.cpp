#include "bookdialog.h"
#include "ui_bookdialog.h"
#include <QRegularExpressionValidator>
#include <QMessageBox>
#include <QDate>

BookDialog::BookDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::BookDialog)
{
    ui->setupUi(this);
    setupValidators();

    connect(ui->saveButton, &QPushButton::clicked, this, &BookDialog::onSaveClicked);
    connect(ui->cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(ui->titleEdit, &QLineEdit::textChanged, this, &BookDialog::validateFields);
    connect(ui->authorEdit, &QLineEdit::textChanged, this, &BookDialog::validateFields);

    validateFields();
}

BookDialog::~BookDialog()
{
    delete ui;
}

void BookDialog::setupValidators()
{
    QRegularExpression isbnRegex("^(\\d{10}|\\d{13}|\\d{3}-\\d{10}|\\d{3}-\\d{9}-\\d{1})$");
    ui->isbnEdit->setValidator(new QRegularExpressionValidator(isbnRegex, this));

    int currentYear = QDate::currentDate().year();
    ui->yearSpin->setRange(1, currentYear);
    ui->ratingSpin->setRange(0, 5);
    ui->pagesSpin->setRange(0, 5000);

    ui->genreCombo->addItems({
        "Художественная литература",
        "Научная литература",
        "Программирование",
        "Биография",
        "История",
        "Фантастика",
        "Детектив",
        "Поэзия",
        "Другое"
    });
    ui->genreCombo->setEditable(true);

    ui->statusCombo->addItems({
        "К прочтению",
        "Читаю",
        "Прочитано"
    });
}

void BookDialog::setBook(const Book &book)
{
    ui->titleEdit->setText(book.title);
    ui->authorEdit->setText(book.author);
    ui->yearSpin->setValue(book.year);
    ui->isbnEdit->setText(book.isbn);

    int genreIndex = ui->genreCombo->findText(book.genre);
    if (genreIndex >= 0)
        ui->genreCombo->setCurrentIndex(genreIndex);
    else
        ui->genreCombo->setCurrentText(book.genre);

    if (book.status == "to_read")
        ui->statusCombo->setCurrentIndex(0);
    else if (book.status == "reading")
        ui->statusCombo->setCurrentIndex(1);
    else if (book.status == "done")
        ui->statusCombo->setCurrentIndex(2);

    ui->ratingSpin->setValue(book.rating);
    ui->pagesSpin->setValue(book.pages);
    ui->notesEdit->setPlainText(book.notes);
}

Book BookDialog::getBook() const
{
    Book b;
    b.title = ui->titleEdit->text().trimmed();
    b.author = ui->authorEdit->text().trimmed();
    b.year = ui->yearSpin->value();
    b.isbn = ui->isbnEdit->text().trimmed();
    b.genre = ui->genreCombo->currentText().trimmed();

    int statusIdx = ui->statusCombo->currentIndex();
    if (statusIdx == 0)
        b.status = "to_read";
    else if (statusIdx == 1)
        b.status = "reading";
    else
        b.status = "done";

    b.rating = ui->ratingSpin->value();
    b.pages = ui->pagesSpin->value();
    b.notes = ui->notesEdit->toPlainText().trimmed();
    return b;
}

void BookDialog::onSaveClicked()
{
    Book b = getBook();

    if (b.title.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Название книги обязательно"));
        return;
    }
    if (b.author.isEmpty()) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Автор книги обязателен"));
        return;
    }

    accept();
}

void BookDialog::validateFields()
{
    bool valid = !ui->titleEdit->text().trimmed().isEmpty() &&
                 !ui->authorEdit->text().trimmed().isEmpty();
    ui->saveButton->setEnabled(valid);
}