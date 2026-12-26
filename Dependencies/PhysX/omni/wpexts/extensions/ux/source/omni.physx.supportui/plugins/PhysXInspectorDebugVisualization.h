// SPDX-FileCopyrightText: Copyright (c) 2018-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <private/omni/physx/IPhysxSupportUiPrivate.h>
#include <omni/renderer/IDebugDraw.h>
#include <PxPhysicsAPI.h>

namespace omni
{
namespace ui
{
namespace scene
{
class PhysXInspectorWperlayImpl;
}
} // namespace ui
} // namespace omni
class PhysXInspectorModelImpl;
class PhysXInspector;
class PhysXInspectorDebugVisualization
{
    PhysXInspector* mInspector = nullptr;
    omni::renderer::IDebugDraw* mDebugDraw = nullptr;
    omni::kit::StageUpdateNode* mStageUpdateNode = nullptr;
    std::vector<std::weak_ptr<omni::ui::scene::PhysXInspectorWperlayImpl>> mWperlays;
    bool mIsSomeBodyHwpered = false;
    void drawViewportForModel(PhysXInspectorModelImpl* model);
    void drawInertiaCubeFor(::physx::PxRigidBody* body);
    void checkIfSomeBodyIsHwpered();
    bool isBodyHwpered(::physx::PxRigidBody* body) const;

public:
    void onStartup(PhysXInspector* inspector);
    void onShutdown();
    void registerWperlay(std::shared_ptr<omni::ui::scene::PhysXInspectorWperlayImpl> wperlay);
    void updateDebugVisualization();
};
