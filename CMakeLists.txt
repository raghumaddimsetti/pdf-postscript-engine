cmake_minimum_required(VERSION 3.16)
project(pdf_postscript_engine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Compiler flags ─────────────────────────────────────────────────────────────
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall -Wextra -Wpedantic
        -Wno-unused-parameter
        $<$<CONFIG:Debug>:-g -O0 -fsanitize=address,undefined>
        $<$<CONFIG:Release>:-O3 -DNDEBUG -march=native>
    )
    add_link_options(
        $<$<CONFIG:Debug>:-fsanitize=address,undefined>
    )
elseif(MSVC)
    add_compile_options(/W4 /WX- /permissive-)
endif()

# ── Include directories ────────────────────────────────────────────────────────
include_directories(${PROJECT_SOURCE_DIR}/include)

# ── Source files ───────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/pdf_parser.cpp
    src/postscript_renderer.cpp
    src/color_manager.cpp
)

# ── Executable ─────────────────────────────────────────────────────────────────
add_executable(pdf_engine ${SOURCES})

target_include_directories(pdf_engine PRIVATE ${PROJECT_SOURCE_DIR}/include)

# ── Math library (Linux) ───────────────────────────────────────────────────────
if(UNIX)
    target_link_libraries(pdf_engine m)
endif()

# ── Install ────────────────────────────────────────────────────────────────────
install(TARGETS pdf_engine DESTINATION bin)

# ── Valgrind targets ───────────────────────────────────────────────────────────
find_program(VALGRIND valgrind)
if(VALGRIND)
    add_custom_target(memcheck
        COMMAND ${VALGRIND}
            --tool=memcheck
            --leak-check=full
            --show-leak-kinds=all
            --track-origins=yes
            --error-exitcode=1
            $<TARGET_FILE:pdf_engine>
        DEPENDS pdf_engine
        COMMENT "Running Valgrind Memcheck"
    )
    add_custom_target(helgrind
        COMMAND ${VALGRIND}
            --tool=helgrind
            --error-exitcode=1
            $<TARGET_FILE:pdf_engine>
        DEPENDS pdf_engine
        COMMENT "Running Valgrind Helgrind (thread analysis)"
    )
    add_custom_target(callgrind
        COMMAND ${VALGRIND}
            --tool=callgrind
            --callgrind-out-file=callgrind.out
            $<TARGET_FILE:pdf_engine>
        DEPENDS pdf_engine
        COMMENT "Running Callgrind (performance profiling)"
    )
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Compiler:   ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
