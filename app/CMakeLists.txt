# The application: a Qt 6 Widgets client of the engine. It shows and asks, it never calculates. The only place
# that may include Qt (the CI guard checks every other folder).
find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets Network LinguistTools)
set(CMAKE_AUTOMOC ON)

# The charts are plain QPainter code with no window of their own, so a test can draw them into an image.
add_library(sillage_charts STATIC src/BarChart.cpp src/HeatMap.cpp)
target_include_directories(sillage_charts PUBLIC src)
target_link_libraries(sillage_charts PUBLIC Qt6::Widgets)

# The words a person reads: the engine's neutral keys turned into text. No window, so it is tested on its own.
add_library(sillage_labels STATIC src/Labels.cpp)
target_include_directories(sillage_labels PUBLIC src)
target_link_libraries(sillage_labels PUBLIC Qt6::Core sillage::core)

# The filter panel turns what a person checks into an engine Filter: a library of its own so a test can drive it.
add_library(sillage_filter STATIC src/FilterPanel.cpp)
target_include_directories(sillage_filter PUBLIC src)
target_link_libraries(sillage_filter PUBLIC Qt6::Widgets sillage::api PRIVATE sillage_labels)

# One indexing pass for the application: no window, so a test can drive it. The thread that runs it belongs to the dialog.
add_library(sillage_indexjob STATIC src/IndexJob.cpp)
target_include_directories(sillage_indexjob PUBLIC src)
target_link_libraries(sillage_indexjob PUBLIC Qt6::Core PRIVATE sillage::index sillage::sqlite)

# The languages the program offers: the translation files are found in the program's resources.
add_library(sillage_languages STATIC src/Languages.cpp)
target_include_directories(sillage_languages PUBLIC src)
target_link_libraries(sillage_languages PUBLIC Qt6::Core)

# Follow the system, or force the light or the dark look.
add_library(sillage_theme STATIC src/Theme.cpp src/Fonts.cpp)
target_include_directories(sillage_theme PUBLIC src)
target_link_libraries(sillage_theme PUBLIC Qt6::Widgets)

# Where the catalogs live and which were opened lately.
add_library(sillage_location STATIC src/CatalogLocation.cpp)
target_include_directories(sillage_location PUBLIC src)
target_link_libraries(sillage_location PUBLIC Qt6::Core)

# The entry "Add to sillage" in the file manager's menu: registry or desktop files, no window.
add_library(sillage_shell STATIC src/ShellIntegration.cpp)
target_include_directories(sillage_shell PUBLIC src)
target_link_libraries(sillage_shell PUBLIC Qt6::Core)

# One launch hands its request to the window already open (a local socket).
add_library(sillage_single STATIC src/SingleInstance.cpp)
target_include_directories(sillage_single PUBLIC src)
target_link_libraries(sillage_single PUBLIC Qt6::Network)

# The new-version check: the request here, the choice of the release in the engine.
add_library(sillage_update STATIC src/UpdateChecker.cpp)
target_include_directories(sillage_update PUBLIC src)
target_link_libraries(sillage_update PUBLIC Qt6::Widgets Qt6::Network sillage::updates PRIVATE sillage_languages)

# The table a person takes away as a CSV file, in the international or the French format.
add_library(sillage_csv STATIC src/CsvTable.cpp)
target_include_directories(sillage_csv PUBLIC src)
target_link_libraries(sillage_csv PUBLIC Qt6::Core)

# The profile as an A4 PDF: a page of text and charts, drawn without any window.
add_library(sillage_report STATIC src/ProfileReport.cpp)
target_include_directories(sillage_report PUBLIC src)
target_link_libraries(sillage_report PUBLIC Qt6::Gui sillage_charts)

# Every window and the main window itself, as a library: a test builds the real window without starting the program.
add_library(sillage_window STATIC
    src/MainWindow.cpp
    src/CountsView.cpp
    src/MatrixView.cpp
    src/QualityView.cpp
    src/GearView.cpp
    src/AfView.cpp
    src/ProfileView.cpp
    src/FilesView.cpp
    src/ComparisonView.cpp
    src/IndexDialog.cpp
    src/IndexStrip.cpp
    src/FolderPicker.cpp
    src/FoldersDialog.cpp
    src/PreferencesDialog.cpp
    src/ContextRulesEditor.cpp
    src/AboutDialog.cpp
    src/HelpWindow.cpp
    src/HelpShots.cpp
    src/LibraryBases.cpp
)
target_include_directories(sillage_window PUBLIC src)
target_link_libraries(sillage_window PUBLIC Qt6::Widgets sillage_report sillage_csv sillage_charts sillage_labels sillage_filter sillage_indexjob sillage_languages sillage_theme
    sillage_location sillage_shell sillage_update sillage::api sillage::sqlite sillage::exiftool)

qt_add_executable(sillage-app WIN32 src/main.cpp)
# The icon: PNG files embedded for the window (every platform) and a resource script for the Windows executable.
qt_add_resources(sillage-app icons PREFIX /icons BASE resources/icons FILES
    resources/icons/sillage-16.png resources/icons/sillage-24.png resources/icons/sillage-32.png
    resources/icons/sillage-48.png resources/icons/sillage-64.png resources/icons/sillage-128.png
    resources/icons/sillage-256.png)
# The help pages and their screenshots, one set per language.
file(GLOB SILLAGE_HELP_FILES CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/help/*.html"
     "${CMAKE_CURRENT_SOURCE_DIR}/help/img/*/*.png")
qt_add_resources(sillage-app help PREFIX /help BASE help FILES ${SILLAGE_HELP_FILES})
if(WIN32)
    target_sources(sillage-app PRIVATE resources/sillage.rc)
endif()
set_target_properties(sillage-app PROPERTIES OUTPUT_NAME sillage)
target_link_libraries(sillage-app PRIVATE sillage_window sillage_single)

# One translation file per language (i18n/sillage_<code>.ts), embedded in the program. Adding a language is adding
# a file here: the menu finds it by itself.
file(GLOB SILLAGE_TS_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/i18n/*.ts")
# The source language needs no file of its own (Qt would write an empty one next to the sources).
qt_add_translations(sillage-app TS_FILES ${SILLAGE_TS_FILES} RESOURCE_PREFIX /i18n NO_GENERATE_PLURALS_TS_FILE)

# Linux installation (the .deb and the AppImage both go through `cmake --install`): the program, its desktop entry,
# its AppStream description and its icons. The files are named after the reverse-DNS id, as Flathub and software
# centers expect. Windows packages are staged by scripts/windows/package-win.ps1 instead.
if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    set(SILLAGE_DESKTOP_ID fr.morfredus.sillage)
    install(TARGETS sillage-app RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    configure_file("${CMAKE_SOURCE_DIR}/packaging/linux/fr.morfredus.sillage.desktop.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/${SILLAGE_DESKTOP_ID}.desktop" @ONLY)
    configure_file("${CMAKE_SOURCE_DIR}/packaging/linux/fr.morfredus.sillage.metainfo.xml.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/${SILLAGE_DESKTOP_ID}.metainfo.xml" @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${SILLAGE_DESKTOP_ID}.desktop" DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${SILLAGE_DESKTOP_ID}.metainfo.xml" DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
    install(FILES "${CMAKE_SOURCE_DIR}/assets/sillage-icon.svg"
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps RENAME "${SILLAGE_DESKTOP_ID}.svg")
    foreach(size 16 24 32 48 64 128 256 512)
        install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/sillage-${size}.png"
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps RENAME "${SILLAGE_DESKTOP_ID}.png")
    endforeach()
endif()

if(SILLAGE_BUILD_TESTS)
    add_subdirectory(tests)
endif()
