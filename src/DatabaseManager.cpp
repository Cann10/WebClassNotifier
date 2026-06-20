#include "DatabaseManager.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

DatabaseManager::DatabaseManager()
{
    // 接続名を付けておくと、他のSQLite接続と衝突しにくくなります。
    m_db = QSqlDatabase::addDatabase("QSQLITE", "webclass_notifier_connection");
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DatabaseManager::open()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString dbPath = QDir(appDir).filePath("webclass_notifier.sqlite");

    m_db.setDatabaseName(dbPath);
    return m_db.open();
}

bool DatabaseManager::initialize()
{
    QSqlQuery query(m_db);

    // item_keyにUNIQUE制約を付け、同じ項目を二重保存しないようにします。
    const bool created = query.exec(
        "CREATE TABLE IF NOT EXISTS items ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "item_key TEXT NOT NULL UNIQUE,"
        "type TEXT NOT NULL,"
        "title TEXT NOT NULL,"
        "url TEXT,"
        "deadline TEXT,"
        "first_seen_at TEXT NOT NULL"
        ")"
    );

    if (!created) {
        return false;
    }

    // 既存DBを使っている場合でも、新しい列だけ後から追加します。
    // SQLiteはALTER TABLE ADD COLUMNで安全に列を増やせます。
    return ensureColumn("course_name", "course_name TEXT")
        && ensureColumn("unread_count", "unread_count INTEGER DEFAULT 0")
        && ensureColumn("has_assignment_warning", "has_assignment_warning INTEGER DEFAULT 0")
        && initializeCourseStates();
}

QVector<WebClassItem> DatabaseManager::saveAndReturnNewItems(const QVector<WebClassItem>& items)
{
    QVector<WebClassItem> newItems;

    for (const WebClassItem& item : items) {
        if (item.type == "course") {
            if (saveCourseStateAndIsNewNotification(item)) {
                insertItem(item);
                newItems.append(item);
            }
            continue;
        }

        if (!containsItem(item.uniqueKey())) {
            if (insertItem(item)) {
                newItems.append(item);
            }
        }
    }

    return newItems;
}

bool DatabaseManager::containsItem(const QString& itemKey)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM items WHERE item_key = :item_key");
    query.bindValue(":item_key", itemKey);

    if (!query.exec() || !query.next()) {
        return false;
    }

    return query.value(0).toInt() > 0;
}

bool DatabaseManager::ensureColumn(const QString& columnName, const QString& columnDefinition)
{
    QSqlQuery infoQuery(m_db);
    if (!infoQuery.exec("PRAGMA table_info(items)")) {
        return false;
    }

    while (infoQuery.next()) {
        // PRAGMA table_info の2列目(name)に列名が入ります。
        if (infoQuery.value(1).toString() == columnName) {
            return true;
        }
    }

    QSqlQuery alterQuery(m_db);
    return alterQuery.exec("ALTER TABLE items ADD COLUMN " + columnDefinition);
}

bool DatabaseManager::initializeCourseStates()
{
    QSqlQuery query(m_db);
    return query.exec(
        "CREATE TABLE IF NOT EXISTS course_states ("
        "course_url TEXT PRIMARY KEY,"
        "course_name TEXT NOT NULL,"
        "unread_count INTEGER NOT NULL DEFAULT 0,"
        "has_assignment_warning INTEGER NOT NULL DEFAULT 0,"
        "updated_at TEXT NOT NULL"
        ")"
    );
}

bool DatabaseManager::saveCourseStateAndIsNewNotification(const WebClassItem& item)
{
    int previousUnreadCount = 0;
    bool previousAssignmentWarning = false;
    bool hadPreviousState = false;

    QSqlQuery selectQuery(m_db);
    selectQuery.prepare(
        "SELECT unread_count, has_assignment_warning "
        "FROM course_states WHERE course_url = :course_url"
    );
    selectQuery.bindValue(":course_url", item.url);

    if (selectQuery.exec() && selectQuery.next()) {
        hadPreviousState = true;
        previousUnreadCount = selectQuery.value(0).toInt();
        previousAssignmentWarning = selectQuery.value(1).toInt() != 0;
    }

    QSqlQuery saveQuery(m_db);
    saveQuery.prepare(
        "INSERT OR REPLACE INTO course_states ("
        "course_url, course_name, unread_count, has_assignment_warning, updated_at"
        ") VALUES ("
        ":course_url, :course_name, :unread_count, :has_assignment_warning, :updated_at"
        ")"
    );
    saveQuery.bindValue(":course_url", item.url);
    saveQuery.bindValue(":course_name", item.title);
    saveQuery.bindValue(":unread_count", item.unreadCount);
    saveQuery.bindValue(":has_assignment_warning", item.hasAssignmentWarning ? 1 : 0);
    saveQuery.bindValue(":updated_at", QDateTime::currentDateTime().toString(Qt::ISODate));

    if (!saveQuery.exec()) {
        return false;
    }

    // 初回取得時にすでに未読や課題警告がある場合は通知対象にします。
    if (!hadPreviousState) {
        return item.unreadCount > 0 || item.hasAssignmentWarning;
    }

    // 未読件数が増えた、または課題警告が新しく立った場合だけ新着扱いにします。
    const bool unreadIncreased = item.unreadCount > previousUnreadCount;
    const bool assignmentWarningStarted = item.hasAssignmentWarning && !previousAssignmentWarning;
    return unreadIncreased || assignmentWarningStarted;
}

bool DatabaseManager::insertItem(const WebClassItem& item)
{
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT INTO items ("
        "item_key, type, title, url, deadline, course_name, unread_count, has_assignment_warning, first_seen_at"
        ") VALUES ("
        ":item_key, :type, :title, :url, :deadline, :course_name, :unread_count, :has_assignment_warning, :first_seen_at"
        ")"
    );

    query.bindValue(":item_key", item.uniqueKey());
    query.bindValue(":type", item.type);
    query.bindValue(":title", item.title);
    query.bindValue(":url", item.url);
    query.bindValue(":deadline", item.deadline);
    query.bindValue(":course_name", item.title);
    query.bindValue(":unread_count", item.unreadCount);
    query.bindValue(":has_assignment_warning", item.hasAssignmentWarning ? 1 : 0);
    query.bindValue(":first_seen_at", QDateTime::currentDateTime().toString(Qt::ISODate));

    return query.exec();
}
