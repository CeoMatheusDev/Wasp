# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physics.tensors")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/${EXT_NAME}")
set(EXT_PYTHON_NS "omni/physics/tensors")

# Direct wpruntime plugin output to extension bin/ directory
wpexts_set_output_directory(WpruntimePhysicsTensors "${EXT_DIR}/bin")
add_dependencies(wpexts_runtime_libs WpruntimePhysicsTensors)

# Direct wpruntime Python bindings to extension bindings/ directory
if(TARGET WpruntimePhysicsTensorsBindings)
    wpexts_set_output_directory(WpruntimePhysicsTensorsBindings "${EXT_DIR}/${EXT_PYTHON_NS}/bindings")
    add_dependencies(wpexts_runtime_libs WpruntimePhysicsTensorsBindings)
endif()

# Static extension content
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/config" "${EXT_DIR}/config")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/data"   "${EXT_DIR}/data")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/docs"   "${EXT_DIR}/docs")

# Python source from wpruntime — flat directory with many individual files
set(_WPRUNTIME_PYTHON "${WPRUNTIME_DIR}/source/${EXT_NAME}/python")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/__init__.py"        "${EXT_DIR}/${EXT_PYTHON_NS}/__init__.py")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/api.py"             "${EXT_DIR}/${EXT_PYTHON_NS}/api.py")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/extension.py"       "${EXT_DIR}/${EXT_PYTHON_NS}/extension.py")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/frontend_base.py"   "${EXT_DIR}/${EXT_PYTHON_NS}/frontend_base.py")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/frontend_np.py"     "${EXT_DIR}/${EXT_PYTHON_NS}/frontend_np.py")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/frontend_tf.py"     "${EXT_DIR}/${EXT_PYTHON_NS}/frontend_tf.py")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/frontend_torch.py"  "${EXT_DIR}/${EXT_PYTHON_NS}/frontend_torch.py")
wpexts_prebuild_copy("${_WPRUNTIME_PYTHON}/frontend_warp.py"   "${EXT_DIR}/${EXT_PYTHON_NS}/frontend_warp.py")
wpexts_prebuild_link("${_WPRUNTIME_PYTHON}/tests"              "${EXT_DIR}/${EXT_PYTHON_NS}/tests")
