cmake_minimum_required(VERSION 3.21)

project(WebClassNotifier VERSION 1.0 LANGUAGES CXX)
set(CMAKE_PREFIX_PATH "C:/Qt/6.11.1/msvc2022_64")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qtのメタオブジェクト処理、UI処理、リソース処理を自動化します。
# Qt Widgetsアプリでは、この3つをONにしておくと設定が簡単です。
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql)

add_executable(WebClassNotifier WIN32
    include/MainWindow.h
    include/SettingsDialog.h
    include/AppController.h
    include/WebClassClient.h
    include/NotificationManager.h
    include/AppSettings.h
    include/DatabaseManager.h
    include/WebClassItem.h
    include/SecretProtector.h
    src/main.cpp
    src/MainWindow.cpp
    src/SettingsDialog.cpp
    src/AppSettings.cpp
    src/AppController.cpp
    src/WebClassClient.cpp
    src/DatabaseManager.cpp
    src/NotificationManager.cpp
    src/WebClassItem.cpp
    src/SecretProtector.cpp
)

target_include_directories(WebClassNotifier PRIVATE include)

target_link_libraries(WebClassNotifier PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
)

# パスワードの暗号化（DPAPI）に使います。
if(WIN32)
    target_link_libraries(WebClassNotifier PRIVATE crypt32)
endif()

# Visual Studioからそのまま実行できるように、ビルド後にQtのDLLを配置します。
# Qt6Sql.dllだけでなく、SQLite用プラグイン(qsqlite.dll)などもwindeployqtがコピーします。
if(WIN32)
    get_target_property(QT_WINDEPLOYQT_EXECUTABLE Qt6::windeployqt IMPORTED_LOCATION)

    add_custom_command(TARGET WebClassNotifier POST_BUILD
        COMMAND "${QT_WINDEPLOYQT_EXECUTABLE}"
                --no-translations
                --compiler-runtime
                "$<TARGET_FILE:WebClassNotifier>"
        COMMENT "Deploying Qt runtime files with windeployqt"
        VERBATIM
    )
endif()

# Visual Studioで開いたときに、デバッガーの作業フォルダを実行ファイルの場所にします。
set_property(TARGET WebClassNotifier PROPERTY
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:WebClassNotifier>"
)
