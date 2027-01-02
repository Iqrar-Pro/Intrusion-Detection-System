
# ============================================================================
#  Intrusion Detection with Streaming Hoeffding Trees
#  Build system: CMake  |  GUI: Qt Widgets  |  Language: C++17
# ============================================================================

cmake_minimum_required(VERSION 3.16)
project(IntrusionDetection VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt's Meta-Object Compiler runs automatically for classes that use Q_OBJECT
set(CMAKE_AUTOMOC ON)

# Default Qt location (your installation). Can be overridden with -DCMAKE_PREFIX_PATH=...
if(NOT CMAKE_PREFIX_PATH AND WIN32)
    set(CMAKE_PREFIX_PATH "D:/VS studio code setup/QT/6.12.1/mingw_64")
endif()

# Qt modules
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

# Collect every .cpp from src/ and every .h from include/
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE PROJECT_HEADERS CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/include/*.h")

add_executable(
    IntrusionDetection
    ${PROJECT_SOURCES}
    ${PROJECT_HEADERS}
    resources/cyberguard.qrc
)

target_include_directories(IntrusionDetection PRIVATE "${CMAKE_SOURCE_DIR}/include")

target_link_libraries(
    IntrusionDetection
    PRIVATE
    Qt6::Widgets
    Qt6::Sql
)

# Hide the black console window on Windows.
# If you ever get "undefined reference to WinMain", configure with -DHIDE_CONSOLE=OFF
option(HIDE_CONSOLE "Hide the console window on Windows" ON)

if(WIN32 AND HIDE_CONSOLE)
    set_target_properties(IntrusionDetection PROPERTIES WIN32_EXECUTABLE ON)
endif()

if(MSVC)
    target_compile_options(IntrusionDetection PRIVATE /W3)
else()
    target_compile_options(IntrusionDetection PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    enable_language(RC)
    target_sources(IntrusionDetection PRIVATE "${CMAKE_SOURCE_DIR}/resources/app.rc")
endif()

option(BUILD_TESTS "Build automated tests" OFF)

if(BUILD_TESTS)
    enable_testing()

    set(TEST_SOURCES ${PROJECT_SOURCES})
    list(FILTER TEST_SOURCES EXCLUDE REGEX "/main\\.cpp$")

    add_executable(core_tests tests/test_core.cpp ${TEST_SOURCES} ${PROJECT_HEADERS})

    target_include_directories(core_tests PRIVATE "${CMAKE_SOURCE_DIR}/include")

    target_link_libraries(
        core_tests
        PRIVATE
        Qt6::Widgets
        Qt6::Sql
    )

    add_test(NAME core_tests COMMAND core_tests)

    set_tests_properties(
        core_tests
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()
