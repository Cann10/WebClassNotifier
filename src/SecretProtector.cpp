#include "SecretProtector.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#endif

namespace {

#ifdef Q_OS_WIN
// 同じPCの別アプリが同じ値を復号しにくくするため、アプリ固有の追加データを使います。
const QByteArray kEntropy = QByteArrayLiteral("WebClassNotifier/password/v1");

DATA_BLOB toBlob(const QByteArray& bytes)
{
    DATA_BLOB blob;
    blob.cbData = static_cast<DWORD>(bytes.size());
    blob.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(bytes.constData()));
    return blob;
}
#endif

} // namespace

bool SecretProtector::isAvailable()
{
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

QString SecretProtector::protect(const QString& plainText)
{
#ifdef Q_OS_WIN
    if (plainText.isEmpty()) {
        return QString();
    }

    const QByteArray plainBytes = plainText.toUtf8();
    DATA_BLOB input = toBlob(plainBytes);
    DATA_BLOB entropy = toBlob(kEntropy);
    DATA_BLOB output = {};

    if (!CryptProtectData(&input, L"WebClassNotifier", &entropy, nullptr, nullptr,
                          CRYPTPROTECT_UI_FORBIDDEN, &output)) {
        return QString();
    }

    const QByteArray encrypted(reinterpret_cast<const char*>(output.pbData),
                               static_cast<int>(output.cbData));
    LocalFree(output.pbData);
    return QString::fromLatin1(encrypted.toBase64());
#else
    Q_UNUSED(plainText);
    return QString();
#endif
}

QString SecretProtector::unprotect(const QString& protectedText)
{
#ifdef Q_OS_WIN
    if (protectedText.isEmpty()) {
        return QString();
    }

    const QByteArray encrypted = QByteArray::fromBase64(protectedText.toLatin1());
    DATA_BLOB input = toBlob(encrypted);
    DATA_BLOB entropy = toBlob(kEntropy);
    DATA_BLOB output = {};

    if (!CryptUnprotectData(&input, nullptr, &entropy, nullptr, nullptr,
                            CRYPTPROTECT_UI_FORBIDDEN, &output)) {
        return QString();
    }

    const QString plainText = QString::fromUtf8(reinterpret_cast<const char*>(output.pbData),
                                                static_cast<int>(output.cbData));
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    return plainText;
#else
    Q_UNUSED(protectedText);
    return QString();
#endif
}
