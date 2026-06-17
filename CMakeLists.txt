cmake_minimum_required(VERSION 3.21)

project(PcTeachToolQt VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Widgets SerialPort)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets SerialPort)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_standard_project_setup()
endif()

set(PC_TEACH_TOOL_QT_SOURCES
    resources/icons.qrc
    src/main.cpp
    src/models/device_state.h
    src/protocol/frame_codec.cpp
    src/protocol/frame_codec.h
    src/protocol/device_commands.cpp
    src/protocol/device_commands.h
    src/serial/serial_port_manager.cpp
    src/serial/serial_port_manager.h
    src/services/device_service.cpp
    src/services/device_service.h
    src/ui/main_window.cpp
    src/ui/main_window.h
    src/ui/app_theme.cpp
    src/ui/app_theme.h
    src/ui/language_manager.cpp
    src/ui/language_manager.h
    src/ui/pages/config_page.cpp
    src/ui/pages/config_page.h
    src/ui/pages/dashboard_page.cpp
    src/ui/pages/dashboard_page.h
    src/ui/pages/debug_page.cpp
    src/ui/pages/debug_page.h
    src/ui/pages/manual_control_page.cpp
    src/ui/pages/manual_control_page.h
    src/ui/pages/mapping_page.cpp
    src/ui/pages/mapping_page.h
    src/ui/pages/pio_page.cpp
    src/ui/pages/pio_page.h
    src/ui/pages/teach_sp_page.cpp
    src/ui/pages/teach_sp_page.h
    src/ui/pages/teach_sweep_page.cpp
    src/ui/pages/teach_sweep_page.h
)

add_executable(PcTeachToolQt ${PC_TEACH_TOOL_QT_SOURCES})

target_include_directories(PcTeachToolQt PRIVATE src)

target_link_libraries(PcTeachToolQt
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::SerialPort
)

set_target_properties(PcTeachToolQt PROPERTIES
    WIN32_EXECUTABLE TRUE
)

install(TARGETS PcTeachToolQt
    BUNDLE DESTINATION .
    RUNTIME DESTINATION .
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(PcTeachToolQt)
endif()
