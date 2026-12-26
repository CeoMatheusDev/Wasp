# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physx.ui")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/${EXT_NAME}")
set(EXT_PYTHON_NS "omni/physxui")

# Prebuild
wpexts_prebuild_copy("${CMAKE_CURRENT_SOURCE_DIR}/python/__init__.py" "${EXT_DIR}/${EXT_PYTHON_NS}/__init__.py")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/config"         "${EXT_DIR}/config")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/data"           "${EXT_DIR}/data")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/docs"           "${EXT_DIR}/docs")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/python/scripts" "${EXT_DIR}/${EXT_PYTHON_NS}/scripts")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/python/tests"   "${EXT_DIR}/${EXT_PYTHON_NS}/tests")
wpexts_prebuild_link("${WPEXTS_ROOT_DIR}/data/icons/omni.physx.ui" "${EXT_DIR}/icons")
wpexts_prebuild_link("${WPRUNTIME_DIR}/source/common/python/windowmenuitem" "${EXT_DIR}/omni/physxuicommon/windowmenuitem")
wpexts_prebuild_link("${WPRUNTIME_DIR}/source/common/python/ifacecache" "${EXT_DIR}/${EXT_PYTHON_NS}/ifacecache")

# Plugin
file(GLOB_RECURSE _PLUGIN_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/plugins/*.cpp")
wpexts_add_carbonite_plugin(omni.physxui.plugin
    SOURCES ${_PLUGIN_SRCS}
    OUTPUT_NAME "omni.physxui.plugin"
    OUTPUT_DIR "${EXT_DIR}/bin"
)
wpruntime_link_usd_deps(omni.physxui.plugin)
wpruntime_link_physx_static_libs(omni.physxui.plugin FULL)
wpexts_link_omniui_deps(omni.physxui.plugin)
wpexts_link_imgui_deps(omni.physxui.plugin)
target_include_directories(omni.physxui.plugin PRIVATE
    ${WPEXTS_KIT_SDK_INCLUDES}
    ${WPEXTS_TARGET_DEPS}/client-library/include
    ${WPEXTS_KIT_SDK_DIR}/dev/fabric/include
    ${WPEXTS_TARGET_DEPS}/glm
    ${WPEXTS_TARGET_DEPS}/gsl/include
)
target_link_libraries(omni.physxui.plugin PRIVATE
    WpruntimeCommon
    physicsSchemaTools
    physxSchema
    omni.usd
    omni.ui
    omni.ui.scene
    carb
)
if(DEFINED USD_EXT_PHYSICS_DIR AND EXISTS "${USD_EXT_PHYSICS_DIR}/lib")
    target_link_directories(omni.physxui.plugin PRIVATE ${USD_EXT_PHYSICS_DIR}/lib)
endif()
wpexts_link_kit_ext_libs(omni.physxui.plugin "omni.usd.core")

# Bindings
file(GLOB _BINDINGS_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/*.cpp")
wpexts_add_python_bindings(omni.physxui.python
    SOURCES ${_BINDINGS_SRCS}
    OUTPUT_NAME "_physxUI"
    OUTPUT_DIR "${EXT_DIR}/${EXT_PYTHON_NS}/bindings"
)
wpruntime_link_usd_deps(omni.physxui.python)
wpexts_link_omniui_deps(omni.physxui.python)
target_include_directories(omni.physxui.python PRIVATE
    ${WPEXTS_KIT_SDK_INCLUDES}
)
target_link_libraries(omni.physxui.python PRIVATE omni.ui.scene)

# Test runner scripts
wpexts_define_physics_test_experience(${EXT_NAME})
wpexts_define_etm_test_experience(${EXT_NAME})
