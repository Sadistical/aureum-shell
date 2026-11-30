cmake_minimum_required(VERSION 3.22)
project(aureum_lumen VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
list(APPEND CMAKE_AUTOMOC_MACRO_NAMES
    "KWIN_EFFECT_FACTORY"
    "KWIN_EFFECT_FACTORY_ENABLED"
    "KWIN_EFFECT_FACTORY_SUPPORTED"
    "KWIN_EFFECT_FACTORY_SUPPORTED_ENABLED"
)
set(QT_MAJOR_VERSION 6)

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH} ${CMAKE_CURRENT_SOURCE_DIR})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Widgets)
find_package(KF6 REQUIRED COMPONENTS CoreAddons Config)
find_package(KWin ${AUREUM_KWIN_ABI} EXACT REQUIRED)

kcoreaddons_add_plugin(aureum_motion
    SOURCES
        aureum_window_motion.cpp
        main.cpp
    INSTALL_NAMESPACE "kwin/effects/plugins"
)

target_link_libraries(aureum_motion
    PRIVATE
        KWin::kwin
        KF6::ConfigCore
        KF6::CoreAddons
        Qt6::Core
        Qt6::Gui
)
