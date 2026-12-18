# WebClassNotifier 設計書

## 1. 目的

WebClassの未読情報を定期取得し、前回値から増加した場合にWindowsとDiscordへ通知するWindows 11向けデスクトップアプリを提供します。

## 2. 構成

| クラス | 責務 |
| --- | --- |
| `MainWindow` | 操作ボタン、状態、ログの表示 |
| `SettingsDialog` | WebClassとDiscordの設定入力 |
| `AppSettings` | `QSettings`による設定・前回値の保存 |
| `SecretProtector` | DPAPIによるパスワードの暗号化・復号 |
| `PasswordStore` | パスワードの保存・読み込みと、平文からの移し替え |
| `AppController` | 定期実行、通信、比較、通知の制御 |
| `WebClassClient` | ログイン、Cookie維持、未読件数APIの呼び出し |
| `NotificationManager` | Windows通知とDiscord Webhook送信 |
| `DatabaseManager` | SQLiteの初期化と取得データの保存 |

## 3. 処理フロー

1. 設定値を読み込み、WebClass URLを正規化します。
2. WebClassへログインし、Cookieを保持します。
3. トップページを取得してログイン成功を確認します。
4. 未読メッセージAPIと未読お知らせAPIへPOSTします。
5. 取得件数を合計し、前回値を読み込みます。
6. 初回は通知せず現在値だけを保存します。
7. 2回目以降は件数が増えた場合にWindows・Discordへ通知します。
8. 1時間後に同じ処理を繰り返します。

## 4. 保存データ

`QSettings`にはWebClass URL、ユーザーID、パスワード、Discord設定、前回未読件数、最後の通知本文を保存します。

パスワードは`SecretProtector`でDPAPI（`CryptProtectData`）により暗号化し、Base64にして`webclass/passwordProtected`へ保存します。アプリ固有の追加データを付けているため、同じユーザーの別アプリからもそのままでは復号できません。以前の`webclass/password`（平文）が残っていた場合は、読み込み時に暗号化して移し替え、平文の値を削除します。

SQLiteには将来の課題・コース単位の比較にも利用できる取得データを保存します。

## 5. 通信

- 通信には`QNetworkAccessManager`を使用します。
- `QNetworkCookieJar`でログイン後のセッションを維持します。
- Discord Webhookには`{"content":"通知本文"}`形式のJSONをPOSTします。
- WebClassのHTML/API仕様が変更された場合は`WebClassClient`を修正します。

## 6. セキュリティ

- 認証情報、Webhook URL、SQLite、取得HTMLはGit管理対象外です。
- Debug用HTMLには個人情報や一時的なセッショントークンが含まれる可能性があります。
- パスワードはDPAPIで暗号化して保存します。Webhook URLは平文のため、今後の改善対象です。
