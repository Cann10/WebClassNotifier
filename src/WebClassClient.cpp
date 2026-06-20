#include "WebClassClient.h"

#include "AppSettings.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QNetworkCookieJar>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>

WebClassClient::WebClassClient(QObject* parent)
    : QObject(parent)
{
    // Cookieを保持することで、ログイン後の通信でもセッションを維持できます。
    m_network.setCookieJar(new QNetworkCookieJar(this));
}


bool WebClassClient::login(
    const QString& baseUrl,
    const QString& userId,
    const QString& password,
    QString* errorMessage)
{
    if (errorMessage) {
        errorMessage->clear();
    }

    const QString normalizedBaseUrl = AppSettings::normalizeBaseUrl(baseUrl);
    const QUrl base(normalizedBaseUrl);
    if (!base.isValid() || base.scheme().isEmpty() || base.host().isEmpty()) {
        if (errorMessage) {
            *errorMessage = "WebClass URLが正しくありません: " + normalizedBaseUrl;
        }
        return false;
    }

    const QUrl loginUrl(
        base.resolved(
            QUrl("/webclass/login.php")));

    emit debugMessage("ログインURL: " + loginUrl.toString());

    QUrlQuery form;

    form.addQueryItem("username", userId);
    form.addQueryItem("val", password);
    form.addQueryItem("language", "JAPANESE");

    const QString html =
        postForm(
            loginUrl,
            form.query(QUrl::FullyEncoded).toUtf8(),
            errorMessage);

    return !html.isEmpty();
}
QString WebClassClient::postForm(
    const QUrl& url,
    const QByteArray& body,
    QString* errorMessage)
{
    QNetworkRequest request(url);

    request.setHeader(
        QNetworkRequest::UserAgentHeader,
        "Mozilla/5.0");

    request.setHeader(
        QNetworkRequest::ContentTypeHeader,
        "application/x-www-form-urlencoded");

    QNetworkReply* reply =
        m_network.post(request, body);

    QEventLoop loop;
    connect(reply,
        &QNetworkReply::finished,
        &loop,
        &QEventLoop::quit);
    loop.exec();

    const QByteArray responseBody =
        reply->readAll();

    const bool ok =
        reply->error() ==
        QNetworkReply::NoError;

    if (!ok && errorMessage) {
        *errorMessage =
            reply->errorString();
    }

    reply->deleteLater();

    return ok
        ? QString::fromUtf8(responseBody)
        : QString();
}
int WebClassClient::fetchUnreadMessageCount(
    const QString& baseUrl,
    QString* fetchedUrl,
    QString* errorMessage)
{
    if (errorMessage) {
        errorMessage->clear();
    }

    QUrl url(AppSettings::normalizeBaseUrl(baseUrl));

    if (url.path().isEmpty()) {
        url.setPath("/");
    }

    if (fetchedUrl) {
        *fetchedUrl = url.toString();
    }

    const QString html =
        getText(url, errorMessage);

    if (html.isEmpty()) {
        return -1;
    }

    emit debugMessage(QString("HTMLサイズ: %1 bytes").arg(html.size()));
    emit debugMessage(QString("contains(js-unread-message-count): %1")
        .arg(html.contains("js-unread-message-count") ? "true" : "false"));
    emit debugMessage("HTML先頭:");
    emit debugMessage(html.left(1000));

    // Visual Studioから実行した場合も見つけやすいよう、exeと同じ場所へ保存します。
    const QString debugFilePath = QCoreApplication::applicationDirPath() + "/debug.html";
    QFile file(debugFilePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(html.toUtf8());
        file.close();
        emit debugMessage("debug.html を保存しました");
        emit debugMessage("debug.html 保存先: " + debugFilePath);
    } else {
        emit debugMessage("debug.html の保存に失敗しました: " + file.errorString());
    }

    // WebClassではバッジが空の場合、JavaScriptが次の2つのAPIを呼び出します。
    // ブラウザーと同じように両方をPOSTで取得し、その合計をバッジの件数として扱います。
    const QRegularExpression emptyBadgeExpression(
        R"(<span[^>]*id=["']js-unread-message-count["'][^>]*>\s*</span\s*>)",
        QRegularExpression::CaseInsensitiveOption);
    if (emptyBadgeExpression.match(html).hasMatch()) {
        QUrl messageCountUrl = url.resolved(QUrl("mbl.php/messages/api/count"));
        QUrlQuery messageQuery;
        messageQuery.addQueryItem("ft[unread]", "1");
        messageQuery.addQueryItem("ft[not_course]", "1");
        messageCountUrl.setQuery(messageQuery);

        QUrl informationCountUrl = url.resolved(QUrl("information.php/api/count"));
        QUrlQuery informationQuery;
        informationQuery.addQueryItem("UnreadOnly", "1");
        informationCountUrl.setQuery(informationQuery);

        emit debugMessage("未読メッセージAPI: " + messageCountUrl.toString());
        emit debugMessage("未読お知らせAPI: " + informationCountUrl.toString());

        QString messageError;
        const QString messageResponse = postForm(messageCountUrl, QByteArray(), &messageError);
        if (!messageError.isEmpty()) {
            if (errorMessage) {
                *errorMessage = "未読メッセージAPIの取得に失敗しました: " + messageError;
            }
            return -1;
        }

        QString parseError;
        const int messageCount = parseUnreadMessageCount(messageResponse, &parseError);
        if (messageCount < 0) {
            if (errorMessage) {
                *errorMessage = "未読メッセージAPIの解析に失敗しました: " + parseError;
            }
            emit debugMessage("未読メッセージAPI応答: " + messageResponse.left(1000));
            return -1;
        }

        QString informationError;
        const QString informationResponse = postForm(
            informationCountUrl, QByteArray(), &informationError);
        if (!informationError.isEmpty()) {
            if (errorMessage) {
                *errorMessage = "未読お知らせAPIの取得に失敗しました: " + informationError;
            }
            return -1;
        }

        bool informationCountOk = false;
        const int informationCount = informationResponse.trimmed().toInt(&informationCountOk);
        if (!informationCountOk) {
            if (errorMessage) {
                *errorMessage = "未読お知らせAPIの応答を整数に変換できませんでした。";
            }
            emit debugMessage("未読お知らせAPI応答: " + informationResponse.left(1000));
            return -1;
        }

        emit debugMessage(QString("未読メッセージAPI件数: %1件").arg(messageCount));
        emit debugMessage(QString("未読お知らせAPI件数: %1件").arg(informationCount));
        return messageCount + informationCount;
    }

    return parseUnreadMessageCount(
        html,
        errorMessage);
}
QString WebClassClient::getText(
    const QUrl& url,
    QString* errorMessage)
{
    QNetworkRequest request(url);

    request.setHeader(
        QNetworkRequest::UserAgentHeader,
        "Mozilla/5.0");

    QNetworkReply* reply =
        m_network.get(request);

    QEventLoop loop;
    connect(reply,
        &QNetworkReply::finished,
        &loop,
        &QEventLoop::quit);
    loop.exec();

    const QByteArray body =
        reply->readAll();

    const bool ok =
        reply->error() ==
        QNetworkReply::NoError;

    if (!ok && errorMessage) {
        *errorMessage =
            reply->errorString();
    }

    reply->deleteLater();

    return ok
        ? QString::fromUtf8(body)
        : QString();
}

int WebClassClient::parseUnreadMessageCount(
    const QString& text,
    QString* errorMessage) const
{
    QRegularExpression htmlRe(
        R"(id=["']js-unread-message-count["'][^>]*>\s*(\d+)\s*<)"
    );

    auto htmlMatch = htmlRe.match(text);

    if (htmlMatch.hasMatch()) {
        return htmlMatch.captured(1).toInt();
    }

    QJsonParseError jsonError;

    QJsonDocument doc =
        QJsonDocument::fromJson(
            text.toUtf8(),
            &jsonError);

    if (jsonError.error ==
        QJsonParseError::NoError &&
        doc.isObject())
    {
        QJsonObject root = doc.object();

        if (root.contains("responseData")) {

            QJsonObject responseData =
                root["responseData"].toObject();

            if (responseData.contains("totalRecords")) {

                return responseData[
                    "totalRecords"
                ].toInt();
            }
        }
    }

    if (errorMessage) {
        *errorMessage =
            "未読メッセージ数を取得できませんでした。";
    }

    return -1;
}
