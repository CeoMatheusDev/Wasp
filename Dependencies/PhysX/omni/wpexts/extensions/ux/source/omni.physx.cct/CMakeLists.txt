# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physx.cct")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/${EXT_NAME}")
set(EXT_PYTHON_NS "omni/physxcct")

# Prebuild
wpexts_prebuild_copy("${CMAKE_CURRENT_SOURCE_DIR}/python/__init__.py" "${EXT_DIR}/${EXT_PYTHON_NS}/__init__.py")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/config"         "${EXT_DIR}/config")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/data"           "${EXT_DIR}/data")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/docs"           "${EXT_DIR}/docs")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/python/scripts" "${EXT_DIR}/${EXT_PYTHON_NS}/scripts")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/nodes"          "${EXT_DIR}/${EXT_PYTHON_NS}/ogn/nodes")
wpexts_prebuild_link("${WPRUNTIME_DIR}/source/common/python/ifacecache" "${EXT_DIR}/${EXT_PYTHON_NS}/ifacecache")

# ---------------------------------------------------------------------------
# OGN code generation (Python-only nodes — no C++ headers needed for plugin)
# ---------------------------------------------------------------------------
wpexts_generate_ogn(omni.physx.cct
    NODES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/nodes"
    EXTENSION "omni.physx.cct"
    MODULE "omni.physxcct"
    PYTHON_DIR "${EXT_DIR}/${EXT_PYTHON_NS}/ogn"
    DOCS_DIR "${EXT_DIR}/ogn/docs"
    TESTS_DIR "${EXT_DIR}/${EXT_PYTHON_NS}/ogn/tests"
    USD_DIR "${EXT_DIR}/${EXT_PYTHON_NS}/ogn/tests/usd"
)

# ---------------------------------------------------------------------------
# Plugin: omni.physx.cct.plugin
# ---------------------------------------------------------------------------
file(GLOB_RECURSE _PLUGIN_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/plugins/*.cpp")
wpexts_add_carbonite_plugin(omni.physx.cct.plugin
    SOURCES ${_PLUGIN_SRCS}
    OUTPUT_NAME "omni.physx.cct.plugin"
    OUTPUT_DIR "${EXT_DIR}/bin"
)

# USD dependencies
wpruntime_link_usd_deps(omni.physx.cct.plugin)

# PhysX SDK — CCT only needs PhysXCharacterKinematic + core libs
wpruntime_link_physx_static_libs(omni.physx.cct.plugin FULL)

target_include_directories(omni.physx.cct.plugin PRIVATE
    ${WPEXTS_KIT_SDK_INCLUDES}
)

# Link libraries
target_link_libraries(omni.physx.cct.plugin PRIVATE
    physxSchema
    omni.usd
)

if(DEFINED USD_EXT_PHYSICS_DIR AND EXISTS "${USD_EXT_PHYSICS_DIR}/lib")
    target_link_directories(omni.physx.cct.plugin PRIVATE ${USD_EXT_PHYSICS_DIR}/lib)
endif()
wpexts_link_kit_ext_libs(omni.physx.cct.plugin "omni.usd.core")

# ---------------------------------------------------------------------------
# Python bindings: _physxCct
# ---------------------------------------------------------------------------
file(GLOB _BINDINGS_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/*.cpp")
wpexts_add_python_bindings(omni.physx.cct.python
    SOURCES ${_BINDINGS_SRCS}
    OUTPUT_NAME "_physxCct"
    OUTPUT_DIR "${EXT_DIR}/${EXT_PYTHON_NS}/bindings"
)

# Test runner scripts
wpexts_define_physics_test_experience(${EXT_NAME})
wpexts_define_etm_test_experience(${EXT_NAME})
