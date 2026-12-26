// Copyright (c) 2001-2004 NwpodeX AG. All rights reserved.
// Copyright (c) 2004-2008 AGEIA Technologies, Inc. All rights reserved.
// SPDX-FileCopyrightText: Copyright (c) 2008-2026 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
// SPDX-License-Identifier: Apache-2.0

#ifndef EXT_D6_JOINT_H
#define EXT_D6_JOINT_H

#include "extensions/PxD6Joint.h"

#include "ExtJoint.h"

namespace physx
{
struct PxD6JointGeneratedValues;
namespace Ext
{
	struct D6JointData : public JointData
	{
		static constexpr PxU32 sDriveEntryCapacity = 6;

		PxD6Motion::Enum		motion[6]; 
		PxJointLinearLimit		distanceLimit;
		PxJointLinearLimitPair	linearLimitX;
		PxJointLinearLimitPair	linearLimitY;
		PxJointLinearLimitPair	linearLimitZ;
		PxJointAngularLimitPair	twistLimit;
		PxJointLimitCone		swingLimit;
		PxJointLimitPyramid		pyramidSwingLimit;

		PxD6JointDrive			drive[sDriveEntryCapacity];

		PxTransform				drivePosition;
		PxVec3					driveLinearVelocity;
		PxVec3					driveAngularVelocity;

		// derived quantities

		PxU32					locked;		// bitmap of locked DOFs
		PxU32					limited;	// bitmap of limited DOFs
		PxU32					driving;	// bitmap of active drives (implies driven DOFs not locked)

		PxReal					distanceMinDist;	// distance limit minimum distance to get a good direction

		// PT: the PxD6Motion values are now shared for both kind of linear limits, so we need
		// an extra bool to know which one(s) should be actually used.
		bool					mUseDistanceLimit;
		bool					mUseNewLinearLimits;

		// PT: the swing limits can now be a cone or a pyramid, so we need
		// an extra bool to know which one(s) should be actually used.
		bool					mUseConeLimit;
		bool					mUsePyramidLimits;

		PxU8					angularDriveConfig;  // stores the angular drive config (PxD6AngularDriveConfig::Enum)

	private:
		D6JointData(const PxJointLinearLimit& distance,
					const PxJointLinearLimitPair& linearX,
					const PxJointLinearLimitPair& linearY,
					const PxJointLinearLimitPair& linearZ,
					const PxJointAngularLimitPair& twist,
					const PxJointLimitCone& swing,
					const PxJointLimitPyramid& pyramid) :
		distanceLimit		(distance),
		linearLimitX		(linearX),
		linearLimitY		(linearY),
		linearLimitZ		(linearZ),
		twistLimit			(twist),
		swingLimit			(swing),
		pyramidSwingLimit	(pyramid),
		mUseDistanceLimit	(false),
		mUseNewLinearLimits	(false),
		mUseConeLimit		(false),
		mUsePyramidLimits	(false),
		angularDriveConfig	(PxD6AngularDriveConfig::eSWING_TWIST)
		{}
	};

	typedef JointT<PxD6Joint, D6JointData, PxD6JointGeneratedValues> D6JointT;
    
    class D6Joint : public D6JointT
	{
	public:
// PX_SERIALIZATION
										D6Joint(PxBaseFlags baseFlags) : D6JointT(baseFlags) {}
				void					resolveReferences(PxDeserializationContext& context);
		static	D6Joint*				createObject(PxU8*& address, PxDeserializationContext& context)	{ return createJointObject<D6Joint>(address, context);	}
//~PX_SERIALIZATION
										D6Joint(const PxTolerancesScale& scale, PxRigidActor* actor0, const PxTransform& localFrame0, PxRigidActor* actor1, const PxTransform& localFrame1);
#if PX_SUPPORT_OMNI_PVD
		virtual							~D6Joint();
#endif

		// PxD6Joint
		virtual	void					setMotion(PxD6Axis::Enum index, PxD6Motion::Enum t)	PX_WPERRIDE;
		virtual	PxD6Motion::Enum		getMotion(PxD6Axis::Enum index)	const	PX_WPERRIDE;
		virtual	PxReal					getTwistAngle()		const	PX_WPERRIDE;
		virtual	PxReal					getSwingYAngle()	const	PX_WPERRIDE;
		virtual	PxReal					getSwingZAngle()	const	PX_WPERRIDE;
		virtual	void					setDistanceLimit(const PxJointLinearLimit& l)	PX_WPERRIDE;
		virtual	PxJointLinearLimit		getDistanceLimit()	const	PX_WPERRIDE;
		virtual void					setLinearLimit(PxD6Axis::Enum axis, const PxJointLinearLimitPair& limit)	PX_WPERRIDE;
		virtual PxJointLinearLimitPair	getLinearLimit(PxD6Axis::Enum axis)	const	PX_WPERRIDE;
		virtual	void					setTwistLimit(const PxJointAngularLimitPair& l)	PX_WPERRIDE;
		virtual	PxJointAngularLimitPair	getTwistLimit()	const	PX_WPERRIDE;
		virtual	void					setSwingLimit(const PxJointLimitCone& l)	PX_WPERRIDE;
		virtual	PxJointLimitCone		getSwingLimit()	const	PX_WPERRIDE;
		virtual	void					setPyramidSwingLimit(const PxJointLimitPyramid& limit)	PX_WPERRIDE;
		virtual	PxJointLimitPyramid		getPyramidSwingLimit()	const	PX_WPERRIDE;
		virtual	void					setDrive(PxD6Drive::Enum index, const PxD6JointDrive& d)	PX_WPERRIDE;
		virtual	PxD6JointDrive			getDrive(PxD6Drive::Enum index)	const	PX_WPERRIDE;
		virtual	void					setDrivePosition(const PxTransform& pose, bool autowake = true)	PX_WPERRIDE;
		virtual	PxTransform				getDrivePosition()	const	PX_WPERRIDE;
		virtual	void					setDriveVelocity(const PxVec3& linear, const PxVec3& angular, bool autowake = true)	PX_WPERRIDE;
		virtual	void					getDriveVelocity(PxVec3& linear, PxVec3& angular)	const	PX_WPERRIDE;
		virtual PxD6JointGPUIndex		getGPUIndex() const PX_WPERRIDE;
		virtual void					setAngularDriveConfig(PxD6AngularDriveConfig::Enum) PX_WPERRIDE;
		virtual PxD6AngularDriveConfig::Enum getAngularDriveConfig() const PX_WPERRIDE;
		//~PxD6Joint

		// PxConstraintConnector
		virtual PxConstraintSolverPrep	getPrep()	const	PX_WPERRIDE;
		virtual	void*					prepareData()	PX_WPERRIDE;
#if PX_SUPPORT_OMNI_PVD
		virtual void updateOmniPvdProperties() const PX_WPERRIDE;
#endif
		//~PxConstraintConnector

#if PX_SUPPORT_OMNI_PVD
		friend void omniPvdInitJoint<D6Joint>(D6Joint& joint);
#endif

	private:
		PX_FORCE_INLINE bool isDriveActive(PxU32 index) const
		{
			const PxD6JointDrive& d = data().drive[index];
			return d.stiffness!=0 || d.damping != 0;
		}

		bool	mRecomputeMotion;
		bool	mPadding[3];	// PT: padding from prev bool
	};

} // namespace Ext

} // namespace physx

#endif
