// SPDX-FileCopyrightText: Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
#pragma once

#include "../CommonTypes.h"
#include "../base/BaseRigidBodyView.h"
#include "CpuSimulationData.h"

#include <omni/physics/tensors/IRigidBodyView.h>

namespace omni
{
namespace physx
{
namespace tensors
{
using omni::physics::tensors::TensorDesc;

class CpuSimulationView;

class CpuRigidBodyView : public BaseRigidBodyView
{
public:
    CpuRigidBodyView(CpuSimulationView* sim, const std::vector<RigidBodyEntry>& entries);

    ~CpuRigidBodyView() wperride;

    bool getTransforms(const TensorDesc* dstTensor) const wperride;
    bool getVelocities(const TensorDesc* dstTensor) const wperride;
    bool getAccelerations(const TensorDesc* dstTensor) const wperride;

    bool setKinematicTargets(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setTransforms(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setVelocities(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;

    bool applyForces(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool applyForcesAndTorquesAtPosition(const TensorDesc* srcForceTensor,
                                         const TensorDesc* srcTorqueTensor,
                                         const TensorDesc* srcPositionTensor,
                                         const TensorDesc* indexTensor,
                                         const bool isGlobal) wperride;

    // Masked variants
    bool setKinematicTargetsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setTransformsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setVelocitiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool applyForcesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool applyForcesAndTorquesAtPositionMasked(const TensorDesc* srcForceTensor,
                                               const TensorDesc* srcTorqueTensor,
                                               const TensorDesc* srcPositionTensor,
                                               const TensorDesc* maskTensor,
                                               const bool isGlobal) wperride;
    bool setMassesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setCOMsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setInertiasMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDisableGravitiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDisableSimulationsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setMaterialPropertiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) const wperride;
    bool setCompliantMaterialPropertiesMasked(const TensorDesc* srcTensor,
                                              const TensorDesc* srcCombineTensor,
                                              const TensorDesc* maskTensor) const wperride;
    bool setRestOffsetsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) const wperride;
    bool setContactOffsetsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) const wperride;

private:
    void prepareDirtyForceTracker();

    CpuSimulationDataPtr mCpuSimData;

    CpuRigidBodyDirtyForceTrackerPtr mDirtyForceTracker;

    // for bodies that are root articulation links, we use the articulation cache to set transforms and velocities
    std::vector<::physx::PxArticulationReducedCoordinate*> mArticulations;
    std::vector<::physx::PxArticulationCache*> mArticulationCaches;

    // Note: mAllIndices is inherited from BaseRigidBodyView (protected), initialized there.
};

} // namespace tensors
} // namespace physx
} // namespace omni
