# The command line: a client of the engine like any other (only the public API and the JSON parser).
add_executable(sillage-cli main.cpp)
target_link_libraries(sillage-cli PRIVATE sillage::api sillage::index nlohmann_json_vendored)

include(GNUInstallDirs)
install(TARGETS sillage-cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
