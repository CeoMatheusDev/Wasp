/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Entities/Light.h>

#include "WpCore/ECS/Components/CLight.h"

namespace WpCore::ECS { class Actor; }

namespace WpCore::ECS::Components
{
	/**
	* A light that is localized and has attenuation
	*/
	class CPointLight : public CLight
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CPointLight(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		std::string GetName() wperride;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() wperride;

		/**
		* Returns the light constant
		*/
		float GetConstant() const;

		/**
		* Returns the light linear
		*/
		float GetLinear() const;

		/**
		* Returns the light quadratic
		*/
		float GetQuadratic() const;

		/**
		* Defines the light constant
		* @param p_constant
		*/
		void SetConstant(float p_constant);

		/**
		* Defines the light linear
		* @param p_linear
		*/
		void SetLinear(float p_linear);

		/**
		* Defines the light quadratic
		* @param p_quadratic
		*/
		void SetQuadratic(float p_quadratic);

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
	struct ComponentTraits<WpCore::ECS::Components::CPointLight>
	{
		static constexpr std::string_view Name = "class WpCore::ECS::Components::CPointLight";
	};
}