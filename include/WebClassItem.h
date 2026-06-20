#pragma once

#include <QString>

// WebClassから取得した「コース通知」1件分のデータです。
// structは、値をまとめて運ぶだけの単純なデータ型に向いています。
struct WebClassItem
{
    QString type;      // この版では主に "course" を使います。
    QString title;     // コース名や通知の表示タイトル
    QString url;       // コースページのURL
    QString deadline;  // 旧実装との互換用。新実装では空でも構いません。
    int unreadCount = 0;
    bool hasAssignmentWarning = false;

    // DB上で同じ項目かどうかを判断するためのキーを作ります。
    // WebClass側に安定したIDが取れる場合は、それを使う方がより安全です。
    QString uniqueKey() const;
};
