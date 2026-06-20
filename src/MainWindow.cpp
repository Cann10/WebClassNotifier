#include "MainWindow.h"
#include "SettingsDialog.h"

#include <QDateTime>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)//MainWindowを作るときに実行される処理
    : QMainWindow(parent)
{
	setWindowTitle("WebClass通知アプリ");//ウィンドウのタイトルを設定
	resize(760, 480);//ウィンドウのサイズを設定

    auto* central = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(central);

    auto* buttonLayout = new QHBoxLayout;
    m_checkButton = new QPushButton("今すぐチェック", this);
    auto* settingsButton = new QPushButton("設定", this);
    buttonLayout->addWidget(m_checkButton);
    buttonLayout->addWidget(settingsButton);
    buttonLayout->addStretch();

    m_logView = new QPlainTextEdit(this);
    m_logView->setReadOnly(true);

    rootLayout->addLayout(buttonLayout);
    rootLayout->addWidget(m_logView);
    setCentralWidget(central);

    connect(settingsButton, &QPushButton::clicked, this, &MainWindow::openSettings);
    connect(m_checkButton, &QPushButton::clicked, &m_controller, &AppController::checkNow);
    connect(&m_controller, &AppController::logMessage, this, &MainWindow::appendLog);

    connect(&m_controller, &AppController::checkFinished, this, [this](int) {
        m_checkButton->setEnabled(true);
    });

    connect(m_checkButton, &QPushButton::clicked, this, [this]() {
        m_checkButton->setEnabled(false);
    });

    if (!m_controller.initialize()) {
        QMessageBox::warning(this, "起動エラー", "初期化に失敗しました。");
    }
    m_controller.startHourlyCheck();
}

void MainWindow::openSettings()
{
    SettingsDialog dialog(this);
    dialog.exec();
}

void MainWindow::appendLog(const QString& message)
{
    const QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    m_logView->appendPlainText(QString("[%1] %2").arg(time, message));
}
