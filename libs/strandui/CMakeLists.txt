project(strandui C)   # note: no comma

find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
pkg_check_modules(PANGO REQUIRED IMPORTED_TARGET pango)

add_library(strandui src/library.c)
target_link_libraries(strandui PUBLIC PkgConfig::CAIRO)
target_link_libraries(strandui PUBLIC PkgConfig::PANGO)
target_include_directories(strandui PUBLIC include)

add_executable(strandui_demo src/demo.c)
target_link_libraries(strandui_demo PRIVATE strandui)
target_compile_definitions(strandui_demo PRIVATE BUILD_DEMO)