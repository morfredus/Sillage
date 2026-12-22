# The examples of docs/en/QUICKSTART.md. Built and run with the tests, so none of them can stop working unnoticed.
set(data "${CMAKE_CURRENT_SOURCE_DIR}/data")

function(sillage_add_example name source)
    add_executable(example_${name} ${source})
    target_link_libraries(example_${name} PRIVATE ${ARGN})
    set_target_properties(example_${name} PROPERTIES OUTPUT_NAME ${name})
endfunction()

sillage_add_example(01_hello 01_hello.cpp sillage::api)
sillage_add_example(02_from_your_data 02_from_your_data.cpp sillage::api)
sillage_add_example(03_filters_and_tables 03_filters_and_tables.cpp sillage::api)
sillage_add_example(04_profile 04_profile.cpp sillage::api)
sillage_add_example(05_json 05_json.cpp sillage::api)
sillage_add_example(06_contexts 06_contexts.cpp sillage::api)
sillage_add_example(07_read_catalog 07_read_catalog.cpp sillage::api sillage::sqlite)
sillage_add_example(08_index_folder 08_index_folder.cpp sillage::index)
sillage_add_example(09_c_api 09_c_api.c sillage_c)
set_target_properties(example_09_c_api PROPERTIES LINKER_LANGUAGE CXX)

foreach(name 01_hello 02_from_your_data 03_filters_and_tables 04_profile 05_json 06_contexts)
    add_test(NAME example_${name} COMMAND example_${name} "${data}/photos.json")
endforeach()

# 08 indexes the pictures of the help into a catalog, 07 reads it. Both are skipped without ExifTool.
set(catalog "${CMAKE_CURRENT_BINARY_DIR}/example-catalog.db")
add_test(NAME example_08_index_folder COMMAND example_08_index_folder "${catalog}" "${PROJECT_SOURCE_DIR}/app/help/img/en")
add_test(NAME example_07_read_catalog COMMAND example_07_read_catalog "${catalog}")
set_tests_properties(example_08_index_folder example_07_read_catalog PROPERTIES SKIP_RETURN_CODE 77)
set_tests_properties(example_08_index_folder PROPERTIES FIXTURES_SETUP example_catalog)
set_tests_properties(example_07_read_catalog PROPERTIES FIXTURES_REQUIRED example_catalog)

add_test(NAME example_09_c_api COMMAND example_09_c_api)
add_test(NAME example_cli_requests COMMAND ${CMAKE_COMMAND} -DCLI=$<TARGET_FILE:sillage-cli> -DDATA=${data}
         -P "${CMAKE_CURRENT_SOURCE_DIR}/run_requests.cmake")

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(NAME example_10_python COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/10_python.py"
             $<TARGET_FILE:sillage_c> "${data}/photos.json")
endif()

# The host project, configured and built from nothing as a stranger would (from these sources, no download).
add_test(NAME example_host COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test "${CMAKE_CURRENT_SOURCE_DIR}/host" "${CMAKE_CURRENT_BINARY_DIR}/host-build"
         --build-generator "${CMAKE_GENERATOR}"
         --build-options "-DSILLAGE_DIR=${PROJECT_SOURCE_DIR}" "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
                         "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}" "-DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}"
         --test-command my_host)

if(WIN32)
    set_property(TEST example_09_c_api PROPERTY ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:sillage_c>")
endif()
