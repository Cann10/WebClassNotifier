#include "AppController.h"

#include <QDateTime>

AppController::AppController(QObject* parent)
    : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &AppController::checkNow);
    connect(&m_client, &WebClassClient::debugMessage, this, &AppController::logMessage);
}

bool AppController::initialize()
{
    if (!m_database.open()) {
        emit logMessage("SQLiteデータベースを開けませんでした。");
        return false;
    }

    if (!m_database.initialize()) {
        emit logMessage("SQLiteテーブルを初期化できませんでした。");
        return false;
    }

    m_notifications.showStartupIcon();
    emit logMessage("アプリを起動しました。");
    return true;
}

void AppController::startHourlyCheck()
{
    // 1時間 = 60分 * 60秒 * 1000ミリ秒
    m_timer.start(60 * 60 * 1000);
    emit logMessage("1時間ごとの自動チェックを開始しました。");
}

void AppController::checkNow()
{

    if (m_isChecking) {
        emit logMessage("前回のチェックがまだ実行中です。");
        return;
    }

    m_isChecking = true;
    emit logMessage("WebClassをチェックしています...");

    const SettingsData settings = m_settings.load();
    if (settings.baseUrl.isEmpty() || settings.userId.isEmpty() || settings.password.isEmpty()) {
        emit logMessage("設定が未入力です。設定画面でWebClass URL、ユーザーID、パスワードを入力してください。");
        m_isChecking = false;
        emit checkFinished(0);
        return;
    }

    emit logMessage("正規化後のWebClass URL: " + settings.baseUrl);

    QString errorMessage;
    if (!m_client.login(settings.baseUrl, settings.userId, settings.password, &errorMessage)) {
        emit logMessage("ログインに失敗しました: " + errorMessage);
        m_isChecking = false;
        emit checkFinished(0);
        return;
    }

    QString fetchedUrl;
    const int unreadMessageCount = m_client.fetchUnreadMessageCount(
        settings.baseUrl,
        &fetchedUrl,
        &errorMessage
    );

    emit logMessage("取得URL: " + fetchedUrl);

    if (!errorMessage.isEmpty()) {
        emit logMessage("取得中のメッセージ: " + errorMessage);
    }

    if (unreadMessageCount < 0) {
        m_isChecking = false;
        emit checkFinished(0);
        return;
    }

    emit logMessage(QString("未読メッセージ: %1件").arg(unreadMessageCount));

    const bool hasPreviousCount = m_settings.hasPreviousUnreadMessageCount();
    const int previousUnreadMessageCount = m_settings.loadUnreadMessageCount();
    m_settings.saveUnreadMessageCount(unreadMessageCount);

    const bool shouldNotify = hasPreviousCount && unreadMessageCount > previousUnreadMessageCount;

    if (shouldNotify) {
        m_notifications.notifyUnreadMessageCount(unreadMessageCount);

        const QString notificationText = m_notifications.buildUnreadMessageNotificationText(unreadMessageCount);
        m_settings.saveLastNotificationText(notificationText);

        if (settings.discordEnabled) {
            QString discordErrorMessage;
            const bool discordOk = m_notifications.sendDiscordUnreadMessageNotification(
                unreadMessageCount,
                settings.discordWebhookUrl,
                &discordErrorMessage
            );

            if (discordOk) {
                emit logMessage("Discord通知送信成功");
            } else {
                emit logMessage("Discord通知送信失敗: " + discordErrorMessage);
            }
        }
    } else {
        if (!hasPreviousCount) {
            emit logMessage("初回取得のため、通知せず現在値のみ保存しました。");
        }

        const QString lastNotificationText = m_settings.loadLastNotificationText();
        if (!lastNotificationText.isEmpty()) {
            emit logMessage("最後に検出した通知内容:\n" + lastNotificationText);
        }
    }

    emit logMessage(QString("チェック完了: 前回%1件 / 今回%2件")
        .arg(hasPreviousCount ? previousUnreadMessageCount : unreadMessageCount)
        .arg(unreadMessageCount));
    emit checkFinished(shouldNotify ? 1 : 0);

    m_isChecking = false;
}
