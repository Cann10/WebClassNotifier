# WebClassNotifier

Qt 6とC++で作成した、Windows 11向けのWebClass未読通知アプリです。
東京電機大学のWebClassを対象に、未読メッセージと未読お知らせを定期的に確認します。

## 主な機能

- WebClassへのログイン
- 未読メッセージ・未読お知らせ件数の取得
- 前回取得値のSQLite保存と増加検知
- Windows通知
- Discord Webhook通知
- 1時間ごとの自動チェック
- GUIからURL、ユーザーID、パスワード、Webhook URLを設定
- 通信確認用のログとDebugビルド用HTML保存

設計の詳細（構成・処理の流れ）は [docs/DESIGN.md](docs/DESIGN.md) にまとめています。

## 動作環境

- Windows 11
- Visual Studio 2022
- Qt 6.11.1 MSVC 2022 64-bit
- CMake 3.21以降

Qtは次のモジュールを使用します。

- Widgets
- Network
- Sql

## ビルド

1. Qt 6のMSVC 2022 64-bit版をインストールします。
2. Visual Studioでこのフォルダを開きます。
3. CMake構成を実行し、`WebClassNotifier` をビルドします。

`C:/Qt/6.11.1/msvc2022_64` にQtがあれば自動で使います。別の場所にある場合は、CMake構成時に `-DCMAKE_PREFIX_PATH=<Qtのフォルダ>` を渡してください。

ビルド後は `windeployqt` が必要なQt DLLとプラグインを実行ファイルの隣へ配置します。

## テスト

画面とネットワークを使わない部分（URLの整形、通知の判定キー、パスワードの暗号化と保存）を Qt Test で確認しています。テストは一時フォルダの設定ファイルを使うため、実際の設定には触れません。

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

GitHub Actions で、push と pull request のたびに Windows と Linux でビルドとテストを実行しています。DPAPI を使う暗号化のテストは Windows でだけ実行されます。

## 使い方

1. アプリを起動して「設定」を開きます。
2. WebClass URL、ユーザーID、パスワードを入力します。
3. Discord通知を使う場合は、有効化してWebhook URLを入力します。
4. 「今すぐチェック」を押します。

初回取得時は現在値だけを保存し、通知しません。2回目以降に未読件数が増えると通知します。

## セキュリティ

- ログイン情報とWebhook URLはリポジトリには保存されません。
- 設定値はWindows上の`QSettings`へ保存します。パスワードはWindowsのDPAPIで暗号化して保存し、保存したWindowsユーザーでしか復号できません。
- 以前のバージョンで平文保存されたパスワードは、起動時に暗号化して保存し直します。
- Webhook URLは暗号化していないため、共有PCでの使用は避けてください。
- Debugビルドでは取得HTMLを`debug.html`へ保存します。HTMLには氏名、履修科目、セッショントークンなどが含まれる可能性があります。公開・共有しないでください。
- Discord Webhookが外部へ漏れた場合は、Discord側で直ちに削除または再生成してください。

## 対応範囲

WebClassのURLやAPI、ログインフォームは導入組織やバージョンによって異なる場合があります。本プロジェクトは東京電機大学の2026年6月時点の環境を基準にしています。

## ライセンス

[MIT License](LICENSE)
