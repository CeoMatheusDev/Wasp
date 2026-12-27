/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <PxPhysicsAPI.h>

#include <WpPhysics/Entities/PhysicalBox.h>
#include <WpPhysics/Tools/Conversion.h>

using namespace WpPhysics::Tools;

WpPhysics::Entities::PhysicalBox::PhysicalBox(const WpMaths::FVector3& p_size) : PhysicalObject()
{
	CreateCollisionShape(p_size);
	Init();
}

WpPhysics::Entities::PhysicalBox::PhysicalBox(WpMaths::FTransform & p_transform, const WpMaths::FVector3& p_size) : PhysicalObject(p_transform)
{
	CreateCollisionShape(p_size);
	Init();
}

void WpPhysics::Entities::PhysicalBox::SetSize(const WpMaths::FVector3& p_size)
{
	if (m_size != p_size)
		RecreateCollisionShape(p_size);
}

WpMaths::FVector3 WpPhysics::Entities::PhysicalBox::GetSize() const
{
	return m_size;
}

void WpPhysics::Entities::PhysicalBox::CreateCollisionShape(const WpMaths::FVector3& p_size)
{
	m_size = p_size;
}

void WpPhysics::Entities::PhysicalBox::RecreateCollisionShape(const WpMaths::FVector3& p_size)
{
	m_size = p_size;

	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyInertia();
	}
}

void WpPhysics::Entities::PhysicalBox::CreateShape()
{
	m_shape = s_physics->createShape(physx::PxBoxGeometry(Conversion::ToPxVector3(m_size)), *m_material, true);
}

void WpPhysics::Entities::PhysicalBox::UpdateShapeGeometry()
{
	const WpMaths::FVector3 halfExtents
	(
		m_size.x * m_scale.x,
		m_size.y * m_scale.y,
		m_size.z * m_scale.z
	);

	m_shape->setGeometry(physx::PxBoxGeometry(Conversion::ToPxVector3(halfExtents)));
}
