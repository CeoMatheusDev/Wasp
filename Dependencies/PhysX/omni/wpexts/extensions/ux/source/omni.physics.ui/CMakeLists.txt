# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physics.ui")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_REPO_DIR}/${EXT_NAME}")
set(EXT_PYTHON_NS "omni/physics/ui")

# Prebuild
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/config"       "${EXT_DIR}/config")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/data/images"  "${EXT_DIR}/data/images")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/docs"         "${EXT_DIR}/docs")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/python"       "${EXT_DIR}/${EXT_PYTHON_NS}")
wpexts_prebuild_link("${WPEXTS_ROOT_DIR}/data/icons/omni.physics.ui"   "${EXT_DIR}/icons")
wpexts_prebuild_link("${WPEXTS_ROOT_DIR}/data/tests/omni.physics.ui"   "${EXT_DIR}/data/tests")

# Test runner scripts
wpexts_define_physics_test_experience(${EXT_NAME})
wpexts_define_etm_test_experience(${EXT_NAME})
