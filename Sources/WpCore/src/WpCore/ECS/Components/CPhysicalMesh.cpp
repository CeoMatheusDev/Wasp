/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CPhysicalMesh.h>

#include <WpPhysics/Entities/PhysicalMesh.h>

using namespace WpPhysics::Entities;

WpCore::ECS::Components::CPhysicalMesh::CPhysicalMesh(ECS::Actor& p_owner) : CPhysicalMeshCollider(p_owner)
{
	m_physicalObject = std::make_unique<WpPhysics::Entities::PhysicalMesh>(p_owner.transform.GetFTransform());

	m_physicalObject->SetUserData<std::reference_wrapper<CPhysicalObject>>(*this);

	BindListener();
	Init();
}

std::string WpCore::ECS::Components::CPhysicalMesh::GetName()
{
	return "Physical Mesh";
}

std::string WpCore::ECS::Components::CPhysicalMesh::GetTypeName()
{
	return std::string{ ComponentTraits<CPhysicalMesh>::Name };
}

void WpCore::ECS::Components::CPhysicalMesh::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	CPhysicalMeshCollider::OnInspector(p_root);

	Helpers::GUIDrawer::DrawReadOnlyString(p_root, "Simulation", []()
	{
		return std::string{ "Static (Triangle meshes cannot be dynamic)" };
	});
}

void WpCore::ECS::Components::CPhysicalMesh::ApplyGeometry(const Utils::MeshGeometry& p_geometry)
{
	GetPhysicalObjectAs<PhysicalMesh>().SetMesh(p_geometry.positions, p_geometry.indices);
}

bool WpCore::ECS::Components::CPhysicalMesh::HasCookedGeometry() const
{
	return GetPhysicalObjectAs<PhysicalMesh>().HasMesh();
}
