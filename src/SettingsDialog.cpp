#include "SettingsDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("設定");
    resize(560, 260);

    m_baseUrlEdit = new QLineEdit(this);
    m_baseUrlEdit->setPlaceholderText("https://els.sa.dendai.ac.jp/webclass/");
    m_userIdEdit = new QLineEdit(this);
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_discordEnabledCheck = new QCheckBox("Discord通知を有効にする", this);
    m_discordWebhookUrlEdit = new QLineEdit(this);
    m_discordWebhookUrlEdit->setPlaceholderText("https://discord.com/api/webhooks/...");

    const SettingsData data = m_settings.load();
    m_baseUrlEdit->setText(data.baseUrl);
    m_userIdEdit->setText(data.userId);
    m_passwordEdit->setText(data.password);
    m_discordEnabledCheck->setChecked(data.discordEnabled);
    m_discordWebhookUrlEdit->setText(data.discordWebhookUrl);

    auto* formLayout = new QFormLayout;
    formLayout->addRow("WebClass URL", m_baseUrlEdit);
    formLayout->addRow("ユーザーID", m_userIdEdit);
    formLayout->addRow("パスワード", m_passwordEdit);
    formLayout->addRow("", m_discordEnabledCheck);
    formLayout->addRow("Discord Webhook URL", m_discordWebhookUrlEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::saveAndClose);
    connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->addLayout(formLayout);
    rootLayout->addWidget(buttons);
}

void SettingsDialog::saveAndClose()
{
    SettingsData data;
    data.baseUrl = AppSettings::normalizeBaseUrl(m_baseUrlEdit->text());
    data.userId = m_userIdEdit->text().trimmed();
    data.password = m_passwordEdit->text();
    data.discordEnabled = m_discordEnabledCheck->isChecked();
    data.discordWebhookUrl = m_discordWebhookUrlEdit->text().trimmed();

    m_settings.save(data);
    accept();
}
