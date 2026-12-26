# SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: LicenseRef-NvidiaProprietary

# --- Plugin headers (private) ---
set(COOKING_PLUGIN_HEADERS
    # service
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/service/CookingComputeService.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/service/CookingHashing.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/service/CookingTask.h
    # utility
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/utility/MeshSimplifyInternal.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/utility/MeshThickness.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/utility/TriangulateUsdMeshPrim.h
)
source_group(plugins\\headers FILES ${COOKING_PLUGIN_HEADERS})

# --- Plugin sources ---
set(COOKING_PLUGIN_SOURCE
    # entry point
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/PhysXCookingService.cpp
    # service
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/service/CookingComputeService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/service/CookingTask.cpp
    # tasks
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/tasks/ConvexDecompositionCookingTask.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/tasks/ConvexMeshCookingTask.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/tasks/DeformableVolumeMeshCookingTask.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/tasks/ParticlePoissonSamplingCookingTask.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/tasks/SphereFillCookingTask.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/tasks/SurfaceDeformableBodyCookingTask.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/tasks/TriangleMeshCookingTask.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/tasks/VolumeDeformableBodyCookingTask.cpp
    # utility
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/utility/MeshSimplifyInternal.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/utility/MeshThickness.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/utility/TriangulateUsdMeshPrim.cpp
)
source_group(plugins\\source FILES ${COOKING_PLUGIN_SOURCE})

# --- Ujitso sources (optional — requires ujitso SDK headers) ---
set(COOKING_UJITSO_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/LoggingUtils.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoContainerCommon.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoCookingComputeService.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoDeformableVolumeMeshInputContainer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoHashUtils.inl
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoMeshCookingContext.inl
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoMeshProcessors.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoMeshUtils.inl
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoProcessContext.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoProcessManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoResourceManager.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoServiceUtils.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoSurfaceDeformableBodyInputContainer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoTriangulationContainer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoVolumeDeformableBodyInputContainer.h
)
set(COOKING_UJITSO_SOURCE
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoCookingComputeService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoDeformableVolumeMeshInputContainer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoMeshCookingProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoMeshTriangulationProcessor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoProcessContext.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoProcessManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoResourceManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoSurfaceDeformableBodyInputContainer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoTriangulationContainer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ujitso/UjitsoVolumeDeformableBodyInputContainer.cpp
)
source_group(plugins\\ujitso FILES ${COOKING_UJITSO_HEADERS} ${COOKING_UJITSO_SOURCE})

# Check if ujitso SDK headers are available
set(_HAS_UJITSO FALSE)

# Ujitso headers may come from carb_sdk_plugins, kit_sdk_<config>, or wpruntime_deps.
# Priority order: CARB_SDK_DIR (explicit wperride) > WPRUNTIME_KIT_SDK_DIR (kit SDK
# bundled with this build) > WPRUNTIME_DEPS_DIR (fallback dep tree).
if(DEFINED CARB_SDK_DIR AND EXISTS "${CARB_SDK_DIR}/include/carb/ujitso")
    set(_HAS_UJITSO TRUE)
elseif(DEFINED WPRUNTIME_KIT_SDK_DIR AND EXISTS "${WPRUNTIME_KIT_SDK_DIR}/dev/include/carb/ujitso")
    set(_HAS_UJITSO TRUE)
elseif(DEFINED WPRUNTIME_DEPS_DIR AND EXISTS "${WPRUNTIME_DEPS_DIR}/include/carb/ujitso")
    set(_HAS_UJITSO TRUE)
endif()

if(_HAS_UJITSO)
    message(STATUS "omni.physx.cooking: Ujitso SDK found — building with ujitso support")
else()
    message(STATUS "omni.physx.cooking: Ujitso SDK not found — building without ujitso support")
endif()

# --- Create shared library (Carbonite plugin) ---
add_library(WpruntimePhysXCooking SHARED
    ${COOKING_PLUGIN_HEADERS}
    ${COOKING_PLUGIN_SOURCE}
    $<$<BOOL:${_HAS_UJITSO}>:${COOKING_UJITSO_HEADERS}>
    $<$<BOOL:${_HAS_UJITSO}>:${COOKING_UJITSO_SOURCE}>
)

set_property(TARGET WpruntimePhysXCooking PROPERTY FOLDER "Runtime/PhysXCooking")

set_target_properties(WpruntimePhysXCooking PROPERTIES
    OUTPUT_NAME "omni.physx.cooking.plugin"
)

# RTTI and exceptions enabled (matching old premake)
if(NOT WIN32)
    target_compile_options(WpruntimePhysXCooking PRIVATE -fexceptions -frtti -fPIC)
endif()

if(NOT _HAS_UJITSO)
    target_compile_definitions(WpruntimePhysXCooking PRIVATE WPRUNTIME_NO_UJITSO=1)
endif()

# Include directories
target_include_directories(WpruntimePhysXCooking
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins          # internal headers
        ${WPRUNTIME_ROOT_DIR}/include                 # <omni/physx/IPhysxCookingService.h> etc.
        ${WPRUNTIME_ROOT_DIR}/include/private         # <private/omni/physx/...>
        ${WPRUNTIME_ROOT_DIR}/source/pch              # UsdPCH.h
        ${WPRUNTIME_ROOT_DIR}/source/common/include   # <common/utilities/...>
)

# External dependencies — SYSTEM includes to suppress third-party warnings
wpruntime_add_external_system_includes(WpruntimePhysXCooking)

# Compile definitions
target_compile_definitions(WpruntimePhysXCooking PRIVATE
    "PX_PHYSX_STATIC_LIB"
    "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
)

# Link dependencies
target_link_libraries(WpruntimePhysXCooking
    PRIVATE WpruntimeCommon
)

if(DEFINED CARB_SDK_DIR)
    set(_CARB_LIB_DIR "${CARB_SDK_DIR}/_build/${CARB_PLATFORM_DIR}")
    target_link_directories(WpruntimePhysXCooking PRIVATE
        ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
    )
    target_link_libraries(WpruntimePhysXCooking PRIVATE carb)
endif()

# physicsSchemaTools + physxSchema libraries
if(DEFINED USD_EXT_PHYSICS_DIR AND EXISTS "${USD_EXT_PHYSICS_DIR}/lib")
    target_link_directories(WpruntimePhysXCooking PRIVATE
        ${USD_EXT_PHYSICS_DIR}/lib
    )
    target_link_libraries(WpruntimePhysXCooking PRIVATE physicsSchemaTools physxSchema)
endif()

# USD, TBB, Python libraries (matching premake extension_usd_deps)
wpruntime_link_usd_deps(WpruntimePhysXCooking)

# PhysX static libraries
wpruntime_link_physx_static_libs(WpruntimePhysXCooking FULL)

# Precompiled header
target_precompile_headers(WpruntimePhysXCooking PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
)

# --- Python bindings (optional) ---
if(WPRUNTIME_ENABLE_PYTHON_BINDINGS)
    set(COOKING_BINDINGS_SOURCE
        ${CMAKE_CURRENT_SOURCE_DIR}/bindings/BindingsPhysXCooking.cpp
    )
    source_group(bindings FILES ${COOKING_BINDINGS_SOURCE})

    add_library(WpruntimePhysXCookingBindings SHARED
        ${COOKING_BINDINGS_SOURCE}
    )

    set_property(TARGET WpruntimePhysXCookingBindings PROPERTY FOLDER "Runtime/PhysXCooking")

    set_target_properties(WpruntimePhysXCookingBindings PROPERTIES
        OUTPUT_NAME "_physxCooking"
        PREFIX ""
    )
    if(WIN32)
        set_target_properties(WpruntimePhysXCookingBindings PROPERTIES SUFFIX ".pyd")
    else()
        set_target_properties(WpruntimePhysXCookingBindings PROPERTIES SUFFIX ".so")
    endif()

    target_include_directories(WpruntimePhysXCookingBindings PRIVATE
        ${WPRUNTIME_ROOT_DIR}/include
        ${WPRUNTIME_ROOT_DIR}/include/private
        ${WPRUNTIME_ROOT_DIR}/source/pch
        ${WPRUNTIME_ROOT_DIR}/source/common/include
    )

    # External dependencies — SYSTEM includes to suppress third-party warnings
    wpruntime_add_external_system_includes(WpruntimePhysXCookingBindings)

    target_compile_definitions(WpruntimePhysXCookingBindings PRIVATE
        "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
    )

    if(NOT WIN32)
        target_compile_options(WpruntimePhysXCookingBindings PRIVATE -fexceptions -frtti -fPIC)
    endif()

    if(DEFINED CARB_SDK_DIR)
        target_link_directories(WpruntimePhysXCookingBindings PRIVATE
            ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
        )
        target_link_libraries(WpruntimePhysXCookingBindings PRIVATE carb)
    endif()

    # Python + USD boost::python libraries
    wpruntime_link_bindings_deps(WpruntimePhysXCookingBindings)

    # Precompiled header for bindings too (includes UsdPCH.h)
    target_precompile_headers(WpruntimePhysXCookingBindings PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
    )

    # Install bindings
    install(
        TARGETS WpruntimePhysXCookingBindings
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION bin
    )
endif()

# Install rules
install(
    TARGETS WpruntimePhysXCooking
    EXPORT WpruntimePhysXCooking
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION bin
    ARCHIVE DESTINATION lib
)
