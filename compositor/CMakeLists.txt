add_executable(strandos-compositor compositor.c)

target_compile_features(strandos-compositor PRIVATE c_std_11)

target_compile_definitions(strandos-compositor PRIVATE WLR_USE_UNSTABLE)

# Find packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(COMPOSITOR_DEPS REQUIRED
        wayland-server
        cairo
        wlroots-0.18
        xkbcommon
)

# Generate protocol headers from the central protocols/ directory
set(LAYER_SHELL_XML "${CMAKE_SOURCE_DIR}/protocols/wlr-layer-shell-unstable-v1.xml")
set(LAYER_SHELL_HEADER "${CMAKE_CURRENT_BINARY_DIR}/wlr-layer-shell-unstable-v1-protocol.h")

add_custom_command(
        OUTPUT ${LAYER_SHELL_HEADER}
        COMMAND ${WAYLAND_SCANNER_EXECUTABLE} server-header ${LAYER_SHELL_XML} ${LAYER_SHELL_HEADER}
        DEPENDS ${LAYER_SHELL_XML}
        VERBATIM
)

set_source_files_properties(${LAYER_SHELL_HEADER} PROPERTIES GENERATED TRUE)

target_sources(strandos-compositor PRIVATE ${LAYER_SHELL_HEADER})

target_include_directories(strandos-compositor BEFORE PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
        ${COMPOSITOR_DEPS_INCLUDE_DIRS}
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(strandos-compositor PRIVATE ${COMPOSITOR_DEPS_LIBRARIES})