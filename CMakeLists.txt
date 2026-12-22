cmake_minimum_required(VERSION 3.16)
project(pcb_viewer C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(PCB_ENABLE_SANITIZERS "Enable AddressSanitizer and UBSan" OFF)

add_library(pcb_build_options INTERFACE)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(pcb_build_options INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )

    if(PCB_ENABLE_SANITIZERS)
        target_compile_options(pcb_build_options INTERFACE
            -O1
            -g
            -fno-omit-frame-pointer
            -fsanitize=address,undefined
        )

        target_link_options(pcb_build_options INTERFACE
            -fsanitize=address,undefined
        )
    endif()
else()
    message(WARNING "Compiler does not support configured GCC/Clang flags")
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    enable_testing()

    function(register_project_test target)
        add_test(
            NAME ${target}
            COMMAND $<TARGET_FILE:${target}>
        )

        set_tests_properties(${target} PROPERTIES
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        )
    endfunction()

    message(STATUS "Debug mode: tests and demos are enabled")
else()
    message(STATUS "Release mode: only the application will be built")
endif()

add_subdirectory(core)
add_subdirectory(gui)
add_subdirectory(render)

