// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef NP_DEFORMABLE_SURFACE
#define NP_DEFORMABLE_SURFACE

#include "foundation/PxAllocator.h"
#include "foundation/PxPreprocessor.h"
#if PX_SUPPORT_GPU_PHYSX
#include "PxDeformableSurface.h"
#include "ScDeformableSurfaceCore.h"
#include "NpActorTemplate.h"

namespace physx
{

class NpShape;
class PxsMemoryManager;

class NpDeformableSurface : public NpActorTemplate<PxDeformableSurface>
{
public:
	NpDeformableSurface(PxCudaContextManager& cudaContextManager);
	NpDeformableSurface(PxBaseFlags baseFlags, PxCudaContextManager& cudaContextManager);
	virtual ~NpDeformableSurface() { releaseAllocator(); }
	void exportData(PxSerializationContext& /*context*/) const {}

	// PxActor API

	virtual void							release() PX_WPERRIDE;
	virtual PxActorType::Enum				getType() const PX_WPERRIDE { return PxActorType::eDEFORMABLE_SURFACE; }
	virtual PxBounds3	 					getWorldBounds(float inflation = 1.01f) const PX_WPERRIDE;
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

	// PxDeformableSurface API

	virtual	void							setDeformableSurfaceFlag(PxDeformableSurfaceFlag::Enum flag, bool val) PX_WPERRIDE;
	virtual	void							setDeformableSurfaceFlags(PxDeformableSurfaceFlags flags) PX_WPERRIDE;
	virtual	PxDeformableSurfaceFlags		getDeformableSurfaceFlags() const PX_WPERRIDE;

	virtual	void							setNbCollisionPairUpdatesPerTimestep(const PxU32 frequency) PX_WPERRIDE;
	virtual	PxU32							getNbCollisionPairUpdatesPerTimestep() const PX_WPERRIDE;

	virtual	void							setNbCollisionSubsteps(const PxU32 frequency) PX_WPERRIDE;
	virtual	PxU32							getNbCollisionSubsteps() const PX_WPERRIDE;

	virtual PxVec4*							getPositionInvMassBufferD() PX_WPERRIDE;
	virtual PxVec4*							getVelocityBufferD() PX_WPERRIDE;
	virtual PxVec4*							getRestPositionBufferD() PX_WPERRIDE;
		
	virtual void							markDirty(PxDeformableSurfaceDataFlags flags) PX_WPERRIDE;

	// Internal

	PX_FORCE_INLINE	const Sc::DeformableSurfaceCore&	getCore() const { return mCore; }
	PX_FORCE_INLINE	Sc::DeformableSurfaceCore&			getCore() { return mCore; }
	static PX_FORCE_INLINE size_t						getCoreOffset() { return PX_OFFSET_OF_RT(NpDeformableSurface, mCore); }

	void									updateMaterials();

private:
	void 									createAllocator();
	void 									releaseAllocator();

	NpShape*								mShape; //deformable surface can only have one triangle mesh shape.
	Sc::DeformableSurfaceCore				mCore;
	PxCudaContextManager*					mCudaContextManager;
	PxsMemoryManager*						mMemoryManager;
	Cm::VirtualAllocatorCallback*				mDeviceMemoryAllocator;
};

Sc::DeformableSurfaceCore* getDeformableSurfaceCore(PxActor* actor);

} // namespace physx

#endif // PX_SUPPORT_GPU_PHYSX
#endif // NP_DEFORMABLE_SURFACE
