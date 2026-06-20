#include "WebClassItem.h"

#include <QCryptographicHash>

QString WebClassItem::uniqueKey() const
{
    // コースURL、未読件数、課題警告の状態をキーに含めます。
    // これにより、同じコースでも未読件数や警告状態が変わったときに新規検出できます。
    const QString source = QString("%1|%2|%3|%4|%5|%6")
        .arg(type, title, url, deadline)
        .arg(unreadCount)
        .arg(hasAssignmentWarning ? 1 : 0);
    const QByteArray hash = QCryptographicHash::hash(source.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(hash.toHex());
}
