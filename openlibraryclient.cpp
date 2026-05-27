#include "openlibraryclient.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QRegularExpression>

OpenLibraryClient::OpenLibraryClient(QObject *parent)
    : QObject(parent)
{
    m_nam = new QNetworkAccessManager(this);
    connect(m_nam, &QNetworkAccessManager::finished,
            this, &OpenLibraryClient::onReplyFinished);
}

void OpenLibraryClient::fetchByIsbn(const QString &isbn)
{
    QString cleanIsbn = isbn;
    cleanIsbn.remove('-');
    QString urlString = QStringLiteral(
                            "https://openlibrary.org/api/books?"
                            "bibkeys=ISBN:%1&format=json&jscmd=data"
                            ).arg(cleanIsbn);

    QUrl url(urlString);
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "BMSTU-LibraryCatalog/1.0");
    m_nam->get(request);
}

void OpenLibraryClient::onReplyFinished(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        emit failed(reply->errorString());
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        emit failed("Не удалось разобрать JSON ответ");
        return;
    }

    QJsonObject root = doc.object();
    QStringList keys = root.keys();
    if (keys.isEmpty()) {
        emit failed("Книга с таким ISBN не найдена");
        return;
    }

    QJsonObject bookData = root[keys.first()].toObject();
    QVariantMap result;

    result["title"] = bookData["title"].toString();

    QJsonArray authors = bookData["authors"].toArray();
    QStringList authorNames;
    for (const QJsonValue &val : authors) {
        authorNames << val.toObject()["name"].toString();
    }
    result["author"] = authorNames.join(", ");

    QString publishDate = bookData["publish_date"].toString();
    QRegularExpression re("\\d{4}");
    QRegularExpressionMatch match = re.match(publishDate);
    if (match.hasMatch()) {
        result["year"] = match.captured(0).toInt();
    } else {
        result["year"] = 0;
    }

    result["pages"] = bookData["number_of_pages"].toInt();

    QString isbnKey = keys.first();
    if (isbnKey.startsWith("ISBN:")) {
        result["isbn"] = isbnKey.mid(5);
    } else {
        result["isbn"] = "";
    }

    QJsonArray subjects = bookData["subjects"].toArray();
    if (!subjects.isEmpty()) {
        result["genre"] = subjects[0].toObject()["name"].toString();
    } else {
        result["genre"] = "";
    }

    emit finished(result);
}