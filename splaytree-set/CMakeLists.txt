cmake_minimum_required(VERSION 3.20)

project(splay_set LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SPLAY_SET_ENABLE_WERROR "Treat warnings as errors" ON)
option(SPLAY_SET_ENABLE_SANITIZERS "Enable sanitizers when supported by the compiler" OFF)
set(
    SPLAY_SET_SANITIZER_KIND
    "address,undefined"
    CACHE STRING
    "Sanitizer set to use when SPLAY_SET_ENABLE_SANITIZERS is ON"
)
set_property(
    CACHE SPLAY_SET_SANITIZER_KIND
    PROPERTY STRINGS "address" "undefined" "address,undefined"
)
option(SPLAY_SET_BUILD_PERFORMANCE_TESTS "Build performance-oriented tests" ON)
option(SPLAY_SET_ENABLE_CLANG_TIDY "Run clang-tidy during compilation when available" OFF)
set(
    SPLAY_SET_API_PERFORMANCE_TIMEOUT
    "15"
    CACHE STRING
    "Timeout in seconds for API performance tests"
)
set(
    SPLAY_SET_CLI_PERFORMANCE_TIMEOUT
    "25"
    CACHE STRING
    "Timeout in seconds for CLI performance tests"
)

if (SPLAY_SET_ENABLE_CLANG_TIDY)
    find_program(CLANG_TIDY_EXECUTABLE NAMES clang-tidy)
    if (CLANG_TIDY_EXECUTABLE)
        set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXECUTABLE}")
    else()
        message(WARNING "clang-tidy was requested, but the executable was not found.")
    endif()
endif()

function(enable_project_warnings target_name)
    target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    if (SPLAY_SET_ENABLE_WERROR)
        target_compile_options(${target_name} PRIVATE -Werror)
    endif()

    string(REGEX MATCH "tests$" IS_TEST_TARGET "${target_name}")
    if (IS_TEST_TARGET AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(${target_name} PRIVATE -Wno-c2y-extensions)
    endif()
endfunction()

function(enable_sanitizers target_name)
    if (NOT SPLAY_SET_ENABLE_SANITIZERS)
        return()
    endif()

    if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        set(_supported_sanitizers "address" "undefined" "address,undefined")
        list(FIND _supported_sanitizers "${SPLAY_SET_SANITIZER_KIND}" _sanitizer_index)
        if (_sanitizer_index EQUAL -1)
            message(
                FATAL_ERROR
                "Unsupported SPLAY_SET_SANITIZER_KIND='${SPLAY_SET_SANITIZER_KIND}'. "
                "Use one of: address, undefined, address,undefined."
            )
        endif()

        target_compile_options(
            ${target_name}
            PRIVATE
                -O1
                -g
                -fsanitize=${SPLAY_SET_SANITIZER_KIND}
                -fno-omit-frame-pointer
                -fno-sanitize-recover=all
        )
        target_link_options(
            ${target_name}
            PRIVATE
                -fsanitize=${SPLAY_SET_SANITIZER_KIND}
        )
    else()
        message(
            WARNING
            "Sanitizers are configured only for GCC/Clang on Linux. "
            "Use Linux or WSL for sanitizer builds."
        )
    endif()
endfunction()

add_library(splay_set src/splay_set.cpp)
target_include_directories(splay_set PUBLIC "${PROJECT_SOURCE_DIR}/include")
target_compile_features(splay_set PUBLIC cxx_std_20)

enable_project_warnings(splay_set)
enable_sanitizers(splay_set)

add_executable(splay_set_cli src/main.cpp)
target_link_libraries(splay_set_cli PRIVATE splay_set)

enable_project_warnings(splay_set_cli)
enable_sanitizers(splay_set_cli)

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
        splay_set_tests
        tests/test_splay_set.cpp
        tests/test_reference_model.cpp
    )
    target_link_libraries(splay_set_tests PRIVATE splay_set Catch2::Catch2WithMain)

    enable_project_warnings(splay_set_tests)
    enable_sanitizers(splay_set_tests)

    include(Catch)
    catch_discover_tests(
        splay_set_tests
    )

    add_executable(
        splay_set_cli_tests
        tests/test_main_cli.cpp
    )
    target_link_libraries(splay_set_cli_tests PRIVATE Catch2::Catch2WithMain)
    target_compile_definitions(
        splay_set_cli_tests
        PRIVATE SPLAY_SET_CLI_FILENAME="splay_set_cli${CMAKE_EXECUTABLE_SUFFIX}"
    )
    add_dependencies(splay_set_cli_tests splay_set_cli)

    enable_project_warnings(splay_set_cli_tests)
    enable_sanitizers(splay_set_cli_tests)

    catch_discover_tests(
        splay_set_cli_tests
    )

    if (SPLAY_SET_BUILD_PERFORMANCE_TESTS)
        add_executable(
            splay_set_performance_tests
            tests/test_performance.cpp
        )
        target_link_libraries(splay_set_performance_tests PRIVATE splay_set Catch2::Catch2WithMain)

        enable_project_warnings(splay_set_performance_tests)
        enable_sanitizers(splay_set_performance_tests)

        catch_discover_tests(
            splay_set_performance_tests
            PROPERTIES
                LABELS performance
                TIMEOUT "${SPLAY_SET_API_PERFORMANCE_TIMEOUT}"
        )

        add_executable(
            splay_set_cli_performance_tests
            tests/test_main_cli_performance.cpp
        )
        target_link_libraries(splay_set_cli_performance_tests PRIVATE Catch2::Catch2WithMain)
        target_compile_definitions(
            splay_set_cli_performance_tests
            PRIVATE SPLAY_SET_CLI_FILENAME="splay_set_cli${CMAKE_EXECUTABLE_SUFFIX}"
        )
        add_dependencies(splay_set_cli_performance_tests splay_set_cli)

        enable_project_warnings(splay_set_cli_performance_tests)
        enable_sanitizers(splay_set_cli_performance_tests)

        catch_discover_tests(
            splay_set_cli_performance_tests
            PROPERTIES
                LABELS performance
                TIMEOUT "${SPLAY_SET_CLI_PERFORMANCE_TIMEOUT}"
        )
    endif()

    add_custom_target(
        check
        COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -LE performance
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        USES_TERMINAL
    )

    if (SPLAY_SET_BUILD_PERFORMANCE_TESTS)
        add_custom_target(
            perf
            COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -L performance
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            USES_TERMINAL
        )
    endif()
endif()

find_program(VALGRIND_EXECUTABLE valgrind)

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
                "Valgrind not found. Install valgrind or build with -DSPLAY_SET_ENABLE_SANITIZERS=ON."
        USES_TERMINAL
    )
endif()
