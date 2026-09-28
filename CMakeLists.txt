cmake_minimum_required(VERSION 3.16)
project(strandos)
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)

#list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.local")

#link_directories("$ENV{HOME}/.local/lib64" "$ENV{HOME}/.local/lib")


#set(CMAKE_BUILD_RPATH "$ENV{HOME}/.local/lib64;$ENV{HOME}/.local/lib")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

find_program(WAYLAND_SCANNER_EXECUTABLE NAMES wayland-scanner REQUIRED)

add_subdirectory(compositor)
add_subdirectory(libs/strandwl-client)
add_subdirectory(libs/strandui)
add_subdirectory(apps)
# add_subdirectory(apps/taskbar)
# add_subdirectory(apps/startmenu)