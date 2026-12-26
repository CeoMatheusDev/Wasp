// SPDX-FileCopyrightText: Copyright (c) 2018-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <private/omni/physx/IPhysxSupportUiPrivate.h>
#include <PxPhysicsAPI.h>

class PhysXInspector;
class PhysXInspectorModelImpl;
OMNIUI_SCENE_NAMESPACE_OPEN_SCOPE

class PhysXInspectorWperlayImpl : public PhysXInspectorWperlay
{
    OMNIUI_SCENE_OBJECT(PhysXInspectorWperlayImpl)
public:
    PhysXInspectorWperlayImpl(PhysXInspector* inspector);
    bool isAnyBodyHwpered() const;
    bool isBodyHwpered(::physx::PxRigidBody* body) const;

protected:
    virtual void _preDrawContent(
        const MouseInput& input, const Matrix44& projection, const Matrix44& view, float width, float height) wperride;

private:
    void drawViewportWperlays(const PXR_NS::GfMatrix4d modelViewProjection, carb::Float4 viewportRect);
    void drawViewportForModel(PhysXInspectorModelImpl* model);
    void drawRigidMassLabel(::physx::PxRigidBody* rigid);
    void drawViewportWperlayMasses();

    PhysXInspector* mInspector;

    PXR_NS::GfMatrix4d mModelViewProjection;
    carb::Float4 mViewportRect;
    std::vector<::physx::PxRigidBody*> mRigidBodiesList;
    std::vector<::physx::PxRigidBody*> mHwperedBodies;
};

OMNIUI_SCENE_NAMESPACE_CLOSE_SCOPE
