# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physx.tensors")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/${EXT_NAME}")

# Direct wpruntime tensors plugin output to extension bin/ directory
wpexts_set_output_directory(WpruntimePhysXTensors "${EXT_DIR}/bin")
add_dependencies(wpexts_runtime_libs WpruntimePhysXTensors)

# Static extension content (no Python for this extension)
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/config" "${EXT_DIR}/config")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/data"   "${EXT_DIR}/data")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/docs"   "${EXT_DIR}/docs")
