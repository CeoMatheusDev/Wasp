# SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: LicenseRef-NvidiaProprietary

# --- Plugin headers (private) ---
set(CONVEXDECOMP_PLUGIN_HEADERS
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FM.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/JobSystem.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/MergeConvexHulls.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Qh.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/QhBounds3.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/QhMath.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/QhPreprocessor.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/QhVec3.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Quantizer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/QuickHull.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/RaycastMesh.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ScopedTime.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ShrinkWrap.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/SimpleMesh.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/SphereApprox.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/TriangulateUsdMeshPrim.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Vector.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Voxel.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/VoxelFillMode.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/VoxelTriMesh.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/aabb.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/vcd.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Volume.h
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/voxelize.h
)
source_group(plugins FILES ${CONVEXDECOMP_PLUGIN_HEADERS})

# --- Plugin sources ---
set(CONVEXDECOMP_PLUGIN_SOURCE
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ConvexDecomposition.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FM.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/JobSystem.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/MergeConvexHulls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Quantizer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/QuickHull.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/RaycastMesh.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/ShrinkWrap.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/TriangulateUsdMeshPrim.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/Volume.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/VoxelTriMesh.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/aabb.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/vcd.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugins/voxelize.cpp
)
source_group(source FILES ${CONVEXDECOMP_PLUGIN_SOURCE})

# --- Public header ---
set(CONVEXDECOMP_PUBLIC_HEADERS
    ${WPRUNTIME_ROOT_DIR}/include/omni/convexdecomposition/ConvexDecomposition.h
)
source_group(include FILES ${CONVEXDECOMP_PUBLIC_HEADERS})

# --- Create shared library (Carbonite plugin) ---
add_library(WpruntimeConvexDecomposition SHARED
    ${CONVEXDECOMP_PUBLIC_HEADERS}
    ${CONVEXDECOMP_PLUGIN_HEADERS}
    ${CONVEXDECOMP_PLUGIN_SOURCE}
)

set_property(TARGET WpruntimeConvexDecomposition PROPERTY FOLDER "Runtime/ConvexDecomposition")

set_target_properties(WpruntimeConvexDecomposition PROPERTIES
    OUTPUT_NAME "omni.convexdecomposition.plugin"
)

# RTTI and exceptions enabled (matching old premake)
if(NOT WIN32)
    target_compile_options(WpruntimeConvexDecomposition PRIVATE -fexceptions -frtti -fPIC)
endif()

# Include directories
target_include_directories(WpruntimeConvexDecomposition
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins          # internal headers
        ${WPRUNTIME_ROOT_DIR}/include                 # <omni/convexdecomposition/...>
        ${WPRUNTIME_ROOT_DIR}/source/pch              # UsdPCH.h
        ${WPRUNTIME_ROOT_DIR}/source/common/include   # <common/utilities/...>
)

# External dependencies — SYSTEM includes to suppress third-party warnings
wpruntime_add_external_system_includes(WpruntimeConvexDecomposition)

# Compile definitions
target_compile_definitions(WpruntimeConvexDecomposition PRIVATE
    "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
)

# Link dependencies
target_link_libraries(WpruntimeConvexDecomposition
    PRIVATE WpruntimeCommon
)

if(DEFINED CARB_SDK_DIR)
    set(_CARB_LIB_DIR "${CARB_SDK_DIR}/_build/${CARB_PLATFORM_DIR}")
    target_link_directories(WpruntimeConvexDecomposition PRIVATE
        ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
    )
    target_link_libraries(WpruntimeConvexDecomposition PRIVATE carb)
endif()

# USD, TBB, Python libraries (matching premake extension_usd_deps)
wpruntime_link_usd_deps(WpruntimeConvexDecomposition)

# Platform-specific: suppress -Wstrict-aliasing for FM.cpp on Linux
if(NOT WIN32)
    set_source_files_properties(
        ${CMAKE_CURRENT_SOURCE_DIR}/plugins/FM.cpp
        PROPERTIES COMPILE_OPTIONS "-Wno-strict-aliasing"
    )
endif()

# Precompiled header
target_precompile_headers(WpruntimeConvexDecomposition PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
)

# --- Python bindings (optional) ---
if(WPRUNTIME_ENABLE_PYTHON_BINDINGS)
    set(CONVEXDECOMP_BINDINGS_SOURCE
        ${CMAKE_CURRENT_SOURCE_DIR}/bindings/BindingsConvexDecompositionPython.cpp
    )
    source_group(bindings FILES ${CONVEXDECOMP_BINDINGS_SOURCE})

    add_library(WpruntimeConvexDecompositionBindings SHARED
        ${CONVEXDECOMP_BINDINGS_SOURCE}
    )

    set_property(TARGET WpruntimeConvexDecompositionBindings PROPERTY FOLDER "Runtime/ConvexDecomposition")

    set_target_properties(WpruntimeConvexDecompositionBindings PROPERTIES
        OUTPUT_NAME "_convexdecomposition"
        PREFIX ""
    )
    if(WIN32)
        set_target_properties(WpruntimeConvexDecompositionBindings PROPERTIES SUFFIX ".pyd")
    else()
        set_target_properties(WpruntimeConvexDecompositionBindings PROPERTIES SUFFIX ".so")
    endif()

    target_include_directories(WpruntimeConvexDecompositionBindings PRIVATE
        ${WPRUNTIME_ROOT_DIR}/include
        ${WPRUNTIME_ROOT_DIR}/source/common/include
    )

    # External dependencies — SYSTEM includes to suppress third-party warnings
    wpruntime_add_external_system_includes(WpruntimeConvexDecompositionBindings)

    target_compile_definitions(WpruntimeConvexDecompositionBindings PRIVATE
        "carb_eventdispatcher_IEventDispatcher=CARB_HEXVERSION(1, 4)"
    )

    if(NOT WIN32)
        target_compile_options(WpruntimeConvexDecompositionBindings PRIVATE -fexceptions -frtti -fPIC)
    endif()

    if(DEFINED CARB_SDK_DIR)
        target_link_directories(WpruntimeConvexDecompositionBindings PRIVATE
            ${_CARB_LIB_DIR}/${WPRUNTIME_CARB_CONFIG}
        )
        target_link_libraries(WpruntimeConvexDecompositionBindings PRIVATE carb)
    endif()

    # Python + USD boost::python libraries
    wpruntime_link_bindings_deps(WpruntimeConvexDecompositionBindings)

    # Install bindings
    install(
        TARGETS WpruntimeConvexDecompositionBindings
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION bin
    )
endif()

# Install rules
install(FILES
    ${WPRUNTIME_ROOT_DIR}/include/omni/convexdecomposition/ConvexDecomposition.h
    DESTINATION include/omni/convexdecomposition
)

install(
    TARGETS WpruntimeConvexDecomposition
    EXPORT WpruntimeConvexDecomposition
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION bin
    ARCHIVE DESTINATION lib
)
