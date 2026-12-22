# sillage: photographic practice analysis (C++17 engine without Qt, and the application).
# The engine builds and is tested without Qt installed; only the application (SILLAGE_BUILD_APP) needs Qt.
cmake_minimum_required(VERSION 3.22)

# The version comes from the VERSION file (single source of truth); CMake keeps only the X.Y.Z
# part, a pre-release suffix stays in the file.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" SILLAGE_VERSION_LINE LIMIT_COUNT 1)
string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" SILLAGE_VERSION_NUMERIC "${SILLAGE_VERSION_LINE}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")

project(sillage VERSION ${SILLAGE_VERSION_NUMERIC} LANGUAGES CXX C)

# The build number: the short hash of the commit, read when CMake configures. A tarball without .git says "unknown";
# -DSILLAGE_BUILD=... sets it by hand.
if(NOT DEFINED SILLAGE_BUILD)
    find_package(Git QUIET)
    set(SILLAGE_BUILD "unknown")
    if(GIT_FOUND AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.git")
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}" rev-parse --short=8 HEAD
                        OUTPUT_VARIABLE SILLAGE_GIT_HASH OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE SILLAGE_GIT_RESULT)
        if(SILLAGE_GIT_RESULT EQUAL 0 AND SILLAGE_GIT_HASH)
            set(SILLAGE_BUILD "${SILLAGE_GIT_HASH}")
        endif()
    endif()
endif()
# The Windows resource compiler is only needed to give the executable its icon.
if(WIN32)
    enable_language(RC)
endif()

option(SILLAGE_BUILD_TESTS "Build the tests" ON)
option(SILLAGE_BUILD_APP "Build the Qt application (needs Qt 6 Widgets)" OFF)
option(SILLAGE_WERROR "Treat compiler warnings as errors (CI)" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# The static libraries end up inside the shared C interface, so they are built position independent.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wshadow -Wpedantic)
    if(SILLAGE_WERROR)
        add_compile_options(-Werror)
    endif()
endif()

add_subdirectory(third_party)
add_subdirectory(core)
add_subdirectory(providers/json-dataset)
add_subdirectory(providers/sidecars)
add_subdirectory(providers/exiftool)
add_subdirectory(providers/sqlite)
add_subdirectory(providers/fs)
add_subdirectory(providers/context)
add_subdirectory(providers/updates)
add_subdirectory(index)
add_subdirectory(api)
add_subdirectory(cli)

if(SILLAGE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    add_subdirectory(examples)
endif()

if(SILLAGE_BUILD_APP)
    add_subdirectory(app)
endif()
