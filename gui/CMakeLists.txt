file(GLOB GUI_SOURCES CONFIGURE_DEPENDS
    src/*.c
)

list(FILTER GUI_SOURCES EXCLUDE REGEX "/main\\.c$")

add_library(pcb_gui_lib STATIC
    ${GUI_SOURCES}
)

target_include_directories(pcb_gui_lib PUBLIC
    include
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)

target_link_libraries(pcb_gui_lib PUBLIC
    pcb_core_lib
    pcb_render_lib
    PkgConfig::GTK4
    pcb_build_options
)

add_executable(pcb_viewer
    src/main.c
)

target_link_libraries(pcb_viewer PRIVATE
    pcb_gui_lib
    pcb_build_options
)
