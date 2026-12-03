find_package(PkgConfig REQUIRED)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)
find_package(Threads REQUIRED)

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
    pcb_core_lib
    PkgConfig::CAIRO
    Threads::Threads
    m
)

target_compile_options(pcb_render_lib PRIVATE
    -Wall
    -Wextra
)

add_executable(test_camera
    tests/test_camera.c
)

add_executable(test_view
    tests/test_view.c
)

add_executable(test_image_surface
    tests/test_image_surface.c
)

add_executable(test_pyramid
    tests/test_pyramid.c
)

add_executable(test_tiles
    tests/test_tiles.c
)

add_executable(test_cache
    tests/test_cache.c
)

add_executable(test_store
    tests/test_store.c
)

add_executable(test_loader
    tests/test_loader.c
)

add_executable(test_scene
    tests/test_scene.c
)

add_executable(render_demo
    demo/render_demo.c
)

foreach(target test_camera test_view test_image_surface test_pyramid test_tiles test_cache test_store test_loader test_scene render_demo)
    target_link_libraries(${target} PRIVATE
        pcb_render_lib
    )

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
    test_view
    test_image_surface
    test_pyramid
    test_tiles
    test_cache
    test_store
    test_loader
    test_scene
    render_demo
)
