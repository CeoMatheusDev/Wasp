/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>

#include <PxPhysicsAPI.h>

#include <WpDebug/Logger.h>
#include <WpPhysics/Entities/Joint.h>
#include <WpPhysics/Entities/PhysicalObject.h>
#include <WpPhysics/Tools/Conversion.h>

using namespace WpPhysics::Tools;

namespace
{
	constexpr float kPi = 3.14159265358979f;

	float ToRadians(float p_degrees)
	{
		return p_degrees * kPi / 180.0f;
	}

	/**
	* Returns the rotation aligning the X axis of a joint frame (Revolute and prismatic joints
	* rotate/slide along their local X axis) with the given axis
	*/
	physx::PxQuat ToAxisRotation(const physx::PxVec3& p_axis)
	{
		if (p_axis.magnitudeSquared() < 1e-8f)
			return physx::PxQuat(physx::PxIdentity);

		const physx::PxVec3 direction = p_axis.getNormalized();
		const physx::PxVec3 xAxis(1.0f, 0.0f, 0.0f);
		const float dot = xAxis.dot(direction);

		if (dot > 0.9999f)
			return physx::PxQuat(physx::PxIdentity);

		if (dot < -0.9999f)
			return physx::PxQuat(kPi, physx::PxVec3(0.0f, 1.0f, 0.0f));

		const physx::PxVec3 rotationAxis = xAxis.cross(direction).getNormalized();

		return physx::PxQuat(std::acos(dot), rotationAxis);
	}

	physx::PxTransform ToAnchorPose(const WpMaths::FVector3& p_anchor, const physx::PxQuat& p_rotation)
	{
		return physx::PxTransform(Conversion::ToPxVector3(p_anchor), p_rotation);
	}
}

WpPhysics::Entities::Joint::Joint(PhysicalObject& p_object, PhysicalObject& p_connectedObject, const Settings::JointSettings& p_settings) :
	m_object(&p_object),
	m_connectedObject(&p_connectedObject),
	m_settings(p_settings)
{
	m_object->RegisterJoint(*this);
	m_connectedObject->RegisterJoint(*this);

	Update();
}

WpPhysics::Entities::Joint::~Joint()
{
	Release();

	if (m_object)
		m_object->UnregisterJoint(*this);

	if (m_connectedObject)
		m_connectedObject->UnregisterJoint(*this);
}

bool WpPhysics::Entities::Joint::Update()
{
	if (m_joint)
		return true;

	return Create();
}

bool WpPhysics::Entities::Joint::Create()
{
	if (m_joint || !m_object || !m_connectedObject)
		return false;

	physx::PxRigidActor* actorA = m_object->GetActor();
	physx::PxRigidActor* actorB = m_connectedObject->GetActor();

	if (!actorA || !actorB)
		return false;

	if (!PhysicalObject::s_physics)
	{
		WPLOG_ERROR("PhysX physics SDK is not initialized, Joint cannot be created");
		return false;
	}

	const physx::PxQuat rotation = (m_settings.type == Settings::EJointType::REVOLUTE || m_settings.type == Settings::EJointType::PRISMATIC)
		? ToAxisRotation(Conversion::ToPxVector3(m_settings.axis))
		: physx::PxQuat(physx::PxIdentity);

	const physx::PxTransform poseA = ToAnchorPose(m_settings.localAnchor, rotation);
	const physx::PxTransform poseB = ToAnchorPose(m_settings.connectedLocalAnchor, rotation);

	const float minLimit = m_settings.minLimit;
	const float maxLimit = std::max(m_settings.minLimit, m_settings.maxLimit);

	switch (m_settings.type)
	{
	case Settings::EJointType::FIXED:
	{
		m_joint = physx::PxFixedJointCreate(*PhysicalObject::s_physics, actorA, poseA, actorB, poseB);
		break;
	}

	case Settings::EJointType::DISTANCE:
	{
		auto* joint = physx::PxDistanceJointCreate(*PhysicalObject::s_physics, actorA, poseA, actorB, poseB);

		if (joint)
		{
			joint->setMinDistance(std::max(minLimit, 0.0f));
			joint->setMaxDistance(std::max(maxLimit, 0.0f));
			joint->setDistanceJointFlag(physx::PxDistanceJointFlag::eMIN_DISTANCE_ENABLED, m_settings.limitEnabled);
			joint->setDistanceJointFlag(physx::PxDistanceJointFlag::eMAX_DISTANCE_ENABLED, m_settings.limitEnabled);
		}

		m_joint = joint;
		break;
	}

	case Settings::EJointType::REVOLUTE:
	{
		auto* joint = physx::PxRevoluteJointCreate(*PhysicalObject::s_physics, actorA, poseA, actorB, poseB);

		if (joint)
		{
			joint->setLimit(physx::PxJointAngularLimitPair(ToRadians(minLimit), ToRadians(maxLimit)));
			joint->setRevoluteJointFlag(physx::PxRevoluteJointFlag::eLIMIT_ENABLED, m_settings.limitEnabled);
		}

		m_joint = joint;
		break;
	}

	case Settings::EJointType::PRISMATIC:
	{
		auto* joint = physx::PxPrismaticJointCreate(*PhysicalObject::s_physics, actorA, poseA, actorB, poseB);

		if (joint)
		{
			joint->setLimit(physx::PxJointLinearLimitPair(PhysicalObject::GetTolerancesScale(), minLimit, maxLimit));
			joint->setPrismaticJointFlag(physx::PxPrismaticJointFlag::eLIMIT_ENABLED, m_settings.limitEnabled);
		}

		m_joint = joint;
		break;
	}

	case Settings::EJointType::SPHERICAL:
	{
		auto* joint = physx::PxSphericalJointCreate(*PhysicalObject::s_physics, actorA, poseA, actorB, poseB);

		if (joint)
		{
			/* The cone of a spherical joint uses the same limit on both axes */
			joint->setLimitCone(physx::PxJointLimitCone(ToRadians(maxLimit), ToRadians(maxLimit)));
			joint->setSphericalJointFlag(physx::PxSphericalJointFlag::eLIMIT_ENABLED, m_settings.limitEnabled);
		}

		m_joint = joint;
		break;
	}
	}

	if (!m_joint)
	{
		WPLOG_ERROR("Failed to create the PhysX joint");
		return false;
	}

	m_joint->setConstraintFlag(physx::PxConstraintFlag::eCOLLISION_ENABLED, m_settings.collisionsEnabled);

	return true;
}

void WpPhysics::Entities::Joint::Release()
{
	if (m_joint)
	{
		m_joint->release();
		m_joint = nullptr;
	}
}

void WpPhysics::Entities::Joint::Invalidate()
{
	Release();
}

void WpPhysics::Entities::Joint::OnObjectDestroyed(PhysicalObject& p_object)
{
	Release();

	if (m_object == &p_object)
		m_object = nullptr;

	if (m_connectedObject == &p_object)
		m_connectedObject = nullptr;
}

bool WpPhysics::Entities::Joint::IsValid() const
{
	return m_joint != nullptr;
}

WpPhysics::Entities::PhysicalObject& WpPhysics::Entities::Joint::GetObject() const
{
	return *m_object;
}

WpPhysics::Entities::PhysicalObject& WpPhysics::Entities::Joint::GetConnectedObject() const
{
	return *m_connectedObject;
}

const WpPhysics::Settings::JointSettings& WpPhysics::Entities::Joint::GetSettings() const
{
	return m_settings;
}

void WpPhysics::Entities::Joint::SetSettings(const Settings::JointSettings& p_settings)
{
	m_settings = p_settings;
	Release();
	Update();
}

void WpPhysics::Entities::Joint::SetLimits(float p_minLimit, float p_maxLimit)
{
	m_settings.minLimit = p_minLimit;
	m_settings.maxLimit = std::max(p_minLimit, p_maxLimit);
	Release();
	Update();
}

void WpPhysics::Entities::Joint::SetLimitEnabled(bool p_enabled)
{
	if (m_settings.limitEnabled == p_enabled)
		return;

	m_settings.limitEnabled = p_enabled;
	Release();
	Update();
}

void WpPhysics::Entities::Joint::SetCollisionsEnabled(bool p_enabled)
{
	if (m_settings.collisionsEnabled == p_enabled)
		return;

	m_settings.collisionsEnabled = p_enabled;

	if (m_joint)
		m_joint->setConstraintFlag(physx::PxConstraintFlag::eCOLLISION_ENABLED, p_enabled);
}

WpMaths::FVector3 WpPhysics::Entities::Joint::GetWorldAnchor() const
{
	if (!m_object)
		return WpMaths::FVector3::Zero;

	return m_object->GetTransform().GetWorldPosition() + m_object->GetTransform().GetWorldRotation() * m_settings.localAnchor;
}

WpMaths::FVector3 WpPhysics::Entities::Joint::GetConnectedWorldAnchor() const
{
	if (!m_connectedObject)
		return WpMaths::FVector3::Zero;

	return m_connectedObject->GetTransform().GetWorldPosition() + m_connectedObject->GetTransform().GetWorldRotation() * m_settings.connectedLocalAnchor;
}
