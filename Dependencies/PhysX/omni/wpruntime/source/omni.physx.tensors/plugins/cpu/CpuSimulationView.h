// SPDX-FileCopyrightText: Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
#pragma once

#include "../base/BaseSimulationView.h"
#include "CpuArticulationView.h"
#include "CpuRigidBodyView.h"
#include "CpuSdfShapeView.h"
#include "CpuVolumeDeformableBodyView.h"
#include "CpuSurfaceDeformableBodyView.h"
#include "CpuDeformableMaterialView.h"
#include "CpuRigidContactView.h"
#include "CpuSimulationData.h"

namespace omni
{
namespace physx
{
namespace tensors
{

class CpuSimulationView : public BaseSimulationView
{
public:
    explicit CpuSimulationView(PXR_NS::UsdStageRefPtr stage, ::physx::PxScene* scene, CpuSimulationDataPtr cpuSimData);

    ~CpuSimulationView() wperride;

    //
    // public API
    //

    int getDeviceOrdinal() const wperride
    {
        return -1;
    }

    void* getCudaContext() const wperride
    {
        return nullptr;
    }

    CpuArticulationView* createArticulationView(const char* pattern) wperride;
    CpuArticulationView* createArticulationView(const std::vector<std::string>& patterns) wperride;

    CpuRigidBodyView* createRigidBodyView(const char* pattern) wperride;
    CpuRigidBodyView* createRigidBodyView(const std::vector<std::string>& patterns) wperride;

    CpuVolumeDeformableBodyView* createVolumeDeformableBodyView(const char* pattern) wperride;
    CpuVolumeDeformableBodyView* createVolumeDeformableBodyView(const std::vector<std::string>& patterns) wperride;
    CpuSurfaceDeformableBodyView* createSurfaceDeformableBodyView(const char* pattern) wperride;
    CpuSurfaceDeformableBodyView* createSurfaceDeformableBodyView(const std::vector<std::string>& patterns) wperride;
    CpuDeformableMaterialView* createDeformableMaterialView(const char* pattern) wperride;
    CpuDeformableMaterialView* createDeformableMaterialView(const std::vector<std::string>& patterns) wperride;

    // DEPRECATED
    CpuRigidContactView* createRigidContactView(const char* pattern,
                                                const char** filterPatterns,
                                                uint32_t numFilterPatterns,
                                                uint32_t maxContactDataCount) wperride;

    CpuRigidContactView* createRigidContactView(const std::string pattern,
                                                const std::vector<std::string>& filterPatterns,
                                                uint32_t maxContactDataCount) wperride;

    CpuRigidContactView* createRigidContactView(const std::vector<std::string>& patterns,
                                                const std::vector<std::vector<std::string>>& filterPatterns,
                                                uint32_t maxContactDataCount) wperride;

    CpuSdfShapeView* createSdfShapeView(const char* pattern, uint32_t numSamplePoints) wperride;


    void clearForces() wperride;

    bool flush() wperride;

    void enableGpuUsageWarnings(bool enable) wperride;

    void updateArticulationsKinematic() wperride{};

    //
    // utilities
    //

    CpuSimulationDataPtr getCpuSimulationData()
    {
        return mCpuSimData;
    }

private:
    CpuSimulationDataPtr mCpuSimData;
};

} // namespace tensors
} // namespace physx
} // namespace omni
