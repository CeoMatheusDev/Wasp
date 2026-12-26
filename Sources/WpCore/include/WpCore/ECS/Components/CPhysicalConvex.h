/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include "WpCore/ECS/Components/CPhysicalMeshCollider.h"

namespace WpCore::ECS { class Actor; }

namespace WpCore::ECS::Components
{
	/**
	* Represent a physical object with a convex mesh shape.
	* The convex hull is cooked from the points of the meshes of the model rendered by the owner.
	* Unlike triangle meshes, convex meshes can be simulated as dynamic bodies.
	*/
	class CPhysicalConvex : public CPhysicalMeshCollider
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPhysicalConvex(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		virtual std::string GetName() wperride;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() wperride;

	protected:
		virtual void ApplyGeometry(const Utils::MeshGeometry& p_geometry) wperride;
		virtual bool HasCookedGeometry() const wperride;

		/**
		* Uses the cooked hull instead of the source mesh to draw the wireframe
		*/
		virtual void BuildWireframe(const Utils::MeshGeometry& p_geometry) wperride;
	};

	template<>
	struct ComponentTraits<WpCore::ECS::Components::CPhysicalConvex>
	{
		static constexpr std::string_view Name = "class WpCore::ECS::Components::CPhysicalConvex";
	};
}
