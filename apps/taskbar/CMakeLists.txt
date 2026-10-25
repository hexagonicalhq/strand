cmake_minimum_required(VERSION 4.3)
project(taskbar C)

set(CMAKE_C_STANDARD 11)

list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")
set(ENV{PKG_CONFIG_PATH} "$ENV{HOME}/.local/lib64/pkgconfig:$ENV{HOME}/.local/lib/pkgconfig:$ENV{PKG_CONFIG_PATH}")
set(CMAKE_BUILD_RPATH "$ENV{HOME}/.local/lib64;$ENV{HOME}/.local/lib")


find_package(PkgConfig REQUIRED)

pkg_check_modules(STRANDWL_CLIENT REQUIRED IMPORTED_TARGET libstrandwl-client)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
pkg_check_modules(GLIB REQUIRED IMPORTED_TARGET glib-2.0)
pkg_check_modules(PANGO REQUIRED IMPORTED_TARGET pango pangocairo pangoft2)

add_executable(taskbar main.c)

target_link_libraries(taskbar PRIVATE PkgConfig::STRANDWL_CLIENT)
target_link_libraries(taskbar PRIVATE PkgConfig::CAIRO)
target_link_libraries(taskbar PRIVATE PkgConfig::GLIB)
target_link_libraries(taskbar PUBLIC PkgConfig::PANGO)

target_include_directories(taskbar SYSTEM PRIVATE ${STRANDWL_CLIENT_INCLUDE_DIRS})