cmake_minimum_required(VERSION 3.20)

project(base64-tools VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(CheckCXXSourceCompiles)
include(CMakePushCheckState)

option(BASE64_TOOLS_STATIC
    "Link the CLI tools as fully static executables" ON)
option(BASE64_TOOLS_STATIC_RUNTIME
    "Link the CLI tools against static libgcc/libstdc++ only" OFF)

if (BASE64_TOOLS_STATIC AND BASE64_TOOLS_STATIC_RUNTIME)
    message(FATAL_ERROR
        "BASE64_TOOLS_STATIC and BASE64_TOOLS_STATIC_RUNTIME are mutually "
        "exclusive. Enable at most one of them.")
endif()

if (BASE64_TOOLS_STATIC)
    set(Boost_USE_STATIC_LIBS ON)
endif()

find_package(Boost CONFIG REQUIRED COMPONENTS program_options)

function(base64_tools_check_static_target target out_missing)
    if (NOT TARGET ${target})
        set(${out_missing}
            "${${out_missing}}  - missing CMake target: ${target}\n"
            PARENT_SCOPE)
        return()
    endif()

    get_target_property(configs ${target} IMPORTED_CONFIGURATIONS)
    set(found FALSE)
    set(checked "")

    if (configs)
        foreach (config ${configs})
            string(TOUPPER "${config}" CONFIG)
            get_target_property(location ${target} IMPORTED_LOCATION_${CONFIG})
            if (location)
                list(APPEND checked "${location}")
                if (EXISTS "${location}")
                    set(found TRUE)
                endif()
            endif()
        endforeach()
    endif()

    get_target_property(location ${target} IMPORTED_LOCATION)
    if (location)
        list(APPEND checked "${location}")
        if (EXISTS "${location}")
            set(found TRUE)
        endif()
    endif()

    if (NOT found)
        set(${out_missing}
            "${${out_missing}}  - ${target} is not available as a static library (checked: ${checked})\n"
            PARENT_SCOPE)
    endif()
endfunction()

set(BASE64_TOOLS_STATIC_CHECK_SOURCE
    "#include <boost/program_options.hpp>\n"
    "int main() {\n"
    "    boost::program_options::options_description options;\n"
    "    options.add_options()(\"help\", \"show help\");\n"
    "    return 0;\n"
    "}\n")

if (BASE64_TOOLS_STATIC)
    set(static_missing "")
    foreach (target Boost::program_options Boost::container)
        if (TARGET ${target})
            base64_tools_check_static_target("${target}" static_missing)
        endif()
    endforeach()

    if (static_missing)
        message(FATAL_ERROR
            "Static linking is enabled by default (BASE64_TOOLS_STATIC=ON), "
            "but the static Boost libraries are not installed:\n"
            "${static_missing}"
            "\n"
            "Install the static libraries, or configure a dynamic build with "
            "-DBASE64_TOOLS_STATIC=OFF.\n"
            "On Fedora: sudo dnf install boost-static glibc-static "
            "libstdc++-static")
    endif()

    unset(BASE64_TOOLS_HAVE_FULL_STATIC CACHE)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_LINK_OPTIONS "-static" "-pthread")
    set(CMAKE_REQUIRED_LIBRARIES Boost::program_options)
    check_cxx_source_compiles(
        "${BASE64_TOOLS_STATIC_CHECK_SOURCE}"
        BASE64_TOOLS_HAVE_FULL_STATIC)
    cmake_pop_check_state()

    if (NOT BASE64_TOOLS_HAVE_FULL_STATIC)
        message(FATAL_ERROR
            "A fully static link test failed. Static linking needs static "
            "Boost.Program_options, libstdc++, libgcc, and libc (including "
            "pthread support).\n"
            "Install the missing static libraries, or configure a dynamic "
            "build with -DBASE64_TOOLS_STATIC=OFF.\n"
            "On Fedora: sudo dnf install boost-static glibc-static "
            "libstdc++-static")
    endif()
elseif (BASE64_TOOLS_STATIC_RUNTIME)
    unset(BASE64_TOOLS_HAVE_STATIC_RUNTIME CACHE)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_LINK_OPTIONS "-static-libgcc" "-static-libstdc++")
    set(CMAKE_REQUIRED_LIBRARIES Boost::program_options)
    check_cxx_source_compiles(
        "${BASE64_TOOLS_STATIC_CHECK_SOURCE}"
        BASE64_TOOLS_HAVE_STATIC_RUNTIME)
    cmake_pop_check_state()

    if (NOT BASE64_TOOLS_HAVE_STATIC_RUNTIME)
        message(FATAL_ERROR
            "A static runtime link test failed. "
            "BASE64_TOOLS_STATIC_RUNTIME needs static libstdc++ and libgcc.\n"
            "Install the missing static libraries, or use "
            "-DBASE64_TOOLS_STATIC_RUNTIME=OFF.")
    endif()
endif()

function(base64_tools_apply_linkage target)
    if (BASE64_TOOLS_STATIC)
        target_link_options(${target} PRIVATE -static -pthread)
    elseif (BASE64_TOOLS_STATIC_RUNTIME)
        target_link_options(${target} PRIVATE -static-libgcc -static-libstdc++)
    endif()
endfunction()

if (BASE64_TOOLS_STATIC)
    message(STATUS "base64-Tools: linking tools fully statically")
elseif (BASE64_TOOLS_STATIC_RUNTIME)
    message(STATUS "base64-Tools: linking tools with static libgcc/libstdc++")
else()
    message(STATUS "base64-Tools: linking tools dynamically")
endif()

add_library(base64_tools_core STATIC
    src/core/base64.cpp
    src/core/batch.cpp
    src/core/file_io.cpp
    src/core/hex.cpp
    src/core/hexdump.cpp
    src/core/output.cpp
)

target_include_directories(base64_tools_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(base64_tools_core PUBLIC Boost::headers)

if (MSVC)
    target_compile_options(base64_tools_core PRIVATE /W4)
else()
    target_compile_options(base64_tools_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(base64ToBin
    src/tools/base64ToBin/main.cpp
)

target_link_libraries(base64ToBin PRIVATE
    base64_tools_core
    Boost::program_options
)

target_compile_definitions(base64ToBin PRIVATE
    BASE64_TOOLS_VERSION="${PROJECT_VERSION}"
)

if (MSVC)
    target_compile_options(base64ToBin PRIVATE /W4)
else()
    target_compile_options(base64ToBin PRIVATE -Wall -Wextra -Wpedantic)
endif()

base64_tools_apply_linkage(base64ToBin)

option(BASE64_TOOLS_BUILD_TESTS "Build the test suite" ON)

if (BASE64_TOOLS_BUILD_TESTS)
    enable_testing()

    add_executable(base64_tools_tests
        tests/unit/test_main.cpp
        tests/unit/test_base64.cpp
        tests/unit/test_batch.cpp
        tests/unit/test_file_io.cpp
        tests/unit/test_hexdump.cpp
        tests/unit/test_output.cpp
    )

    target_link_libraries(base64_tools_tests PRIVATE base64_tools_core)

    if (MSVC)
        target_compile_options(base64_tools_tests PRIVATE /W4)
    else()
        target_compile_options(base64_tools_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME base64_tools_unit COMMAND base64_tools_tests)

    add_test(
        NAME base64ToBin_cli
        COMMAND ${CMAKE_COMMAND}
            -DCLI_BIN=$<TARGET_FILE:base64ToBin>
            -DWORK=${CMAKE_CURRENT_BINARY_DIR}/base64ToBin_cli_work
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli/cli_tests.cmake
    )
endif()

include(GNUInstallDirs)
install(TARGETS base64ToBin RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
