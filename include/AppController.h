#pragma once

#include "AppSettings.h"
#include "DatabaseManager.h"
#include "NotificationManager.h"
#include "WebClassClient.h"

#include <QObject>
#include <QTimer>

// アプリ全体の動きをまとめる司令塔です。
// MainWindowは画面表示に集中し、実処理はこのクラスに寄せています。
class AppController : public QObject
{
    Q_OBJECT

public:
    explicit AppController(QObject* parent = nullptr);

    bool initialize();
    void startHourlyCheck();

public slots:
    void checkNow();

signals:
    void logMessage(const QString& message);
    void checkFinished(int newItemCount);

private:
    AppSettings m_settings;
    DatabaseManager m_database;
    NotificationManager m_notifications;
    WebClassClient m_client;
    QTimer m_timer;
    bool m_isChecking = false;
};
