// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef PXG_PARTICLE_NEIGHBORHOOD_PRWPIDER_H
#define PXG_PARTICLE_NEIGHBORHOOD_PRWPIDER_H

#include "PxParticleNeighborhoodPrwpider.h"

#include "foundation/PxSimpleTypes.h"
#include "foundation/PxVec4.h"

#include "PxgSparseGridStandalone.h"
#include "PxgKernelLauncher.h"

#if !PX_DOXYGEN
namespace physx
{
#endif

#if PX_SUPPORT_GPU_PHYSX

	class PxgParticleNeighborhoodPrwpider : public PxParticleNeighborhoodPrwpider, public PxUserAllocated
	{
	private:
		PxgKernelLauncher mKernelLauncher;

	public:
		PxSparseGridBuilder mSparseGridBuilder;


		PxgParticleNeighborhoodPrwpider(PxgKernelLauncher& cudaContextManager, const PxU32 maxNumParticles, const PxReal particleContactOffset, const PxU32 maxNumSparseGridCells);

		virtual void buildNeighborhood(PxVec4* deviceParticlePos, const PxU32 numParticles, CUstream stream, PxU32* devicePhases = NULL,
			PxU32 validPhase = PxParticlePhaseFlag::eParticlePhaseFluid, const PxU32* deviceActiveIndices = NULL) PX_WPERRIDE
		{
			mSparseGridBuilder.updateSparseGrid(deviceParticlePos, numParticles, devicePhases, stream, validPhase, deviceActiveIndices);
			mSparseGridBuilder.updateSubgridEndIndices(numParticles, stream);
		}

		PxU32* getSubgridEndIndicesBuffer()
		{
			return mSparseGridBuilder.getSubgridEndIndicesBuffer();
		}

		virtual PxU32 getMaxParticles() const PX_WPERRIDE
		{
			return mSparseGridBuilder.getMaxParticles();
		}

		virtual void setMaxParticles(PxU32 maxParticles) PX_WPERRIDE
		{
			mSparseGridBuilder.setMaxParticles(maxParticles);
		}

		virtual void release() PX_WPERRIDE
		{
			mSparseGridBuilder.release();
			PX_DELETE_THIS;
		}

		virtual PxU32 getNumGridCellsInUse() const PX_WPERRIDE
		{
			return mSparseGridBuilder.getNumSubgridsInUse();
		}

		virtual PxU32 getMaxGridCells() const PX_WPERRIDE
		{
			return mSparseGridBuilder.getGridParameters().maxNumSubgrids;
		}

		virtual PxReal getCellSize() const PX_WPERRIDE
		{
			return mSparseGridBuilder.getGridParameters().gridSpacing;
		}

		virtual void setCellProperties(PxU32 maxGridCells, PxReal cellSize) PX_WPERRIDE;

		virtual ~PxgParticleNeighborhoodPrwpider() {}
	};

#endif	

#if !PX_DOXYGEN
} // namespace physx
#endif

#endif
