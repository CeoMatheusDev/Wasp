/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <variant>

#include <WpCore/Resources/Material.h>
#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CModelRenderer.h>

#include "WpEditor/Panels/AViewControllable.h"

namespace WpEditor::Panels
{
	/**
	* Provide a view for assets
	*/
	class AssetView : public WpEditor::Panels::AViewControllable
	{
	public:
		using ViewableResource = std::variant<WpRendering::Resources::Model*, WpRendering::Resources::Texture*, WpCore::Resources::Material*>;

		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		AssetView(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Returns the scene used by this view
		*/
		virtual WpCore::SceneSystem::Scene* GetScene();

		/**
		* Defines the resource to preview
		* @parma p_resource
		*/
		void SetResource(ViewableResource p_resource);

		/**
		* Clear any currently viewed resource
		*/
		void ClearResource();

		/**
		* Set the currently viewed resource to the given texture
		* @param p_texture
		*/
		void SetTexture(WpRendering::Resources::Texture& p_texture);

		/**
		* Set the currently viewed resource to the given model
		* @param p_model
		*/
		void SetModel(WpRendering::Resources::Model& p_model);

		/**
		* Set the currently viewed resource to the given material
		* @param p_material
		*/
		void SetMaterial(WpCore::Resources::Material& p_material);

		/**
		* Return the currently previewed resource
		*/
		const ViewableResource& GetResource() const;

	private:
		WpCore::Resources::Material m_defaultMaterial;
		WpCore::Resources::Material m_textureMaterial;

		WpCore::ECS::Actor* m_assetActor;
		WpCore::ECS::Components::CModelRenderer* m_modelRenderer;
		WpCore::ECS::Components::CMaterialRenderer* m_materialRenderer;
		ViewableResource m_resource;
		WpCore::SceneSystem::Scene m_scene;
	};
}