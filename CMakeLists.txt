
cmake_minimum_required(VERSION 3.25)

project(mirage-Chip8
    VERSION 0.1.0
    DESCRIPTION "CHIP-8 interpreter and assembler"
    LANGUAGES CXX
)

# ---------------------------------------------------------------------------
# Build configuration
# ---------------------------------------------------------------------------

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Compiler warnings
# ---------------------------------------------------------------------------

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# ---------------------------------------------------------------------------
# Mirage CHIP-8 core library
# ---------------------------------------------------------------------------

add_library(mirage_chip8_core STATIC
    src/chip8.cpp
)

set_target_properties(mirage_chip8_core PROPERTIES
    OUTPUT_NAME "mc8_core"
)

target_include_directories(mirage_chip8_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Embed debug information in static library object files.
# Avoids requiring a separate PDB when linking the core into other targets.

if(MSVC)
    set_property(TARGET mirage_chip8_core
        PROPERTY MSVC_DEBUG_INFORMATION_FORMAT Embedded
    )
endif()

# ---------------------------------------------------------------------------
# Mirage CHIP-8 CLI
# ---------------------------------------------------------------------------

add_executable(mirage_chip8_cli
    src/main.cpp
)

set_target_properties(mirage_chip8_cli PROPERTIES
    OUTPUT_NAME "mc8"
    PDB_NAME "mc8_cli"
)

target_compile_definitions(mirage_chip8_cli
    PRIVATE
        MC8_TEST_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}/tests/assembler"
)

if(WIN32)
    enable_language(RC)
    target_sources(mirage_chip8_cli PRIVATE resources/mc8.rc)
endif()

target_link_libraries(mirage_chip8_cli
    PRIVATE
        mirage_chip8_core
)

add_dependencies(mirage_chip8_cli mirage_chip8_core)

# ---------------------------------------------------------------------------
# Mirage CHIP-8 plugin
# ---------------------------------------------------------------------------

add_library(mirage_chip8_plugin SHARED
    src/plugin.cpp
)

set_target_properties(mirage_chip8_plugin PROPERTIES
    OUTPUT_NAME "mc8"
    ARCHIVE_OUTPUT_NAME "mc8_plugin"
    PDB_NAME "mc8_plugin"
)

target_include_directories(mirage_chip8_plugin
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(mirage_chip8_plugin
    PRIVATE
        mirage_chip8_core
)

add_dependencies(mirage_chip8_plugin mirage_chip8_core)
