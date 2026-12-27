/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>

#include <PxPhysicsAPI.h>

#include <WpPhysics/Entities/PhysicalCapsule.h>
#include <WpPhysics/Tools/Conversion.h>

using namespace WpPhysics::Tools;

WpPhysics::Entities::PhysicalCapsule::PhysicalCapsule(float p_radius, float p_height) : PhysicalObject()
{
	CreateCollisionShape(p_radius, p_height);
	Init();
}

WpPhysics::Entities::PhysicalCapsule::PhysicalCapsule(WpMaths::FTransform & p_transform, float p_radius, float p_height) : PhysicalObject(p_transform)
{
	CreateCollisionShape(p_radius, p_height);
	Init();
}

void WpPhysics::Entities::PhysicalCapsule::SetRadius(float p_radius)
{
	RecreateCollisionShape(p_radius, m_height);
}

void WpPhysics::Entities::PhysicalCapsule::SetHeight(float p_height)
{
	RecreateCollisionShape(m_radius, p_height);
}

float WpPhysics::Entities::PhysicalCapsule::GetRadius() const
{
	return m_radius;
}

float WpPhysics::Entities::PhysicalCapsule::GetHeight() const
{
	return m_height;
}

void WpPhysics::Entities::PhysicalCapsule::CreateCollisionShape(float p_radius, float p_height)
{
	m_radius = p_radius;
	m_height = p_height;
}

void WpPhysics::Entities::PhysicalCapsule::RecreateCollisionShape(float p_radius, float p_height)
{
	m_radius = p_radius;
	m_height = p_height;

	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyInertia();
	}
}

void WpPhysics::Entities::PhysicalCapsule::CreateShape()
{
	m_shape = s_physics->createShape(physx::PxCapsuleGeometry(m_radius, m_height * 0.5f), *m_material, true);

	if (m_shape)
	{
		/*
		* A PxCapsuleGeometry is aligned along the X axis, while the capsules of the engine are
		* aligned along the Y axis (just like the ones rendered by the debug shape renderer and
		* Bullet's btCapsuleShape). A +90 degrees rotation around Z turns the shape back to Y.
		*/
		m_shape->setLocalPose(physx::PxTransform(physx::PxQuat(physx::PxHalfPi, physx::PxVec3(0.0f, 0.0f, 1.0f))));
	}
}

void WpPhysics::Entities::PhysicalCapsule::UpdateShapeGeometry()
{
	const float radiusScale = std::max(m_scale.x, m_scale.z);
	m_shape->setGeometry(physx::PxCapsuleGeometry
	(
		m_radius * radiusScale,
		m_height * 0.5f * m_scale.y
	));
}
