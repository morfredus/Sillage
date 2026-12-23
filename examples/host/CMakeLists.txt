# A program of your own that embeds the engine. Copy this folder anywhere and build it:
#   cmake -S . -B build && cmake --build build
# By default the sources are downloaded; -DSILLAGE_DIR=/path/to/sillage uses a copy you already have.
cmake_minimum_required(VERSION 3.22)
project(my_host LANGUAGES CXX C)

set(SILLAGE_BUILD_TESTS OFF CACHE BOOL "")   # only the engine, not its tests (and no Qt: the app is off by default)
if(SILLAGE_DIR)
    add_subdirectory("${SILLAGE_DIR}" sillage EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(sillage GIT_REPOSITORY https://github.com/morfredus/Sillage.git GIT_TAG v0.22.0-beta.1)
    FetchContent_MakeAvailable(sillage)
endif()

add_executable(my_host main.cpp)
target_compile_features(my_host PRIVATE cxx_std_17)
# sillage::api is enough for analyses. Add sillage::sqlite to read catalogs, sillage::index to index folders.
target_link_libraries(my_host PRIVATE sillage::api)
