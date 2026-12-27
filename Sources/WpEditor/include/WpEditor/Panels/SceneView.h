/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpEditor/Core/GizmoBehaviour.h>
#include <WpEditor/Panels/AViewControllable.h>
#include <WpEditor/Rendering/PickingRenderPass.h>
#include <WpTools/Eventing/Event.h>

namespace WpEditor::Panels
{
	class SceneView : public WpEditor::Panels::AViewControllable
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		SceneView(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Update the scene view
		*/
		virtual void Update(float p_deltaTime) override;

		/**
		* Prepare the renderer for rendering
		*/
		virtual void InitFrame() override;

		/**
		* Returns the scene used by this view
		*/
		virtual WpCore::SceneSystem::Scene* GetScene() override;

		/**
		* Set the gizmo operation
		* @param p_operation
		*/
		void SetGizmoOperation(Core::EGizmoOperation p_operation);
	
		/**
		* Returns the current gizmo operation
		*/
		Core::EGizmoOperation GetGizmoOperation() const;

	protected:
		virtual WpCore::Rendering::SceneRenderer::SceneDescriptor CreateSceneDescriptor() override;

	private:
		virtual void DrawFrame() override;
		void HandleActorPicking();
		WpEditor::Rendering::PickingRenderPass::PickingResult GetPickingResult();
		void OnSceneDropped(const std::string& p_path);
		void OnModelDropped(const std::string& p_path);
		void OnMaterialDropped(const std::string& p_path);
		void OnPrefabDropped(const std::string& p_path);

	private:
		WpCore::SceneSystem::SceneManager& m_sceneManager;
		WpEditor::Core::GizmoBehaviour m_gizmoOperations;
		WpEditor::Core::EGizmoOperation m_currentOperation = WpEditor::Core::EGizmoOperation::TRANSLATE;
		WpCore::Resources::Material m_fallbackMaterial;

		WpTools::Utils::OptRef<WpCore::ECS::Actor> m_highlightedActor;
		std::optional<WpEditor::Core::GizmoBehaviour::EDirection> m_highlightedGizmoDirection;
	};
}
