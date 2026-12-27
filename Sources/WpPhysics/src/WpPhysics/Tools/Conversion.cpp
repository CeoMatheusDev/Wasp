/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpPhysics/Tools/Conversion.h>

physx::PxTransform WpPhysics::Tools::Conversion::ToPxTransform(const WpMaths::FTransform& p_transform)
{
	/* PhysX stores the position first, then the rotation */
	return physx::PxTransform(ToPxVector3(p_transform.GetWorldPosition()), ToPxQuaternion(p_transform.GetWorldRotation()));
}

physx::PxVec3 WpPhysics::Tools::Conversion::ToPxVector3(const WpMaths::FVector3& p_vector)
{
	return physx::PxVec3(p_vector.x, p_vector.y, p_vector.z);
}

physx::PxQuat WpPhysics::Tools::Conversion::ToPxQuaternion(const WpMaths::FQuaternion& p_quaternion)
{
	return physx::PxQuat(p_quaternion.x, p_quaternion.y, p_quaternion.z, p_quaternion.w);
}

WpMaths::FTransform WpPhysics::Tools::Conversion::ToWpTransform(const physx::PxTransform& p_transform)
{
	WpMaths::FQuaternion q = ToWpQuaternion(p_transform.q);
	WpMaths::FVector3  v = ToWpVector3(p_transform.p);
	return WpMaths::FTransform(v, q);
}

WpMaths::FVector3 WpPhysics::Tools::Conversion::ToWpVector3(const physx::PxVec3& p_vector)
{
	return WpMaths::FVector3(p_vector.x, p_vector.y, p_vector.z);
}

WpMaths::FQuaternion WpPhysics::Tools::Conversion::ToWpQuaternion(const physx::PxQuat& p_quaternion)
{
	return WpMaths::FQuaternion(p_quaternion.x, p_quaternion.y, p_quaternion.z, p_quaternion.w);
}
