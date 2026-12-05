# Copyright (c) 2026 Krzysztof Hawrylewicz
# SPDX-License-Identifier: MIT
# Part of the OctoEdit sample plugins (https://octoedit.com).

cmake_minimum_required(VERSION 3.16)

# macOS: the editor ships for macOS 14.4 (arm64). A plugin built against a
# newer minimum is refused by the system loader on every Mac below that
# version, so pin the editor's floor here. CMake reads this variable in
# project(), so it has to be set before that call.
if (APPLE AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "14.4" CACHE STRING
        "Minimum macOS version the plugin runs on (the editor's floor)")
endif()

project(HelloWorldPlugin CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Locate the Plugin SDK that ships inside every OctoEdit package. Either:
#   - set MTEPluginSDK_DIR to <sdk>/lib/cmake/MTEPluginSDK, or
#   - put <sdk> on CMAKE_PREFIX_PATH.
find_package(MTEPluginSDK 1.0 REQUIRED)

# The sample adds a Preferences page, so it needs Qt Widgets on top of the
# Qt Core that mte_add_plugin() links.
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# TRANSLATIONS needs Qt's lrelease (Qt Linguist tools); without it the
# plugin still builds and shows its English strings.
mte_add_plugin(HelloWorldPlugin
    SOURCES      Src/HelloWorldPlugin.cpp
    METADATA     plugin.json
    TRANSLATIONS Translations/HelloWorldPlugin_en.ts
                 Translations/HelloWorldPlugin_pl.ts
                 Translations/HelloWorldPlugin_de.ts
                 Translations/HelloWorldPlugin_fr.ts
                 Translations/HelloWorldPlugin_es.ts
                 Translations/HelloWorldPlugin_pt_PT.ts
                 Translations/HelloWorldPlugin_pt_BR.ts
                 Translations/HelloWorldPlugin_nl.ts
                 Translations/HelloWorldPlugin_sv.ts
                 Translations/HelloWorldPlugin_nb.ts
                 Translations/HelloWorldPlugin_da.ts
                 Translations/HelloWorldPlugin_fi.ts
                 Translations/HelloWorldPlugin_it.ts
                 Translations/HelloWorldPlugin_cs.ts
                 Translations/HelloWorldPlugin_sk.ts)

target_link_libraries(HelloWorldPlugin PRIVATE Qt6::Widgets)
