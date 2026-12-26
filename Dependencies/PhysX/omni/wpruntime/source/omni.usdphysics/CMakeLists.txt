# SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: LicenseRef-NvidiaProprietary

# --- Plugin headers (private) ---
set(USDPHYSICS_PLUGIN_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Articulation.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Attachment.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Collision.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/CollisionGroup.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/DeformableBody.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FilteredPairs.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Joint.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/RigidBody.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Scene.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/UsdLoad.h
)
source_group(plugins FILES ${USDPHYSICS_PLUGIN_HEADERS})

# --- Plugin sources ---
set(USDPHYSICS_PLUGIN_SOURCE
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Articulation.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Attachment.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Collision.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/CollisionGroup.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/DeformableBody.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FilteredPairs.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Joint.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/RigidBody.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Scene.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/UsdLoad.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/UsdPhysics.cpp
)
source_group(source FILES ${USDPHYSICS_PLUGIN_SOURCE})

# --- Create shared library (Carbonite plugin) ---
add_library(WpruntimeUsdPhysics SHARED
    ${USDPHYSICS_PLUGIN_HEADERS}
    ${USDPHYSICS_PLUGIN_SOURCE}
)

set_property(TARGET WpruntimeUsdPhysics PROPERTY FOLDER "Runtime/UsdPhysics")

set_target_properties(WpruntimeUsdPhysics PROPERTIES
    OUTPUT_NAME "omni.usdphysics.plugin"
)

# RTTI and exceptions enabled (matching old premake)
if(NOT WIN32)
    target_compile_options(WpruntimeUsdPhysics PRIVATE -fexceptions -frtti -fPIC)
endif()

# Include directories
target_include_directories(WpruntimeUsdPhysics
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins          # internal headers
        ${WPRUNTIME_ROOT_DIR}/include                 # <omni/physics/schema/...>
        ${WPRUNTIME_ROOT_DIR}/include/private         # <private/omni/physics/schema/...>
        ${WPRUNTIME_ROOT_DIR}/source/pch              # UsdPCH.h
        ${WPRUNTIME_ROOT_DIR}/source/common/include   # <common/utilities/...>
)

# External dependencies — SYSTEM includes to suppress third-party warnings
wpruntime_add_external_system_includes(WpruntimeUsdPhysics)

# Compile definitions
target_compile_definitions(WpruntimeUsdPhysics PRIVATE
    "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
)

# Link dependencies
target_link_libraries(WpruntimeUsdPhysics
    PRIVATE WpruntimeCommon
)

if(DEFINED CARB_SDK_DIR)
    set(_CARB_LIB_DIR "${CARB_SDK_DIR}/_build/${CARB_PLATFORM_DIR}")
    target_link_directories(WpruntimeUsdPhysics PRIVATE
        ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
    )
    target_link_libraries(WpruntimeUsdPhysics PRIVATE carb)
endif()

# physicsSchemaTools library
if(DEFINED USD_EXT_PHYSICS_DIR AND EXISTS "${USD_EXT_PHYSICS_DIR}/lib")
    target_link_directories(WpruntimeUsdPhysics PRIVATE
        ${USD_EXT_PHYSICS_DIR}/lib
    )
    target_link_libraries(WpruntimeUsdPhysics PRIVATE physicsSchemaTools)
endif()

# USD, TBB, Python libraries (matching premake extension_usd_deps)
wpruntime_link_usd_deps(WpruntimeUsdPhysics)

# Precompiled header
target_precompile_headers(WpruntimeUsdPhysics PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
)

# --- Python bindings (optional) ---
if(WPRUNTIME_ENABLE_PYTHON_BINDINGS)
    set(USDPHYSICS_BINDINGS_SOURCE
        ${CMAKE_CURRENT_SOURCE_DIR}/bindings/BindingsUsdPhysicsPython.cpp
    )
    source_group(bindings FILES ${USDPHYSICS_BINDINGS_SOURCE})

    add_library(WpruntimeUsdPhysicsBindings SHARED
        ${USDPHYSICS_BINDINGS_SOURCE}
    )

    set_property(TARGET WpruntimeUsdPhysicsBindings PROPERTY FOLDER "Runtime/UsdPhysics")

    set_target_properties(WpruntimeUsdPhysicsBindings PROPERTIES
        OUTPUT_NAME "_usdphysics"
        PREFIX ""
    )
    if(WIN32)
        set_target_properties(WpruntimeUsdPhysicsBindings PROPERTIES SUFFIX ".pyd")
    else()
        set_target_properties(WpruntimeUsdPhysicsBindings PROPERTIES SUFFIX ".so")
    endif()

    target_include_directories(WpruntimeUsdPhysicsBindings PRIVATE
        ${WPRUNTIME_ROOT_DIR}/include
        ${WPRUNTIME_ROOT_DIR}/include/private
        ${WPRUNTIME_ROOT_DIR}/source/pch
        ${WPRUNTIME_ROOT_DIR}/source/common/include
    )

    # External dependencies — SYSTEM includes to suppress third-party warnings
    wpruntime_add_external_system_includes(WpruntimeUsdPhysicsBindings)

    # physicsSchemaTools (bindings link this too)
    if(DEFINED USD_EXT_PHYSICS_DIR AND EXISTS "${USD_EXT_PHYSICS_DIR}/lib")
        target_link_directories(WpruntimeUsdPhysicsBindings PRIVATE
            ${USD_EXT_PHYSICS_DIR}/lib
        )
        target_link_libraries(WpruntimeUsdPhysicsBindings PRIVATE physicsSchemaTools)
    endif()

    target_compile_definitions(WpruntimeUsdPhysicsBindings PRIVATE
        "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
    )

    if(NOT WIN32)
        target_compile_options(WpruntimeUsdPhysicsBindings PRIVATE -fexceptions -frtti -fPIC)
    endif()

    if(DEFINED CARB_SDK_DIR)
        target_link_directories(WpruntimeUsdPhysicsBindings PRIVATE
            ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
        )
        target_link_libraries(WpruntimeUsdPhysicsBindings PRIVATE carb)
    endif()

    # Python + USD boost::python libraries
    wpruntime_link_bindings_deps(WpruntimeUsdPhysicsBindings)

    # Precompiled header
    target_precompile_headers(WpruntimeUsdPhysicsBindings PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
    )

    # Install bindings
    install(
        TARGETS WpruntimeUsdPhysicsBindings
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION bin
    )
endif()

# Install rules
install(
    TARGETS WpruntimeUsdPhysics
    EXPORT WpruntimeUsdPhysics
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION bin
    ARCHIVE DESTINATION lib
)
