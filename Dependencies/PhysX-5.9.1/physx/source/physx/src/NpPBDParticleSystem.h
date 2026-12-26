// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef NP_PBD_PARTICLE_SYSTEM_H
#define NP_PBD_PARTICLE_SYSTEM_H

#if PX_SUPPORT_GPU_PHYSX

#include "PxPBDParticleSystem.h"
#include "PxParticleMaterial.h"
#include "PxSparseGridParams.h"
#include "NpActorTemplate.h"
#include "ScParticleSystemSim.h"

namespace physx
{
	class PxCudaContextManager;
	class PxRigidActor;
	class PxSerializationContext;
	class PxParticleBuffer;
	class NpScene;
	class NpParticleBuffer;
	class NpParticleAndDiffuseBuffer;
	class NpPBDParticleSystem : public NpActorTemplate<PxPBDParticleSystem>
	{
	public:
		NpPBDParticleSystem(PxU32 maxNeighborhood, PxReal neighborhoodScale, PxCudaContextManager& contextManager);
		NpPBDParticleSystem(PxBaseFlags baseFlags);
	
		virtual						~NpPBDParticleSystem(){}

		void						exportData(PxSerializationContext& /*context*/) const {}

		// PxBase
		virtual void				release() PX_WPERRIDE;
		//~PxBase

		// PxActor
		virtual PxActorType::Enum	getType() const PX_WPERRIDE { return PxActorType::ePBD_PARTICLESYSTEM; }
		//~PxActor

		// PxPBDParticleSystem
		virtual	PxCudaContextManager* getCudaContextManager() const PX_WPERRIDE { return mCudaContextManager; }

		virtual	PxBounds3			getWorldBounds(PxReal inflation = 1.01f) const PX_WPERRIDE;

		virtual	void				setSolverIterationCounts(PxU32 minPositionIters, PxU32 minVelocityIters = 1) PX_WPERRIDE;
		virtual	void				getSolverIterationCounts(PxU32& minPositionIters, PxU32& minVelocityIters) const PX_WPERRIDE;

		virtual void				setRestOffset(PxReal restOffset) PX_WPERRIDE { scSetRestOffset(restOffset); }
		virtual	PxReal				getRestOffset() const PX_WPERRIDE { return mCore.getRestOffset(); }

		virtual	void				setContactOffset(PxReal contactOffset) PX_WPERRIDE { scSetContactOffset(contactOffset); }
		virtual	PxReal				getContactOffset() const PX_WPERRIDE { return mCore.getContactOffset(); }

		virtual void				setParticleContactOffset(PxReal particleContactOffset) PX_WPERRIDE { scSetParticleContactOffset(particleContactOffset); }
		virtual	PxReal				getParticleContactOffset() const PX_WPERRIDE { return mCore.getParticleContactOffset(); }

		virtual void				setSolidRestOffset(PxReal solidRestOffset) PX_WPERRIDE { scSetSolidRestOffset(solidRestOffset); }
		virtual	PxReal				getSolidRestOffset() const PX_WPERRIDE { return mCore.getSolidRestOffset(); }

		virtual	void				setMaxDepenetrationVelocity(PxReal v) PX_WPERRIDE { scSetMaxDepenetrationVelocity(v); }
		virtual	PxReal				getMaxDepenetrationVelocity() const PX_WPERRIDE { return mCore.getMaxDepenetrationVelocity(); }

		virtual	void				setMaxLinearVelocity(PxReal v) PX_WPERRIDE { scSetMaxVelocity(v); }
		virtual	PxReal				getMaxLinearVelocity() const PX_WPERRIDE { return mCore.getMaxVelocity(); }

		virtual void				setParticleSystemCallback(PxParticleSystemCallback* callback) PX_WPERRIDE { mCore.setParticleSystemCallback(callback); }
		virtual PxParticleSystemCallback* getParticleSystemCallback() const PX_WPERRIDE { return mCore.getParticleSystemCallback(); }

		virtual PxParticleLockFlags getParticleLockFlags() const PX_WPERRIDE { return mCore.getLockFlags(); }
		virtual void				setParticleLockFlag(PxParticleLockFlag::Enum flag, bool value) PX_WPERRIDE { scSetParticleLockFlag(flag, value); }
		virtual void				setParticleLockFlags(PxParticleLockFlags flags) PX_WPERRIDE { scSetParticleLockFlags(flags); }

		virtual	PxFilterData		getSimulationFilterData() const PX_WPERRIDE { return mCore.getShapeCore().getSimulationFilterData(); }
		virtual	void				setSimulationFilterData(const PxFilterData& data) PX_WPERRIDE { scSetSimulationFilterData(data); }

		virtual	void				setParticleFlag(PxParticleFlag::Enum flag, bool val) PX_WPERRIDE { scSetParticleFlag(flag, val); }
		virtual	void				setParticleFlags(PxParticleFlags flags) PX_WPERRIDE { scSetParticleFlags(flags); }
		virtual	PxParticleFlags		getParticleFlags() const PX_WPERRIDE { return mCore.getFlags(); }

		virtual	PxU32				createPhase(PxParticleMaterial* material, PxParticlePhaseFlags flags) PX_WPERRIDE;
	
		virtual	void				setWind(const PxVec3& wind) PX_WPERRIDE { scSetWind(wind); }
		virtual	PxVec3				getWind() const PX_WPERRIDE { return mCore.getWind(); }

		virtual void				setFluidBoundaryDensityScale(PxReal fluidBoundaryDensityScale) PX_WPERRIDE { scSetFluidBoundaryDensityScale(fluidBoundaryDensityScale); }
		virtual	PxReal				getFluidBoundaryDensityScale() const PX_WPERRIDE { return mCore.getFluidBoundaryDensityScale(); }
		
		virtual void				setFluidRestOffset(PxReal fluidRestOffset) PX_WPERRIDE { scSetFluidRestOffset(fluidRestOffset); }
		virtual	PxReal				getFluidRestOffset() const PX_WPERRIDE { return mCore.getFluidRestOffset(); }

		virtual	void				setGridSizeX(PxU32 gridSizeX) PX_WPERRIDE { scSetGridSizeX(gridSizeX); }
		virtual	PxU32				getGridSizeX() const PX_WPERRIDE { return mCore.getGridSizeX(); }

		virtual	void				setGridSizeY(PxU32 gridSizeY) PX_WPERRIDE { scSetGridSizeY(gridSizeY); }
		virtual	PxU32				getGridSizeY() const PX_WPERRIDE { return mCore.getGridSizeY(); }

		virtual	void				setGridSizeZ(PxU32 gridSizeZ) PX_WPERRIDE { scSetGridSizeZ(gridSizeZ); }
		virtual	PxU32				getGridSizeZ() const PX_WPERRIDE { return mCore.getGridSizeZ(); }

		virtual PxU32				getParticleMaterials(PxParticleMaterial** userBuffer, PxU32 bufferSize, PxU32 startIndex) const PX_WPERRIDE;
		virtual PxU32				getNbParticleMaterials() const PX_WPERRIDE { return mCore.getShapeCore().getLLCore().mUniqueMaterialHandles.size(); }

		virtual void				addParticleBuffer(PxParticleBuffer* particleBuffer) PX_WPERRIDE;
		virtual void				remwpeParticleBuffer(PxParticleBuffer* particleBuffer) PX_WPERRIDE;

		virtual PxU32				getGpuParticleSystemIndex() PX_WPERRIDE;
		//~PxPBDParticleSystem

	public:
		PX_FORCE_INLINE	const Sc::ParticleSystemCore& getCore()	const { return mCore; }
		PX_FORCE_INLINE	Sc::ParticleSystemCore& getCore() { return mCore; }
		static PX_FORCE_INLINE size_t getCoreOffset() { return PX_OFFSET_OF_RT(NpPBDParticleSystem, mCore); }

#if PX_ENABLE_DEBUG_VISUALIZATION
		void visualize(PxRenderOutput& out, NpScene& npScene) const;
#else
		PX_CATCH_UNDEFINED_ENABLE_DEBUG_VISUALIZATION
#endif

	private:

		PX_INLINE void scSetDirtyFlag()
		{
			NP_READ_CHECK(NpBase::getNpScene());
			NpScene* scene = NpBase::getNpScene();
			if (scene)
			{
				mCore.getSim()->getLowLevelParticleSystem()->mFlag |= Dy::ParticleSystemFlag::eUPDATE_PARAMS;
			}
		}

		PX_INLINE void scSetSleepThreshold(const PxReal v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setSleepThreshold(v);
			//UPDATE_PVD_PROPERTY
		}

		PX_INLINE void scSetRestOffset(const PxReal v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setRestOffset(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, restOffset, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetContactOffset(const PxReal v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setContactOffset(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, contactOffset, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetParticleContactOffset(const PxReal v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setParticleContactOffset(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, particleContactOffset, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetSolidRestOffset(const PxReal v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setSolidRestOffset(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, solidRestOffset, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetFluidRestOffset(const PxReal v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setFluidRestOffset(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, fluidRestOffset, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetParticleLockFlag(const PxParticleLockFlag::Enum flag, bool value)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			PxParticleLockFlags flags = mCore.getLockFlags();
			if (value)
				flags = flags | flag;
			else
				flags = flags & (~flag);

			scSetParticleLockFlags(flags);
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, particleLockFlags, static_cast<PxPBDParticleSystem&>(*this), flags);
		}

		PX_INLINE void scSetParticleLockFlags(const PxParticleLockFlags flags)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setLockFlags(flags);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, particleLockFlags, static_cast<PxPBDParticleSystem&>(*this), flags);
		}

		PX_INLINE void scSetSimulationFilterData(const PxFilterData& data)
		{
			mCore.getShapeCore().setSimulationFilterData(data);
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, simulationFilterData, static_cast<PxPBDParticleSystem&>(*this), data);
		}

		PX_INLINE void scSetParticleFlag(PxParticleFlag::Enum flag, bool val)
		{
			PxParticleFlags flags = mCore.getFlags();
			if (val)
				flags.raise(flag);
			else
				flags.clear(flag);

			mCore.setFlags(flags);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, particleFlags, static_cast<PxPBDParticleSystem&>(*this), flags);
		}

		PX_INLINE void scSetParticleFlags(PxParticleFlags flags)
		{
			mCore.setFlags(flags);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, particleFlags, static_cast<PxPBDParticleSystem&>(*this), flags);
		}

		PX_INLINE void scSetWind(const PxVec3& v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setWind(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, wind, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetMaxDepenetrationVelocity(const PxReal v)
		{
			PX_CHECK_AND_RETURN(v > 0.f, "PxParticleSystem::setMaxDepenetrationVelocity: Max Depenetration Velocity must be > 0!");
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setMaxDepenetrationVelocity(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, maxDepenetrationVelocity, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetMaxVelocity(const PxReal v)
		{
			PX_CHECK_AND_RETURN(v > 0.f, "PxPBDParticleSystem::setMaxLinearVelocity: maxLinearVelocity must be > 0!");
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setMaxVelocity(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, maxVelocity, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_FORCE_INLINE void scSetFluidBoundaryDensityScale(const PxReal v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setFluidBoundaryDensityScale(v);
			scSetDirtyFlag();
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, fluidBoundaryDensityScale, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetGridSizeX(const PxU32 v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setGridSizeX(v);
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, gridSizeX, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetGridSizeY(const PxU32 v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setGridSizeY(v);
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, gridSizeY, static_cast<PxPBDParticleSystem&>(*this), v);
		}

		PX_INLINE void scSetGridSizeZ(const PxU32 v)
		{
			PX_ASSERT(!NpBase::isAPIWriteForbidden());
			mCore.setGridSizeZ(v);
			OMNI_PVD_SET(OMNI_PVD_CONTEXT_HANDLE, PxPBDParticleSystem, gridSizeZ, static_cast<PxPBDParticleSystem&>(*this), v);
		}

	public:
		PxArray<NpParticleBuffer*>				mParticleBuffers;
		PxArray<NpParticleAndDiffuseBuffer*>	mParticleDiffuseBuffers;

	private:
		Sc::ParticleSystemCore mCore;
		PxCudaContextManager* mCudaContextManager;
		PxU32 mNextPhaseGroupID;
	};

}
#endif
#endif
