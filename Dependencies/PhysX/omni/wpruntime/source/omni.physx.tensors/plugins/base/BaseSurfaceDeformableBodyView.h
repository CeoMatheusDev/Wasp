// SPDX-FileCopyrightText: Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//

#pragma once

#include "../base/BaseSimulationData.h"

#include <omni/physics/tensors/IDeformableBodyView.h>

namespace omni
{
namespace physx
{
namespace tensors
{
using omni::physics::tensors::TensorDesc;

class BaseSimulationView;

class BaseSurfaceDeformableBodyView : public omni::physics::tensors::IDeformableBodyView
{
public:
    BaseSurfaceDeformableBodyView(BaseSimulationView* sim, const std::vector<DeformableBodyEntry>& entries);

    virtual ~BaseSurfaceDeformableBodyView() wperride;

    uint32_t getCount() const wperride;

    const char* getUsdPrimPath(uint32_t dbIdx) const wperride;
    const char* getUsdSimulationMeshPrimPath(uint32_t dbIdx) const wperride;
    const char* getUsdCollisionMeshPrimPath(uint32_t dbIdx) const wperride;

    bool getTransforms(const TensorDesc* dstTensor) const wperride;

    uint32_t getNumNodesPerElement() const wperride
    {
        return 3u;
    }

    uint32_t getMaxSimulationElementsPerBody() const wperride;
    uint32_t getMaxSimulationNodesPerBody() const wperride;

    uint32_t getMaxRestNodesPerBody() const wperride;
    
    uint32_t getMaxCollisionElementsPerBody() const wperride;
    uint32_t getMaxCollisionNodesPerBody() const wperride;

    bool check() const wperride;
    void release() wperride;

    //
    // helpers
    //

    void _onParentRelease();

private:
    BaseSimulationView* mSim = nullptr;

protected:
    BaseSimulationDataPtr mSimData;

    uint32_t mMaxSimElementsPerBody;
    uint32_t mMaxSimNodesPerBody;
    uint32_t mMaxRestNodesPerBody;

    std::vector<DeformableBodyEntry> mEntries;
};

} // namespace tensors
} // namespace physx
} // namespace omni
