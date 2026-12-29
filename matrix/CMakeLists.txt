cmake_minimum_required(VERSION 3.20)

project(matrix LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(MATRIX_ENABLE_WERROR "Treat warnings as errors" OFF)
option(MATRIX_ENABLE_EXTRA_WARNINGS "Enable extra compiler warnings" ON)
option(MATRIX_ENABLE_SANITIZERS "Enable sanitizers for Linux/WSL builds" OFF)
option(MATRIX_BUILD_PERFORMANCE_TESTS "Build performance-oriented tests" ON)
option(MATRIX_ENABLE_CLANG_TIDY "Run clang-tidy during compilation when available" OFF)
option(MATRIX_ENABLE_GLIBCXX_ASSERTIONS "Enable libstdc++ runtime assertions on GCC/Clang" ON)
option(MATRIX_REQUIRE_VALGRIND "Fail configuration when valgrind is required but not found" OFF)
set(
    MATRIX_SANITIZER_KIND
    "address,undefined"
    CACHE STRING
    "Sanitizer set to use when MATRIX_ENABLE_SANITIZERS is ON"
)
set(
    MATRIX_POWER_PERFORMANCE_TIMEOUT
    "3"
    CACHE STRING
    "Timeout in seconds for matrix power performance tests"
)
set_property(
    CACHE MATRIX_SANITIZER_KIND
    PROPERTY STRINGS "address" "undefined" "address,undefined"
)

if (MATRIX_ENABLE_CLANG_TIDY)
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
        if (MATRIX_ENABLE_WERROR)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if (MATRIX_ENABLE_EXTRA_WARNINGS)
            target_compile_options(
                ${target_name}
                PRIVATE
                    -Wconversion
                    -Wsign-conversion
                    -Wshadow
                    -Wold-style-cast
                    -Wnull-dereference
                    -Wformat=2
            )
        endif()
        if (MATRIX_ENABLE_WERROR)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

function(enable_runtime_checks target_name)
    if (MATRIX_ENABLE_GLIBCXX_ASSERTIONS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_definitions(${target_name} PRIVATE _GLIBCXX_ASSERTIONS)
    endif()
endfunction()

function(enable_sanitizers target_name)
    if (NOT MATRIX_ENABLE_SANITIZERS)
        return()
    endif()

    if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        set(_supported_sanitizers "address" "undefined" "address,undefined")
        list(FIND _supported_sanitizers "${MATRIX_SANITIZER_KIND}" _sanitizer_index)
        if (_sanitizer_index EQUAL -1)
            message(
                FATAL_ERROR
                "Unsupported MATRIX_SANITIZER_KIND='${MATRIX_SANITIZER_KIND}'. "
                "Use one of: address, undefined, address,undefined."
            )
        endif()

        target_compile_options(
            ${target_name}
            PRIVATE
                -O1
                -g
                -fsanitize=${MATRIX_SANITIZER_KIND}
                -fno-omit-frame-pointer
                -fno-sanitize-recover=all
        )
        target_link_options(
            ${target_name}
            PRIVATE
                -fsanitize=${MATRIX_SANITIZER_KIND}
        )
    else()
        message(
            WARNING
            "Sanitizers are configured only for GCC/Clang on Linux. "
            "Use WSL or Linux for sanitizer builds."
        )
    endif()
endfunction()

add_library(matrix src/Matrix.cpp)
target_include_directories(matrix PUBLIC "${PROJECT_SOURCE_DIR}/includes")
target_compile_features(matrix PUBLIC cxx_std_20)

enable_project_warnings(matrix)
enable_runtime_checks(matrix)
enable_sanitizers(matrix)

if (BUILD_TESTING)
    add_executable(matrix_tests test/test_matrix.cpp)
    target_link_libraries(matrix_tests PRIVATE matrix)

    enable_project_warnings(matrix_tests)
    enable_runtime_checks(matrix_tests)
    enable_sanitizers(matrix_tests)

    add_test(NAME matrix_tests COMMAND matrix_tests)

    if (MATRIX_BUILD_PERFORMANCE_TESTS)
        add_executable(matrix_performance_tests test/test_performance.cpp)
        target_link_libraries(matrix_performance_tests PRIVATE matrix)

        enable_project_warnings(matrix_performance_tests)
        enable_runtime_checks(matrix_performance_tests)
        enable_sanitizers(matrix_performance_tests)

        add_test(NAME matrix_power_performance_tests COMMAND matrix_performance_tests)
        set_tests_properties(
            matrix_power_performance_tests
            PROPERTIES
                LABELS performance
                TIMEOUT "${MATRIX_POWER_PERFORMANCE_TIMEOUT}"
        )
    endif()

    add_custom_target(
        check
        COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -LE performance
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        USES_TERMINAL
    )

    if (MATRIX_BUILD_PERFORMANCE_TESTS)
        add_custom_target(
            perf
            COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -L performance
            WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
            USES_TERMINAL
        )
    endif()
endif()

find_program(VALGRIND_EXECUTABLE valgrind)

if (BUILD_TESTING AND MATRIX_REQUIRE_VALGRIND AND NOT VALGRIND_EXECUTABLE)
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
