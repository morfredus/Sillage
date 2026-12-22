# The charts are drawn into an image without any window, and the panels run on the platform plugin that needs no
# screen.
set(SILLAGE_OFFSCREEN "QT_QPA_PLATFORM=offscreen")

sillage_add_test(test_barchart test_barchart.cpp sillage_charts)
sillage_add_test(test_heatmap test_heatmap.cpp sillage_charts)
sillage_add_test(test_labels test_labels.cpp sillage_labels)
sillage_add_test(test_csv test_csv.cpp sillage_csv)
sillage_add_test(test_report test_report.cpp sillage_report)
sillage_add_test(test_filterpanel test_filterpanel.cpp sillage_filter sillage_labels)
sillage_add_test(test_indexjob test_indexjob.cpp sillage_indexjob sillage::exiftool sillage::sqlite)

# Settings, file manager entry, new-version check, single instance: no window, a core application is enough.
sillage_add_test(test_location test_location.cpp sillage_location)
sillage_add_test(test_shell test_shell.cpp sillage_shell)
sillage_add_test(test_update test_update.cpp sillage_update sillage_languages)
sillage_add_test(test_single test_single.cpp sillage_single)
# The real windows, offscreen.
sillage_add_test(test_folders test_folders.cpp sillage_window)
sillage_add_test(test_languages test_languages.cpp sillage_languages)
sillage_add_test(test_theme test_theme.cpp sillage_theme)
sillage_add_test(test_fonts test_fonts.cpp sillage_theme)
sillage_add_test(test_indexstrip test_indexstrip.cpp sillage_window sillage::exiftool)
sillage_add_test(test_folderpicker test_folderpicker.cpp sillage_window)
sillage_add_test(test_mainwindow test_mainwindow.cpp sillage_window)
sillage_add_test(test_help test_help.cpp sillage_window)
sillage_add_test(test_preferences test_preferences.cpp sillage_window)
sillage_add_test(test_profileview test_profileview.cpp sillage_window)
sillage_add_test(test_contextrules test_contextrules.cpp sillage_window)
sillage_add_test(test_pathtext test_pathtext.cpp sillage_window)
sillage_add_test(test_exporttables test_exporttables.cpp sillage_window)
sillage_add_test(test_filesview test_filesview.cpp sillage_window)
target_compile_definitions(test_help PRIVATE SILLAGE_APP_DIR="${CMAKE_SOURCE_DIR}/app")
# One screenshot as a resource, as in the program, for the test that clicks on it.
qt_add_resources(test_help help PREFIX /help BASE "${CMAKE_SOURCE_DIR}/app/help"
                 FILES "${CMAKE_SOURCE_DIR}/app/help/img/en/counts.png")
foreach(t test_csv test_report test_languages test_theme test_fonts test_barchart test_heatmap test_labels test_filterpanel test_indexjob test_location test_shell test_update test_single
          test_folders test_indexstrip test_folderpicker test_mainwindow test_help test_preferences test_profileview test_contextrules test_pathtext test_exporttables test_filesview)
    target_include_directories(${t} PRIVATE ${CMAKE_SOURCE_DIR}/tests)
    set_tests_properties(${t} PROPERTIES ENVIRONMENT "${SILLAGE_OFFSCREEN}")
endforeach()
