#include "MainWindow.h" //MainWindowクラスのヘッダファイルをインクルード

#include <QApplication>// QApplicationクラスのヘッダファイルをインクルード。GUIアプリケーションのエントリポイントを提供するクラスです。

int main(int argc, char* argv[])
{
    QApplication app(argc/*コマンドラインの引数の個数*/, argv/*コマンドラインの引数*/);//QtのGUIアプリを開始

    // QSettingsで使われるアプリ情報です。
    // Windowsではレジストリ上の保存場所にも関係します。
    QApplication::setOrganizationName("SampleApps");//会社名
    QApplication::setApplicationName("WebClassNotifier");//アプリ名

    MainWindow window;//画面を作る
	window.show();//画面を表示する

	return app.exec();//QtのGUIアプリを終了するまで待機
}
