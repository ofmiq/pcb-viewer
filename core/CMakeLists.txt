find_package(GSL REQUIRED)

file(GLOB CORE_SOURCES CONFIGURE_DEPENDS
    src/*.c
)

add_library(pcb_core_lib STATIC
    ${CORE_SOURCES}
)

target_include_directories(pcb_core_lib PUBLIC
    include
    ${CMAKE_SOURCE_DIR}/third_party/stb
)

target_link_libraries(pcb_core_lib PUBLIC
    pcb_build_options
    GSL::gsl
    GSL::gslcblas
    m
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_executable(test_batch tests/test_batch.c)
    add_executable(test_pipeline tests/test_pipeline.c)
    add_executable(test_orb tests/test_orb.c)

    set(CORE_TESTS
        test_batch
        test_pipeline
        test_orb
    )

    foreach(target ${CORE_TESTS})
        target_link_libraries(${target} PRIVATE
            pcb_core_lib
        )

        set_target_properties(${target} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        )

        register_project_test(${target})
    endforeach()

    add_custom_target(core_build DEPENDS
        ${CORE_TESTS}
    )
endif()

