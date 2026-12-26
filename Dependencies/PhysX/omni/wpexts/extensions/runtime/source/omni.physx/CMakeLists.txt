# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physx")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/${EXT_NAME}")
set(EXT_PYTHON_NS "omni/physx")

# Direct wpruntime plugin output to extension bin/ directory
wpexts_set_output_directory(WpruntimePhysX "${EXT_DIR}/bin")
add_dependencies(wpexts_runtime_libs WpruntimePhysX)

# PVDRuntime is built/copied by WpruntimePhysXGpu into omni.physx.gpu/bin/,
# but omni.physx extension.toml declares it as a native.library in its own bin/.
set(_GPU_EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/omni.physx.gpu")
if(WIN32)
    set(_PVDRUNTIME_NAME "PVDRuntime_64.dll")
else()
    set(_PVDRUNTIME_NAME "libPVDRuntime_64.so")
endif()
add_custom_target(omni.physx.pvdruntime_copy ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_GPU_EXT_DIR}/bin/${_PVDRUNTIME_NAME}"
        "${EXT_DIR}/bin/${_PVDRUNTIME_NAME}"
    COMMENT "Copying ${_PVDRUNTIME_NAME} to omni.physx extension"
    DEPENDS WpruntimePhysXGpu
)

# Direct wpruntime Python bindings to extension bindings/ directory
if(TARGET WpruntimePhysXBindings)
    wpexts_set_output_directory(WpruntimePhysXBindings "${EXT_DIR}/${EXT_PYTHON_NS}/bindings")
    add_dependencies(wpexts_runtime_libs WpruntimePhysXBindings)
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
