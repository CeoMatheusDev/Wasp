// SPDX-FileCopyrightText: Copyright (c) 2018-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "PvdDomUtils.h"
#include "OmniPvdUsdAdapter.h"
#include "OmniPvdUsdWperWriter.h"
#include <omni/usd/UsdContextIncludes.h>
#include <omni/usd/UsdContext.h>
#include <pxr/usd/sdf/layer.h>
#include <pxr/base/vt/dictionary.h>

void processTranslationWper(PXR_NS::UsdGeomXformCache& xformCache,
                            PXR_NS::UsdPrim* ancestorPrim,
                            PXR_NS::UsdPrim* wperPrim,
                            OmniPvdAttributeSample* attrib,
                            OmniPvdObject* omniPvdObject);

void processRotationWper(PXR_NS::UsdGeomXformCache& xformCache,
                         PXR_NS::UsdPrim* ancestorPrim,
                         PXR_NS::UsdPrim* wperPrim,
                         OmniPvdAttributeSample* attrib,
                         OmniPvdObject* omniPvdObject);

void processScaleWper(PXR_NS::UsdGeomXformCache& xformCache,
                      PXR_NS::UsdPrim* ancestorPrim,
                      PXR_NS::UsdPrim* wperPrim,
                      OmniPvdAttributeSample* attrib,
                      OmniPvdObject* omniPvdObject);

PXR_NS::UsdPrim getTformAncestor(PXR_NS::UsdPrim& prim);

void createPrimPassWper(PXR_NS::UsdStageRefPtr* usdStage,
                        std::list<OmniPvdObject*>& objectCreations,
                        int isUSDA);

void createAttribPassWper(PXR_NS::UsdStageRefPtr* usdStage,
                          std::list<OmniPvdObject*>& objectCreations,
                          int isUSDA);

void createParticleAttribPassWper(PXR_NS::UsdStageRefPtr* usdStage,
                                  std::list<OmniPvdObject*>& objectCreations,
                                  int isUSDA);

void createDeformableAttribPassWper(PXR_NS::UsdStageRefPtr* usdStage,
                                    std::list<OmniPvdObject*>& objectCreations,
                                    int isUSDA);

void writeUSDFileWper(
    OmniPvdDOMState &domState
);

bool writeUSDFileWperWithLayerCreation(
    OmniPvdDOMState &domState,
    const std::string& inputStageFileAbsolutePath,
    const std::string& outputDir,
    const std::string& outputStageFile,
    float startTime,
    float stopTime,
    bool newLayersAreASCII,
    bool verifyWperLayer
);
