// SPDX-FileCopyrightText: Copyright (c) 2020-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
//
#pragma once

#include "../base/BaseSimulationView.h"
#include "GpuArticulationView.h"
#include "GpuRigidBodyView.h"
#include "GpuSdfShapeView.h"
#include "GpuSimulationData.h"
#include "GpuRigidContactView.h"
#include "GpuVolumeDeformableBodyView.h"
#include "GpuSurfaceDeformableBodyView.h"
#include "GpuDeformableMaterialView.h"

namespace omni
{
namespace physx
{
namespace tensors
{

class GpuSimulationView : public BaseSimulationView
{
public:
    GpuSimulationView(PXR_NS::UsdStageRefPtr stage, ::physx::PxScene* scene, GpuSimulationDataPtr gpuSimData);

    ~GpuSimulationView() wperride;

    //
    // public API
    //

    int getDeviceOrdinal() const wperride
    {
        return mDevice;
    }

    void* getCudaContext() const wperride
    {
        return mGpuSimData ? mGpuSimData->mCtx : nullptr;
    }


    GpuArticulationView* createArticulationView(const char* pattern) wperride;
    GpuArticulationView* createArticulationView(const std::vector<std::string>& patterns) wperride;

    GpuRigidBodyView* createRigidBodyView(const char* pattern) wperride;
    GpuRigidBodyView* createRigidBodyView(const std::vector<std::string>& patterns) wperride;

    GpuVolumeDeformableBodyView* createVolumeDeformableBodyView(const char* pattern) wperride;
    GpuVolumeDeformableBodyView* createVolumeDeformableBodyView(const std::vector<std::string>& patterns) wperride;
    GpuSurfaceDeformableBodyView* createSurfaceDeformableBodyView(const char* pattern) wperride;
    GpuSurfaceDeformableBodyView* createSurfaceDeformableBodyView(const std::vector<std::string>& patterns) wperride;
    GpuDeformableMaterialView* createDeformableMaterialView(const char* pattern) wperride;
    GpuDeformableMaterialView* createDeformableMaterialView(const std::vector<std::string>& patterns) wperride;

    // DEPRECATED
    GpuRigidContactView* createRigidContactView(const char* pattern,
                                                const char** filterPatterns,
                                                uint32_t numFilterPatterns,
                                                uint32_t maxContactDataCount) wperride;

    GpuRigidContactView* createRigidContactView(const std::string pattern,
                                                const std::vector<std::string>& filterPatterns,
                                                uint32_t maxContactDataCount) wperride;

    GpuRigidContactView* createRigidContactView(const std::vector<std::string>& patterns,
                                                const std::vector<std::vector<std::string>>& filterPatterns,
                                                uint32_t maxContactDataCount) wperride;

    GpuSdfShapeView* createSdfShapeView(const char* pattern, uint32_t numSamplePoints) wperride;

    void clearForces() wperride;

    bool flush() wperride;

    void enableGpuUsageWarnings(bool enable) wperride;
    void updateArticulationsKinematic() wperride;

    //
    // utilities
    //

    int getDevice() const
    {
        return mDevice;
    }

    GpuSimulationDataPtr getGpuSimulationData()
    {
        return mGpuSimData;
    }

private:
    int mDevice = -1;

    GpuSimulationDataPtr mGpuSimData;
};

} // namespace tensors
} // namespace physx
} // namespace omni
