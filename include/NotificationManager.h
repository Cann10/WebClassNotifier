#pragma once

#include "WebClassItem.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QSystemTrayIcon>
#include <QVector>

// Windows通知を表示するクラスです。
// QtのQSystemTrayIconを使うため、Windows以外でも最低限動かしやすい構成です。
class NotificationManager : public QObject
{
    Q_OBJECT

public:
    explicit NotificationManager(QObject* parent = nullptr);

    void showStartupIcon();
    void notifyNewItems(const QVector<WebClassItem>& items);
    void notifyUnreadMessageCount(int unreadCount);
    bool sendDiscordNotification(const QVector<WebClassItem>& items, const QString& webhookUrl, QString* errorMessage);
    bool sendDiscordUnreadMessageNotification(int unreadCount, const QString& webhookUrl, QString* errorMessage);
    QString buildNotificationText(const QVector<WebClassItem>& items) const;
    QString buildUnreadMessageNotificationText(int unreadCount) const;

private:
    bool postDiscordContent(const QString& content, const QString& webhookUrl, QString* errorMessage);

    QNetworkAccessManager m_network;
    QSystemTrayIcon m_trayIcon;
};
