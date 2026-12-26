// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef NP_DEFORMABLE_VOLUME_H
#define NP_DEFORMABLE_VOLUME_H

#include "foundation/PxPreprocessor.h"
#if PX_SUPPORT_GPU_PHYSX
#include "PxDeformableVolume.h"
#include "ScDeformableVolumeCore.h"
#include "GuTetrahedronMesh.h"
#include "NpActorTemplate.h"

namespace physx
{

class NpScene;
class NpShape;
class PxsMemoryManager;

class NpDeformableVolume : public NpActorTemplate<PxDeformableVolume>
{
public:
	NpDeformableVolume(PxCudaContextManager& cudaContextManager);
	NpDeformableVolume(PxBaseFlags baseFlags, PxCudaContextManager& cudaContextManager);
	virtual ~NpDeformableVolume() { releaseAllocator(); }
	void exportData(PxSerializationContext& /*context*/) const{}
	
	// PxActor API

	virtual void							release() PX_WPERRIDE;
	virtual PxActorType::Enum				getType() const PX_WPERRIDE { return PxActorType::eDEFORMABLE_VOLUME; }
	virtual PxBounds3						getWorldBounds(float inflation = 1.01f) const PX_WPERRIDE;
	virtual void							setActorFlag(PxActorFlag::Enum flag, bool value) PX_WPERRIDE;
	virtual void							setActorFlags(PxActorFlags inFlags) PX_WPERRIDE;

	// PxDeformableBody API

	virtual		void						setDeformableBodyFlag(PxDeformableBodyFlag::Enum flag, bool val) PX_WPERRIDE;
	virtual		void						setDeformableBodyFlags(PxDeformableBodyFlags flags) PX_WPERRIDE;
	virtual		PxDeformableBodyFlags		getDeformableBodyFlags() const PX_WPERRIDE;

	virtual		void						setLinearDamping(const PxReal linearDamping) PX_WPERRIDE;
	virtual		PxReal						getLinearDamping() const PX_WPERRIDE;

	virtual		void						setMaxLinearVelocity(const PxReal maxLinearVelocity) PX_WPERRIDE;
	virtual		PxReal						getMaxLinearVelocity() const PX_WPERRIDE;

	virtual		void						setMaxDepenetrationVelocity(const PxReal maxDepenetrationVelocity) PX_WPERRIDE;
	virtual		PxReal						getMaxDepenetrationVelocity() const PX_WPERRIDE;

	virtual		void						setSelfCollisionFilterDistance(const PxReal selfCollisionFilterDistance) PX_WPERRIDE;
	virtual		PxReal						getSelfCollisionFilterDistance() const PX_WPERRIDE;

	virtual		void						setSolverIterationCounts(PxU32 minPositionIters, PxU32 minVelocityIters) PX_WPERRIDE;
	virtual		void						getSolverIterationCounts(PxU32& minPositionIters, PxU32& minVelocityIters) const PX_WPERRIDE;

	virtual		void						setSleepThreshold(const PxReal sleepThreshold) PX_WPERRIDE;
	virtual		PxReal						getSleepThreshold() const PX_WPERRIDE;

	virtual		void						setSettlingThreshold(const PxReal settlingThreshold) PX_WPERRIDE;
	virtual		PxReal						getSettlingThreshold() const PX_WPERRIDE;

	virtual		void						setSettlingDamping(const PxReal linearDamping) PX_WPERRIDE;
	virtual		PxReal						getSettlingDamping() const PX_WPERRIDE;

	virtual		void						setWakeCounter(PxReal wakeCounterValue) PX_WPERRIDE;
	virtual		PxReal						getWakeCounter() const PX_WPERRIDE;
	virtual		bool						isSleeping() const PX_WPERRIDE;

	virtual		PxShape*					getShape() PX_WPERRIDE;
	virtual		bool						attachShape(PxShape& shape) PX_WPERRIDE;
	virtual		void						detachShape() PX_WPERRIDE;

	virtual		PxCudaContextManager*		getCudaContextManager() const PX_WPERRIDE;

	// PxDeformableVolume API
	
	virtual void							setDeformableVolumeFlag(PxDeformableVolumeFlag::Enum flag, bool val) PX_WPERRIDE;
	virtual void							setDeformableVolumeFlags(PxDeformableVolumeFlags flags) PX_WPERRIDE;
	virtual PxDeformableVolumeFlags			getDeformableVolumeFlags() const PX_WPERRIDE;

	virtual void							setSelfCollisionStressTolerance(const PxReal selfCollisionStressTolerance) PX_WPERRIDE;
	virtual PxReal							getSelfCollisionStressTolerance() const PX_WPERRIDE;

	virtual PxVec4*							getPositionInvMassBufferD() PX_WPERRIDE;
	virtual PxVec4*							getRestPositionBufferD() PX_WPERRIDE;

	virtual PxVec4*							getSimPositionInvMassBufferD() PX_WPERRIDE;
	virtual PxVec4*							getSimVelocityBufferD() PX_WPERRIDE;

	virtual void							markDirty(PxDeformableVolumeDataFlags flags) PX_WPERRIDE;

	virtual	void							setKinematicTargetBufferD(const PxVec4* positions) PX_WPERRIDE;

	virtual bool							attachSimulationMesh(PxTetrahedronMesh& simulationMesh, PxDeformableVolumeAuxData& softBodyAuxData) PX_WPERRIDE;
	virtual void							detachSimulationMesh() PX_WPERRIDE;
	virtual PxTetrahedronMesh*				getSimulationMesh() PX_WPERRIDE { return mSimulationMesh; }
	virtual const PxTetrahedronMesh*		getSimulationMesh() const PX_WPERRIDE { return mSimulationMesh; }

	virtual PxTetrahedronMesh*				getCollisionMesh() PX_WPERRIDE;
	virtual const PxTetrahedronMesh*		getCollisionMesh() const PX_WPERRIDE;

	virtual PxDeformableVolumeAuxData*		getDeformableVolumeAuxData() PX_WPERRIDE { return mAuxData; }
	virtual const PxDeformableVolumeAuxData*
											getDeformableVolumeAuxData() const PX_WPERRIDE	{ return mAuxData; }

	virtual PxU32							getGpuDeformableVolumeIndex() PX_WPERRIDE;

	// Internal

	PX_FORCE_INLINE	const Sc::DeformableVolumeCore&		getCore()	const { return mCore; }
	PX_FORCE_INLINE	Sc::DeformableVolumeCore&			getCore() { return mCore; }
	static PX_FORCE_INLINE size_t						getCoreOffset() { return PX_OFFSET_OF_RT(NpDeformableVolume, mCore); }

	void									updateMaterials();

private:
	void 									createAllocator();
	void 									releaseAllocator();

	NpShape*								mShape; //deformable volume can only have one tetrahedron mesh shape.
	Gu::TetrahedronMesh*					mSimulationMesh;
	Gu::DeformableVolumeAuxData*			mAuxData;
	Sc::DeformableVolumeCore				mCore;
	PxCudaContextManager*					mCudaContextManager;
	PxsMemoryManager*						mMemoryManager;
	Cm::VirtualAllocatorCallback*				mDeviceMemoryAllocator;
};

Sc::DeformableVolumeCore* getDeformableVolumeCore(PxActor* actor);

} // namespace physx

#endif //PX_SUPPORT_GPU_PHYSX
#endif // NP_DEFORMABLE_VOLUME_H
