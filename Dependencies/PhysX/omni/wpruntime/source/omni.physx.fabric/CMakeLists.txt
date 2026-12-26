# SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: LicenseRef-NvidiaProprietary

# --- Plugin headers (private) ---
set(FABRIC_PLUGIN_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/DirectGpuHelper.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FabricKernels.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FabricManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FabricMapper.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/SurfaceDeformableBodyManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/VolumeDeformableBodyManager.h
)
source_group(plugins\\headers FILES ${FABRIC_PLUGIN_HEADERS})

# --- Plugin sources (C++) ---
set(FABRIC_PLUGIN_SOURCE
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/DirectGpuHelper.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FabricManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FabricMapper.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/PhysXFabric.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/SurfaceDeformableBodyManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/VolumeDeformableBodyManager.cpp
)
source_group(plugins\\source FILES ${FABRIC_PLUGIN_SOURCE})

# --- CUDA sources ---
set(FABRIC_CUDA_SOURCE
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FabricKernels.cu
)
source_group(plugins\\cuda FILES ${FABRIC_CUDA_SOURCE})

# --- Create shared library (Carbonite plugin) ---
add_library(WpruntimePhysXFabric SHARED
    ${FABRIC_PLUGIN_HEADERS}
    ${FABRIC_PLUGIN_SOURCE}
)

set_property(TARGET WpruntimePhysXFabric PROPERTY FOLDER "Runtime/PhysXFabric")

set_target_properties(WpruntimePhysXFabric PROPERTIES
    OUTPUT_NAME "omni.physx.fabric.plugin"
)

# RTTI and exceptions enabled (matching old premake)
if(NOT WIN32)
    target_compile_options(WpruntimePhysXFabric PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-fexceptions -frtti -fPIC>
    )
endif()

# Include directories
target_include_directories(WpruntimePhysXFabric
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins          # internal headers
        ${WPRUNTIME_ROOT_DIR}/include                 # public interfaces
        ${WPRUNTIME_ROOT_DIR}/include/private         # private interfaces
        ${WPRUNTIME_ROOT_DIR}/source/pch              # UsdPCH.h
        ${WPRUNTIME_ROOT_DIR}/source/common/include   # <common/utilities/...>
)

# External dependencies — SYSTEM includes to suppress third-party warnings
wpruntime_add_external_system_includes(WpruntimePhysXFabric)

# Compile definitions
target_compile_definitions(WpruntimePhysXFabric PRIVATE
    "PX_PHYSX_STATIC_LIB"
    "$<$<COMPILE_LANGUAGE:CXX>:carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)>"
)

# Link dependencies
target_link_libraries(WpruntimePhysXFabric
    PRIVATE WpruntimeCommon
)

if(DEFINED CARB_SDK_DIR)
    set(_CARB_LIB_DIR "${CARB_SDK_DIR}/_build/${CARB_PLATFORM_DIR}")
    target_link_directories(WpruntimePhysXFabric PRIVATE
        ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
    )
    target_link_libraries(WpruntimePhysXFabric PRIVATE carb)
endif()

# physicsSchemaTools + physxSchema libraries
if(DEFINED USD_EXT_PHYSICS_DIR AND EXISTS "${USD_EXT_PHYSICS_DIR}/lib")
    target_link_directories(WpruntimePhysXFabric PRIVATE
        ${USD_EXT_PHYSICS_DIR}/lib
    )
    target_link_libraries(WpruntimePhysXFabric PRIVATE physicsSchemaTools physxSchema)
endif()

# USD, TBB, Python libraries (matching premake extension_usd_deps)
wpruntime_link_usd_deps(WpruntimePhysXFabric)

# PhysX static libraries
wpruntime_link_physx_static_libs(WpruntimePhysXFabric FULL)
if(NOT WIN32)
    target_link_libraries(WpruntimePhysXFabric PRIVATE rt)
endif()

# CUDA libraries
if(DEFINED CUDA_DIR)
    if(WIN32)
        target_link_directories(WpruntimePhysXFabric PRIVATE ${CUDA_DIR}/lib/x64)
        target_link_libraries(WpruntimePhysXFabric PRIVATE cuda cudart_static)
    else()
        target_link_directories(WpruntimePhysXFabric PRIVATE
            ${CUDA_DIR}/lib64
        )
        # Pass stubs/ as a bare -L so CMake does NOT add it to RUNPATH.
        # Prevents stub libcuda.so (SONAME libcuda.so.1) from shadowing the
        # real CUDA driver at runtime (CUDA_ERROR_STUB_LIBRARY / error 34).
        target_link_options(WpruntimePhysXFabric PRIVATE
            -L${CUDA_DIR}/lib64/stubs
        )
        target_link_libraries(WpruntimePhysXFabric PRIVATE cuda cudart_static)
    endif()
endif()

# CUDA sources — platform-adaptive: native CUDA language (Linux) or direct nvcc
# invocation via add_custom_command (Windows). See cmake/CudaUtils.cmake.
wpruntime_target_add_cuda_sources(WpruntimePhysXFabric
    SOURCES     ${FABRIC_CUDA_SOURCE}
    INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/plugins"
)

# Precompiled header (CXX only — CUDA files don't use PCH)
target_precompile_headers(WpruntimePhysXFabric PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
)

# --- Python bindings (optional) ---
if(WPRUNTIME_ENABLE_PYTHON_BINDINGS)
    set(FABRIC_BINDINGS_SOURCE
        ${CMAKE_CURRENT_SOURCE_DIR}/bindings/BindingsPhysXFabricPython.cpp
    )
    source_group(bindings FILES ${FABRIC_BINDINGS_SOURCE})

    add_library(WpruntimePhysXFabricBindings SHARED
        ${FABRIC_BINDINGS_SOURCE}
    )

    set_property(TARGET WpruntimePhysXFabricBindings PROPERTY FOLDER "Runtime/PhysXFabric")

    set_target_properties(WpruntimePhysXFabricBindings PROPERTIES
        OUTPUT_NAME "_physxFabric"
        PREFIX ""
    )
    if(WIN32)
        set_target_properties(WpruntimePhysXFabricBindings PROPERTIES SUFFIX ".pyd")
    else()
        set_target_properties(WpruntimePhysXFabricBindings PROPERTIES SUFFIX ".so")
    endif()

    target_include_directories(WpruntimePhysXFabricBindings PRIVATE
        ${WPRUNTIME_ROOT_DIR}/include
        ${WPRUNTIME_ROOT_DIR}/include/private
        ${WPRUNTIME_ROOT_DIR}/source/pch
        ${WPRUNTIME_ROOT_DIR}/source/common/include
    )

    # External dependencies — SYSTEM includes to suppress third-party warnings
    wpruntime_add_external_system_includes(WpruntimePhysXFabricBindings)

    target_compile_definitions(WpruntimePhysXFabricBindings PRIVATE
        "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
    )

    if(NOT WIN32)
        target_compile_options(WpruntimePhysXFabricBindings PRIVATE -fexceptions -frtti -fPIC)
    endif()

    if(DEFINED CARB_SDK_DIR)
        target_link_directories(WpruntimePhysXFabricBindings PRIVATE
            ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
        )
        target_link_libraries(WpruntimePhysXFabricBindings PRIVATE carb)
    endif()

    # Python + USD boost::python libraries
    wpruntime_link_bindings_deps(WpruntimePhysXFabricBindings)

    # Precompiled header
    target_precompile_headers(WpruntimePhysXFabricBindings PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
    )

    # Install bindings
    install(
        TARGETS WpruntimePhysXFabricBindings
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION bin
    )
endif()

# Install rules
install(
    TARGETS WpruntimePhysXFabric
    EXPORT WpruntimePhysXFabric
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION bin
    ARCHIVE DESTINATION lib
)
