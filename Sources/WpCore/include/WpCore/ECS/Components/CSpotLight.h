/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpCore/ECS/Components/CLight.h"

namespace WpCore::ECS { class Actor; }

namespace WpCore::ECS::Components
{
	/**
	* A light that is localized, has attenuation and has a direction
	*/
	class CSpotLight : public CLight
	{
	public:
		/**
		* Constructor
		* @param p_owner
		*/
		CSpotLight(ECS::Actor& p_owner);

		/**
		* Returns the name of the component
		*/
		std::string GetName() override;

		/**
		* Returns the type name of the component
		*/
		virtual std::string GetTypeName() override;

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
		* Returns the light cutoff
		*/
		float GetCutoff() const;

		/**
		* Returns the light outercutoff
		*/
		float GetOuterCutoff() const;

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
		* Defines the light cutoff
		* @param p_cutoff
		*/
		void SetCutoff(float p_cutoff);

		/**
		* Defines the light outercutoff
		* @param p_cutoff
		*/
		void SetOuterCutoff(float p_outerCutoff);

		/**
		* Defines if the light should cast shadows
		* @param p_enabled
		*/
		void SetCastShadows(bool p_enabled);

		/**
		* Returns true if the light casts shadows
		*/
		bool GetCastShadows() const;

		/**
		* Defines the resolution of the shadow map
		* @param p_resolution
		*/
		void SetShadowMapResolution(uint32_t p_resolution);

		/**
		* Returns the resolution of the shadow map
		*/
		uint32_t GetShadowMapResolution() const;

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
	struct ComponentTraits<WpCore::ECS::Components::CSpotLight>
	{
		static constexpr std::string_view Name = "class WpCore::ECS::Components::CSpotLight";
	};
}