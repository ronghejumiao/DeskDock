set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /utf-8")

cmake_minimum_required(VERSION 3.21)

project(DeskDock LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg SvgWidgets Sql)

option(DESKDOCK_WITH_FRAMELESSHELPER "Build with Qt FramelessHelper (Widgets/Core)" ON)

add_executable(DeskDock WIN32
    DeskDock/DeskDock.cpp
    DeskDock/DeskDock.h
    DeskDock/main.cpp
    DeskDock/DeskDock.ui
    DeskDock/DeskDock.qrc

    DeskDock/Controls/ButtonContainerWidget.cpp
    DeskDock/Controls/ButtonContainerWidget.h
    DeskDock/Controls/ButtonOverlayController.cpp
    DeskDock/Controls/ButtonOverlayController.h
    DeskDock/Controls/ConfigurationMaskWidget.cpp
    DeskDock/Controls/ConfigurationMaskWidget.h
    DeskDock/Controls/ConfigurationWindowDialog.cpp
    DeskDock/Controls/ConfigurationWindowDialog.h
    DeskDock/Controls/DockContainerWidget.cpp
    DeskDock/Controls/DockContainerWidget.h
    DeskDock/Controls/FileDropLineEdit.cpp
    DeskDock/Controls/FileDropLineEdit.h
    DeskDock/Controls/DesktopCanvasWidget.cpp
    DeskDock/Controls/DesktopCanvasWidget.h
    DeskDock/Controls/SettingsWindowDialog.cpp
    DeskDock/Controls/SettingsWindowDialog.h
    DeskDock/Controls/WidgetPickerDialog.cpp
    DeskDock/Controls/WidgetPickerDialog.h
    DeskDock/Controls/WidgetContainerEditDialog.cpp
    DeskDock/Controls/WidgetContainerEditDialog.h
    DeskDock/Controls/NowPlayingPartsPanelDialog.cpp
    DeskDock/Controls/NowPlayingPartsPanelDialog.h
    DeskDock/Widgets/NowPlayingComposableWidget.cpp
    DeskDock/Widgets/NowPlayingComposableWidget.h
    DeskDock/Services/NowPlayingSessionController.cpp
    DeskDock/Services/NowPlayingSessionController.h
    DeskDock/Services/NowPlayingState.h
    DeskDock/Services/INowPlayingProvider.h
    DeskDock/Services/INowPlayingLyricsProvider.h
    DeskDock/Services/NeteaseCloudMusicProvider.cpp
    DeskDock/Services/NeteaseCloudMusicProvider.h
    DeskDock/Services/NowPlayingProviderManager.cpp
    DeskDock/Services/NowPlayingProviderManager.h
    DeskDock/Services/NowPlayingLyricsManager.cpp
    DeskDock/Services/NowPlayingLyricsManager.h
    DeskDock/Services/LocalLrcLyricsProvider.cpp
    DeskDock/Services/LocalLrcLyricsProvider.h
    DeskDock/Services/NullLyricsProvider.cpp
    DeskDock/Services/NullLyricsProvider.h
    DeskDock/Services/SystemMediaSessionProvider.cpp
    DeskDock/Services/SystemMediaSessionProvider.h

    DeskDock/Data/AppDatabase.cpp
    DeskDock/Data/AppDatabase.h
    DeskDock/Data/ContainerItemRepository.cpp
    DeskDock/Data/ContainerItemRepository.h
    DeskDock/Data/DockContainerRepository.cpp
    DeskDock/Data/DockContainerRepository.h
    DeskDock/Data/LaunchItemRepository.cpp
    DeskDock/Data/LaunchItemRepository.h
    DeskDock/Data/UsageStatisticRepository.cpp
    DeskDock/Data/UsageStatisticRepository.h
    DeskDock/Data/UserSettingRepository.cpp
    DeskDock/Data/UserSettingRepository.h
    DeskDock/Data/WidgetRepository.cpp
    DeskDock/Data/WidgetRepository.h

    DeskDock/Models/ContainerItem.h
    DeskDock/Models/DockContainer.h
    DeskDock/Models/LaunchCandidate.h
    DeskDock/Models/LaunchItem.h
    DeskDock/Models/UsageStatistic.h
    DeskDock/Models/UserSetting.h
    DeskDock/Models/Widget.h

    DeskDock/Services/ConfigurationService.cpp
    DeskDock/Services/ConfigurationService.h
    DeskDock/Services/ContainerManagerService.cpp
    DeskDock/Services/ContainerManagerService.h
    DeskDock/Services/DockContainerService.cpp
    DeskDock/Services/DockContainerService.h
    DeskDock/Services/DrawingService.cpp
    DeskDock/Services/DrawingService.h
    DeskDock/Services/DesktopService.cpp
    DeskDock/Services/DesktopService.h
    DeskDock/Services/AppDiscoveryService.cpp
    DeskDock/Services/AppDiscoveryService.h
    DeskDock/Services/TempDesktopAreaService.cpp
    DeskDock/Services/TempDesktopAreaService.h
    DeskDock/Services/UserLaunchItemImportService.cpp
    DeskDock/Services/UserLaunchItemImportService.h
    DeskDock/Services/LaunchItemService.cpp
    DeskDock/Services/LaunchItemService.h
    DeskDock/Services/WindowPositionService.cpp
    DeskDock/Services/WindowPositionService.h

    DeskDock/Utils/Win32Helper.cpp
    DeskDock/Utils/Win32Helper.h
    DeskDock/Utils/ShellLinkResolver.cpp
    DeskDock/Utils/ShellLinkResolver.h
    DeskDock/Utils/UwpAppsEnumerator.cpp
    DeskDock/Utils/UwpAppsEnumerator.h
    DeskDock/Utils/RegistryAppsEnumerator.cpp
    DeskDock/Utils/RegistryAppsEnumerator.h
    DeskDock/Utils/IconDecodeHelper.cpp
    DeskDock/Utils/IconDecodeHelper.h
)

target_include_directories(DeskDock PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/DeskDock
)

if(DESKDOCK_WITH_FRAMELESSHELPER)
    set(FRAMELESSHELPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(FRAMELESSHELPER_BUILD_QUICK OFF CACHE BOOL "" FORCE)
    set(FRAMELESSHELPER_NO_PRIVATE ON CACHE BOOL "" FORCE)
    set(FRAMELESSHELPER_NO_INSTALL ON CACHE BOOL "" FORCE)
    set(FRAMELESSHELPER_NO_SUMMARY ON CACHE BOOL "" FORCE)

    if(NOT TARGET Qt6::CorePrivate)
        get_target_property(_qt6_core_includes Qt6::Core INTERFACE_INCLUDE_DIRECTORIES)
        set(_qt6_include_root "")
        foreach(_p IN LISTS _qt6_core_includes)
            if(_p MATCHES "/include$" OR _p MATCHES "\\\\include$")
                set(_qt6_include_root "${_p}")
                break()
            endif()
        endforeach()
        unset(_qt6_core_includes)

        set(_qt6_version "")
        foreach(_qt6_version_candidate IN ITEMS Qt6Core_VERSION_STRING Qt6Core_VERSION Qt6_VERSION QT_VERSION)
            if(DEFINED ${_qt6_version_candidate} AND NOT "x${${_qt6_version_candidate}}" STREQUAL "x")
                set(_qt6_version "${${_qt6_version_candidate}}")
                break()
            endif()
        endforeach()

        if(_qt6_include_root AND _qt6_version)
            add_library(Qt6::CorePrivate INTERFACE IMPORTED)
            set_target_properties(Qt6::CorePrivate PROPERTIES
                INTERFACE_INCLUDE_DIRECTORIES "${_qt6_include_root}/QtCore/${_qt6_version};${_qt6_include_root}/QtCore/${_qt6_version}/QtCore"
            )
            target_link_libraries(Qt6::CorePrivate INTERFACE Qt6::Core)

            add_library(Qt6::GuiPrivate INTERFACE IMPORTED)
            set_target_properties(Qt6::GuiPrivate PROPERTIES
                INTERFACE_INCLUDE_DIRECTORIES "${_qt6_include_root}/QtGui/${_qt6_version};${_qt6_include_root}/QtGui/${_qt6_version}/QtGui"
            )
            target_link_libraries(Qt6::GuiPrivate INTERFACE Qt6::Gui)
        endif()
        unset(_qt6_version)
        unset(_qt6_include_root)
    endif()

    add_subdirectory(third_party/framelesshelper EXCLUDE_FROM_ALL)

    if(TARGET FramelessHelperCore)
        target_compile_definitions(FramelessHelperCore PRIVATE
            FRAMELESSHELPER_CORE_NO_PRIVATE
        )
    endif()

    if(DEFINED _qt6_include_root AND DEFINED _qt6_version)
        if(TARGET FramelessHelperCore)
            target_include_directories(FramelessHelperCore PRIVATE
                "${_qt6_include_root}/QtCore/${_qt6_version}"
                "${_qt6_include_root}/QtCore/${_qt6_version}/QtCore"
                "${_qt6_include_root}/QtGui/${_qt6_version}"
                "${_qt6_include_root}/QtGui/${_qt6_version}/QtGui"
            )
        endif()
        if(TARGET FramelessHelperWidgets)
            target_include_directories(FramelessHelperWidgets PRIVATE
                "${_qt6_include_root}/QtCore/${_qt6_version}"
                "${_qt6_include_root}/QtCore/${_qt6_version}/QtCore"
                "${_qt6_include_root}/QtGui/${_qt6_version}"
                "${_qt6_include_root}/QtGui/${_qt6_version}/QtGui"
            )
        endif()
    endif()
endif()

target_link_libraries(DeskDock PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Svg
    Qt6::SvgWidgets
    Qt6::Sql
    Ole32
    RuntimeObject
    windowsapp
    Shell32
    Shlwapi
)

if(DESKDOCK_WITH_FRAMELESSHELPER)
    target_link_libraries(DeskDock PRIVATE
        FramelessHelper::Core
        FramelessHelper::Widgets
    )
endif()
