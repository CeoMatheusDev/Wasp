# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physx.fabric")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/${EXT_NAME}")
set(EXT_PYTHON_NS "omni/physxfabric")

# Direct wpruntime plugin output to extension bin/ directory
wpexts_set_output_directory(WpruntimePhysXFabric "${EXT_DIR}/bin")
add_dependencies(wpexts_runtime_libs WpruntimePhysXFabric)

# Direct wpruntime Python bindings to extension bindings/ directory
if(TARGET WpruntimePhysXFabricBindings)
    wpexts_set_output_directory(WpruntimePhysXFabricBindings "${EXT_DIR}/${EXT_PYTHON_NS}/bindings")
    add_dependencies(wpexts_runtime_libs WpruntimePhysXFabricBindings)
endif()

# Static extension content
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/config" "${EXT_DIR}/config")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/data"   "${EXT_DIR}/data")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/docs"   "${EXT_DIR}/docs")

# Python source from wpruntime
set(_WPRUNTIME_PYTHON "${WPRUNTIME_DIR}/source/${EXT_NAME}/python")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/__init__.py" "${EXT_DIR}/${EXT_PYTHON_NS}/__init__.py")
wpexts_prebuild_link("${_WPRUNTIME_PYTHON}/scripts"     "${EXT_DIR}/${EXT_PYTHON_NS}/scripts")
wpexts_prebuild_link("${_WPRUNTIME_PYTHON}/tests"        "${EXT_DIR}/${EXT_PYTHON_NS}/tests")
wpexts_prebuild_link("${WPRUNTIME_DIR}/source/common/python/ifacecache" "${EXT_DIR}/${EXT_PYTHON_NS}/ifacecache")

# Test runner scripts
wpexts_define_physics_test_experience(${EXT_NAME})
