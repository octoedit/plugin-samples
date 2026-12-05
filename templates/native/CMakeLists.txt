cmake_minimum_required(VERSION 3.16)

# macOS: the editor ships for macOS 14.4 (arm64). A plugin built against a
# newer minimum (a bare configure takes the Xcode SDK's default, 27.0 with
# Xcode 27) is refused by the system loader on every Mac below that version,
# so pin the editor's floor here. CMake reads this variable in project(), so
# it has to be set before that call; -DCMAKE_OSX_DEPLOYMENT_TARGET=... on the
# configure command line still overrides it.
if (APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "14.4" CACHE STRING
        "Minimum macOS version the plugin runs on (the editor's floor)")
endif()

project(MyPlugin CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Locate the installed Plugin SDK. Either:
#   - set MTEPluginSDK_DIR to <sdk>/lib/cmake/MTEPluginSDK, or
#   - put <sdk> on CMAKE_PREFIX_PATH.
find_package(MTEPluginSDK 1.0 REQUIRED)

mte_add_plugin(MyPlugin
    SOURCES  Src/MyPlugin.cpp
    METADATA plugin.json)
