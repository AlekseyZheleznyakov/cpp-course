cmake_minimum_required(VERSION 3.20)

project(splay_map LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SPLAY_MAP_ENABLE_WERROR "Treat warnings as errors" OFF)
option(SPLAY_MAP_ENABLE_EXTRA_WARNINGS "Enable extra compiler warnings" ON)
option(SPLAY_MAP_ENABLE_SANITIZERS "Enable sanitizers for Linux/WSL builds" OFF)
option(SPLAY_MAP_BUILD_PERFORMANCE_TESTS "Build performance-oriented tests" ON)
option(SPLAY_MAP_ENABLE_CLANG_TIDY "Run clang-tidy during compilation when available" OFF)
option(SPLAY_MAP_REQUIRE_VALGRIND "Fail configuration when valgrind is required but not found" OFF)
set(
    SPLAY_MAP_SANITIZER_KIND
    "address,undefined"
    CACHE STRING
    "Sanitizer set to use when SPLAY_MAP_ENABLE_SANITIZERS is ON"
)
set(
    SPLAY_MAP_PERFORMANCE_TIMEOUT
    "8"
    CACHE STRING
    "Timeout in seconds for performance tests"
)
set_property(
    CACHE SPLAY_MAP_SANITIZER_KIND
    PROPERTY STRINGS "address" "undefined" "address,undefined"
)

if (SPLAY_MAP_ENABLE_CLANG_TIDY)
    find_program(CLANG_TIDY_EXECUTABLE NAMES clang-tidy)
    if (CLANG_TIDY_EXECUTABLE)
        set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXECUTABLE}")
    else()
        message(WARNING "clang-tidy was requested, but the executable was not found.")
    endif()
endif()

function(enable_project_warnings target_name)
    if (MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
        if (SPLAY_MAP_ENABLE_WERROR)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if (SPLAY_MAP_ENABLE_EXTRA_WARNINGS)
            target_compile_options(
                ${target_name}
                PRIVATE
                    -Wconversion
                    -Wsign-conversion
                    -Wshadow
                    -Wold-style-cast
                    -Wformat=2
            )
        endif()
        if (SPLAY_MAP_ENABLE_WERROR)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

function(enable_sanitizers target_name)
    if (NOT SPLAY_MAP_ENABLE_SANITIZERS)
        return()
    endif()

    if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(
            ${target_name}
            PRIVATE
                -O1
                -g
                -fsanitize=${SPLAY_MAP_SANITIZER_KIND}
                -fno-omit-frame-pointer
                -fno-sanitize-recover=all
        )
        target_link_options(${target_name} PRIVATE -fsanitize=${SPLAY_MAP_SANITIZER_KIND})
    else()
        message(WARNING "Sanitizers are configured only for GCC/Clang on Linux. Use WSL or Linux.")
    endif()
endfunction()

function(enable_static_mingw_runtime target_name)
    if (MINGW)
        target_link_options(${target_name} PRIVATE -static-libgcc -static-libstdc++)
    endif()
endfunction()

add_library(splay_tree src/splay_tree.cpp)
target_include_directories(splay_tree PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_features(splay_tree PUBLIC cxx_std_20)

enable_project_warnings(splay_tree)
enable_sanitizers(splay_tree)

if (BUILD_TESTING)
    include(FetchContent)

    find_package(Catch2 3 QUIET)

    if (NOT Catch2_FOUND)
        message(STATUS "Catch2 not found, fetching via FetchContent")

        FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.5.3
        )
        FetchContent_MakeAvailable(Catch2)
    else()
        message(STATUS "Using system-installed Catch2")
    endif()

    add_executable(
        splay_tree_tests
        tests/test_map.cpp
        tests/test_set.cpp
        tests/test_reference_model.cpp
    )
    target_link_libraries(splay_tree_tests PRIVATE splay_tree Catch2::Catch2WithMain)

    enable_project_warnings(splay_tree_tests)
    enable_sanitizers(splay_tree_tests)
    enable_static_mingw_runtime(splay_tree_tests)

    include(Catch)
    catch_discover_tests(
        splay_tree_tests
        DISCOVERY_MODE PRE_TEST
    )

    if (SPLAY_MAP_BUILD_PERFORMANCE_TESTS)
        add_executable(splay_tree_performance_tests tests/test_performance.cpp)
        target_link_libraries(splay_tree_performance_tests PRIVATE splay_tree Catch2::Catch2WithMain)

        enable_project_warnings(splay_tree_performance_tests)
        enable_sanitizers(splay_tree_performance_tests)
        enable_static_mingw_runtime(splay_tree_performance_tests)

        catch_discover_tests(
            splay_tree_performance_tests
            DISCOVERY_MODE PRE_TEST
            PROPERTIES
                LABELS performance
                TIMEOUT "${SPLAY_MAP_PERFORMANCE_TIMEOUT}"
        )
    endif()

    add_custom_target(
        check
        COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -LE performance
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        USES_TERMINAL
    )

    if (SPLAY_MAP_BUILD_PERFORMANCE_TESTS)
        add_custom_target(
            perf
            COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -L performance
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            USES_TERMINAL
        )
    endif()
endif()

find_program(VALGRIND_EXECUTABLE valgrind)

if (BUILD_TESTING AND SPLAY_MAP_REQUIRE_VALGRIND AND NOT VALGRIND_EXECUTABLE)
    message(FATAL_ERROR "Valgrind is required, but it was not found.")
endif()

if (BUILD_TESTING AND VALGRIND_EXECUTABLE)
    set(MEMORYCHECK_COMMAND "${VALGRIND_EXECUTABLE}")
    set(MEMORYCHECK_COMMAND_OPTIONS
        "--leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1"
    )

    add_custom_target(
        memcheck
        COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -T memcheck -LE performance
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        USES_TERMINAL
    )
elseif (BUILD_TESTING)
    add_custom_target(
        memcheck
        COMMAND ${CMAKE_COMMAND} -E echo
                "Valgrind not found. Install valgrind in WSL or Linux to run memcheck."
        USES_TERMINAL
    )
endif()
