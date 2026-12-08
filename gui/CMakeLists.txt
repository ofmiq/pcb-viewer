find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4)

file(GLOB GUI_SOURCES CONFIGURE_DEPENDS
    *.c
)

target_link_libraries(pcb-viewer PRIVATE
    PkgConfig::GTK4
    pcb_render_lib
)
