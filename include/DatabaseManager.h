#pragma once

#include "WebClassItem.h"

#include <QSqlDatabase>
#include <QVector>

// SQLiteへの保存と重複チェックを担当します。
class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool open();
    bool initialize();

    // DBに存在しない項目だけ保存し、新着として返します。
    QVector<WebClassItem> saveAndReturnNewItems(const QVector<WebClassItem>& items);

private:
    bool ensureColumn(const QString& columnName, const QString& columnDefinition);
    bool initializeCourseStates();
    bool saveCourseStateAndIsNewNotification(const WebClassItem& item);
    bool containsItem(const QString& itemKey);
    bool insertItem(const WebClassItem& item);

    QSqlDatabase m_db;
};
