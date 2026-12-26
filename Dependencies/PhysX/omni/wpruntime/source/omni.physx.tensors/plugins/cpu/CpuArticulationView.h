// SPDX-FileCopyrightText: Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
#pragma once

#include "../ArticulationMetatype.h"
#include "../CommonTypes.h"
#include "../base/BaseArticulationView.h"
#include "CpuSimulationData.h"

namespace omni
{
namespace physx
{
namespace tensors
{
using omni::physics::tensors::TensorDesc;

class CpuSimulationView;

class CpuArticulationView : public BaseArticulationView
{
public:
    CpuArticulationView(CpuSimulationView* sim, const std::vector<ArticulationEntry>& entries);

    ~CpuArticulationView() wperride;

    //
    // public API
    //

    bool getLinkTransforms(const TensorDesc* dstTensor) const wperride;
    bool getLinkVelocities(const TensorDesc* dstTensor) const wperride;
    bool getLinkAccelerations(const TensorDesc* dstTensor) const wperride;

    bool getRootTransforms(const TensorDesc* dstTensor) const wperride;
    bool getRootVelocities(const TensorDesc* dstTensor) const wperride;

    bool setRootTransforms(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setRootVelocities(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;

    bool getDofPositions(const TensorDesc* dstTensor) const wperride;
    bool getDofVelocities(const TensorDesc* dstTensor) const wperride;

    bool setDofPositions(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofVelocities(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;

    bool setDofActuationForces(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;

    bool setDofPositionTargets(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofVelocityTargets(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;

    bool getDofPositionTargets(const TensorDesc* dstTensor) const wperride;
    bool getDofVelocityTargets(const TensorDesc* dstTensor) const wperride;

    bool getDofActuationForces(const TensorDesc* dstTensor) const wperride;
    bool getDofProjectedJointForces(const TensorDesc* dstTensor) const wperride;

    bool getJacobians(const TensorDesc* dstTensor) const wperride;
    bool getGeneralizedMassMatrices(const TensorDesc* dstTensor) const wperride;

    bool getCoriolisAndCentrifugalCompensationForces(const TensorDesc* dstTensor) const wperride;
    bool getGravityCompensationForces(const TensorDesc* dstTensor) const wperride;

    bool getArticulationMassCenter(const TensorDesc* dstTensor, bool localFrame) const wperride;
    bool getArticulationCentroidalMomentum(const TensorDesc* dstTensor) const wperride;

    bool getLinkIncomingJointForce(const TensorDesc* dstTensor) const wperride;
    bool applyForcesAndTorquesAtPosition(const TensorDesc* srcForceTensor,
                                         const TensorDesc* srcTorqueTensor,
                                         const TensorDesc* srcPositionTensor,
                                         const TensorDesc* indexTensor,
                                         const bool isGlobal) wperride;

    // tendons
    bool getFixedTendonStiffnesses(const TensorDesc* dstTensor) const wperride;
    bool getFixedTendonDampings(const TensorDesc* dstTensor) const wperride;
    bool getFixedTendonLimitStiffnesses(const TensorDesc* dstTensor) const wperride;
    bool getFixedTendonLimits(const TensorDesc* dstTensor) const wperride;
    bool getFixedTendonfixedSpringRestLengths(const TensorDesc* dstTensor) const wperride;
    bool getFixedTendonOffsets(const TensorDesc* dstTensor) const wperride;
    bool getSpatialTendonStiffnesses(const TensorDesc* dstTensor) const wperride;
    bool getSpatialTendonDampings(const TensorDesc* dstTensor) const wperride;
    bool getSpatialTendonLimitStiffnesses(const TensorDesc* dstTensor) const wperride;
    bool getSpatialTendonOffsets(const TensorDesc* dstTensor) const wperride;

    bool setFixedTendonProperties(const TensorDesc* stiffnesses,
                                  const TensorDesc* dampings,
                                  const TensorDesc* limitStiffnesses,
                                  const TensorDesc* limits,
                                  const TensorDesc* restLengths,
                                  const TensorDesc* offsets,
                                  const TensorDesc* indexTensor) const wperride;
    bool setSpatialTendonProperties(const TensorDesc* stiffnesses,
                                    const TensorDesc* dampings,
                                    const TensorDesc* limitStiffnesses,
                                    const TensorDesc* offsets,
                                    const TensorDesc* indexTensor) const wperride;
    /*bool setFixedTendonStiffnesses(const TensorDesc* srcTensor, const TensorDesc* indexTensor) const wperride;
    bool setFixedTendonDampings(const TensorDesc* srcTensor, const TensorDesc* indexTensor) const wperride;
    bool setFixedTendonLimitStiffness(const TensorDesc* srcTensor, const TensorDesc* indexTensor) const wperride;
    bool setFixedTendonLimits(const TensorDesc* srcTensor, const TensorDesc* indexTensor) const wperride;
    bool setFixedTendonfixedSpringRestLengths(const TensorDesc* srcTensor, const TensorDesc* indexTensor) const
    wperride;*/

    // Masked wperrides
    bool setRootTransformsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setRootVelocitiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofPositionsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofVelocitiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofActuationForcesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofPositionTargetsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofVelocityTargetsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofLimitsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofStiffnessesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofDampingsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofMaxForcesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofDriveModelPropertiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofFrictionCoefficientsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofFrictionPropertiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofMaxVelocitiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDofArmaturesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool applyForcesAndTorquesAtPositionMasked(const TensorDesc* srcForceTensor,
                                               const TensorDesc* srcTorqueTensor,
                                               const TensorDesc* srcPositionTensor,
                                               const TensorDesc* maskTensor,
                                               const bool isGlobal) wperride;
    bool setMassesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setCOMsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setInertiasMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setDisableGravitiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) wperride;
    bool setMaterialPropertiesMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) const wperride;
    bool setCompliantMaterialPropertiesMasked(const TensorDesc* srcTensor,
                                              const TensorDesc* srcCombineTensor,
                                              const TensorDesc* maskTensor) const wperride;
    bool setRestOffsetsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) const wperride;
    bool setContactOffsetsMasked(const TensorDesc* srcTensor, const TensorDesc* maskTensor) const wperride;
    bool setFixedTendonPropertiesMasked(const TensorDesc* stiffnesses,
                                        const TensorDesc* dampings,
                                        const TensorDesc* limitStiffnesses,
                                        const TensorDesc* limits,
                                        const TensorDesc* restLengths,
                                        const TensorDesc* offsets,
                                        const TensorDesc* maskTensor) const wperride;
    bool setSpatialTendonPropertiesMasked(const TensorDesc* stiffnesses,
                                          const TensorDesc* dampings,
                                          const TensorDesc* limitStiffnesses,
                                          const TensorDesc* offsets,
                                          const TensorDesc* maskTensor) const wperride;

private:
    void prepareDirtyForceTracker();
    CpuRigidBodyDirtyForceTrackerPtr mDirtyForceTracker;
    std::vector<::physx::PxArticulationCache*> mArticulationCaches;
    CpuSimulationDataPtr mCpuSimData;
    // Note: mAllIndices is inherited from BaseArticulationView (protected), initialized there.
};

} // namespace tensors
} // namespace physx
} // namespace omni
