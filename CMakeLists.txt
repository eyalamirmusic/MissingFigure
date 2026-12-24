cmake_minimum_required(VERSION 3.31)

project(MissingFigure VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if (APPLE)
    enable_language(OBJCXX)
    set(CMAKE_XCODE_ATTRIBUTE_CLANG_LINK_OBJC_RUNTIME NO)
endif ()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMake")

# eacp comes first so the options and dependencies it shares with the others are its own.
find_package(eacp REQUIRED)

if (PROJECT_IS_TOP_LEVEL)
    eacp_default_setup()
endif ()

find_package(MakeASound REQUIRED)
find_package(EACPModels REQUIRED)

option(MISSING_FIGURE_BUILD_TESTS "Build the test suites" ON)

if (MISSING_FIGURE_BUILD_TESTS)
    enable_testing()
endif ()

add_subdirectory(Lib)

if (EACP_HAS_GPU)
    add_subdirectory(Apps)
endif ()

if (MISSING_FIGURE_BUILD_TESTS)
    find_package(NanoTest REQUIRED)
    add_subdirectory(Tests)
endif ()
