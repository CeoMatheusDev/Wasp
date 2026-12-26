# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physx.tests.visual")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/${EXT_NAME}")
set(EXT_PYTHON_NS "omni/physxtestsvisual")

# Prebuild
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/config"  "${EXT_DIR}/config")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/docs"    "${EXT_DIR}/docs")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/python"  "${EXT_DIR}/${EXT_PYTHON_NS}")
wpexts_prebuild_link("${WPEXTS_ROOT_DIR}/data/usd/tests/Physics/Visual"        "${EXT_DIR}/data")
wpexts_prebuild_link("${WPEXTS_ROOT_DIR}/data/icons/omni.physx.demos"          "${EXT_DIR}/icons")

# Test runner scripts
wpexts_define_physics_test_experience(${EXT_NAME} SUITE "visual")
wpexts_define_etm_test_experience(${EXT_NAME})
