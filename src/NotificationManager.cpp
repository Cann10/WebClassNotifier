#include "NotificationManager.h"

#include <QApplication>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>
#include <QStyle>
#include <QUrl>

NotificationManager::NotificationManager(QObject* parent)
    : QObject(parent)
{
    // 標準アイコンを使います。あとで独自アイコンに差し替えることもできます。
    m_trayIcon.setIcon(QApplication::style()->standardIcon(QStyle::SP_MessageBoxInformation));
    m_trayIcon.setToolTip("WebClass通知アプリ");
}

void NotificationManager::showStartupIcon()
{
    m_trayIcon.show();
}

void NotificationManager::notifyNewItems(const QVector<WebClassItem>& items)
{
    if (items.isEmpty()) {
        return;
    }

    const QString title = QString("WebClass: 新着%1件").arg(items.size());

    QString body;
    const int maxLines = qMin(items.size(), 5);
    for (int i = 0; i < maxLines; ++i) {
        body += items[i].title;
        if (i + 1 < maxLines) {
            body += "\n";
        }
    }

    if (items.size() > maxLines) {
        body += QString("\nほか%1件").arg(items.size() - maxLines);
    }

    m_trayIcon.showMessage(title, body, QSystemTrayIcon::Information, 10000);
}

void NotificationManager::notifyUnreadMessageCount(int unreadCount)
{
    m_trayIcon.showMessage(
        "WebClass新着メッセージ",
        QString("未読件数: %1件").arg(unreadCount),
        QSystemTrayIcon::Information,
        10000
    );
}

bool NotificationManager::sendDiscordNotification(const QVector<WebClassItem>& items, const QString& webhookUrl, QString* errorMessage)
{
    if (items.isEmpty()) {
        return true;
    }

    return postDiscordContent(buildNotificationText(items), webhookUrl, errorMessage);
}

bool NotificationManager::sendDiscordUnreadMessageNotification(int unreadCount, const QString& webhookUrl, QString* errorMessage)
{
    return postDiscordContent(buildUnreadMessageNotificationText(unreadCount), webhookUrl, errorMessage);
}

bool NotificationManager::postDiscordContent(const QString& content, const QString& webhookUrl, QString* errorMessage)
{
    if (webhookUrl.trimmed().isEmpty()) {
        if (errorMessage) {
            *errorMessage = "Discord Webhook URLが未入力です。";
        }
        return false;
    }

    // Discord WebhookはJSONで {"content": "..."} をPOSTするとメッセージを送れます。
    QJsonObject json;
    json.insert("content", content);

    QNetworkRequest request{QUrl(webhookUrl)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setHeader(QNetworkRequest::UserAgentHeader, "WebClassNotifier/1.0");

    QNetworkReply* reply = m_network.post(request, QJsonDocument(json).toJson(QJsonDocument::Compact));

    // アプリ全体を複雑にしないため、このサンプルでは送信完了まで待つ形にしています。
    // 通知件数は少ない想定なので、初心者向けには処理の流れが追いやすい実装です。
    QEventLoop loop;
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const bool networkOk = reply->error() == QNetworkReply::NoError;
    const bool httpOk = statusCode >= 200 && statusCode < 300;

    if ((!networkOk || !httpOk) && errorMessage) {
        const QString replyText = QString::fromUtf8(reply->readAll());
        *errorMessage = QString("HTTP %1: %2 %3")
            .arg(statusCode)
            .arg(reply->errorString())
            .arg(replyText);
    }

    reply->deleteLater();
    return networkOk && httpOk;
}

QString NotificationManager::buildUnreadMessageNotificationText(int unreadCount) const
{
    return QString::fromUtf8("📩 WebClass新着メッセージ\n\n未読件数: %1件").arg(unreadCount);
}

QString NotificationManager::buildNotificationText(const QVector<WebClassItem>& items) const
{
    QString message = "【WebClass通知】\n\n";
    message += QString("新しいコース通知: %1件\n\n").arg(items.size());

    for (const WebClassItem& item : items) {
        QStringList details;
        if (item.unreadCount > 0) {
            details.append(QString("新着メッセージ(%1)").arg(item.unreadCount));
        }
        if (item.hasAssignmentWarning) {
            details.append("締切が近い課題があります");
        }

        message += "・" + item.title;
        if (!details.isEmpty()) {
            message += " - " + details.join(" / ");
        }
        message += "\n";
    }

    return message.trimmed();
}
