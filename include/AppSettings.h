#pragma once

#include <QString>

// アプリ設定をまとめる構造体です。
struct SettingsData
{
    QString baseUrl;
    QString userId;
    QString password;
    bool discordEnabled = false;
    QString discordWebhookUrl;
};

// QSettingsを使って設定を読み書きするクラスです。
// 画面側が保存形式を知らなくて済むように分離しています。
class AppSettings
{
public:
    // 入力ミスでURLが二重に連結されていても、通信に使える形へ修正します。
    static QString normalizeBaseUrl(const QString& baseUrl);

    SettingsData load() const;
    void save(const SettingsData& data) const;
    QString loadLastNotificationText() const;
    void saveLastNotificationText(const QString& text) const;
    bool hasPreviousUnreadMessageCount() const;
    int loadUnreadMessageCount() const;
    void saveUnreadMessageCount(int count) const;
};
