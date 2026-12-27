/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CPhysicalConvex.h>

#include <WpPhysics/Entities/PhysicalConvex.h>

using namespace WpPhysics::Entities;

WpCore::ECS::Components::CPhysicalConvex::CPhysicalConvex(ECS::Actor& p_owner) : CPhysicalMeshCollider(p_owner)
{
	m_physicalObject = std::make_unique<WpPhysics::Entities::PhysicalConvex>(p_owner.transform.GetFTransform());

	m_physicalObject->SetUserData<std::reference_wrapper<CPhysicalObject>>(*this);

	BindListener();
	Init();
}

std::string WpCore::ECS::Components::CPhysicalConvex::GetName()
{
	return "Physical Convex";
}

std::string WpCore::ECS::Components::CPhysicalConvex::GetTypeName()
{
	return std::string{ ComponentTraits<CPhysicalConvex>::Name };
}

void WpCore::ECS::Components::CPhysicalConvex::ApplyGeometry(const Utils::MeshGeometry& p_geometry)
{
	GetPhysicalObjectAs<PhysicalConvex>().SetVertices(p_geometry.positions);
}

void WpCore::ECS::Components::CPhysicalConvex::BuildWireframe(const Utils::MeshGeometry& p_geometry)
{
	auto hullTriangles = GetPhysicalObjectAs<PhysicalConvex>().GetHullTriangles();

	if (hullTriangles.empty())
	{
		CPhysicalMeshCollider::BuildWireframe(p_geometry);
		return;
	}

	m_wireframeVertices = std::move(hullTriangles);
	m_triangleCount = static_cast<std::uint32_t>(m_wireframeVertices.size() / 3);

	UpdateBoundingRadius();
}

bool WpCore::ECS::Components::CPhysicalConvex::HasCookedGeometry() const
{
	return GetPhysicalObjectAs<PhysicalConvex>().HasMesh();
}
