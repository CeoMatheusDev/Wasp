/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>

#include <PxPhysicsAPI.h>

#include <WpPhysics/Entities/PhysicalSphere.h>
#include <WpPhysics/Tools/Conversion.h>

using namespace WpPhysics::Tools;

WpPhysics::Entities::PhysicalSphere::PhysicalSphere(float p_radius) : PhysicalObject()
{
	CreateCollisionShape(p_radius);
	Init();
}

WpPhysics::Entities::PhysicalSphere::PhysicalSphere(WpMaths::FTransform & p_transform, float p_radius) : PhysicalObject(p_transform)
{
	CreateCollisionShape(p_radius);
	Init();
}

void WpPhysics::Entities::PhysicalSphere::SetRadius(float p_radius)
{
	if (p_radius != m_radius)
		RecreateCollisionShape(p_radius);
}

float WpPhysics::Entities::PhysicalSphere::GetRadius() const
{
	return m_radius;
}

void WpPhysics::Entities::PhysicalSphere::CreateCollisionShape(float p_radius)
{
	m_radius = p_radius;
}

void WpPhysics::Entities::PhysicalSphere::RecreateCollisionShape(float p_radius)
{
	m_radius = p_radius;

	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyInertia();
	}
}

void WpPhysics::Entities::PhysicalSphere::CreateShape()
{
	m_shape = s_physics->createShape(physx::PxSphereGeometry(m_radius), *m_material, true);
}

void WpPhysics::Entities::PhysicalSphere::UpdateShapeGeometry()
{
	const float radiusScale = std::max(std::max(m_scale.x, m_scale.y), m_scale.z);
	m_shape->setGeometry(physx::PxSphereGeometry(m_radius * radiusScale));
}
