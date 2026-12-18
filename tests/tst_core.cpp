#include "AppSettings.h"
#include "PasswordStore.h"
#include "SecretProtector.h"
#include "WebClassItem.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

// 画面やネットワークを使わない部分のテストです。
// 設定はテスト用の一時フォルダのINIファイルに書くので、実際の設定には触れません。
class TestCore : public QObject
{
    Q_OBJECT

private slots:
    void normalizeBaseUrl_data();
    void normalizeBaseUrl();

    void uniqueKey_changesWhenUnreadCountChanges();
    void uniqueKey_sameForSameItem();

    void secretProtector_roundTrip();
    void secretProtector_rejectsBrokenText();

    void passwordStore_roundTrip();
    void passwordStore_migratesLegacyPlainText();
    void passwordStore_clearRemovesBothKeys();
};

void TestCore::normalizeBaseUrl_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("expected");

    QTest::newRow("末尾のスラッシュを補う")
        << "https://els.sa.dendai.ac.jp/webclass"
        << "https://els.sa.dendai.ac.jp/webclass/";
    QTest::newRow("前後の空白を除く")
        << "  https://els.sa.dendai.ac.jp/webclass/  "
        << "https://els.sa.dendai.ac.jp/webclass/";
    QTest::newRow("クエリとフラグメントを除く")
        << "https://els.sa.dendai.ac.jp/webclass/?acs_=1#top"
        << "https://els.sa.dendai.ac.jp/webclass/";
    QTest::newRow("二重に貼り付けたURLは後ろを使う")
        << "https://example.comhttps://els.sa.dendai.ac.jp/webclass/"
        << "https://els.sa.dendai.ac.jp/webclass/";
    QTest::newRow("パスがなければ / にする")
        << "https://els.sa.dendai.ac.jp"
        << "https://els.sa.dendai.ac.jp/";
}

void TestCore::normalizeBaseUrl()
{
    QFETCH(QString, input);
    QFETCH(QString, expected);
    QCOMPARE(AppSettings::normalizeBaseUrl(input), expected);
}

void TestCore::uniqueKey_changesWhenUnreadCountChanges()
{
    WebClassItem item;
    item.type = "course";
    item.title = "プログラミング演習";
    item.url = "https://example.com/course/1";
    item.unreadCount = 1;

    WebClassItem updated = item;
    updated.unreadCount = 2;

    QVERIFY(item.uniqueKey() != updated.uniqueKey());
}

void TestCore::uniqueKey_sameForSameItem()
{
    WebClassItem a;
    a.type = "course";
    a.title = "線形代数";
    a.url = "https://example.com/course/2";
    a.unreadCount = 3;
    a.hasAssignmentWarning = true;

    const WebClassItem b = a;
    QCOMPARE(a.uniqueKey(), b.uniqueKey());
    QCOMPARE(a.uniqueKey().size(), 64); // SHA-256 の16進数
}

void TestCore::secretProtector_roundTrip()
{
    if (!SecretProtector::isAvailable()) {
        QSKIP("この環境では暗号化を使えません（Windows以外）");
    }
    const QString secret = QStringLiteral("p@ss-ワード-123");
    const QString protectedText = SecretProtector::protect(secret);
    QVERIFY(!protectedText.isEmpty());
    QVERIFY(!protectedText.contains(secret));
    QCOMPARE(SecretProtector::unprotect(protectedText), secret);
}

void TestCore::secretProtector_rejectsBrokenText()
{
    QCOMPARE(SecretProtector::unprotect(QStringLiteral("not-a-valid-secret")), QString());
}

void TestCore::passwordStore_roundTrip()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QSettings settings(dir.filePath("test.ini"), QSettings::IniFormat);

    PasswordStore::save(settings, QStringLiteral("secret-1"));
    QCOMPARE(PasswordStore::load(settings), QStringLiteral("secret-1"));

    if (SecretProtector::isAvailable()) {
        // 暗号化できる環境では、平文は残しません。
        QVERIFY(!settings.contains("webclass/password"));
        QVERIFY(settings.contains("webclass/passwordProtected"));
        QVERIFY(settings.value("webclass/passwordProtected").toString() != "secret-1");
    }
}

void TestCore::passwordStore_migratesLegacyPlainText()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QSettings settings(dir.filePath("test.ini"), QSettings::IniFormat);
    settings.setValue("webclass/password", "old-plain");

    QCOMPARE(PasswordStore::load(settings), QStringLiteral("old-plain"));

    if (SecretProtector::isAvailable()) {
        // 読み込んだ時点で暗号化され、平文は消えます。
        QVERIFY(!settings.contains("webclass/password"));
        QVERIFY(settings.contains("webclass/passwordProtected"));
        QCOMPARE(PasswordStore::load(settings), QStringLiteral("old-plain"));
    } else {
        QCOMPARE(settings.value("webclass/password").toString(), QStringLiteral("old-plain"));
    }
}

void TestCore::passwordStore_clearRemovesBothKeys()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QSettings settings(dir.filePath("test.ini"), QSettings::IniFormat);
    settings.setValue("webclass/password", "old-plain");
    settings.setValue("webclass/passwordProtected", "something");

    PasswordStore::save(settings, QString());

    QVERIFY(!settings.contains("webclass/password"));
    QVERIFY(!settings.contains("webclass/passwordProtected"));
    QCOMPARE(PasswordStore::load(settings), QString());
}

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"
