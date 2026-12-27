/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpMaths/FTransform.h>
#include <WpMaths/FVector3.h>
#include <WpMaths/FQuaternion.h>

#include <foundation/PxTransform.h>
#include <foundation/PxVec3.h>
#include <foundation/PxQuat.h>

namespace WpPhysics::Tools
{
	/**
	* Conversion helper to convert WpMaths types to PhysX maths types (and the other way around)
	*/
	class Conversion
	{
	public:
		Conversion() = delete;

		/**
		* Convert a FTransform to PxTransform
		* @param p_transform
		*/
		static physx::PxTransform ToPxTransform(const WpMaths::FTransform& p_transform);

		/**
		* Convert a FVector3 to PxVec3
		* @param p_vector
		*/
		static physx::PxVec3 ToPxVector3(const WpMaths::FVector3& p_vector);

		/**
		* Convert a FQuaternion to PxQuat
		* @param p_quaternion
		*/
		static physx::PxQuat ToPxQuaternion(const WpMaths::FQuaternion& p_quaternion);

		/**
		* Convert a PxTransform to FTransform
		* @param p_transform
		*/
		static WpMaths::FTransform ToWpTransform(const physx::PxTransform& p_transform);

		/**
		* Convert a PxVec3 to FVector3
		* @param p_vector
		*/
		static WpMaths::FVector3 ToWpVector3(const physx::PxVec3& p_vector);

		/**
		* Convert a PxQuat to FQuaternion
		* @param p_quaternion
		*/
		static WpMaths::FQuaternion ToWpQuaternion(const physx::PxQuat& p_quaternion);
	};
}
