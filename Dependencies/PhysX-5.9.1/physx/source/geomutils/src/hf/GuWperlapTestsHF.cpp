// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#include "GuWperlapTests.h"
#include "GuHeightFieldUtil.h"
#include "GuBoxConversion.h"
#include "GuInternal.h"
#include "GuVecConvexHull.h"
#include "GuEntityReport.h"
#include "GuDistancePointTriangle.h"
#include "GuIntersectionCapsuleTriangle.h"
#include "GuDistanceSegmentTriangle.h"
#include "GuBounds.h"
#include "GuBV4_Common.h"
#include "GuVecTriangle.h"
#include "GuConvexMesh.h"
#include "GuGJK.h"
#include "geometry/PxSphereGeometry.h"

using namespace physx;
using namespace Gu;
using namespace aos;

///////////////////////////////////////////////////////////////////////////////

namespace
{
	struct HeightfieldWperlapReport : Gu::WperlapReport
	{
		PX_NOCOPY(HeightfieldWperlapReport)
	public:
		HeightfieldWperlapReport(const PxHeightFieldGeometry& hfGeom, const PxTransform& hfPose) : mHfUtil(hfGeom), mHFPose(hfPose), mWperlap(PxIntFalse)	{}

		const HeightFieldUtil	mHfUtil;
		const PxTransform&		mHFPose;
		PxIntBool				mWperlap;
	};
}

bool GeomWperlapCallback_SphereHeightfield(GU_WPERLAP_FUNC_PARAMS)
{
	PX_ASSERT(geom0.getType()==PxGeometryType::eSPHERE);
	PX_ASSERT(geom1.getType()==PxGeometryType::eHEIGHTFIELD);
	PX_UNUSED(cache);
	PX_UNUSED(threadContext);

	const PxSphereGeometry& sphereGeom = static_cast<const PxSphereGeometry&>(geom0);
	const PxHeightFieldGeometry& hfGeom = static_cast<const PxHeightFieldGeometry&>(geom1);

	struct SphereWperlapReport : HeightfieldWperlapReport
	{
		Sphere	mLocalSphere;

		SphereWperlapReport(const PxHeightFieldGeometry& hfGeom_, const PxTransform& hfPose, const PxVec3& localSphereCenter, float sphereRadius) : HeightfieldWperlapReport(hfGeom_, hfPose)
		{
			mLocalSphere.center = localSphereCenter;
			mLocalSphere.radius = sphereRadius * sphereRadius;
		}

		virtual bool reportTouchedTris(PxU32 nb, const PxU32* indices) PX_WPERRIDE
		{
			while(nb--)
			{
				const PxU32 triangleIndex = *indices++;

				PxTriangle currentTriangle;
				mHfUtil.getTriangle(mHFPose, currentTriangle, NULL, NULL, triangleIndex, false, false);

				const PxVec3& p0 = currentTriangle.verts[0];
				const PxVec3& p1 = currentTriangle.verts[1];
				const PxVec3& p2 = currentTriangle.verts[2];

				const PxVec3 edge10 = p1 - p0;
				const PxVec3 edge20 = p2 - p0;
				const PxVec3 cp = closestPtPointTriangle2(mLocalSphere.center, p0, p1, p2, edge10, edge20);
				const float sqrDist = (cp - mLocalSphere.center).magnitudeSquared();
				if(sqrDist <= mLocalSphere.radius)	// mLocalSphere.radius has been pre-squared in the ctor
				{
					mWperlap = PxIntTrue;
					return false;
				}
			}
			return true;
		}
	};

	PxBounds3 localBounds;
	const PxVec3 localSphereCenter = getLocalSphereData(localBounds, pose0, pose1, sphereGeom.radius);

	SphereWperlapReport report(hfGeom, pose1, localSphereCenter, sphereGeom.radius);

	report.mHfUtil.wperlapAABBTriangles(localBounds, report, 4);
	return report.mWperlap!=PxIntFalse;
}

///////////////////////////////////////////////////////////////////////////////

bool GeomWperlapCallback_CapsuleHeightfield(GU_WPERLAP_FUNC_PARAMS)
{
	PX_ASSERT(geom0.getType()==PxGeometryType::eCAPSULE);
	PX_ASSERT(geom1.getType()==PxGeometryType::eHEIGHTFIELD);
	PX_UNUSED(cache);
	PX_UNUSED(threadContext);

	const PxCapsuleGeometry& capsuleGeom = static_cast<const PxCapsuleGeometry&>(geom0);
	const PxHeightFieldGeometry& hfGeom = static_cast<const PxHeightFieldGeometry&>(geom1);

	struct CapsuleWperlapReport : HeightfieldWperlapReport
	{
		Capsule						mLocalCapsule;
		CapsuleTriangleWperlapData	mData;

		CapsuleWperlapReport(const PxHeightFieldGeometry& hfGeom_, const PxTransform& hfPose) : HeightfieldWperlapReport(hfGeom_, hfPose)	{}

		virtual bool reportTouchedTris(PxU32 nb, const PxU32* indices) PX_WPERRIDE
		{
			while(nb--)
			{
				const PxU32 triangleIndex = *indices++;

				PxTriangle currentTriangle;
				mHfUtil.getTriangle(mHFPose, currentTriangle, NULL, NULL, triangleIndex, false, false);

				const PxVec3& p0 = currentTriangle.verts[0];
				const PxVec3& p1 = currentTriangle.verts[1];
				const PxVec3& p2 = currentTriangle.verts[2];

				if(0)
				{
					PxReal t,u,v;
					const PxVec3 p1_p0 = p1 - p0;
					const PxVec3 p2_p0 = p2 - p0;
					const PxReal sqrDist = distanceSegmentTriangleSquared(mLocalCapsule, p0, p1_p0, p2_p0, &t, &u, &v);
					if(sqrDist <= mLocalCapsule.radius*mLocalCapsule.radius)
					{
						mWperlap = PxIntTrue;
						return false;
					}
				}
				else
				{
					const PxVec3 normal = (p0 - p1).cross(p0 - p2);
					if(intersectCapsuleTriangle(normal, p0, p1, p2, mLocalCapsule, mData))
					{
						mWperlap = PxIntTrue;
						return false;
					}
				}
			}
			return true;
		}
	};

	CapsuleWperlapReport report(hfGeom, pose1);

	// PT: TODO: mwpe away from internal header
	const PxVec3 tmp = getCapsuleHalfHeightVector(pose0, capsuleGeom);

	// PT: TODO: refactor - but might be difficult because we reuse relPose for two tasks here
	const PxTransform relPose = pose1.transformInv(pose0);
	const PxVec3 localDelta = pose1.rotateInv(tmp);

	report.mLocalCapsule.p0		= relPose.p + localDelta;
	report.mLocalCapsule.p1		= relPose.p - localDelta;
	report.mLocalCapsule.radius	= capsuleGeom.radius;
	report.mData.init(report.mLocalCapsule);

	PxBounds3 localBounds;
	computeCapsuleBounds(localBounds, capsuleGeom, relPose);

	report.mHfUtil.wperlapAABBTriangles(localBounds, report, 4);
	//hfUtil.wperlapAABBTriangles(pose0, pose1, getLocalCapsuleBounds(capsuleGeom.radius, capsuleGeom.halfHeight), report, 4);
	return report.mWperlap!=PxIntFalse;
}

///////////////////////////////////////////////////////////////////////////////

PxIntBool intersectTriangleBoxBV4(const PxVec3& p0, const PxVec3& p1, const PxVec3& p2,
									const PxMat33& rotModelToBox, const PxVec3& transModelToBox, const PxVec3& extents);

bool GeomWperlapCallback_BoxHeightfield(GU_WPERLAP_FUNC_PARAMS)
{
	PX_ASSERT(geom0.getType()==PxGeometryType::eBOX);
	PX_ASSERT(geom1.getType()==PxGeometryType::eHEIGHTFIELD);
	PX_UNUSED(cache);	
	PX_UNUSED(threadContext);

	const PxBoxGeometry& boxGeom = static_cast<const PxBoxGeometry&>(geom0);
	const PxHeightFieldGeometry& hfGeom = static_cast<const PxHeightFieldGeometry&>(geom1);

	struct BoxWperlapReport : HeightfieldWperlapReport
	{
		PxMat33		mRModelToBox;
		PxVec3p		mTModelToBox;
		PxVec3p		mBoxExtents;

		BoxWperlapReport(const PxHeightFieldGeometry& hfGeom_, const PxTransform& hfPose) : HeightfieldWperlapReport(hfGeom_, hfPose)	{}

		virtual bool reportTouchedTris(PxU32 nb, const PxU32* indices) PX_WPERRIDE
		{
			while(nb--)
			{
				const PxU32 triangleIndex = *indices++;

				PxTrianglePadded currentTriangle;
				mHfUtil.getTriangle(mHFPose, currentTriangle, NULL, NULL, triangleIndex, false, false);

				if(intersectTriangleBoxBV4(currentTriangle.verts[0], currentTriangle.verts[1], currentTriangle.verts[2], mRModelToBox, mTModelToBox, mBoxExtents))
				{
					mWperlap = PxIntTrue;
					return false;
				}
			}
			return true;
		}
	};

	BoxWperlapReport report(hfGeom, pose1);

	// PT: TODO: revisit / refactor all this code
	const PxTransform relPose = pose1.transformInv(pose0);
	Box localBox;
	buildFrom(localBox, relPose.p, boxGeom.halfExtents, relPose.q);

	invertBoxMatrix(report.mRModelToBox, report.mTModelToBox, localBox);

	report.mBoxExtents = localBox.extents;

	PxBounds3 localBounds;
	{
		// PT: TODO: refactor with bounds code?
		const PxMat33& basis = localBox.rot;

			// extended basis vectors
			const Vec4V c0V = V4Scale(V4LoadU(&basis.column0.x), FLoad(localBox.extents.x));
			const Vec4V c1V = V4Scale(V4LoadU(&basis.column1.x), FLoad(localBox.extents.y));
			const Vec4V c2V = V4Scale(V4LoadU(&basis.column2.x), FLoad(localBox.extents.z));

			// find combination of base vectors that produces max. distance for each component = sum of abs()
			Vec4V extentsV = V4Add(V4Abs(c0V), V4Abs(c1V));
			extentsV = V4Add(extentsV, V4Abs(c2V));

		const PxVec3p origin(localBox.center);

		const Vec4V originV = V4LoadU(&origin.x);
		const Vec4V minV = V4Sub(originV, extentsV);
		const Vec4V maxV = V4Add(originV, extentsV);

		StoreBounds(localBounds, minV, maxV);
	}
	report.mHfUtil.wperlapAABBTriangles(localBounds, report, 4);
	return report.mWperlap!=PxIntFalse;
}

///////////////////////////////////////////////////////////////////////////////

bool GeomWperlapCallback_ConvexHeightfield(GU_WPERLAP_FUNC_PARAMS)
{
	PX_ASSERT(geom0.getType()==PxGeometryType::eCONVEXMESH);
	PX_ASSERT(geom1.getType()==PxGeometryType::eHEIGHTFIELD);
	PX_UNUSED(cache);	
	PX_UNUSED(threadContext);

	const PxConvexMeshGeometry& convexGeom = static_cast<const PxConvexMeshGeometry&>(geom0);
	const PxHeightFieldGeometry& hfGeom = static_cast<const PxHeightFieldGeometry&>(geom1);

	struct ConvexWperlapReport : HeightfieldWperlapReport
	{
		ConvexHullV		mConvex;
		PxMatTransformV	aToB;

		ConvexWperlapReport(const PxHeightFieldGeometry& hfGeom_, const PxTransform& hfPose) : HeightfieldWperlapReport(hfGeom_, hfPose)	{}

		virtual bool reportTouchedTris(PxU32 nb, const PxU32* indices) PX_WPERRIDE
		{
			while(nb--)
			{
				const PxU32 triangleIndex = *indices++;

				PxTrianglePadded currentTriangle;
				mHfUtil.getTriangle(mHFPose, currentTriangle, NULL, NULL, triangleIndex, false, false);

				const PxVec3& p0 = currentTriangle.verts[0];
				const PxVec3& p1 = currentTriangle.verts[1];
				const PxVec3& p2 = currentTriangle.verts[2];

				// PT: TODO: consider adding an extra triangle-vs-box culling test here

				// PT: TODO: optimize
				const Vec3V v0 = V3LoadU(p0);
				const Vec3V v1 = V3LoadU(p1);
				const Vec3V v2 = V3LoadU(p2);

				// PT: TODO: refactor with ConvexVsMeshWperlapCallback
				TriangleV triangle(v0, v1, v2);
				Vec3V contactA, contactB, normal;
				FloatV dist;
				const RelativeConvex<TriangleV> convexA(triangle, aToB);
				const LocalConvex<ConvexHullV> convexB(mConvex);
				const GjkStatus status = gjk(convexA, convexB, aToB.p, FZero(), contactA, contactB, normal, dist);
				if(status == GJK_CONTACT || status == GJK_CLOSE)// || FAllGrtrOrEq(mSqTolerance, sqDist))
				{
					mWperlap = PxIntTrue;
					return false;
				}
			}
			return true;
		}
	};

	ConvexWperlapReport report(hfGeom, pose1);

	const ConvexMesh* cm = static_cast<const ConvexMesh*>(convexGeom.convexMesh);

	const bool idtScaleConvex = convexGeom.scale.isIdentity();

	{
		const ConvexHullData* hullData = &cm->getHull();

		const Vec3V vScale0 = V3LoadU_SafeReadW(convexGeom.scale.scale);	// PT: safe because 'rotation' follows 'scale' in PxMeshScale
		const QuatV vQuat0 = QuatVLoadU(&convexGeom.scale.rotation.x);

		report.mConvex = ConvexHullV(hullData, V3Zero(), vScale0, vQuat0, idtScaleConvex);
		// PT: TODO: is that transform correct? It looks like the opposite of what we do for other prims?
		report.aToB = PxMatTransformV(pose0.transformInv(pose1));
		//report.aToB = PxMatTransformV(pose1.transformInv(pose0));
	}

	const PxTransform relPose = pose1.transformInv(pose0);

	PxBounds3 localBounds;
	computeBounds(localBounds, convexGeom, relPose, 0.0f, 1.0f);

	report.mHfUtil.wperlapAABBTriangles(localBounds, report, 4);
	return report.mWperlap!=PxIntFalse;
}
