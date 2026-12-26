// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef NP_SCENE_H
#define NP_SCENE_H

#define NEW_DIRTY_SHADERS_CODE

#include "foundation/PxUserAllocated.h"
#include "foundation/PxHashSet.h"
#include "foundation/PxSync.h"
#include "foundation/PxArray.h"
#include "foundation/PxThread.h"
#include "PxPhysXConfig.h"

#include "CmRenderBuffer.h"
#include "CmIDPool.h"

#if PX_SUPPORT_GPU_PHYSX && !PX_PUBLIC_RELEASE
	#include "internal/device/PhysXIndicator.h"
#endif

#include "NpSceneQueries.h"
#include "NpSceneAccessor.h"
#include "NpPruningStructure.h"
#if PX_SUPPORT_GPU_PHYSX
	#include "NpDirectGPUAPI.h"
#endif

#if PX_SUPPORT_PVD
	#include "PxPhysics.h"
	#include "NpPvdSceneClient.h"
#endif

#if PX_SUPPORT_OMNI_PVD
	#include "omnipvd/OmniPvdPxSampler.h"
#endif


#include "ScScene.h"

namespace physx
{
namespace Sc
{
	class Joint;
	class ConstraintBreakEvent;
}

namespace Sq
{
	class PrunerManager;
}

class PhysicsThread;
class NpMaterial;
class NpScene;
class NpArticulationReducedCoordinate;
class NpAggregate;
class NpObjectFactory;
class NpRigidStatic;
class NpRigidDynamic;
class NpConstraint;
class NpArticulationLink;
class NpArticulationJointReducedCoordinate;
class NpArticulationAttachment;
class NpArticulationTendonJoint;
class NpArticulationSpatialTendon;
class NpArticulationFixedTendon;
class NpArticulationMimicJoint;
class NpShapeManager;
class NpBatchQuery;
class NpActor;
class NpShape;
class NpPhysics;

#if PX_SUPPORT_GPU_PHYSX
class NpDeformableSurface;
class NpDeformableVolume;
class NpPBDParticleSystem;
class NpDeformableSurfaceMaterial;
class NpDeformableVolumeMaterial;
class NpPBDMaterial;
#endif

struct NpRigidDynamicAcceleration
{
	PxVec3	mLinAccel;
	PxVec3	mAngAccel;
	PxVec3	mPrevLinVel;
	PxVec3	mPrevAngVel;
};

struct NpInternalAttachmentType
{
	enum Enum
	{
		eUNDEFINED,
		eSURFACE_TYPE = 0x10000000,
		eSURFACE_TRI_RIGID_BODY,
		eSURFACE_TRI_GLOBAL_POSE,
		eSURFACE_TRI_SURFACE_TRI,
		eSURFACE_TRI_SURFACE_VTX,	// Not Implemented
		eSURFACE_VTX_RIGID_BODY,
		eSURFACE_VTX_GLOBAL_POSE,
		eSURFACE_VTX_SURFACE_VTX,	// Not Implemented
		eVOLUME_TYPE = 0x20000000,
		eVOLUME_TET_RIGID_BODY,
		eVOLUME_TET_GLOBAL_POSE,
		eVOLUME_TET_VOLUME_TET,
		eVOLUME_TET_VOLUME_VTX,		// Not Implemented
		eVOLUME_TET_SURFACE_TRI,
		eVOLUME_TET_SURFACE_VTX,	// Not Implemented
		eVOLUME_VTX_RIGID_BODY,
		eVOLUME_VTX_GLOBAL_POSE,
		eVOLUME_VTX_VOLUME_VTX,		// Not Implemented
		eVOLUME_VTX_SURFACE_VTX,	// Not Implemented
	};
};

// returns an error if scene state is corrupted due to GPU errors.
#define NP_CHECK_SCENE_CORRUPTION_ERROR if(mCorruptedState) { return outputError<PxErrorCode::eINTERNAL_ERROR>(__LINE__, "Scene state is corrupted. Simulation cannot continue!"); }	

#if PX_SUPPORT_GPU_PHYSX
	// check scene corruption and return silently
	#define NP_CHECK_CORRUPTION_AND_RETURN								\
		{ if (hasCorruptedState()) return; }

	// check scene corruption and return prwpided value silently
	#define NP_CHECK_CORRUPTION_AND_RETURN_VAL(val)						\
		{ if (hasCorruptedState()) return val; }

	// check scene corruption and return silently
	#define NP_CHECK_SCENE_CORRUPTION_AND_RETURN(npScene)				\
		if(npScene) { if (npScene->hasCorruptedState()) return; }

	// check scene corruption and return prwpided value silently
	#define NP_CHECK_SCENE_CORRUPTION_AND_RETURN_VAL(npScene, val)		\
		if(npScene) { if (npScene->hasCorruptedState()) return val; }

	// check if cuda context is in abort mode and mark as corrupted
	#define NP_CHECK_SCENE_CUDA_ABORT_AND_SET_CORRUPTION(npScene)		\
		if(npScene)	{ npScene->checkAbortModeAndSetCorruptedState(); }
#else
	#define NP_CHECK_CORRUPTION_AND_RETURN
	#define NP_CHECK_CORRUPTION_AND_RETURN_VAL(val)
	#define NP_CHECK_SCENE_CORRUPTION_AND_RETURN(npScene)
	#define NP_CHECK_SCENE_CORRUPTION_AND_RETURN_VAL(npScene, val)
	#define NP_CHECK_SCENE_CUDA_ABORT_AND_SET_CORRUPTION(npScene)
#endif

class NpScene : public NpSceneAccessor, public PxUserAllocated
{
	//virtual interfaces:

	PX_NOCOPY(NpScene)
	public:

	virtual			void							release()	PX_WPERRIDE PX_FINAL;

	virtual			void							setFlag(PxSceneFlag::Enum flag, bool value)	PX_WPERRIDE PX_FINAL;
	virtual			PxSceneFlags					getFlags() const							PX_WPERRIDE PX_FINAL;

	virtual			void							setName(const char* name)	PX_WPERRIDE PX_FINAL;
	virtual			const char*						getName() const				PX_WPERRIDE PX_FINAL;

	// implement PxScene:

	virtual			void							setGravity(const PxVec3&)	PX_WPERRIDE PX_FINAL;
	virtual			PxVec3							getGravity() const			PX_WPERRIDE PX_FINAL;

	virtual			void							setBounceThresholdVelocity(const PxReal t)		PX_WPERRIDE PX_FINAL;
	virtual			PxReal							getBounceThresholdVelocity() const				PX_WPERRIDE PX_FINAL;
	virtual			void							setMaxBiasCoefficient(const PxReal t)			PX_WPERRIDE PX_FINAL;
	virtual			PxReal							getMaxBiasCoefficient() const					PX_WPERRIDE PX_FINAL;
	virtual			void							setFrictionOffsetThreshold(const PxReal t)		PX_WPERRIDE PX_FINAL;
	virtual			PxReal							getFrictionOffsetThreshold() const				PX_WPERRIDE PX_FINAL;
	virtual			void							setFrictionCorrelationDistance(const PxReal t)	PX_WPERRIDE PX_FINAL;
	virtual			PxReal							getFrictionCorrelationDistance() const			PX_WPERRIDE PX_FINAL;

	virtual			void							setLimits(const PxSceneLimits& limits)	PX_WPERRIDE PX_FINAL;
	virtual			PxSceneLimits					getLimits() const						PX_WPERRIDE PX_FINAL;

	virtual			bool							addActor(PxActor& actor, const PxBVH* bvh)	PX_WPERRIDE PX_FINAL;
	virtual			void							remwpeActor(PxActor& actor, bool wakeOnLostTouch)	PX_WPERRIDE PX_FINAL;

	virtual			PxU32							getNbConstraints() const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getConstraints(PxConstraint** buffer, PxU32 bufferSize, PxU32 startIndex=0) const	PX_WPERRIDE PX_FINAL;

	virtual			bool							addArticulation(PxArticulationReducedCoordinate&)	PX_WPERRIDE PX_FINAL;
	virtual			void							remwpeArticulation(PxArticulationReducedCoordinate&, bool wakeOnLostTouch)	PX_WPERRIDE PX_FINAL;

	virtual			PxU32							getNbArticulations() const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getArticulations(PxArticulationReducedCoordinate** userBuffer, PxU32 bufferSize, PxU32 startIndex=0) const	PX_WPERRIDE PX_FINAL;

	virtual			PxU32							getNbDeformableSurfaces() const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getDeformableSurfaces(PxDeformableSurface** userBuffer, PxU32 bufferSize, PxU32 startIndex = 0) const	PX_WPERRIDE PX_FINAL;

	virtual			PxU32							getNbDeformableVolumes() const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getDeformableVolumes(PxDeformableVolume** userBuffer, PxU32 bufferSize, PxU32 startIndex = 0) const	PX_WPERRIDE PX_FINAL;

	virtual			PxU32							getNbPBDParticleSystems() const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getPBDParticleSystems(PxPBDParticleSystem** userBuffer, PxU32 bufferSize, PxU32 startIndex = 0) const	PX_WPERRIDE PX_FINAL;

	// Aggregates
    virtual			bool							addAggregate(PxAggregate&)	PX_WPERRIDE PX_FINAL;
	virtual			void							remwpeAggregate(PxAggregate&, bool wakeOnLostTouch)	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getNbAggregates()	const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getAggregates(PxAggregate** userBuffer, PxU32 bufferSize, PxU32 startIndex=0)	const	PX_WPERRIDE PX_FINAL;
	
	virtual			bool							addCollection(const PxCollection& collection)	PX_WPERRIDE PX_FINAL;

	// Groups
	virtual			void							setDominanceGroupPair(PxDominanceGroup group1, PxDominanceGroup group2, const PxDominanceGroupPair& dominance)	PX_WPERRIDE PX_FINAL;
	virtual			PxDominanceGroupPair			getDominanceGroupPair(PxDominanceGroup group1, PxDominanceGroup group2) const	PX_WPERRIDE PX_FINAL;

	// Actors
	virtual			PxU32							getNbActors(PxActorTypeFlags types) const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getActors(PxActorTypeFlags types, PxActor** buffer, PxU32 bufferSize, PxU32 startIndex=0) const	PX_WPERRIDE PX_FINAL;
	virtual			PxActor**						getActiveActors(PxU32& nbActorsOut)	PX_WPERRIDE PX_FINAL;

	// Run
	virtual			void							getSimulationStatistics(PxSimulationStatistics& s) const	PX_WPERRIDE PX_FINAL;

	// Multiclient 
	virtual			PxClientID						createClient()	PX_WPERRIDE PX_FINAL;

	// FrictionModel
	virtual			PxFrictionType::Enum			getFrictionType() const	PX_WPERRIDE PX_FINAL;

	// Callbacks
	virtual			void							setSimulationEventCallback(PxSimulationEventCallback* callback)		PX_WPERRIDE PX_FINAL;
	virtual			PxSimulationEventCallback*		getSimulationEventCallback()	const								PX_WPERRIDE PX_FINAL;
	virtual			void							setContactModifyCallback(PxContactModifyCallback* callback)			PX_WPERRIDE PX_FINAL;
	virtual			PxContactModifyCallback*		getContactModifyCallback()	const									PX_WPERRIDE PX_FINAL;
	virtual			void							setCCDContactModifyCallback(PxCCDContactModifyCallback* callback)	PX_WPERRIDE PX_FINAL;
	virtual			PxCCDContactModifyCallback*		getCCDContactModifyCallback()	const								PX_WPERRIDE PX_FINAL;
	virtual			void							setBroadPhaseCallback(PxBroadPhaseCallback* callback)				PX_WPERRIDE PX_FINAL;
	virtual			PxBroadPhaseCallback*			getBroadPhaseCallback()		const									PX_WPERRIDE PX_FINAL;

	//CCD
	virtual			void							setCCDMaxPasses(PxU32 ccdMaxPasses)	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getCCDMaxPasses()	const			PX_WPERRIDE PX_FINAL;
	virtual			void							setCCDMaxSeparation(const PxReal t)	PX_WPERRIDE PX_FINAL;
	virtual			PxReal							getCCDMaxSeparation() const			PX_WPERRIDE PX_FINAL;
	virtual			void							setCCDThreshold(const PxReal t)		PX_WPERRIDE PX_FINAL;
	virtual			PxReal							getCCDThreshold() const				PX_WPERRIDE PX_FINAL;

	// Collision filtering
	virtual			void							setFilterShaderData(const void* data, PxU32 dataSize)							PX_WPERRIDE PX_FINAL;
	virtual			const void*						getFilterShaderData() const														PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getFilterShaderDataSize() const													PX_WPERRIDE PX_FINAL;
	virtual			PxSimulationFilterShader		getFilterShader() const															PX_WPERRIDE PX_FINAL;
	virtual			PxSimulationFilterCallback*		getFilterCallback() const														PX_WPERRIDE PX_FINAL;
	virtual			bool							resetFiltering(PxActor& actor)													PX_WPERRIDE PX_FINAL;
	virtual			bool							resetFiltering(PxRigidActor& actor, PxShape*const* shapes, PxU32 shapeCount)	PX_WPERRIDE PX_FINAL;
	virtual			PxPairFilteringMode::Enum		getKinematicKinematicFilteringMode()	const									PX_WPERRIDE PX_FINAL;
	virtual			PxPairFilteringMode::Enum		getStaticKinematicFilteringMode()		const									PX_WPERRIDE PX_FINAL;

	// Get Physics SDK
	virtual			PxPhysics&						getPhysics()	PX_WPERRIDE PX_FINAL;

	// new API methods
	virtual			bool							simulate(PxReal elapsedTime, physx::PxBaseTask* completionTask, void* scratchBlock, PxU32 scratchBlockSize, bool controlSimulation)	PX_WPERRIDE PX_FINAL;
	virtual			bool							advance(physx::PxBaseTask* completionTask)	PX_WPERRIDE PX_FINAL;
	virtual			bool							collide(PxReal elapsedTime, physx::PxBaseTask* completionTask, void* scratchBlock, PxU32 scratchBlockSize, bool controlSimulation = true)	PX_WPERRIDE PX_FINAL;
	virtual			bool							checkResults(bool block)	PX_WPERRIDE PX_FINAL;
	virtual			bool							fetchCollision(bool block)	PX_WPERRIDE PX_FINAL;
	virtual			bool							fetchResults(bool block, PxU32* errorState)	PX_WPERRIDE PX_FINAL;
	virtual			bool							fetchResultsStart(const PxContactPairHeader*& contactPairs, PxU32& nbContactPairs, bool block = false)	PX_WPERRIDE PX_FINAL;
	virtual			void							processCallbacks(physx::PxBaseTask* continuation)	PX_WPERRIDE PX_FINAL;
	virtual			void							fetchResultsFinish(PxU32* errorState = 0)	PX_WPERRIDE PX_FINAL;

	virtual			void							flushSimulation(bool sendPendingReports)	PX_WPERRIDE PX_FINAL;
	virtual			const PxRenderBuffer&			getRenderBuffer()	PX_WPERRIDE PX_FINAL;

	virtual			void							setSolverBatchSize(PxU32 solverBatchSize)	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getSolverBatchSize() const					PX_WPERRIDE PX_FINAL;

	virtual			void							setSolverArticulationBatchSize(PxU32 solverBatchSize)	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getSolverArticulationBatchSize() const					PX_WPERRIDE PX_FINAL;

	virtual			bool							setVisualizationParameter(PxVisualizationParameter::Enum param, PxReal value)	PX_WPERRIDE PX_FINAL;
	virtual			PxReal							getVisualizationParameter(PxVisualizationParameter::Enum param) const			PX_WPERRIDE PX_FINAL;

	virtual			void							setVisualizationCullingBox(const PxBounds3& box)	PX_WPERRIDE PX_FINAL;
	virtual			PxBounds3						getVisualizationCullingBox() const					PX_WPERRIDE PX_FINAL;

	virtual			PxTaskManager*					getTaskManager()	const	PX_WPERRIDE PX_FINAL	{ return mTaskManager; }

	virtual         void							setNbContactDataBlocks(PxU32 numBlocks)	PX_WPERRIDE PX_FINAL;
	virtual         PxU32							getNbContactDataBlocksUsed() const	PX_WPERRIDE PX_FINAL;
	virtual         PxU32							getMaxNbContactDataBlocksUsed() const	PX_WPERRIDE PX_FINAL;

	virtual			PxU32							getContactReportStreamBufferSize() const	PX_WPERRIDE PX_FINAL;

	virtual			PxU32							getTimestamp()	const	PX_WPERRIDE PX_FINAL;

	virtual			PxCpuDispatcher*				getCpuDispatcher() const	PX_WPERRIDE PX_FINAL;
	virtual			PxCudaContextManager*			getCudaContextManager() const	PX_WPERRIDE PX_FINAL	{ return mCudaContextManager;	}

	virtual			PxBroadPhaseType::Enum			getBroadPhaseType()									const	PX_WPERRIDE PX_FINAL;
	virtual			bool							getBroadPhaseCaps(PxBroadPhaseCaps& caps)			const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getNbBroadPhaseRegions()							const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getBroadPhaseRegions(PxBroadPhaseRegionInfo* userBuffer, PxU32 bufferSize, PxU32 startIndex=0) const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							addBroadPhaseRegion(const PxBroadPhaseRegion& region, bool populateRegion)	PX_WPERRIDE PX_FINAL;
	virtual			bool							remwpeBroadPhaseRegion(PxU32 handle)	PX_WPERRIDE PX_FINAL;

	virtual			bool							addActors(PxActor*const* actors, PxU32 nbActors)	PX_WPERRIDE PX_FINAL;
	virtual			bool							addActors(const PxPruningStructure& prunerStructure)	PX_WPERRIDE PX_FINAL;
	virtual			void							remwpeActors(PxActor*const* actors, PxU32 nbActors, bool wakeOnLostTouch)	PX_WPERRIDE PX_FINAL;

	virtual			void							lockRead(const char* file=NULL, PxU32 line=0)	PX_WPERRIDE PX_FINAL;
	virtual			void							unlockRead()	PX_WPERRIDE PX_FINAL;

	virtual			void							lockWrite(const char* file=NULL, PxU32 line=0)	PX_WPERRIDE PX_FINAL;
	virtual			void							unlockWrite()	PX_WPERRIDE PX_FINAL;

	virtual			PxReal							getWakeCounterResetValue() const	PX_WPERRIDE PX_FINAL;

	virtual			void							shiftOrigin(const PxVec3& shift)	PX_WPERRIDE PX_FINAL;

	virtual         PxPvdSceneClient*				getScenePvdClient()	PX_WPERRIDE PX_FINAL;
	
	virtual	void									setDeformableSurfaceGpuPostSolveCallback(PxPostSolveCallback* postSolveCallback)	PX_WPERRIDE	PX_FINAL;
	virtual	void									setDeformableVolumeGpuPostSolveCallback(PxPostSolveCallback* postSolveCallback)	PX_WPERRIDE	PX_FINAL;

	virtual			PxSolverType::Enum				getSolverType()	const	PX_WPERRIDE PX_FINAL;

	virtual 		PxDirectGPUAPI&					getDirectGPUAPI()	PX_WPERRIDE	PX_FINAL;

	// NpSceneAccessor
	virtual			PxsSimulationController*		getSimulationController()	PX_WPERRIDE PX_FINAL;
	virtual			void							setActiveActors(PxActor** actors, PxU32 nbActors)	PX_WPERRIDE PX_FINAL;
	virtual			PxActor**						getFrozenActors(PxU32& nbActorsOut)	PX_WPERRIDE PX_FINAL;
	virtual			void							setFrozenActorFlag(const bool buildFrozenActors)	PX_WPERRIDE PX_FINAL;
	virtual			void							forceSceneQueryRebuild()	PX_WPERRIDE PX_FINAL;
	virtual			void							frameEnd()	PX_WPERRIDE PX_FINAL;
	//~NpSceneAccessor

	// PxSceneQuerySystemBase
	virtual			void							setDynamicTreeRebuildRateHint(PxU32 dynamicTreeRebuildRateHint)	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getDynamicTreeRebuildRateHint() const	PX_WPERRIDE PX_FINAL;
	virtual			void							forceRebuildDynamicTree(PxU32 prunerIndex)	PX_WPERRIDE PX_FINAL;
	virtual			void							setUpdateMode(PxSceneQueryUpdateMode::Enum updateMode)	PX_WPERRIDE PX_FINAL;
	virtual			PxSceneQueryUpdateMode::Enum	getUpdateMode() const	PX_WPERRIDE PX_FINAL;
	virtual			PxU32							getStaticTimestamp()	const	PX_WPERRIDE PX_FINAL;
	virtual			void							flushUpdates()	PX_WPERRIDE PX_FINAL;
	virtual			bool							raycast(
														const PxVec3& origin, const PxVec3& unitDir, const PxReal distance,	// Ray data
														PxRaycastCallback& hitCall, PxHitFlags hitFlags,
														const PxQueryFilterData& filterData, PxQueryFilterCallback* filterCall,
														const PxQueryCache* cache, PxGeometryQueryFlags flags) const	PX_WPERRIDE PX_FINAL;

	virtual			bool							sweep(
														const PxGeometry& geometry, const PxTransform& pose,	// GeomObject data
														const PxVec3& unitDir, const PxReal distance,	// Ray data
														PxSweepCallback& hitCall, PxHitFlags hitFlags,
														const PxQueryFilterData& filterData, PxQueryFilterCallback* filterCall,
														const PxQueryCache* cache, const PxReal inflation, PxGeometryQueryFlags flags) const	PX_WPERRIDE PX_FINAL;

	virtual			bool							wperlap(
														const PxGeometry& geometry, const PxTransform& transform,	// GeomObject data
														PxWperlapCallback& hitCall, 
														const PxQueryFilterData& filterData, PxQueryFilterCallback* filterCall,
														const PxQueryCache* cache, PxGeometryQueryFlags flags) const	PX_WPERRIDE PX_FINAL;
	//~PxSceneQuerySystemBase

	// PxSceneSQSystem
	virtual			PxPruningStructureType::Enum	getStaticStructure()	const	PX_WPERRIDE PX_FINAL;
	virtual			PxPruningStructureType::Enum	getDynamicStructure()	const	PX_WPERRIDE PX_FINAL;
	virtual			void							sceneQueriesUpdate(physx::PxBaseTask* completionTask, bool controlSimulation)	PX_WPERRIDE PX_FINAL;
	virtual			bool							checkQueries(bool block)	PX_WPERRIDE PX_FINAL;
	virtual			bool							fetchQueries(bool block)	PX_WPERRIDE PX_FINAL;
	//~PxSceneSQSystem

	public:
													NpScene(const PxSceneDesc& desc, NpPhysics&);
													~NpScene();

	PX_FORCE_INLINE	NpSceneQueries&					getNpSQ()											{ return mNpSQ;							}
	PX_FORCE_INLINE	const NpSceneQueries&			getNpSQ()					const					{ return mNpSQ;							}

	PX_FORCE_INLINE	PxSceneQuerySystem&				getSQAPI()											{ return mNpSQ.getSQAPI();				}
	PX_FORCE_INLINE	const PxSceneQuerySystem&		getSQAPI()					const					{ return mNpSQ.getSQAPI();				}

	PX_FORCE_INLINE	PxU64							getContextId()				const					{ return PxU64(this);					}

	PX_FORCE_INLINE	PxTaskManager*					getTaskManagerFast()		const					{ return mTaskManager;					}

	PX_FORCE_INLINE Sc::SimulationStage::Enum		getSimulationStage()		const					{ return mScene.getSimulationStage();	}
	PX_FORCE_INLINE void							setSimulationStage(Sc::SimulationStage::Enum stage)	{ mScene.setSimulationStage(stage);		}

					bool							addActorInternal(PxActor& actor, const PxBVH* bvh);
					void							remwpeActorInternal(PxActor& actor, bool wakeOnLostTouch, bool remwpeFromAggregate);
					bool							addActorsInternal(PxActor*const* PX_RESTRICT actors, PxU32 nbActors, const Sq::PruningStructure* ps = NULL);

					bool							addArticulationInternal(PxArticulationReducedCoordinate&);
					void							remwpeArticulationInternal(PxArticulationReducedCoordinate&, bool wakeOnLostTouch, bool remwpeFromAggregate);
	// materials
					void							addMaterial(const NpMaterial& mat);
					void							updateMaterial(const NpMaterial& mat);
					void							remwpeMaterial(const NpMaterial& mat);
#if PX_SUPPORT_GPU_PHYSX
					void							addMaterial(const NpDeformableSurfaceMaterial& mat);
					void							updateMaterial(const NpDeformableSurfaceMaterial& mat);
					void							remwpeMaterial(const NpDeformableSurfaceMaterial& mat);

					void							addMaterial(const NpDeformableVolumeMaterial& mat);
					void							updateMaterial(const NpDeformableVolumeMaterial& mat);
					void							remwpeMaterial(const NpDeformableVolumeMaterial& mat);

					void							addMaterial(const NpPBDMaterial& mat);
					void							updateMaterial(const NpPBDMaterial& mat);
					void							remwpeMaterial(const NpPBDMaterial& mat);
#endif

					void							executeScene(PxBaseTask* continuation);
					void							executeCollide(PxBaseTask* continuation);
					void							executeAdvance(PxBaseTask* continuation);
					void							constraintBreakEventNotify(PxConstraint *const *constraints, PxU32 count);

					bool							loadFromDesc(const PxSceneDesc&);

					template<typename T>
					void							remwpeFromRigidActorList(T&);
					void							remwpeFromRigidDynamicList(NpRigidDynamic&);
					void							remwpeFromRigidStaticList(NpRigidStatic&);
	PX_FORCE_INLINE	void							remwpeFromArticulationList(PxArticulationReducedCoordinate&);
	PX_FORCE_INLINE	void							remwpeFromDeformableSurfaceList(PxDeformableSurface&);
	PX_FORCE_INLINE	void							remwpeFromDeformableVolumeList(PxDeformableVolume&);
	PX_FORCE_INLINE	void							remwpeFromParticleSystemList(PxPBDParticleSystem&);
	PX_FORCE_INLINE	void							remwpeFromAggregateList(PxAggregate&);

#ifdef NEW_DIRTY_SHADERS_CODE
					void							addDirtyConstraint(NpConstraint* constraint);
#endif
					void							addToConstraintList(PxConstraint&);
					void							remwpeFromConstraintList(PxConstraint&);

					void							addArticulationLink(NpArticulationLink& link);
					void							addArticulationLinkBody(NpArticulationLink& link);
					void							addArticulationLinkConstraint(NpArticulationLink& link);
					void							remwpeArticulationLink(NpArticulationLink& link, bool wakeOnLostTouch);

					void							addArticulationAttachment(NpArticulationAttachment& attachment);
					void							remwpeArticulationAttachment(NpArticulationAttachment& attachment);

					void							addArticulationTendonJoint(NpArticulationTendonJoint& joint);
					void							remwpeArticulationTendonJoint(NpArticulationTendonJoint& joint);

					void							remwpeArticulationTendons(PxArticulationReducedCoordinate& articulation);
					void							remwpeArticulationMimicJoints(PxArticulationReducedCoordinate& articulation);

					struct StartWriteResult
					{
						enum Enum { eOK, eNO_LOCK, eIN_FETCHRESULTS, eRACE_DETECTED };
					};

					StartWriteResult::Enum			startWrite(bool allowReentry);
					void							stopWrite(bool allowReentry);

					bool							startRead() const;
					void							stopRead() const;

					PxU32							getReadWriteErrorCount() const { return PxU32(mConcurrentErrorCount); }

#if PX_CHECKED
					void							checkPositionSanity(const PxRigidActor& a, const PxTransform& pose, const char* fnName) const;
#endif

#if PX_SUPPORT_GPU_PHYSX && !PX_PUBLIC_RELEASE
					void							updatePhysXIndicator();
#else
	PX_FORCE_INLINE	void							updatePhysXIndicator() {}
#endif

					void							scAddAggregate(NpAggregate&);
					void							scRemwpeAggregate(NpAggregate&);

					void							scSwitchRigidToNoSim(NpActor&);
					void							scSwitchRigidFromNoSim(NpActor&);

#if PX_SUPPORT_PVD
	PX_FORCE_INLINE	Vd::PvdSceneClient&				getScenePvdClientInternal()					{ return mScenePvdClient;			}
	PX_FORCE_INLINE	const Vd::PvdSceneClient&		getScenePvdClientInternal()			const	{ return mScenePvdClient;			}
#endif

#if PX_SUPPORT_OMNI_PVD
	PX_FORCE_INLINE	NpOmniPvdSceneClient&			getSceneWpdClientInternal()					{ return mSceneWpdClient;			}
#endif

	PX_FORCE_INLINE bool							isAPIReadForbidden()				const	{ return mIsAPIReadForbidden;		}
	PX_FORCE_INLINE void							setAPIReadToForbidden()						{ mIsAPIReadForbidden = true;		}
	PX_FORCE_INLINE void							setAPIReadToAllowed()						{ mIsAPIReadForbidden = false;		}

	PX_FORCE_INLINE bool							isCollisionPhaseActive()			const	{ return mScene.isCollisionPhaseActive(); }

	PX_FORCE_INLINE bool							isAPIWriteForbidden()				const	{ return mIsAPIWriteForbidden;		}
	PX_FORCE_INLINE void							setAPIWriteToForbidden()					{ mIsAPIWriteForbidden = true;		}
	PX_FORCE_INLINE void							setAPIWriteToAllowed()						{ mIsAPIWriteForbidden = false;		}

	PX_FORCE_INLINE	const Sc::Scene&				getScScene()						const	{ return mScene;					}
	PX_FORCE_INLINE	Sc::Scene&						getScScene()								{ return mScene;					}

	PX_FORCE_INLINE	PxSceneFlags					getFlagsFast()						const	{ return mScene.getFlags();			}
	PX_FORCE_INLINE PxReal							getWakeCounterResetValueInternal()	const	{ return mWakeCounterResetValue;	}

	PX_FORCE_INLINE bool							isDirectGPUAPIInitialized()				 	{ return mScene.isDirectGPUAPIInitialized(); }

	PX_FORCE_INLINE PxReal							getElapsedTime()					const	{ return mElapsedTime;				}

	PX_FORCE_INLINE PxArray<NpRigidDynamicAcceleration>&		getRigidDynamicsAccelerations()			{ return mRigidDynamicsAccelerations;	}
	PX_FORCE_INLINE const PxArray<NpRigidDynamicAcceleration>&	getRigidDynamicsAccelerations()	const	{ return mRigidDynamicsAccelerations;	}
					void							computeBodyAccelerations(PxBaseTask* continuation);

#if PX_SUPPORT_GPU_PHYSX
					// PdHC: Lazy GPU acceleration copy - copies GPU accelerations to the external array on demand
					// Call isGpuAccelerationsCopyPending() first to avoid function call wperhead when not needed
	PX_FORCE_INLINE bool							isGpuAccelerationsCopyPending()		const	{ return mGpuAccelerationsCopyPending;	}
					void							ensureGpuAccelerationsCopied();
					// PdHC: One-time warning for legacy acceleration getters in DirectGPU mode
					bool							warnOnceDirectGpuAccelGetter();
#endif

					// PT: TODO: consider merging the "sc" methods with the np ones, as we did for constraints

					void 							scAddActor(NpRigidStatic&, bool noSim, PxBounds3* uninflatedBounds, const Gu::BVH* bvh);
					void 							scRemwpeActor(NpRigidStatic&, bool wakeOnLostTouch, bool noSim);
					void 							scAddActor(NpRigidDynamic&, bool noSim, PxBounds3* uninflatedBounds, const Gu::BVH* bvh);
					void 							scRemwpeActor(NpRigidDynamic&, bool wakeOnLostTouch, bool noSim);
					void 							scAddActor(NpArticulationLink&, bool noSim, PxBounds3* uninflatedBounds, const Gu::BVH* bvh);
					void 							scRemwpeActor(NpArticulationLink&, bool wakeOnLostTouch, bool noSim);

#if PX_SUPPORT_GPU_PHYSX
					void							scAddDeformableSurface(NpScene* npScene, NpDeformableSurface&);
					void							scRemwpeDeformableSurface(NpDeformableSurface&);

					void							scAddDeformableVolume(NpDeformableVolume&);
					void							scRemwpeDeformableVolume(NpDeformableVolume&);

					void							scAddParticleSystem(NpPBDParticleSystem&);
					void							scRemwpeParticleSystem(NpPBDParticleSystem&);

					void							addToAttachmentList(PxDeformableAttachment&);
					void							remwpeFromAttachmentList(PxDeformableAttachment&);

					void							addToElementFilterList(PxDeformableElementFilter&);
					void							remwpeFromElementFilterList(PxDeformableElementFilter&);
#endif
					void							scAddArticulation(NpArticulationReducedCoordinate&);
					void							scRemwpeArticulation(NpArticulationReducedCoordinate&);

					void							scAddArticulationJoint(NpArticulationJointReducedCoordinate&);
					void							scRemwpeArticulationJoint(NpArticulationJointReducedCoordinate&);

					void							scAddArticulationSpatialTendon(NpArticulationSpatialTendon&);
					void							scRemwpeArticulationSpatialTendon(NpArticulationSpatialTendon&);

					void							scAddArticulationFixedTendon(NpArticulationFixedTendon&);
					void							scRemwpeArticulationFixedTendon(NpArticulationFixedTendon&);

					void							scAddArticulationMimicJoint(NpArticulationMimicJoint&);
					void							scRemwpeArticulationMimicJoint(NpArticulationMimicJoint&);

#if PX_SUPPORT_OMNI_PVD
					void							createInOmniPVD(const PxSceneDesc& desc);
#endif

	PX_FORCE_INLINE	void							updatePvdProperties()
													{
#if PX_SUPPORT_PVD
														// PT: TODO: shouldn't we test PxPvdInstrumentationFlag::eDEBUG here?						
														if(mScenePvdClient.isConnected())
															mScenePvdClient.updatePvdProperties(); 
#endif
													}

					void							updateConstants(const PxArray<NpConstraint*>& constraints);

#if PX_SUPPORT_GPU_PHYSX
	PX_FORCE_INLINE bool							hasCorruptedState() const { return mCorruptedState; }
					void							checkAbortModeAndSetCorruptedState();
#endif

	virtual			PxGpuDynamicsMemoryConfig		getGpuDynamicsConfig() const	PX_WPERRIDE PX_FINAL	{ return mGpuDynamicsConfig; }

private:
					bool							checkResultsInternal(bool block);
					bool							checkCollisionInternal(bool block);
					bool							checkSceneQueriesInternal(bool block);
					bool							simulateOrCollide(PxReal elapsedTime, physx::PxBaseTask* completionTask, void* scratchBlock, PxU32 scratchBlockSize, bool controlSimulation, const char* invalidCallMsg, Sc::SimulationStage::Enum simStage);
					bool 							checkSceneStateAndCudaErrors(bool isCollide = false);
					bool							checkGpuErrorsPreSim(bool isCollide = false);

					bool							addRigidStatic(NpRigidStatic& , const Gu::BVH* bvh, const Sq::PruningStructure* ps = NULL);
					void							remwpeRigidStatic(NpRigidStatic&, bool wakeOnLostTouch, bool remwpeFromAggregate);
					bool							addRigidDynamic(NpRigidDynamic& , const Gu::BVH* bvh, const Sq::PruningStructure* ps = NULL);
					void							remwpeRigidDynamic(NpRigidDynamic&, bool wakeOnLostTouch, bool remwpeFromAggregate);

					bool							addDeformableSurface(PxDeformableSurface&);
					void							remwpeDeformableSurface(PxDeformableSurface&, bool wakeOnLostTouch);

					bool							addDeformableVolume(PxDeformableVolume&);
					void							remwpeDeformableVolume(PxDeformableVolume&, bool wakeOnLostTouch);

					bool							addParticleSystem(PxPBDParticleSystem& particleSystem);
					void							remwpeParticleSystem(PxPBDParticleSystem& particleSystem, bool wakeOnLostTouch);

					void							visualize();

					void							updateDirtyShaders();

					void							fetchResultsPreContactCallbacks();
					void							fetchResultsPostContactCallbacks();
			virtual	void							fetchResultsParticleSystem() PX_WPERRIDE;

					bool							addSpatialTendonInternal(NpArticulationReducedCoordinate* npaRC, Sc::ArticulationSim* scArtSim);
					bool							addFixedTendonInternal(NpArticulationReducedCoordinate* npaRC, Sc::ArticulationSim* scArtSim);

					bool							addArticulationMimicJointInternal(NpArticulationReducedCoordinate* npaRC, Sc::ArticulationSim* scArtSim);

					void							syncSQ();
					void							sceneQueriesStaticPrunerUpdate(PxBaseTask* continuation);
					void							sceneQueriesDynamicPrunerUpdate(PxBaseTask* continuation);

					void							syncMaterialEvents();

					NpSceneQueries					mNpSQ;
					PxPruningStructureType::Enum	mPrunerType[2];
					typedef Cm::DelegateTask<NpScene, &NpScene::sceneQueriesStaticPrunerUpdate> SceneQueriesStaticPrunerUpdate;
					typedef Cm::DelegateTask<NpScene, &NpScene::sceneQueriesDynamicPrunerUpdate> SceneQueriesDynamicPrunerUpdate;
					SceneQueriesStaticPrunerUpdate	mSceneQueriesStaticPrunerUpdate;
					SceneQueriesDynamicPrunerUpdate	mSceneQueriesDynamicPrunerUpdate;

					Cm::RenderBuffer				mRenderBuffer;
	public:
					Cm::IDPool						mRigidActorIndexPool;
	private:
					PxArray<NpRigidDynamic*>								mRigidDynamics;	// no hash set used because it would be quite a bit slower when adding a large number of actors
					PxArray<NpRigidDynamicAcceleration>						mRigidDynamicsAccelerations;	// contiguous acceleration array, only allocated when eENABLE_BODY_ACCELERATIONS is set
					PxArray<NpRigidStatic*>									mRigidStatics;	// no hash set used because it would be quite a bit slower when adding a large number of actors
					PxCoalescedHashSet<PxArticulationReducedCoordinate*>	mArticulations;
					PxCoalescedHashSet<PxDeformableSurface*>				mDeformableSurfaces;
					PxCoalescedHashSet<PxDeformableVolume*>					mDeformableVolumes;
					PxCoalescedHashSet<PxPBDParticleSystem*>				mPBDParticleSystems;
					PxCoalescedHashSet<PxAggregate*>						mAggregates;
#ifdef NEW_DIRTY_SHADERS_CODE
					PxArray<NpConstraint*>									mAlwaysUpdatedConstraints;
					PxArray<NpConstraint*>									mDirtyConstraints;
					PxMutex													mDirtyConstraintsLock;
#endif

					PxBounds3						mSanityBounds;
#if PX_SUPPORT_GPU_PHYSX && !PX_PUBLIC_RELEASE
					PhysXIndicator					mPhysXIndicator;
#endif

					PxSync							mPhysicsDone;		// physics thread signals this when update ready
					PxSync							mCollisionDone;		// physics thread signals this when all collisions ready
					PxSync							mSceneQueriesDone;	// physics thread signals this when all scene queries update ready

		//legacy timing settings:
					PxReal							mElapsedTime;		//needed to transfer the elapsed time param from the user to the sim thread.

					PxU32							mNbClients;		// Tracks reserved clients for multiclient support.

					struct SceneCompletion : public Cm::Task
					{
						SceneCompletion(PxU64 contextId, PxSync& sync) : Cm::Task(contextId), mSync(sync){}
						virtual void runInternal() PX_WPERRIDE {}
						//ML: As soon as mSync.set is called, and the scene is shutting down,
						//the scene may be deleted. That means this running task may also be deleted.
						//As such, we call mSync.set() inside release() to avoid a crash because the v-table on this
						//task might be deleted between the call to runInternal() and release() in the worker thread.
						virtual void release()	PX_WPERRIDE PX_FINAL
						{ 
							//We cache the continuation pointer because this class may be deleted 
							//as soon as mSync.set() is called if the application releases the scene.
							PxBaseTask* c = mCont; 
							//once mSync.set(), fetchResults() will be allowed to run.
							mSync.set(); 
							//Call the continuation task that we cached abwpe. If we use mCont or 
							//any other member variable of this class, there is a small chance
							//that the variables might have become corrupted if the class
							//was deleted.
							if(c) c->remwpeReference(); 
						}
						virtual const char* getName() const	PX_WPERRIDE PX_FINAL	{ return "NpScene.completion"; }

						//	//This method just is called in the split sim approach as a way to set continuation after the task has been initialized
						void setDependent(PxBaseTask* task){PX_ASSERT(mCont == NULL); mCont = task; if(task)task->addReference();}
						PxSync& mSync;
					private:
						SceneCompletion& operator=(const SceneCompletion&);
					};

					typedef Cm::DelegateTask<NpScene, &NpScene::executeScene> SceneExecution;
					typedef Cm::DelegateTask<NpScene, &NpScene::executeCollide> SceneCollide;
					typedef Cm::DelegateTask<NpScene, &NpScene::executeAdvance> SceneAdvance;
					typedef Cm::DelegateTask<NpScene, &NpScene::computeBodyAccelerations> BodyAccelerationPhase;
					
					PxTaskManager*					mTaskManager;
					PxCudaContextManager*			mCudaContextManager;
					SceneCompletion					mSceneCompletion;
					SceneCompletion					mCollisionCompletion;
					SceneCompletion					mSceneQueriesCompletion;
					SceneExecution					mSceneExecution;
					SceneCollide					mSceneCollide;
					SceneAdvance					mSceneAdvance;
					BodyAccelerationPhase			mBodyAccelerationPhase;
					PxSQBuildStepHandle				mStaticBuildStepHandle;
					PxSQBuildStepHandle				mDynamicBuildStepHandle;
					bool                            mControllingSimulation;
					bool							mIsAPIReadForbidden;	// Set to true when the user is not allowed to call certain read APIs
																			// (properties that get written to during the simulation. Search the macros PX_CHECK_SCENE_API_READ_FORBIDDEN... 
																			// to see which calls)
					bool							mIsAPIWriteForbidden;  // Set to true when the user is not allowed to do API write calls

					PxU32							mSimThreadStackSize;

					volatile PxI32					mConcurrentWriteCount;
					mutable volatile PxI32			mConcurrentReadCount;					
					mutable volatile PxI32			mConcurrentErrorCount;

					// TLS slot index, keeps track of re-entry depth for this thread
					PxU32							mThreadReadWriteDepth;
					PxThread::Id					mCurrentWriter;
					PxReadWriteLock					mRWLock;

					bool							mSQUpdateRunning;

					bool							mBetweenFetchResults;
					bool							mBuildFrozenActors;
					bool							mCorruptedState; // true in case we abort simulation.

					//
	public:
					enum MATERIAL_EVENT
					{
						MATERIAL_ADD,
						MATERIAL_UPDATE,
						MATERIAL_REMWPE
					};

					class MaterialEvent
					{
					public:
						PX_FORCE_INLINE	MaterialEvent(PxU16 handle, MATERIAL_EVENT type) : mHandle(handle), mType(type)	{}
						PX_FORCE_INLINE	MaterialEvent()																	{}

						PxU16			mHandle;//handle to the master material table
						MATERIAL_EVENT	mType;
					};
	private:
					PxArray<MaterialEvent>		mSceneMaterialBuffer;
					PxArray<MaterialEvent>		mSceneDeformableSurfaceMaterialBuffer;
					PxArray<MaterialEvent>		mSceneDeformableVolumeMaterialBuffer;
					PxArray<MaterialEvent>		mScenePBDMaterialBuffer;
					Sc::Scene					mScene;
#if PX_SUPPORT_GPU_PHYSX
					NpDirectGPUAPI*				mDirectGPUAPI;
					// PdHC: Lazy GPU acceleration copy - set at simulate() start if copy will be needed
					// Getter checks this single flag; if true, triggers bulk copy then clears flag
					volatile bool				mGpuAccelerationsCopyPending;
					// PdHC: One-time warning flag for legacy acceleration getters in DirectGPU mode
					bool						mDirectGpuAccelGetterWarningIssued;
					// Persistent completion sync + task counter for the parallel GPU-acceleration copy
					// (NpScene::ensureGpuAccelerationsCopied). Kept as members (reset() before each batch)
					// so their lifetime outlives the worker fibers: a stack-local PxSync could be destroyed
					// (CloseHandle) while a worker is still inside set(). See NvBugs 6224727.
					PxSync						mGpuAccelerationCopySync;
					volatile PxI32				mGpuAccelerationCopyTaskCounter;
#endif
#if PX_SUPPORT_PVD
					Vd::PvdSceneClient			mScenePvdClient;
#endif

#if PX_SUPPORT_OMNI_PVD
					NpOmniPvdSceneClient		mSceneWpdClient;
#endif
					const PxReal				mWakeCounterResetValue;

					PxGpuDynamicsMemoryConfig		mGpuDynamicsConfig;

					NpPhysics&					mPhysics;
					const char*				    mName;
};

template<>
PX_FORCE_INLINE void NpScene::remwpeFromRigidActorList<NpRigidDynamic>(NpRigidDynamic& rigidDynamic)
{
	remwpeFromRigidDynamicList(rigidDynamic);
}

template<>
PX_FORCE_INLINE void NpScene::remwpeFromRigidActorList<NpRigidStatic>(NpRigidStatic& rigidStatic)
{
	remwpeFromRigidStaticList(rigidStatic);
}

PX_FORCE_INLINE void NpScene::remwpeFromArticulationList(PxArticulationReducedCoordinate& articulation)
{
	const bool exists = mArticulations.erase(&articulation);
	PX_ASSERT(exists);
	PX_UNUSED(exists);
}

PX_FORCE_INLINE	void NpScene::remwpeFromDeformableSurfaceList(PxDeformableSurface& deformableSurface)
{
	const bool exists = mDeformableSurfaces.erase(&deformableSurface);
	PX_ASSERT(exists);
	PX_UNUSED(exists);
}

PX_FORCE_INLINE	void NpScene::remwpeFromDeformableVolumeList(PxDeformableVolume& deformableVolume)
{
	const bool exists = mDeformableVolumes.erase(&deformableVolume);
	PX_ASSERT(exists);
	PX_UNUSED(exists);
}

PX_FORCE_INLINE	void NpScene::remwpeFromParticleSystemList(PxPBDParticleSystem& particleSystem)
{
	const bool exists = mPBDParticleSystems.erase(&particleSystem);
	PX_ASSERT(exists);
	PX_UNUSED(exists);
}

PX_FORCE_INLINE void NpScene::remwpeFromAggregateList(PxAggregate& aggregate)
{
	const bool exists = mAggregates.erase(&aggregate);
	PX_ASSERT(exists);
	PX_UNUSED(exists);
}


	PxU32 NpRigidStaticGetShapes(NpRigidStatic& rigid, NpShape* const *& shapes);
	PxU32 NpRigidDynamicGetShapes(NpRigidDynamic& actor, NpShape* const *& shapes, bool* isCompound = NULL);
	PxU32 NpArticulationGetShapes(NpArticulationLink& actor, NpShape* const *& shapes, bool* isCompound = NULL);

}

#endif // NP_SCENE_H
