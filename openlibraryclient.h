#pragma once

#include <QObject>
#include <QVariantMap>

class QNetworkAccessManager;
class QNetworkReply;

class OpenLibraryClient : public QObject
{
    Q_OBJECT

public:
    explicit OpenLibraryClient(QObject *parent = nullptr);

public slots:
    void fetchByIsbn(const QString &isbn);

signals:
    void finished(const QVariantMap &data);
    void failed(const QString &message);

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    QNetworkAccessManager *m_nam = nullptr;
};