cmake_minimum_required(VERSION 3.25)

project(VideoDownloader
    VERSION 0.1.0
    DESCRIPTION "A cross-platform video downloader powered by yt-dlp and FFmpeg."
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Network)

include(CTest)

add_library(videodownloader_warnings INTERFACE)
if(MSVC)
    target_compile_options(videodownloader_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(videodownloader_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

add_library(videodownloader_lib STATIC
    src/backend/ToolDetector.cpp
    src/backend/ToolDetector.h
    src/backend/ToolInstaller.cpp
    src/backend/ToolInstaller.h
    src/download/DownloadController.cpp
    src/download/DownloadController.h
    src/download/DownloadArguments.cpp
    src/download/DownloadArguments.h
    src/settings/SettingsStore.cpp
    src/settings/SettingsStore.h
    src/ui/MainWindow.cpp
    src/ui/MainWindow.h
    src/ui/GlassSurface.cpp
    src/ui/GlassSurface.h
)
target_link_libraries(videodownloader_lib PUBLIC Qt6::Widgets Qt6::Network PRIVATE videodownloader_warnings)
target_include_directories(videodownloader_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

qt_add_executable(VideoDownloader src/app/main.cpp)
qt_add_resources(VideoDownloader app_icons PREFIX "/icons"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources"
    FILES resources/VideoDownloader.png)
if(WIN32)
    enable_language(RC)
    configure_file(packaging/windows/app-icon.rc.in "${CMAKE_CURRENT_BINARY_DIR}/app-icon.rc" @ONLY)
    target_sources(VideoDownloader PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/app-icon.rc")
endif()
target_link_libraries(VideoDownloader PRIVATE videodownloader_lib videodownloader_warnings)
set_target_properties(VideoDownloader PROPERTIES WIN32_EXECUTABLE TRUE)

if(BUILD_TESTING)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
    qt_add_executable(VideoDownloaderTests tests/VideoDownloaderTests.cpp)
    target_link_libraries(VideoDownloaderTests PRIVATE videodownloader_lib Qt6::Test videodownloader_warnings)
    add_test(NAME VideoDownloaderTests COMMAND VideoDownloaderTests)
    set_tests_properties(VideoDownloaderTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

include(GNUInstallDirs)
install(TARGETS VideoDownloader RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(UNIX AND NOT APPLE)
    install(FILES packaging/linux/videodownloader.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    foreach(size IN ITEMS 16 32 48 64 128 256)
        install(FILES resources/VideoDownloader-${size}.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
            RENAME videodownloader.png)
    endforeach()
endif()

option(VIDEODOWNLOADER_DEPLOY_QT "Include Qt runtime dependencies in the install" OFF)
if(VIDEODOWNLOADER_DEPLOY_QT)
    qt_generate_deploy_app_script(TARGET VideoDownloader OUTPUT_SCRIPT deploy_script)
    install(SCRIPT ${deploy_script})
endif()

install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/VideoDownloader)
set(CPACK_PACKAGE_NAME "VideoDownloader")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/package-version.txt" CONTENT "${PROJECT_VERSION}\n")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
if(WIN32)
    set(CPACK_GENERATOR ZIP)
else()
    set(CPACK_GENERATOR TGZ)
endif()
include(CPack)
