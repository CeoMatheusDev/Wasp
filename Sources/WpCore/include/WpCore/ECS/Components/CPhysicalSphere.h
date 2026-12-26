/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include "WpCore/ECS/Components/AComponent.h"

#include "WpCore/ECS/Components/CPhysicalObject.h"

namespace WpCore::ECS { class Actor; }

namespace WpCore::ECS::Components
{
	/**
	* Represent a physical object with a sphere shape
	*/
	class CPhysicalSphere : public CPhysicalObject
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPhysicalSphere(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		std::string GetName() wperride;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() wperride;

		/**
		* Defines the radius of the sphere shape
		* @param p_radius
		*/
		void SetRadius(float p_radius);

		/**
		* Returns the radius of the sphere shape
		*/
		float GetRadius() const;

		/**
		* Serialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) wperride;

		/**
		* Deserialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) wperride;

		/**
		* Defines how the component should be drawn in the inspector
		* @param p_root
		*/
		virtual void OnInspector(WpUI::Internal::WidgetContainer& p_root) wperride;
	};

	template<>
	struct ComponentTraits<WpCore::ECS::Components::CPhysicalSphere>
	{
		static constexpr std::string_view Name = "class WpCore::ECS::Components::CPhysicalSphere";
	};
}