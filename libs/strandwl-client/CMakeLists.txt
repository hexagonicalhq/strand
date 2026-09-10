project(strandwl-client C)

# Find dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(WAYLAND REQUIRED IMPORTED_TARGET wayland-client)

if(NOT WAYLAND_SCANNER_EXECUTABLE)
    find_program(WAYLAND_SCANNER_EXECUTABLE NAMES wayland-scanner REQUIRED)
endif()


set(PROTO_DIR "${CMAKE_SOURCE_DIR}/protocols")
set(GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

# Helper function to generate Wayland protocol code
function(generate_wayland_protocol target xml_name)
    set(xml_path "${PROTO_DIR}/${xml_name}")
    get_filename_component(name ${xml_name} NAME_WE)

    set(header "${GEN_DIR}/${name}-client-protocol.h")
    set(code   "${GEN_DIR}/${name}-protocol.c")

    add_custom_command(
            OUTPUT "${header}"
            COMMAND ${WAYLAND_SCANNER_EXECUTABLE} client-header "${xml_path}" "${header}"
            DEPENDS "${xml_path}"
            VERBATIM
    )
    add_custom_command(
            OUTPUT "${code}"
            COMMAND ${WAYLAND_SCANNER_EXECUTABLE} private-code "${xml_path}" "${code}"
            DEPENDS "${xml_path}"
            VERBATIM
    )

    target_sources(${target} PRIVATE "${code}" "${header}")
endfunction()

# --- The Library ---
add_library(strandwl-client SHARED
        src/library.c
        src/os-compatibility.c
)

# Add generated headers to the library
generate_wayland_protocol(strandwl-client "wlr-layer-shell-unstable-v1.xml")
generate_wayland_protocol(strandwl-client "xdg-shell.xml")
generate_wayland_protocol(strandwl-client "xdg-decoration-unstable-v1.xml")
generate_wayland_protocol(strandwl-client "wlr-foreign-toplevel-management-unstable-v1.xml")

target_include_directories(strandwl-client
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        PRIVATE
        ${GEN_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(strandwl-client PUBLIC PkgConfig::WAYLAND)
target_compile_definitions(strandwl-client PRIVATE _GNU_SOURCE)

configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/pkg/libstrandwl-client.pc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/libstrandwl-client.pc"
        @ONLY
)

include(GNUInstallDirs)

install(TARGETS strandwl-client
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/include/strandwl/client.h"
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/strandwl
)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/libstrandwl-client.pc"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)