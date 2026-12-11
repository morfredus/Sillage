# Provider: reads the sidecars photographers' software leaves next to the images (XMP, DxO, ...)
# and merges them field by field. Standard C++ only: no Qt, no JSON, no file access (the caller
# hands over the bytes), so it builds and tests anywhere.
add_library(sillage_sidecars STATIC src/xmp.cpp src/dop.cpp src/rawtherapee.cpp src/reads.cpp src/library.cpp)
add_library(sillage::sidecars ALIAS sillage_sidecars)
target_include_directories(sillage_sidecars PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(sillage_sidecars PUBLIC sillage::core)
