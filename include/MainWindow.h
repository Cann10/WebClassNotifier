#pragma once

#include "AppController.h"

#include <QMainWindow>
#include <QPlainTextEdit>
#include <QPushButton>

// アプリのメイン画面です。
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void openSettings();
    void appendLog(const QString& message);

private:
    AppController m_controller;
    QPlainTextEdit* m_logView = nullptr;
    QPushButton* m_checkButton = nullptr;
};
