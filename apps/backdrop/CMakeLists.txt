cmake_minimum_required(VERSION 4.3)
project(backdrop C)

set(CMAKE_C_STANDARD 11)

list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")
set(ENV{PKG_CONFIG_PATH} "$ENV{HOME}/.local/lib64/pkgconfig:$ENV{HOME}/.local/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
set(CMAKE_BUILD_RPATH "$ENV{HOME}/.local/lib64;$ENV{HOME}/.local/lib")

find_package(PkgConfig REQUIRED)
pkg_check_modules(STRANDWL_CLIENT REQUIRED IMPORTED_TARGET libstrandwl-client)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
pkg_check_modules(GLIB REQUIRED IMPORTED_TARGET glib-2.0)

# Locate wayland-scanner
find_program(WAYLAND_SCANNER_EXECUTABLE NAMES wayland-scanner REQUIRED)

set(LAYER_SHELL_XML "${CMAKE_SOURCE_DIR}/protocols/wlr-layer-shell-unstable-v1.xml")
set(LAYER_SHELL_HEADER "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-unstable-v1-protocol.h")

add_custom_command(
        OUTPUT ${LAYER_SHELL_HEADER}
        COMMAND ${WAYLAND_SCANNER_EXECUTABLE} server-header ${LAYER_SHELL_XML} ${LAYER_SHELL_HEADER}
        DEPENDS ${LAYER_SHELL_XML}
        VERBATIM
)

set_source_files_properties(${LAYER_SHELL_HEADER} PROPERTIES GENERATED TRUE)

add_executable(backdrop main.c)
target_sources(backdrop PRIVATE ${LAYER_SHELL_HEADER})

# Let the compiler find the generated header
target_include_directories(backdrop PRIVATE ${CMAKE_CURRENT_BINARY_DIR})

target_link_libraries(backdrop PRIVATE PkgConfig::STRANDWL_CLIENT)
target_link_libraries(backdrop PRIVATE PkgConfig::CAIRO)
target_link_libraries(backdrop PRIVATE PkgConfig::GLIB)