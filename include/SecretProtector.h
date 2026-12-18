#pragma once

#include <QByteArray>
#include <QString>

// パスワードなどの秘密情報を、設定ファイルに保存できる形へ暗号化・復号するクラスです。
// Windowsでは DPAPI（CryptProtectData）を使い、
// 保存したのと同じWindowsユーザーでしか復号できないようにします。
class SecretProtector
{
public:
    // 暗号化できる環境かどうかを返します。
    static bool isAvailable();

    // 平文を暗号化し、設定に保存しやすいBase64文字列で返します。
    // 失敗した場合は空文字列を返します。
    static QString protect(const QString& plainText);

    // protect() で作った文字列を復号します。
    // 失敗した場合（別ユーザーで保存した値など）は空文字列を返します。
    static QString unprotect(const QString& protectedText);
};
