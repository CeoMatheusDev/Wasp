/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpCore/ECS/Components/AComponent.h"

#include "WpCore/ECS/Components/CPhysicalObject.h"

namespace WpCore::ECS { class Actor; }

namespace WpCore::ECS::Components
{
	/**
	* Represent a physical object with a box shape
	*/
	class CPhysicalBox : public CPhysicalObject
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPhysicalBox(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() override;

		/**
		* Defines the size of the box shape
		* @param p_size
		*/
		void SetSize(const WpMaths::FVector3& p_size);

		/**
		* Returns the size of the box shape
		*/
		WpMaths::FVector3 GetSize() const;

		/**
		* Serialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Deserialize the component
		* @param p_doc
		* @param p_node
		*/
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		/**
		* Defines how the component should be drawn in the inspector
		* @param p_root
		*/
		virtual void OnInspector(WpUI::Internal::WidgetContainer& p_root) override;
	};

	template<>
	struct ComponentTraits<WpCore::ECS::Components::CPhysicalBox>
	{
		static constexpr std::string_view Name = "class WpCore::ECS::Components::CPhysicalBox";
	};
}