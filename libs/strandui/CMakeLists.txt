project(strandui C)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
pkg_check_modules(PANGO REQUIRED IMPORTED_TARGET pango pangocairo pangoft2)
#pkg_check_modules(STRANDWL_CLIENT REQUIRED IMPORTED_TARGET libstrandwl-client)

add_library(strandui src/library.c)
target_link_libraries(strandui PUBLIC PkgConfig::CAIRO)
target_link_libraries(strandui PUBLIC PkgConfig::PANGO)

#target_link_libraries(strandui PRIVATE PkgConfig::STRANDWL_CLIENT)


target_include_directories(strandui PUBLIC include)

add_executable(strandui_demo src/demo.c)
target_link_libraries(strandui_demo PRIVATE strandui)
target_link_libraries(strandui_demo PRIVATE strandwl-client)
target_compile_definitions(strandui_demo PRIVATE BUILD_DEMO)


configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/pkg/libstrandui.pc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/libstrandui.pc"
        @ONLY
)

install(TARGETS strandui
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/include/strandui.h"
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/libstrandui.pc"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)