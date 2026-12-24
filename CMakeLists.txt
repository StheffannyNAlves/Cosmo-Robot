cmake_minimum_required(VERSION 3.16)

project(cosmo_linux VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
option(
    ENABLE_SANITIZERS
    "Enable runtime memory and undefined behavior checks"
    OFF
)

if(ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")

        add_compile_options(
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -fno-sanitize-recover=all
            -g
        )

        add_link_options(
            -fsanitize=address,undefined
        )

    else()
        message(FATAL_ERROR
            "Compiler does not support configured sanitizers"
        )
    endif()
endif()
option(
    ENABLE_COVERAGE
    "Enable GCC code coverage instrumentation"
    OFF
)

if(ENABLE_COVERAGE)

    if(NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR
            "Coverage requires GCC"
        )
    endif()

    add_compile_options(
        --coverage
        -O0
        -g
    )

    add_link_options(--coverage)

endif()
option(
    COMPILE_ONLY
    "Compile objects without linking an executable"
    OFF
)

set(COSMO_SOURCES
    src/main.c
    src/ssd1306.c
    src/eyes.c
    src/ipc.c
)

if(COMPILE_ONLY)
    add_library(cosmo_linux OBJECT ${COSMO_SOURCES})
else()
    add_executable(cosmo_linux ${COSMO_SOURCES})
endif()

target_include_directories(cosmo_linux PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(cosmo_linux PRIVATE
    _POSIX_C_SOURCE=200809L
)

target_compile_options(cosmo_linux PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
if(COMPILE_ONLY)
    return()
endif()
include(CTest)

if(BUILD_TESTING)

    add_executable(test_ipc
        tests/integration/test_ipc.c
        src/ipc.c
    )

    target_include_directories(test_ipc PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_compile_options(test_ipc PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    set(IPC_TESTS
        initialization
        null_path
        empty_path
        long_path
        address_in_use
        no_data
        valid_message
        empty_message
        maximum_message
        oversized_message
        embedded_null
        small_buffer
        message_boundaries
        resource_cleanup
        socket_restart
        invalid_descriptor
        null_buffer
        invalid_capacity
        non_socket_descriptor
        invalid_close
        protocol_limit
        close_without_path
    )

    set(TEST_ID 0)

    foreach(TEST_NAME IN LISTS IPC_TESTS)

        math(EXPR TEST_ID "${TEST_ID} + 1")

        add_test(
            NAME ipc_${TEST_NAME}
            COMMAND test_ipc ${TEST_ID}
        )

        set_tests_properties(
            ipc_${TEST_NAME}
            PROPERTIES
                TIMEOUT 5
                LABELS "ipc;integration"
        )

    endforeach()

endif()