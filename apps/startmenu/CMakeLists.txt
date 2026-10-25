cmake_minimum_required(VERSION 4.3)
project(startmenu C)

set(CMAKE_C_STANDARD 11)

list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")
set(ENV{PKG_CONFIG_PATH} "$ENV{HOME}/.local/lib64/pkgconfig:$ENV{HOME}/.local/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
set(CMAKE_BUILD_RPATH "$ENV{HOME}/.local/lib64;$ENV{HOME}/.local/lib")


find_package(PkgConfig REQUIRED)

pkg_check_modules(STRANDWL_CLIENT REQUIRED IMPORTED_TARGET libstrandwl-client)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
pkg_check_modules(GLIB REQUIRED IMPORTED_TARGET glib-2.0)

add_executable(startmenu main.c)

target_link_libraries(startmenu PRIVATE PkgConfig::STRANDWL_CLIENT)
target_link_libraries(startmenu PRIVATE PkgConfig::CAIRO)
target_link_libraries(startmenu PRIVATE PkgConfig::GLIB)

target_include_directories(startmenu SYSTEM PRIVATE ${STRANDWL_CLIENT_INCLUDE_DIRS})