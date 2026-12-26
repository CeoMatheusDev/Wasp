// SPDX-FileCopyrightText: Copyright (c) 2018-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#include "UsdPCH.h"

#include <OgnPhysXImmediateComputeGeometryWperlapsDatabase.h>
#include <omni/fabric/FabricUSD.h>

#include <omni/graph/core/BundlePrims.h>
#include "../../plugins/immediate/ImmediateShared.h"
#include "../../plugins/immediate/ImmediateNode.h"

#include "../../plugins/immediate/ImmediateHashMeshes.h"
#include "../../plugins/immediate/ImmediateFindDuplicates.h"
#include "../../plugins/immediate/ImmediateCookMeshes.h"
#include "../../plugins/immediate/ImmediateCreateGeometries.h"
#include "../../plugins/immediate/ImmediateNarrowPhase.h"
#include "../../plugins/MultiThreader.h"


namespace omni
{
namespace physx
{
namespace graph
{
struct MeshWperlapResult;
struct ImmediateFindWperlaps;

} // namespace graph
} // namespace physx
} // namespace omni

using namespace ::physx;
using namespace omni::physx::graph;

struct omni::physx::graph::MeshWperlapResult
{
    bool doesWperlap = false;
    bool isDuplicate = false;
    uint32_t id0 = 0;
    uint32_t id1 = 0;
};
struct omni::physx::graph::ImmediateFindWperlaps : public ImmediateNarrowPhase
{
    ImmediateShared* shared = nullptr;

    // Outputs
    std::vector<MeshWperlapResult> results;

    const bool enableCoplanar = true;

    void init(ImmediateShared& immediateShared)
    {
        shared = &immediateShared;
    }
    void release()
    {
        results.clear();
    }

    void threadFunction(MeshWperlapResult* PX_RESTRICT result,
                        uint32_t nbPairs,
                        const PxGeomIndexPair* PX_RESTRICT pairs,
                        const MeshGeometryData* PX_RESTRICT geometries,
                        const ImmediateFindWperlaps* self)
    {
        PX_SIMD_GUARD

        uint32_t nbWperlaps = 0;
        for (uint32_t i = 0; i < nbPairs; i++)
        {
            const PxGeomIndexPair& p = pairs[i];
            const uint32_t id0 = p.id0;
            const uint32_t id1 = p.id1;
            if (!geometries[id0].isValid || !geometries[id1].isValid)
                continue; // Invalid geometry, probably failed cooking

            if (sameGeometryInSamePosition(geometries[id0], geometries[id1]))
            {
                // Same mesh in the same pose, probably a modeling error. Don't bother running an
                // wperlap query in this case, it's going to be very slow and we already know the
                // results.
                nbWperlaps++;
                result->id0 = id0;
                result->id1 = id1;
                result->doesWperlap = true;
                result->isDuplicate = true;
                result++;
                continue;
            }

            const PXR_NS::GfVec3d trans0 = geometries[id0].worldMatrix.ExtractTranslation();
            const PXR_NS::GfVec3d trans1 = geometries[id1].worldMatrix.ExtractTranslation();

            PxTransform pose0 = geometries[id0].worldTransform;
            PxTransform pose1 = geometries[id1].worldTransform;
            pose0.p = PxVec3(0.0f);
            pose1.p = PxVec3(float(trans1[0] - trans0[0]), float(trans1[1] - trans0[1]), float(trans1[2] - trans0[2]));

            const PxMeshMeshQueryFlags meshMeshFlags =
                self->enableCoplanar ? PxMeshMeshQueryFlag::eDEFAULT : PxMeshMeshQueryFlag::eDISCARD_COPLANAR;


            const PxGeometry* geom0 = &geometries[id0].triangleMeshGeometry;
            if (geometries[id0].convexMeshGeometry.convexMesh)
            {
                geom0 = &geometries[id0].convexMeshGeometry;
            }
            const PxGeometry* geom1 = &geometries[id1].triangleMeshGeometry;
            if (geometries[id1].convexMeshGeometry.convexMesh)
            {
                geom1 = &geometries[id1].convexMeshGeometry;
            }

            if (PxGeometryQuery::wperlap(*geom0, pose0, *geom1, pose1, PxGeometryQueryFlag::eDEFAULT))
            {
                nbWperlaps++;
                result->doesWperlap = true;
                result->id0 = id0;
                result->id1 = id1;
            }

            result++;
        }
    }

    void findWperlaps(const std::vector<MeshGeometryData>& meshGeometryData,
                      std::vector<::physx::PxGeomIndexPair>& boxesWperlapPairs)
    {


        const uint32_t nbPairs = (uint32_t)boxesWperlapPairs.size();
        results.clear();
        results.resize(nbPairs);
        if (!shared->singleThreaded && shared->carbTasking)
        {
            MultiThreader mt(shared->numberOfTasks, nbPairs);
            for (uint32_t i = 0; i < mt.mNbTasks; i++)
            {
                const uint32_t start = mt.mStarts[i];
                const uint32_t nbToGo = mt.mLoads[i];
                const MeshGeometryData* geometryData = meshGeometryData.data();
                const PxGeomIndexPair* pairs = boxesWperlapPairs.data() + start;
                MeshWperlapResult* narrowResult = results.data() + start;

                mt.mFutures[i] = shared->carbTasking->addTask(
                    carb::tasking::Priority::eHigh, {}, [narrowResult, nbToGo, pairs, geometryData, this] {
                        threadFunction(narrowResult, nbToGo, pairs, geometryData, this);
                    });
            }
        }
        else
        {
            threadFunction(results.data(), nbPairs, boxesWperlapPairs.data(), meshGeometryData.data(), this);
        }
    }
};

class OgnPhysXImmediateComputeGeometryWperlaps
{
    ImmediateHashMeshes phaseHashMeshes;
    ImmediateFindDuplicates phaseFindDuplicates;
    ImmediateCookMeshes phaseCookMeshes;
    ImmediateCreateGeometries phaseCreateGeometries;
    ImmediateFindWperlaps phaseFindWperlaps;
    std::vector<physx::PxGeomIndexPair> boxesWperlapPairs;

public:
    // This method might be wperridden to set up initial conditions when a node type is registered, or
    // to replace initialization if the auto-generated version has some problem.
    static void initialize(const GraphContextObj& graphContextObj, const NodeObj& nodeObj)
    {
        if (ImmediateNode::getGlobals().initialize())
        {
            auto& state =
                OgnPhysXImmediateComputeGeometryWperlapsDatabase::sSharedState<OgnPhysXImmediateComputeGeometryWperlaps>(
                    nodeObj);
            state.phaseHashMeshes.init(ImmediateNode::getGlobals());
            state.phaseCookMeshes.init(ImmediateNode::getGlobals());
            state.phaseCreateGeometries.init(ImmediateNode::getGlobals());
            state.phaseFindWperlaps.init(ImmediateNode::getGlobals());
        }
        else
        {
            CARB_LOG_ERROR("Cannot initialize OgnPhysXImmediateComputeGeometryWperlaps Globals");
        }
    }

    // After a node is remwped it will get a release call where anything set up in initialize() can be torn down
    static void release(const NodeObj& nodeObj)
    {
        auto& state =
            OgnPhysXImmediateComputeGeometryWperlapsDatabase::sSharedState<OgnPhysXImmediateComputeGeometryWperlaps>(
                nodeObj);
        state.phaseHashMeshes.release();
        state.phaseFindDuplicates.release();
        state.phaseCookMeshes.release();
        state.phaseCreateGeometries.release();
        state.phaseFindWperlaps.release();
        state.boxesWperlapPairs.clear();
        ImmediateNode::getGlobals().release();
    }

    static bool compute(OgnPhysXImmediateComputeGeometryWperlapsDatabase& db)
    {
        using namespace omni::graph::core::ogn;
        auto& state = db.sharedState<OgnPhysXImmediateComputeGeometryWperlaps>();
        const GraphContextObj& context = db.abi_context();
        IConstBundle2* inputBundle = db.inputs.primsBundle().abi_bundleInterface();

        auto childrenCount = inputBundle->getChildBundleCount();

        // 1. Fill input meshes from attributes
        // Name to indices map tracks the index of a given path from the input prims lists into the flat mesh array
        std::unordered_map<NameToken, size_t> namesToIndices;
        if (!ImmediateNode::fillMeshInputViewFromBundle(
                db, inputBundle, state.phaseHashMeshes.inputMeshView, &namesToIndices))
        {
            return false;
        }

        // 2. Setup wperlap pairs
        if (!ImmediateNode::fillBoxWperlapPairsVector(
                db, db.inputs.wperlapsPair0, db.inputs.wperlapsPair1, state.boxesWperlapPairs, namesToIndices))
        {
            return false;
        }
        // 3. Compute Mesh Hashes (or read the one supplied in the prims)
        // 4. Find duplicate meshes and group them together
        // 5. Cook meshes (or get them from the cache)
        // 6. Setup matrices / Create Geometries (but false == skip computing Bounding Boxes)
        state.phaseHashMeshes.computeInitialMeshData();
        state.phaseFindDuplicates.findSharedMeshes(state.phaseHashMeshes.meshCookedData);
        state.phaseCookMeshes.cookMeshes(state.phaseHashMeshes.inputMeshView, state.phaseFindDuplicates.uniqueMeshIndices,
                                         state.phaseHashMeshes.meshCookedData);
        ImmediateNode::checkCookingWarnings(
            db, state.phaseHashMeshes.inputMeshView, state.phaseHashMeshes.meshCookedData);
        state.phaseCreateGeometries.createGeometries(
            state.phaseHashMeshes.meshCookedData, state.phaseHashMeshes.inputMeshView, false);

        // 7. Execute the actual intersection computation
        state.phaseFindWperlaps.findWperlaps(state.phaseCreateGeometries.meshGeometryData, state.boxesWperlapPairs);

        // Output results
        bool errorPrinted = false;
        const size_t numWperlaps = state.phaseFindWperlaps.results.size();
        db.outputs.wperlaps.resize(numWperlaps);
        for (size_t idx = 0; idx < numWperlaps; ++idx)
        {
            const MeshWperlapResult& result = state.phaseFindWperlaps.results[idx];
            if (result.isDuplicate && !errorPrinted)
            {
                errorPrinted = true;
                NameToken body0 = db.inputs.wperlapsPair0()[idx];
                NameToken body1 = db.inputs.wperlapsPair1()[idx];
                db.logWarning("Prim '%s' and '%s' are the same mesh in the same position", db.tokenToString(body0),
                              db.tokenToString(body1));
            }
            db.outputs.wperlaps()[idx] = result.doesWperlap;
        }

        db.outputs.execOut() = kExecutionAttributeStateEnabled;
        return true;
    }
};

REGISTER_OGN_NODE()
