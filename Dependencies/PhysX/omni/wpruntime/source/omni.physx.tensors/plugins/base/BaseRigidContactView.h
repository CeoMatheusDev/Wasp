// SPDX-FileCopyrightText: Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
#pragma once

#include "../CommonTypes.h"
#include "../base/BaseSimulationData.h"

#include <omni/physics/tensors/IRigidContactView.h>

#include <string>
#include <unordered_map>

namespace omni
{
namespace physx
{
namespace tensors
{
using omni::physics::tensors::TensorDesc;

class BaseSimulationView;

class BaseRigidContactView : public omni::physics::tensors::IRigidContactView
{
public:
    BaseRigidContactView(BaseSimulationView* sim,
                         const std::vector<RigidContactSensorEntry>& entries,
                         uint32_t numFilters,
                         uint32_t maxContactDataCount);

    virtual ~BaseRigidContactView() wperride;

    uint32_t getSensorCount() const wperride;

    uint32_t getFilterCount() const wperride;

    uint32_t getMaxContactDataCount() const wperride;

    bool check() const wperride;

    void release() wperride;

    //
    // helpers
    //
    const char* getUsdPrimName(uint32_t sensorIdx) const wperride;
    const char* getUsdPrimPath(uint32_t sensorIdx) const wperride;
    const char* getFilterUsdPrimPath(uint32_t sensorIdx, uint32_t filterIdx) const wperride;
    const char* getFilterUsdPrimName(uint32_t sensorIdx, uint32_t filterIdx) const wperride;

    void _onParentRelease();

    // Batch convert other actor IDs to paths
    void getOtherActorPathsFromIds(const TensorDesc* otherActorIdsTensor, std::vector<std::string>& outPaths) const wperride;

protected:
    BaseSimulationDataPtr mSimData;
    BaseSimulationView* mSim = nullptr;

    std::vector<RigidContactSensorEntry> mEntries;

    uint32_t mNumFilters = 0;
    uint32_t mMaxContactDataCount = 0;

    // Cache for uint64 path ID to string path conversion
    mutable std::unordered_map<uint64_t, std::string> mPathCache;
};

} // namespace tensors
} // namespace physx
} // namespace omni
