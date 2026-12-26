# SPDX-FileCopyrightText: Copyright (c) 2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0

set(EXT_NAME "omni.physx.supportui")
set(EXT_DIR "${WPEXTS_EXTS_PHYSICS_DIR}/${EXT_NAME}")
set(EXT_PYTHON_NS "omni/physxsupportui")

# Prebuild
wpexts_prebuild_copy("${CMAKE_CURRENT_SOURCE_DIR}/python/__init__.py" "${EXT_DIR}/${EXT_PYTHON_NS}/__init__.py")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/config"         "${EXT_DIR}/config")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/data"           "${EXT_DIR}/data")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/docs"           "${EXT_DIR}/docs")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/python/scripts" "${EXT_DIR}/${EXT_PYTHON_NS}/scripts")
wpexts_prebuild_link("${CMAKE_CURRENT_SOURCE_DIR}/resources"      "${EXT_DIR}/resources")
wpexts_prebuild_link("${WPEXTS_ROOT_DIR}/data/images/omni.physx.placement" "${EXT_DIR}/icons")
wpexts_prebuild_link("${WPRUNTIME_DIR}/source/common/python/ifacecache" "${EXT_DIR}/${EXT_PYTHON_NS}/ifacecache")

# Plugin
file(GLOB_RECURSE _PLUGIN_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/plugins/*.cpp")
wpexts_add_carbonite_plugin(omni.physx.supportui.plugin
    SOURCES ${_PLUGIN_SRCS}
    OUTPUT_NAME "omni.physx.supportui.plugin"
    OUTPUT_DIR "${EXT_DIR}/bin"
)
wpruntime_link_usd_deps(omni.physx.supportui.plugin)
wpruntime_link_physx_static_libs(omni.physx.supportui.plugin FULL)
wpexts_link_omniui_deps(omni.physx.supportui.plugin)
wpexts_link_imgui_deps(omni.physx.supportui.plugin)
target_include_directories(omni.physx.supportui.plugin PRIVATE
    ${WPEXTS_KIT_SDK_INCLUDES}
    ${WPEXTS_TARGET_DEPS}/client-library/include
    ${WPEXTS_KIT_SDK_DIR}/dev/fabric/include
    ${WPEXTS_TARGET_DEPS}/gsl/include
)
target_link_libraries(omni.physx.supportui.plugin PRIVATE
    WpruntimeCommon
    physxSchema
    omni.usd
    carb
    omni.ui
    omni.ui.scene
)
if(DEFINED USD_EXT_PHYSICS_DIR AND EXISTS "${USD_EXT_PHYSICS_DIR}/lib")
    target_link_directories(omni.physx.supportui.plugin PRIVATE ${USD_EXT_PHYSICS_DIR}/lib)
endif()
wpexts_link_kit_ext_libs(omni.physx.supportui.plugin "omni.usd.core")

# Bindings
file(GLOB _BINDINGS_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/bindings/*.cpp")
wpexts_add_python_bindings(omni.physx.supportui.python
    SOURCES ${_BINDINGS_SRCS}
    OUTPUT_NAME "_physxSupportUi"
    OUTPUT_DIR "${EXT_DIR}/${EXT_PYTHON_NS}/bindings"
)
wpruntime_link_usd_deps(omni.physx.supportui.python)
wpexts_link_omniui_deps(omni.physx.supportui.python)
target_include_directories(omni.physx.supportui.python PRIVATE
    ${WPEXTS_KIT_SDK_INCLUDES}
)
target_link_libraries(omni.physx.supportui.python PRIVATE omni.ui omni.ui.scene)

# Test runner scripts
wpexts_define_physics_test_experience(${EXT_NAME} DIR "extsPhysicsRepo")
wpexts_define_etm_test_experience(${EXT_NAME})
