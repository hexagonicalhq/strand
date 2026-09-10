project(strandui, C)

find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)

add_library(strandui src/library.c)
target_link_libraries(strandui PRIVATE PkgConfig::CAIRO)

target_include_directories(strandui PUBLIC include)

add_executable(strandui_demo src/demo.c)

target_compile_definitions(strandui_demo PRIVATE BUILD_DEMO)