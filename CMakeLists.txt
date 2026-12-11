# sillage: photographic practice analysis (C++17 engine without Qt, and the application).
# The engine builds and is tested without Qt installed; only the application (SILLAGE_BUILD_APP) needs Qt.
cmake_minimum_required(VERSION 3.22)

# The version comes from the VERSION file (single source of truth); CMake keeps only the X.Y.Z
# part, a pre-release suffix stays in the file.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" SILLAGE_VERSION_LINE LIMIT_COUNT 1)
string(REGEX MATCH "^[0-9]+\\.[0-9]+\\.[0-9]+" SILLAGE_VERSION_NUMERIC "${SILLAGE_VERSION_LINE}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")

project(sillage VERSION ${SILLAGE_VERSION_NUMERIC} LANGUAGES CXX C)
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
endif()

if(SILLAGE_BUILD_APP)
    add_subdirectory(app)
endif()
