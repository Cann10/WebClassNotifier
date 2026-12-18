#include "AppSettings.h"

#include "SecretProtector.h"

#include <QRegularExpression>
#include <QSettings>
#include <QUrl>

namespace {

// 暗号化したパスワードの保存先です。
const char* const kProtectedPasswordKey = "webclass/passwordProtected";
// 以前のバージョンが平文で保存していた場所です。読み込み後に暗号化して移し替えます。
const char* const kLegacyPasswordKey = "webclass/password";

void savePassword(QSettings& settings, const QString& password)
{
    if (password.isEmpty()) {
        settings.remove(kProtectedPasswordKey);
        settings.remove(kLegacyPasswordKey);
        return;
    }

    const QString protectedPassword = SecretProtector::protect(password);
    if (!protectedPassword.isEmpty()) {
        settings.setValue(kProtectedPasswordKey, protectedPassword);
        settings.remove(kLegacyPasswordKey);
        return;
    }

    // 暗号化できない環境では、従来どおりの保存にとどめます。
    settings.setValue(kLegacyPasswordKey, password);
}

QString loadPassword(QSettings& settings)
{
    if (settings.contains(kProtectedPasswordKey)) {
        return SecretProtector::unprotect(settings.value(kProtectedPasswordKey).toString());
    }

    const QString legacyPassword = settings.value(kLegacyPasswordKey).toString();
    if (!legacyPassword.isEmpty() && SecretProtector::isAvailable()) {
        // 平文の値が残っていたら、暗号化して保存し直します。
        savePassword(settings, legacyPassword);
    }
    return legacyPassword;
}

} // namespace

QString AppSettings::normalizeBaseUrl(const QString& baseUrl)
{
    QString normalized = baseUrl.trimmed();

    // 二重入力された場合は、最後の http:// または https:// 以降を採用します。
    const QRegularExpression schemeExpression(
        R"(https?://)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatchIterator matches = schemeExpression.globalMatch(normalized);
    int lastSchemePosition = -1;
    int schemeCount = 0;
    while (matches.hasNext()) {
        lastSchemePosition = matches.next().capturedStart();
        ++schemeCount;
    }
    if (schemeCount > 1 && lastSchemePosition >= 0) {
        normalized = normalized.mid(lastSchemePosition);
    }

    QUrl url = QUrl::fromUserInput(normalized);
    if (!url.isValid() || url.scheme().isEmpty() || url.host().isEmpty()) {
        return normalized;
    }

    QString path = url.path();
    if (path.isEmpty()) {
        path = "/";
    }
    if (!path.endsWith('/')) {
        path += '/';
    }
    url.setPath(path);
    url.setQuery(QString());
    url.setFragment(QString());
    return url.toString();
}

SettingsData AppSettings::load() const
{
    QSettings settings("SampleApps", "WebClassNotifier");

    SettingsData data;
    data.baseUrl = normalizeBaseUrl(settings.value("webclass/baseUrl").toString());
    if (data.baseUrl.isEmpty()) {
        // 東京電機大学のWebClass入口URLです。
        // 設定画面で別のURLを保存した場合は、その値が優先されます。
        data.baseUrl = "https://els.sa.dendai.ac.jp/webclass/";
    }
    // 古い壊れたURLも、読み込んだ時点で修正版へ置き換えます。
    settings.setValue("webclass/baseUrl", data.baseUrl);
    data.userId = settings.value("webclass/userId").toString();
    data.password = loadPassword(settings);
    data.discordEnabled = settings.value("discord/enabled", false).toBool();
    data.discordWebhookUrl = settings.value("discord/webhookUrl").toString();
    return data;
}

void AppSettings::save(const SettingsData& data) const
{
    QSettings settings("SampleApps", "WebClassNotifier");

    settings.setValue("webclass/baseUrl", normalizeBaseUrl(data.baseUrl));
    settings.setValue("webclass/userId", data.userId);
    savePassword(settings, data.password);
    settings.setValue("discord/enabled", data.discordEnabled);
    settings.setValue("discord/webhookUrl", data.discordWebhookUrl);
}

QString AppSettings::loadLastNotificationText() const
{
    QSettings settings("SampleApps", "WebClassNotifier");
    return settings.value("notification/lastText").toString();
}

void AppSettings::saveLastNotificationText(const QString& text) const
{
    QSettings settings("SampleApps", "WebClassNotifier");
    settings.setValue("notification/lastText", text);
}

bool AppSettings::hasPreviousUnreadMessageCount() const
{
    QSettings settings("SampleApps", "WebClassNotifier");
    return settings.contains("webclass/unreadMessageCount");
}

int AppSettings::loadUnreadMessageCount() const
{
    QSettings settings("SampleApps", "WebClassNotifier");
    return settings.value("webclass/unreadMessageCount", 0).toInt();
}

void AppSettings::saveUnreadMessageCount(int count) const
{
    QSettings settings("SampleApps", "WebClassNotifier");
    settings.setValue("webclass/unreadMessageCount", count);
}
