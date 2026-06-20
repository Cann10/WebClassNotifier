#pragma once

#include "WebClassItem.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QUrl>

// WebClassとの通信を担当するクラスです。
// Qtのネットワーク機能は非同期が基本ですが、初心者向けに使いやすいよう
// このサンプルでは小さな同期風ヘルパーを内部で使っています。
class WebClassClient : public QObject
{
    Q_OBJECT

public:
    explicit WebClassClient(QObject* parent = nullptr);

    bool login(const QString& baseUrl, const QString& userId, const QString& password, QString* errorMessage);
    int fetchUnreadMessageCount(const QString& baseUrl, QString* fetchedUrl, QString* errorMessage);

signals:
    // 通信のデバッグ情報をMainWindowのログへ渡します。
    void debugMessage(const QString& message);

private:
    QString getText(const QUrl& url, QString* errorMessage);
    QString postForm(const QUrl& url, const QByteArray& body, QString* errorMessage);
    int parseUnreadMessageCount(const QString& html, QString* errorMessage) const;

    QNetworkAccessManager m_network;
};
