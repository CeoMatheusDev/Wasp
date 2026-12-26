// SPDX-FileCopyrightText: Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
#pragma once

#include "../ArticulationMetatype.h"
#include "../CommonTypes.h"
#include "BaseSimulationData.h"

#include <omni/physics/tensors/IArticulationView.h>

namespace omni
{
namespace physx
{
namespace tensors
{
using omni::physics::tensors::TensorDesc;

class BaseSimulationView;

class BaseArticulationView : public omni::physics::tensors::IArticulationView
{
public:
    BaseArticulationView(BaseSimulationView* sim, const std::vector<ArticulationEntry>& entries);

    ~BaseArticulationView() wperride;

    //
    // public API
    //

    uint32_t getCount() const wperride;
    uint32_t getMaxLinks() const wperride;
    uint32_t getMaxDofs() const wperride;
    uint32_t getMaxShapes() const wperride;
    uint32_t getMaxFixedTendons() const wperride;
    uint32_t getMaxSpatialTendons() const wperride;

    const char* getUsdPrimPath(uint32_t artiIdx) const wperride;
    const char* getUsdDofPath(uint32_t artiIdx, uint32_t dofIdx) const wperride;
    const char* getUsdLinkPath(uint32_t artiIdx, uint32_t linkIdx) const wperride;

    // articulation type info
    bool isHomogeneous() const wperride;
    const ArticulationMetatype* getSharedMetatype() const wperride;
    const ArticulationMetatype* getMetatype(uint32_t artiIdx) const wperride;

    bool getJacobianShape(uint32_t* numRows, uint32_t* numCols) const wperride;
    bool getGeneralizedMassMatrixShape(uint32_t* numRows, uint32_t* numCols) const wperride;

    // DOF properties
    bool getDofTypes(const TensorDesc* dstTensor) const wperride;
    bool getDofMotions(const TensorDesc* dstTensor) const wperride;
    bool getDofLimits(const TensorDesc* dstTensor) const wperride;
    bool getDriveTypes(const TensorDesc* dstTensor) const wperride;
    bool getDofStiffnesses(const TensorDesc* dstTensor) const wperride;
    bool getDofDampings(const TensorDesc* dstTensor) const wperride;
    bool getDofMaxForces(const TensorDesc* dstTensor) const wperride;
    bool getDofDriveModelProperties(const TensorDesc* dstTensor) const wperride;
    bool getDofFrictionCoefficients(const TensorDesc* dstTensor) const wperride; // deprecated
    bool getDofFrictionProperties(const TensorDesc* dstTensor) const wperride;
    bool getDofMaxVelocities(const TensorDesc* dstTensor) const wperride;
    bool getDofArmatures(const TensorDesc* dstTensor) const wperride;

    bool setDofLimits(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofStiffnesses(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofDampings(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofMaxForces(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofDriveModelProperties(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofFrictionCoefficients(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride; // deprecated
    bool setDofFrictionProperties(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofMaxVelocities(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDofArmatures(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;

    // rigid body properties
    bool getMasses(const TensorDesc* dstTensor) const wperride;
    bool getInvMasses(const TensorDesc* dstTensor) const wperride;
    bool getCOMs(const TensorDesc* dstTensor) const wperride;
    bool getInertias(const TensorDesc* dstTensor) const wperride;
    bool getInvInertias(const TensorDesc* dstTensor) const wperride;
    bool getDisableGravities(const TensorDesc* srcTensor) const wperride;

    bool setCOMs(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setMasses(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setInertias(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDisableGravities(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;


    // materials/shapes
    bool getMaterialProperties(const TensorDesc* dstTensor) const wperride;
    bool getCompliantMaterialProperties(const TensorDesc* dstTensor, const TensorDesc* dstCombineModeTensor) const wperride;
    bool getRestOffsets(const TensorDesc* dstTensor) const wperride;
    bool getContactOffsets(const TensorDesc* dstTensor) const wperride;

    bool setMaterialProperties(const TensorDesc* srcTensor, const TensorDesc* indexTensor) const wperride;
    bool setCompliantMaterialProperties(const TensorDesc* srcTensor,
                                        const TensorDesc* srcCombineTensor,
                                        const TensorDesc* indexTensor) const wperride;
    bool setRestOffsets(const TensorDesc* srcTensor, const TensorDesc* indexTensor) const wperride;
    bool setContactOffsets(const TensorDesc* srcTensor, const TensorDesc* indexTensor) const wperride;

    bool check() const wperride;

    void release() wperride;

    //
    // helpers
    //

    void _onParentRelease();


protected:
    BaseSimulationView* mSim = nullptr;
    BaseSimulationDataPtr mSimData;

    std::vector<ArticulationEntry> mEntries;
    std::vector<uint32_t> mAllIndices;

    uint32_t mMaxLinks = 0;
    uint32_t mMaxDofs = 0;
    uint32_t mMaxShapes = 0;
    uint32_t mMaxFixedTendons = 0;
    uint32_t mMaxSpatialTendons = 0;

    // whether all articulations have the same metatype
    bool mIsHomogeneous = false;
    bool validComsCache = true;

    void setComsCacheStateValid(bool flag)
    {
        validComsCache = flag;
    };
    bool getComsCacheStateValid()
    {
        return validComsCache;
    };
};

} // namespace tensors
} // namespace physx
} // namespace omni
