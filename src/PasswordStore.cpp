#include "PasswordStore.h"

#include "SecretProtector.h"

#include <QSettings>

namespace {

// 暗号化したパスワードの保存先です。
const char* const kProtectedPasswordKey = "webclass/passwordProtected";
// 以前のバージョンが平文で保存していた場所です。読み込み後に暗号化して移し替えます。
const char* const kLegacyPasswordKey = "webclass/password";

} // namespace

namespace PasswordStore {

void save(QSettings& settings, const QString& password)
{
    if (password.isEmpty()) {
        settings.remove(kProtectedPasswordKey);
        settings.remove(kLegacyPasswordKey);
        return;
    }

    const QString protectedPassword = SecretProtector::protect(password);
    if (!protectedPassword.isEmpty()) {
        settings.setValue(kProtectedPasswordKey, protectedPassword);
        settings.remove(kLegacyPasswordKey);
        return;
    }

    // 暗号化できない環境では、従来どおりの保存にとどめます。
    settings.setValue(kLegacyPasswordKey, password);
}

QString load(QSettings& settings)
{
    if (settings.contains(kProtectedPasswordKey)) {
        return SecretProtector::unprotect(settings.value(kProtectedPasswordKey).toString());
    }

    const QString legacyPassword = settings.value(kLegacyPasswordKey).toString();
    if (!legacyPassword.isEmpty() && SecretProtector::isAvailable()) {
        // 平文の値が残っていたら、暗号化して保存し直します。
        save(settings, legacyPassword);
    }
    return legacyPassword;
}

} // namespace PasswordStore
