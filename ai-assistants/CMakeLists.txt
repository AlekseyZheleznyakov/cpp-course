cmake_minimum_required(VERSION 3.20)

project(ai_assistants LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ASSISTANTS_ENABLE_WERROR "Treat warnings as errors" OFF)
option(ASSISTANTS_ENABLE_EXTRA_WARNINGS "Enable extra compiler warnings" ON)
option(ASSISTANTS_ENABLE_SANITIZERS "Enable sanitizers for Linux/WSL builds" OFF)
option(ASSISTANTS_ENABLE_CLANG_TIDY "Run clang-tidy during compilation when available" OFF)
option(ASSISTANTS_REQUIRE_VALGRIND "Fail configuration when valgrind is required but not found" OFF)
set(
    ASSISTANTS_SANITIZER_KIND
    "address,undefined"
    CACHE STRING
    "Sanitizer set to use when ASSISTANTS_ENABLE_SANITIZERS is ON"
)
set_property(
    CACHE ASSISTANTS_SANITIZER_KIND
    PROPERTY STRINGS "address" "undefined" "address,undefined"
)

if (ASSISTANTS_ENABLE_CLANG_TIDY)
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
        if (ASSISTANTS_ENABLE_WERROR)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if (ASSISTANTS_ENABLE_EXTRA_WARNINGS)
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
        if (ASSISTANTS_ENABLE_WERROR)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

function(enable_sanitizers target_name)
    if (NOT ASSISTANTS_ENABLE_SANITIZERS)
        return()
    endif()

    if (CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        set(_supported_sanitizers "address" "undefined" "address,undefined")
        list(FIND _supported_sanitizers "${ASSISTANTS_SANITIZER_KIND}" _sanitizer_index)
        if (_sanitizer_index EQUAL -1)
            message(
                FATAL_ERROR
                "Unsupported ASSISTANTS_SANITIZER_KIND='${ASSISTANTS_SANITIZER_KIND}'. "
                "Use one of: address, undefined, address,undefined."
            )
        endif()

        target_compile_options(
            ${target_name}
            PRIVATE
                -O1
                -g
                -fsanitize=${ASSISTANTS_SANITIZER_KIND}
                -fno-omit-frame-pointer
                -fno-sanitize-recover=all
        )
        target_link_options(
            ${target_name}
            PRIVATE
                -fsanitize=${ASSISTANTS_SANITIZER_KIND}
        )
    else()
        message(
            WARNING
            "Sanitizers are configured only for GCC/Clang on Linux. "
            "Use WSL or Linux for sanitizer builds."
        )
endif()
endfunction()

function(enable_static_mingw_runtime target_name)
    if (MINGW)
        target_link_options(${target_name} PRIVATE -static-libgcc -static-libstdc++)
    endif()
endfunction()

add_library(ai_assistants src/assistants.cpp)
target_include_directories(ai_assistants PUBLIC "${PROJECT_SOURCE_DIR}/include")
target_compile_features(ai_assistants PUBLIC cxx_std_20)

enable_project_warnings(ai_assistants)
enable_sanitizers(ai_assistants)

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

    add_executable(ai_assistants_tests test/test_assistants.cpp)
    target_link_libraries(ai_assistants_tests PRIVATE ai_assistants Catch2::Catch2WithMain)

    enable_project_warnings(ai_assistants_tests)
    enable_sanitizers(ai_assistants_tests)
    enable_static_mingw_runtime(ai_assistants_tests)

    include(Catch)
    catch_discover_tests(
        ai_assistants_tests
        DISCOVERY_MODE PRE_TEST
    )

    add_custom_target(
        check
        COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        USES_TERMINAL
    )
endif()

find_program(VALGRIND_EXECUTABLE valgrind)

if (BUILD_TESTING AND ASSISTANTS_REQUIRE_VALGRIND AND NOT VALGRIND_EXECUTABLE)
    message(FATAL_ERROR "Valgrind is required, but it was not found.")
endif()

if (BUILD_TESTING AND VALGRIND_EXECUTABLE)
    set(MEMORYCHECK_COMMAND "${VALGRIND_EXECUTABLE}")
    set(MEMORYCHECK_COMMAND_OPTIONS
        "--leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1"
    )

    add_custom_target(
        memcheck
        COMMAND "${CMAKE_CTEST_COMMAND}" --output-on-failure -T memcheck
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
