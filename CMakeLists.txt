cmake_minimum_required(VERSION 3.21)

project(WebClassNotifier VERSION 1.0 LANGUAGES CXX)
# 手元のWindowsでは、インストール済みのQtを自動で見つけます。
# CIなど別の場所にQtがある環境では、CMAKE_PREFIX_PATHを外から渡します。
if(NOT CMAKE_PREFIX_PATH AND EXISTS "C:/Qt/6.11.1/msvc2022_64")
    set(CMAKE_PREFIX_PATH "C:/Qt/6.11.1/msvc2022_64")
endif()

option(WEBCLASS_BUILD_TESTS "テストもビルドする" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qtのメタオブジェクト処理、UI処理、リソース処理を自動化します。
# Qt Widgetsアプリでは、この3つをONにしておくと設定が簡単です。
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql)

# 画面を持たない処理（設定・暗号化・通知の判定キー）は、テストからも使えるようにライブラリにまとめます。
add_library(WebClassCore STATIC
    include/AppSettings.h
    include/PasswordStore.h
    include/SecretProtector.h
    include/WebClassItem.h
    src/AppSettings.cpp
    src/PasswordStore.cpp
    src/SecretProtector.cpp
    src/WebClassItem.cpp
)
target_include_directories(WebClassCore PUBLIC include)
target_link_libraries(WebClassCore PUBLIC Qt6::Core)

# パスワードの暗号化（DPAPI）に使います。
if(WIN32)
    target_link_libraries(WebClassCore PUBLIC crypt32)
endif()

add_executable(WebClassNotifier WIN32
    include/MainWindow.h
    include/SettingsDialog.h
    include/AppController.h
    include/WebClassClient.h
    include/NotificationManager.h
    include/DatabaseManager.h
    src/main.cpp
    src/MainWindow.cpp
    src/SettingsDialog.cpp
    src/AppController.cpp
    src/WebClassClient.cpp
    src/DatabaseManager.cpp
    src/NotificationManager.cpp
)

target_include_directories(WebClassNotifier PRIVATE include)

target_link_libraries(WebClassNotifier PRIVATE
    WebClassCore
    Qt6::Widgets
    Qt6::Network
    Qt6::Sql
)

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

if(WEBCLASS_BUILD_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(tst_core tests/tst_core.cpp)
    target_link_libraries(tst_core PRIVATE WebClassCore Qt6::Test)
    add_test(NAME tst_core COMMAND tst_core)
endif()
