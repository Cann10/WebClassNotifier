#pragma once

#include "AppSettings.h"

#include <QCheckBox>
#include <QDialog>
#include <QLineEdit>

// ログイン情報を入力する設定画面です。
class SettingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget* parent = nullptr);

private slots:
    void saveAndClose();

private:
    AppSettings m_settings;
    QLineEdit* m_baseUrlEdit = nullptr;
    QLineEdit* m_userIdEdit = nullptr;
    QLineEdit* m_passwordEdit = nullptr;
    QCheckBox* m_discordEnabledCheck = nullptr;
    QLineEdit* m_discordWebhookUrlEdit = nullptr;
};
