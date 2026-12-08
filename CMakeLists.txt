cmake_minimum_required(VERSION 3.21)
project(ChoreQuestGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

qt_add_executable(chorequest_gui
    main.cpp
    gui/resources.qrc
    gui/AppSession.cpp
    gui/MainWindow.cpp
    gui/HomePage.cpp
    gui/QuestsPage.cpp
    gui/RewardsPage.cpp
    gui/ProfilePage.cpp
    gui/RoomCard.cpp
    gui/QuestCard.cpp
    gui/RoomQuestsPage.cpp
    gui/PhotoDialog.cpp
    gui/GeminiPhotoAnalyzer.cpp
    gui/ProfileStore.cpp
    gui/AvatarWidget.cpp
    gui/ProfileDialog.cpp
    gui/ThemeManager.cpp
    gui/SoundManager.cpp
    gui/FlameWidget.cpp
    gui/Celebration.cpp
    gui/ShopDialogs.cpp
    gui/ShopPage.cpp
    gui/TutorialDialog.cpp
    gui/Localization.cpp
    gui/Translations.cpp
    gui/CustomQuestDialog.cpp
    gui/GeminiXpEstimator.cpp
    gui/FileImport.cpp
    src/Player.cpp
    src/Quest.cpp
    src/QuestManager.cpp
    src/StreakTracker.cpp
    src/BonusSystem.cpp
    src/SaveManager.cpp
    src/PhotoVerifier.cpp
    src/PhotoVerificationService.cpp
    src/UserStats.cpp
    src/ShopCatalog.cpp
    src/Economy.cpp
    src/Milestones.cpp
)

# На Android Qt сам називає бібліотеку lib<target>_<abi>.so — власний OUTPUT_NAME їй шкодить.
if(NOT ANDROID)
    set_target_properties(chorequest_gui PROPERTIES OUTPUT_NAME ChoreQuest)
endif()

target_include_directories(chorequest_gui PRIVATE include gui)
target_link_libraries(chorequest_gui PRIVATE Qt6::Widgets Qt6::Network)

# Звуки: Qt Multimedia необов'язковий. Якщо його не встановлено, програма
# збирається так само, а замість звуків із файлів грає системний сигнал.
find_package(Qt6 QUIET OPTIONAL_COMPONENTS Multimedia)
if(Qt6Multimedia_FOUND)
    target_link_libraries(chorequest_gui PRIVATE Qt6::Multimedia)
    target_compile_definitions(chorequest_gui PRIVATE CHOREQUEST_HAS_MULTIMEDIA)
    message(STATUS "ChoreQuest: Qt Multimedia found - sound effects enabled")
else()
    message(STATUS "ChoreQuest: Qt Multimedia not found - using system beep instead of sounds")
endif()

if(WIN32)
    set_target_properties(chorequest_gui PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# ---------------------------------------------------------------- Android
if(ANDROID)
    set(CHOREQUEST_ANDROID_PACKAGE "com.chorequest.app" CACHE STRING "Android package name (applicationId)")
    set(CHOREQUEST_VERSION_NAME "1.1.2" CACHE STRING "Android versionName")
    set(CHOREQUEST_VERSION_CODE 1 CACHE STRING "Android versionCode (збільшуй при кожному релізі)")

    set_target_properties(chorequest_gui PROPERTIES
        QT_ANDROID_PACKAGE_NAME        "${CHOREQUEST_ANDROID_PACKAGE}"
        QT_ANDROID_VERSION_NAME        "${CHOREQUEST_VERSION_NAME}"
        QT_ANDROID_VERSION_CODE        "${CHOREQUEST_VERSION_CODE}"
        # Наш AndroidManifest.xml (INTERNET, портретна орієнтація) накладається на шаблон Qt.
        QT_ANDROID_PACKAGE_SOURCE_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/android"
    )

    # HTTPS для Gemini: Qt на Android потребує OpenSSL .so. Необов'язково (без ключа Gemini
    # не викликається). Щоб увімкнути: клонуй github.com/KDAB/android_openssl і передай
    # -DANDROID_OPENSSL_DIR=<шлях до клону>.
    set(ANDROID_OPENSSL_DIR "" CACHE PATH "Каталог із KDAB/android_openssl")
    if(ANDROID_OPENSSL_DIR AND EXISTS "${ANDROID_OPENSSL_DIR}/ssl_3/${CMAKE_ANDROID_ARCH_ABI}/libssl_3.so")
        set_property(TARGET chorequest_gui APPEND PROPERTY QT_ANDROID_EXTRA_LIBS
            "${ANDROID_OPENSSL_DIR}/ssl_3/${CMAKE_ANDROID_ARCH_ABI}/libcrypto_3.so"
            "${ANDROID_OPENSSL_DIR}/ssl_3/${CMAKE_ANDROID_ARCH_ABI}/libssl_3.so")
        message(STATUS "ChoreQuest: OpenSSL for Android added (${CMAKE_ANDROID_ARCH_ABI})")
    else()
        message(STATUS "ChoreQuest: ANDROID_OPENSSL_DIR not set - Gemini (HTTPS) will not work on Android")
    endif()
endif()

if(MSVC)
    target_compile_options(chorequest_gui PRIVATE /utf-8 /W4)
else()
    target_compile_options(chorequest_gui PRIVATE -Wall -Wextra)
endif()
