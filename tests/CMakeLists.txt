# Tests need no framework: one executable per area, a return code, helpers in check.h.
function(sillage_add_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

sillage_add_test(test_version core/test_version.cpp sillage::core)
# The expected version is read from VERSION by CMake: the test fails if the two ever differ.
target_compile_definitions(test_version PRIVATE SILLAGE_EXPECTED_VERSION="${SILLAGE_VERSION_LINE}")

sillage_add_test(test_datetime core/test_datetime.cpp sillage::core)
sillage_add_test(test_dataset core/test_dataset.cpp sillage::core)
sillage_add_test(test_text core/test_text.cpp sillage::core)
sillage_add_test(test_context_rules core/test_context_rules.cpp sillage::core)
sillage_add_test(test_json_dataset providers/test_json_dataset.cpp sillage::json_dataset)
sillage_add_test(test_analysis core/test_analysis.cpp sillage::core)
sillage_add_test(test_profile core/test_profile.cpp sillage::core sillage::exiftool)

# The public interface: typed and JSON forms agree, the C header is valid C, and the three ways
# of calling the engine (C++, C, command line) give identical answers.
sillage_add_test(test_engine api/test_engine.cpp sillage::api nlohmann_json_vendored)

add_executable(test_c_abi api/test_c_abi.c)
target_link_libraries(test_c_abi PRIVATE sillage_c)
add_test(NAME test_c_abi COMMAND test_c_abi)

sillage_add_test(test_three_ways api/test_three_ways.cpp sillage::api sillage_c)
target_compile_definitions(test_three_ways PRIVATE SILLAGE_CLI_PATH="$<TARGET_FILE:sillage-cli>")
add_dependencies(test_three_ways sillage-cli)

# On Windows the shared library is found next to nothing by default: put its folder on the path.
if(WIN32)
    foreach(t test_c_abi test_three_ways)
        set_property(TEST ${t} PROPERTY ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:sillage_c>")
    endforeach()
endif()

# Non-regression against the Photo page of morfAnalytics, on a synthetic dataset (no real data).
# golden.json is made by tools/oracle/run-oracle.js; this test only reads it.
sillage_add_test(test_characterization characterization/test_characterization.cpp sillage::json_dataset nlohmann_json_vendored)
target_compile_definitions(test_characterization PRIVATE SILLAGE_CHARACTERIZATION_DIR="${CMAKE_CURRENT_SOURCE_DIR}/characterization")

# Sidecar readers on invented files (XMP, Lightcraft, DxO), matching, merging, three states.
sillage_add_test(test_sidecars providers/test_sidecars.cpp sillage::sidecars)

# ExifTool provider on invented answers (arguments, protocol guards, reading, embedded XMP, three states).
sillage_add_test(test_exiftool providers/test_exiftool.cpp sillage::exiftool)

# The ExifTool session against a real ExifTool (skipped when it is not installed).
sillage_add_test(test_exiftool_session providers/test_exiftool_session.cpp sillage::exiftool)

# The session against a stand-in script that speaks the -stay_open protocol (POSIX only: it needs /bin/sh).
if(NOT WIN32)
    sillage_add_test(test_exiftool_fake providers/test_exiftool_fake.cpp sillage::exiftool)
endif()

# The catalog database (morfPhoto schema 8): migrations, refusals, and the dataset read from a base.
sillage_add_test(test_sqlite providers/test_sqlite.cpp sillage::sqlite)
sillage_add_test(test_crop providers/test_crop.cpp sillage::sqlite)

# digiKam's own base as a source of the library: reading it, and the fingerprint.
sillage_add_test(test_digikam providers/test_digikam.cpp sillage::sqlite sillage::index)

# darktable's library and a Lightroom Classic catalog as sources of the library.
sillage_add_test(test_darktable_lightroom providers/test_darktable_lightroom.cpp sillage::sqlite sillage::index)

# Walking the watched folders: images, sidecar files, interruption, allowed roots, reachability.
sillage_add_test(test_scanner providers/test_scanner.cpp sillage::fs)

# Comparing versions and choosing the release to announce (no network).
sillage_add_test(test_updates providers/test_updates.cpp sillage::updates)

# The folder context file (`.morfphoto.json`).
sillage_add_test(test_context providers/test_context.cpp sillage::context)

# An indexing pass end to end (needs ExifTool; skipped without it).
sillage_add_test(test_indexer index/test_indexer.cpp sillage::index)

# The command line end to end: index a folder into a catalog, then analyse straight from it.
sillage_add_test(test_cli_index index/test_cli_index.cpp sillage::exiftool sillage::sqlite nlohmann_json_vendored)
target_compile_definitions(test_cli_index PRIVATE SILLAGE_CLI_PATH="$<TARGET_FILE:sillage-cli>")
add_dependencies(test_cli_index sillage-cli)
