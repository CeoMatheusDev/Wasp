/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/


#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CPhysicalSphere.h>

#include <WpPhysics/Entities/PhysicalSphere.h>
#include <WpUI/Widgets/Drags/DragFloat.h>

using namespace WpPhysics::Entities;

WpCore::ECS::Components::CPhysicalSphere::CPhysicalSphere(ECS::Actor & p_owner) :
	CPhysicalObject(p_owner)
{
	m_physicalObject = std::make_unique<PhysicalSphere>(p_owner.transform.GetFTransform());

	m_physicalObject->SetUserData<std::reference_wrapper<CPhysicalObject>>(*this);

	BindListener();
	Init();
}

std::string WpCore::ECS::Components::CPhysicalSphere::GetName()
{
	return "Physical Sphere";
}

std::string WpCore::ECS::Components::CPhysicalSphere::GetTypeName()
{
	return std::string{ComponentTraits<CPhysicalSphere>::Name};
}

void WpCore::ECS::Components::CPhysicalSphere::SetRadius(float p_radius)
{
	GetPhysicalObjectAs<PhysicalSphere>().SetRadius(p_radius);
}

float WpCore::ECS::Components::CPhysicalSphere::GetRadius() const
{
	return GetPhysicalObjectAs<PhysicalSphere>().GetRadius();
}

void WpCore::ECS::Components::CPhysicalSphere::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	CPhysicalObject::OnSerialize(p_doc, p_node);

	Helpers::Serializer::SerializeFloat(p_doc, p_node, "radius", GetRadius());
}

void WpCore::ECS::Components::CPhysicalSphere::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	CPhysicalObject::OnDeserialize(p_doc, p_node);

	SetRadius(Helpers::Serializer::DeserializeFloat(p_doc, p_node, "radius"));
}

void WpCore::ECS::Components::CPhysicalSphere::OnInspector(WpUI::Internal::WidgetContainer & p_root)
{
	CPhysicalObject::OnInspector(p_root);

	Helpers::GUIDrawer::DrawScalar<float>(p_root, "Radius", std::bind(&CPhysicalSphere::GetRadius, this), std::bind(&CPhysicalSphere::SetRadius, this, std::placeholders::_1), 0.1f, 0.f, 100000.f);
}