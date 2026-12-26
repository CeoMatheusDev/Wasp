# SPDX-FileCopyrightText: Copyright (c) 2025-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: LicenseRef-NvidiaProprietary

# Collect header files (public API)
set(COMMON_HEADERS
    # foundation
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation/Algorithms.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation/Allocator.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation/Preprocessor.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation/TypeCast.h
    # ui
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/ui/ImguiDrawingUtils.h
    # utilities
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/CudaHelpers.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/Defer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/LockingList.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/MemoryMacros.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/MemoryUtilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/OmniPhysXUtilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/PhysXErrorCallback.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/PrimHierarchyStorage.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/PrimUtilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/pyboost11.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/UsdMaterialParsing.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/Utilities.h
)
source_group(include FILES ${COMMON_HEADERS})

# Collect source files
set(COMMON_SOURCE
    ${CMAKE_CURRENT_SOURCE_DIR}/source/foundation/Allocator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ui/ImguiDrawingUtils.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/utilities/PhysXErrorCallback.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/utilities/PrimHierarchyStorage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/utilities/PrimUtilities.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/source/utilities/UsdMaterialParsing.cpp
)
source_group(source FILES ${COMMON_SOURCE})

# PCH files
set(COMMON_PCH
    ${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h
    ${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.cpp
)
source_group(pch FILES ${COMMON_PCH})

# Create the static library (matching old premake "foundation" target)
add_library(WpruntimeCommon STATIC
    ${COMMON_HEADERS}
    ${COMMON_SOURCE}
    ${COMMON_PCH}
)

set_property(TARGET WpruntimeCommon PROPERTY FOLDER "Runtime/Common")

# RTTI enabled (matching old premake config)
set_target_properties(WpruntimeCommon PROPERTIES
    OUTPUT_NAME "WpruntimeCommon"
)

# Include directories
target_include_directories(WpruntimeCommon
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include             # <common/foundation/...>, <common/utilities/...>, <common/ui/...>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation
        ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities
        ${CMAKE_CURRENT_SOURCE_DIR}/include/common/ui
        ${WPRUNTIME_ROOT_DIR}/source/pch                # UsdPCH.h
        ${WPRUNTIME_ROOT_DIR}/include                   # <omni/physx/...>, <omni/physics/...>
        ${WPRUNTIME_ROOT_DIR}/include/private           # <private/omni/...>
)

# External dependencies — SYSTEM includes to suppress third-party warnings
wpruntime_add_external_system_includes(WpruntimeCommon)

# Platform-specific settings
if(WIN32)
    # WpruntimeCommon.lib is consumed by both wpruntime (VS2022/v143) and wpexts
    # (VS2019/v142).  The VS2022 STL vectorizes std::find via __std_find_trivial_*
    # symbols that don't exist in the v142 runtime, causing LNK2019 in wpexts.
    # Disable vectorized STL algorithms so the .lib stays v142-compatible.
    target_compile_definitions(WpruntimeCommon PRIVATE _USE_STD_VECTOR_ALGORITHMS=0)
else()
    # Match old premake: exceptions on, fPIC, suppress some warnings
    target_compile_options(WpruntimeCommon PRIVATE -fexceptions -fPIC)
endif()

# Precompiled header: use UsdPCH.h for source files that include it
# The PCH is used by most .cpp files except Allocator.cpp
target_precompile_headers(WpruntimeCommon PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${WPRUNTIME_ROOT_DIR}/source/pch/UsdPCH.h>"
)

# Install rules - public headers (preserving directory structure)
install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation/Algorithms.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation/Allocator.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation/Preprocessor.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/foundation/TypeCast.h
    DESTINATION include/common/foundation
)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/ui/ImguiDrawingUtils.h
    DESTINATION include/common/ui
)

install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/CudaHelpers.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/Defer.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/LockingList.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/MemoryMacros.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/MemoryUtilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/OmniPhysXUtilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/PhysXErrorCallback.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/PrimHierarchyStorage.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/PrimUtilities.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/pyboost11.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/UsdMaterialParsing.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/common/utilities/Utilities.h
    DESTINATION include/common/utilities
)

install(
    TARGETS WpruntimeCommon
    EXPORT WpruntimeCommon
    ARCHIVE DESTINATION lib
)
