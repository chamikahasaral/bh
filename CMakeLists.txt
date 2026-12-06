cmake_minimum_required(VERSION 3.16)

project(BlackHoleGPU C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_check_modules(GLFW REQUIRED IMPORTED_TARGET glfw3)
pkg_check_modules(EPOXY REQUIRED IMPORTED_TARGET epoxy)

add_executable(blackhole
    src/main.c
)

target_include_directories(blackhole PRIVATE
    ${OPENGL_INCLUDE_DIR}
)

target_compile_definitions(blackhole PRIVATE
    BH_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
)

target_link_libraries(blackhole PRIVATE
    PkgConfig::GLFW
    PkgConfig::EPOXY
    OpenGL::GL
    m
)

target_compile_options(blackhole PRIVATE
    -O3
    -Wall
    -Wextra
)