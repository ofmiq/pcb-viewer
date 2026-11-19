find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)

file(GLOB RENDER_SOURCES CONFIGURE_DEPENDS
    src/*.c
)

add_library(pcb_render_lib STATIC
    ${RENDER_SOURCES}
)

target_include_directories(pcb_render_lib PUBLIC
    include
)

target_link_libraries(pcb_render_lib PUBLIC
    PkgConfig::CAIRO
)

target_compile_options(pcb_render_lib PRIVATE
    -Wall
    -Wextra
)

add_executable(test_camera
    tests/test_camera.c
)

target_link_libraries(test_camera PRIVATE
    pcb_render_lib
)

foreach(target test_camera)
    target_compile_options(${target} PRIVATE
        -Wall
        -Wextra
    )

    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
    )
endforeach()

add_custom_target(render_build DEPENDS
    test_camera
)