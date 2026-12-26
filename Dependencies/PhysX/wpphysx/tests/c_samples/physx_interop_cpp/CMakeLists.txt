cmake_minimum_required(VERSION 3.16)
project(PhysxInteropCpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(wpphysx REQUIRED)

add_executable(physx_interop_cpp main.cpp)

target_link_libraries(physx_interop_cpp PRIVATE wpphysx::wpphysx)

# PhysX SDK headers shipped with the wpphysx SDK (headers only, no library linking needed)
target_include_directories(physx_interop_cpp PRIVATE ${wpphysx_PHYSX_INCLUDE_DIR})

get_filename_component(WPPHYSX_TEST_DATA_DIR "${CMAKE_CURRENT_LIST_DIR}/../../data" ABSOLUTE)
target_compile_definitions(physx_interop_cpp PRIVATE
    WPPHYSX_TEST_DATA="${WPPHYSX_TEST_DATA_DIR}"
)
if(WIN32)
    wpphysx_copy_runtime_dlls(physx_interop_cpp)
endif()
