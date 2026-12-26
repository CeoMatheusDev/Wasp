# SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: LicenseRef-NvidiaProprietary

# --- Plugin sources ---
set(PHYSICS_TENSORS_PLUGIN_SOURCE
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/PhysicsTensors.cpp
)
source_group(plugins FILES ${PHYSICS_TENSORS_PLUGIN_SOURCE})

# --- Create shared library (Carbonite plugin) ---
add_library(WpruntimePhysicsTensors SHARED
    ${PHYSICS_TENSORS_PLUGIN_SOURCE}
)

set_property(TARGET WpruntimePhysicsTensors PROPERTY FOLDER "Runtime/PhysicsTensors")

set_target_properties(WpruntimePhysicsTensors PROPERTIES
    OUTPUT_NAME "omni.physics.tensors.plugin"
)

# RTTI and exceptions enabled (matching old premake)
if(NOT WIN32)
    target_compile_options(WpruntimePhysicsTensors PRIVATE -fexceptions -frtti -fPIC)
endif()

# Include directories
target_include_directories(WpruntimePhysicsTensors
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins          # internal headers
        ${WPRUNTIME_ROOT_DIR}/include                 # public interfaces
        ${WPRUNTIME_ROOT_DIR}/include/private         # private interfaces
        ${WPRUNTIME_ROOT_DIR}/source/pch              # UsdPCH.h
        ${WPRUNTIME_ROOT_DIR}/source/common/include   # <common/utilities/...>
)

# External dependencies — SYSTEM includes to suppress third-party warnings
wpruntime_add_external_system_includes(WpruntimePhysicsTensors)

# Compile definitions
target_compile_definitions(WpruntimePhysicsTensors PRIVATE
    "PX_PHYSX_STATIC_LIB"
    "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
)

# Link dependencies
target_link_libraries(WpruntimePhysicsTensors
    PRIVATE WpruntimeCommon
)

if(DEFINED CARB_SDK_DIR)
    set(_CARB_LIB_DIR "${CARB_SDK_DIR}/_build/${CARB_PLATFORM_DIR}")
    target_link_directories(WpruntimePhysicsTensors PRIVATE
        ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
    )
    target_link_libraries(WpruntimePhysicsTensors PRIVATE carb)
endif()

# physxSchema library
if(EXISTS "${USD_EXT_PHYSICS_DIR}/lib")
    target_link_directories(WpruntimePhysicsTensors PRIVATE
        ${USD_EXT_PHYSICS_DIR}/lib
    )
    target_link_libraries(WpruntimePhysicsTensors PRIVATE physxSchema)
endif()

# USD, TBB, Python libraries (matching premake extension_usd_deps)
wpruntime_link_usd_deps(WpruntimePhysicsTensors)

# PhysX static libraries
wpruntime_link_physx_static_libs(WpruntimePhysicsTensors FULL)
if(NOT WIN32)
    target_link_libraries(WpruntimePhysicsTensors PRIVATE rt)
endif()

# Precompiled header
target_precompile_headers(WpruntimePhysicsTensors PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
)

# --- Python bindings (optional) ---
if(WPRUNTIME_ENABLE_PYTHON_BINDINGS)
    set(PHYSICS_TENSORS_BINDINGS_SOURCE
        ${CMAKE_CURRENT_SOURCE_DIR}/bindings/python/PhysicsTensorsBindingsPython.cpp
    )
    source_group(bindings FILES ${PHYSICS_TENSORS_BINDINGS_SOURCE})

    add_library(WpruntimePhysicsTensorsBindings SHARED
        ${PHYSICS_TENSORS_BINDINGS_SOURCE}
    )

    set_property(TARGET WpruntimePhysicsTensorsBindings PROPERTY FOLDER "Runtime/PhysicsTensors")

    set_target_properties(WpruntimePhysicsTensorsBindings PROPERTIES
        OUTPUT_NAME "_physicsTensors"
        PREFIX ""
    )
    if(WIN32)
        set_target_properties(WpruntimePhysicsTensorsBindings PROPERTIES SUFFIX ".pyd")
    else()
        set_target_properties(WpruntimePhysicsTensorsBindings PROPERTIES SUFFIX ".so")
    endif()

    target_include_directories(WpruntimePhysicsTensorsBindings PRIVATE
        ${WPRUNTIME_ROOT_DIR}/include
        ${WPRUNTIME_ROOT_DIR}/include/private
        ${WPRUNTIME_ROOT_DIR}/source/pch
        ${WPRUNTIME_ROOT_DIR}/source/common/include
    )

    # External dependencies — SYSTEM includes to suppress third-party warnings
    wpruntime_add_external_system_includes(WpruntimePhysicsTensorsBindings)

    target_compile_definitions(WpruntimePhysicsTensorsBindings PRIVATE
        "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
    )

    if(NOT WIN32)
        target_compile_options(WpruntimePhysicsTensorsBindings PRIVATE -fexceptions -frtti -fPIC)
    endif()

    if(DEFINED CARB_SDK_DIR)
        target_link_directories(WpruntimePhysicsTensorsBindings PRIVATE
            ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
        )
        target_link_libraries(WpruntimePhysicsTensorsBindings PRIVATE carb)
    endif()

    # Python + USD boost::python libraries
    wpruntime_link_bindings_deps(WpruntimePhysicsTensorsBindings)

    # Precompiled header
    target_precompile_headers(WpruntimePhysicsTensorsBindings PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
    )

    # Install bindings
    install(
        TARGETS WpruntimePhysicsTensorsBindings
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION bin
    )
endif()

# Install rules
install(
    TARGETS WpruntimePhysicsTensors
    EXPORT WpruntimePhysicsTensors
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION bin
    ARCHIVE DESTINATION lib
)
