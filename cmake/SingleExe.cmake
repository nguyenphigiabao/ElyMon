# ELYMON_SINGLE_EXE: the whole game in one file that needs nothing but Windows (docs/RELEASE_PACKAGING.md).
#   elymon_static_raylib()     defines the target `raylib` from the static MSYS2 libraries (no DLL)
#   elymon_bundle()            packs data/ and assets/ into one file, again whenever one of them changes
#   elymon_embed_assets(exe)   puts that file into the exe as the resource ELYMON_ASSETS

if(NOT MINGW)
    message(FATAL_ERROR "ELYMON_SINGLE_EXE needs the MinGW-w64 toolchain (MSYS2 UCRT64).")
endif()

function(elymon_static_raylib)
    find_library(ELYMON_RAYLIB_A NAMES libraylib.a REQUIRED)
    find_library(ELYMON_GLFW_A NAMES libglfw3.a REQUIRED)
    find_path(ELYMON_RAYLIB_INCLUDE NAMES raylib.h REQUIRED)
    add_library(elymon_glfw_imp STATIC ${CMAKE_CURRENT_SOURCE_DIR}/cmake/glfw_imp.c)
    add_library(raylib STATIC IMPORTED GLOBAL)
    set_target_properties(raylib PROPERTIES
        IMPORTED_LOCATION "${ELYMON_RAYLIB_A}"
        INTERFACE_INCLUDE_DIRECTORIES "${ELYMON_RAYLIB_INCLUDE}"
        INTERFACE_LINK_LIBRARIES "elymon_glfw_imp;${ELYMON_GLFW_A};gdi32;winmm;user32;shell32")
endfunction()

set(ELYMON_BUNDLE ${CMAKE_CURRENT_BINARY_DIR}/elymon_assets.bin)
set(ELYMON_BUNDLE_RC ${CMAKE_CURRENT_BINARY_DIR}/elymon_assets.rc)

# pack_assets has its own copy of GameFiles, the one that reads the disk.
function(elymon_bundle)
    file(GLOB_RECURSE packed CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/data/*.json ${CMAKE_CURRENT_SOURCE_DIR}/assets/*)
    add_executable(pack_assets tools/pack_assets.cpp src/core/GameFiles.cpp src/core/ProcessStats.cpp)
    target_include_directories(pack_assets PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    target_link_libraries(pack_assets PRIVATE raylib)
    target_link_options(pack_assets PRIVATE -static)
    set(list ${CMAKE_CURRENT_BINARY_DIR}/elymon_assets.list)  # changes when a file is added, renamed or removed
    file(CONFIGURE OUTPUT ${list} CONTENT "${packed}" @ONLY)
    add_custom_command(OUTPUT ${ELYMON_BUNDLE}
        COMMAND pack_assets ${CMAKE_CURRENT_SOURCE_DIR} ${ELYMON_BUNDLE}
        DEPENDS pack_assets ${list} ${packed}
        VERBATIM)
    add_custom_target(elymon_bundle DEPENDS ${ELYMON_BUNDLE})
    file(CONFIGURE OUTPUT ${ELYMON_BUNDLE_RC} CONTENT "ELYMON_ASSETS RCDATA \"${ELYMON_BUNDLE}\"\n" @ONLY)
endfunction()

function(elymon_embed_assets exe)
    target_sources(${exe} PRIVATE ${ELYMON_BUNDLE_RC})
    set_source_files_properties(${ELYMON_BUNDLE_RC} PROPERTIES OBJECT_DEPENDS ${ELYMON_BUNDLE})
    add_dependencies(${exe} elymon_bundle)
    target_link_options(${exe} PRIVATE -static)
endfunction()
