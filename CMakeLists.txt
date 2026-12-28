# WaspEngine - source-tree checks.
#
# The engine itself is built with Premake (see ./gen_proj.sh and
# Docs/ImplementationRoadmap.md); this file only registers checks that do
# not need a compiler toolchain or a GPU, so they can run anywhere (CI
# included). It is not a replacement for the Premake build.
cmake_minimum_required(VERSION 3.20)

project(WaspEngine LANGUAGES CXX)

find_package(Python3 COMPONENTS Interpreter REQUIRED)

enable_testing()

add_test(
    NAME shader-sources
    COMMAND Python3::Interpreter
            "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Shaders/check_shaders.py"
            "${CMAKE_CURRENT_SOURCE_DIR}"
)

add_custom_target(
    check-shaders
    COMMAND Python3::Interpreter
            "${CMAKE_CURRENT_SOURCE_DIR}/Tests/Shaders/check_shaders.py"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Validating shader source includes and stage markers"
    VERBATIM
)
