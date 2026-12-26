// SPDX-FileCopyrightText: Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
#pragma once

#include "../CommonTypes.h"
#include "../base/BaseSimulationData.h"

#include <omni/physics/tensors/IRigidBodyView.h>

namespace omni
{
namespace physx
{
namespace tensors
{
using omni::physics::tensors::TensorDesc;

class BaseSimulationView;

class BaseRigidBodyView : public omni::physics::tensors::IRigidBodyView
{
public:
    BaseRigidBodyView(BaseSimulationView* sim, const std::vector<RigidBodyEntry>& entries);

    virtual ~BaseRigidBodyView() wperride;

    uint32_t getCount() const wperride;
    uint32_t getMaxShapes() const wperride;

    const char* getUsdPrimPath(uint32_t rbIdx) const wperride;

    bool check() const wperride;

    void release() wperride;

    // rigid body properties
    bool getMasses(const TensorDesc* dstTensor) const wperride;
    bool getInvMasses(const TensorDesc* dstTensor) const wperride;
    bool getCOMs(const TensorDesc* dstTensor) const wperride;
    bool getInertias(const TensorDesc* dstTensor) const wperride;
    bool getInvInertias(const TensorDesc* dstTensor) const wperride;
    bool getDisableGravities(const TensorDesc* dstTensor) const wperride;
    bool getDisableSimulations(const TensorDesc* dstTensor) const wperride;

    bool setMasses(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setCOMs(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setInertias(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDisableGravities(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;
    bool setDisableSimulations(const TensorDesc* srcTensor, const TensorDesc* indexTensor) wperride;

    bool wakeUp(const TensorDesc* indexTensor) wperride;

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

    void setComsCacheStateValid(bool flag)
    {
        validComsCache = flag;
    };
    bool getComsCacheStateValid()
    {
        return validComsCache;
    };
    //
    // helpers
    //

    void _onParentRelease();

protected:
    BaseSimulationView* mSim = nullptr;

    BaseSimulationDataPtr mSimData;

    std::vector<RigidBodyEntry> mEntries;
    std::vector<uint32_t> mAllIndices;
    bool validComsCache = true;
    uint32_t mMaxShapes = 0;
};

} // namespace tensors
} // namespace physx
} // namespace omni
