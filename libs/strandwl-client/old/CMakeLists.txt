cmake_minimum_required(VERSION 3.16)
project(libstrandwl_client C)

set(CMAKE_C_STANDARD 11)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "$ENV{HOME}/.local" CACHE PATH "Default install prefix" FORCE)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND REQUIRED IMPORTED_TARGET wayland-client)

pkg_get_variable(WAYLAND_SCANNER wayland-scanner wayland_scanner)


macro(generate_wayland_protocol xml_path result_sources)
    get_filename_component(protocol_name ${xml_path} NAME_WE)

    set(header "${CMAKE_CURRENT_BINARY_DIR}/${protocol_name}-client-protocol.h")
    set(code "${CMAKE_CURRENT_BINARY_DIR}/${protocol_name}-protocol.c")

    add_custom_command(
            OUTPUT "${header}"
            COMMAND ${WAYLAND_SCANNER} client-header "${xml_path}" "${header}"
            DEPENDS "${xml_path}"
    )

    add_custom_command(
            OUTPUT "${code}"
            COMMAND ${WAYLAND_SCANNER} private-code "${xml_path}" "${code}"
            DEPENDS "${xml_path}" "${header}"
    )

    list(APPEND ${result_sources} "${header}" "${code}")
endmacro()

set(PROTO_SOURCES)
generate_wayland_protocol("xml/wlr-layer-shell-unstable-v1.xml" PROTO_SOURCES)
generate_wayland_protocol("xml/xdg-shell.xml" PROTO_SOURCES)
generate_wayland_protocol("xml/xdg-decoration-unstable-v1.xml" PROTO_SOURCES)
generate_wayland_protocol("xml/wlr-foreign-toplevel-management-unstable-v1.xml" PROTO_SOURCES)


add_library(strandwl_client SHARED
        library.c
        os-compatibility.c
        ${PROTO_SOURCES}
        "${CMAKE_CURRENT_BINARY_DIR}/strandwl_client.h"
)

target_compile_definitions(strandwl_client PRIVATE _GNU_SOURCE)
target_include_directories(strandwl_client PRIVATE
        ..
        ${CMAKE_CURRENT_BINARY_DIR}
)
target_link_libraries(strandwl_client PUBLIC PkgConfig::WAYLAND)

set(PC_FILE "${CMAKE_CURRENT_BINARY_DIR}/libstrandwl-client.pc")
file(WRITE "${PC_FILE}"
        "prefix=${CMAKE_INSTALL_PREFIX}
exec_prefix=\${prefix}
libdir=\${prefix}/lib64
includedir=\${prefix}/include

Name: libstrandwl_client
Description: Strand Wayland Client Library
Version: 0.1.0
Requires: wayland-client
Cflags: -I\${includedir}
Libs: -L\${libdir} -lstrandwl_client
"
)

# Standard CMake install directives
install(TARGETS strandwl_client DESTINATION lib64)
install(FILES "libstrandwl_client.h" DESTINATION include)
install(FILES "${PC_FILE}" DESTINATION lib64/pkgconfig)