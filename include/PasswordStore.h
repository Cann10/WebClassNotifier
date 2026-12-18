#pragma once

#include <QString>

class QSettings;

// パスワードを設定ファイル（QSettings）へ保存・読み込みする処理です。
// 暗号化できる環境では SecretProtector で暗号化して保存し、
// 以前の版が平文で保存した値は、読み込んだときに暗号化して移し替えます。
namespace PasswordStore {

void save(QSettings& settings, const QString& password);
QString load(QSettings& settings);

} // namespace PasswordStore
