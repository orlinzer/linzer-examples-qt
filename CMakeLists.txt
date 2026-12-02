cmake_minimum_required(VERSION 3.21)

project(linzer_examples_qt
    VERSION 0.1.0
    DESCRIPTION "C++20 + Qt 6 Widgets Real-Time Sensor & Metric Monitor"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_QT_APP "Build the Qt 6 Widgets GUI application and UI tests" ON)
option(REQUIRE_QT6 "Fail configuration if Qt6 is not found" OFF)

enable_testing()

# Pure C++20 domain/core library (zero Qt dependency)
add_library(qt_example_core STATIC
    src/core/monitor_engine.cpp
    src/core/sensor_source.cpp
)

target_include_directories(qt_example_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(qt_example_core PRIVATE /W4)
else()
    target_compile_options(qt_example_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Core C++20 unit tests (zero Qt/display dependency)
add_executable(core_tests
    tests/monitor_engine_test.cpp
)
target_link_libraries(core_tests PRIVATE qt_example_core)
if(NOT MSVC)
    target_compile_options(core_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME core_tests COMMAND core_tests)

# Qt 6 Widgets application and headless Qt Test suite
if(BUILD_QT_APP)
    if(REQUIRE_QT6)
        find_package(Qt6 REQUIRED COMPONENTS Widgets Test)
    else()
        find_package(Qt6 QUIET COMPONENTS Widgets Test)
    endif()

    if(Qt6_FOUND)
        set(CMAKE_AUTOMOC ON)
        set(CMAKE_AUTORCC ON)
        set(CMAKE_AUTOUIC ON)

        add_library(qt_example_ui STATIC
            src/ui/channel_table_model.cpp
            src/ui/channel_table_model.hpp
            src/ui/main_window.cpp
            src/ui/main_window.hpp
            src/ui/waveform_widget.cpp
            src/ui/waveform_widget.hpp
        )
        target_link_libraries(qt_example_ui
            PUBLIC
                qt_example_core
                Qt6::Widgets
        )
        if(NOT MSVC)
            target_compile_options(qt_example_ui PRIVATE -Wall -Wextra)
        endif()

        add_executable(linzer_qt_app
            src/main.cpp
        )
        target_link_libraries(linzer_qt_app PRIVATE qt_example_ui)

        add_executable(ui_tests
            tests/main_window_test.cpp
        )
        target_link_libraries(ui_tests PRIVATE qt_example_ui Qt6::Test)
        add_test(NAME ui_tests COMMAND ui_tests)
        set_tests_properties(ui_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    else()
        message(WARNING
            "Qt6 development packages not found. Skipping linzer_qt_app and ui_tests. "
            "Install qt6-base-dev (Ubuntu/Debian) or pass -DREQUIRE_QT6=ON in CI."
        )
    endif()
endif()
