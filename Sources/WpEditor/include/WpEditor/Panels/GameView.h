/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpCore/SceneSystem/SceneManager.h>

#include "WpEditor/Panels/AView.h"

namespace WpEditor::Panels
{
	class GameView : public WpEditor::Panels::AView
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		GameView(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Returns the main camera used by the attached scene
		*/
		virtual WpRendering::Entities::Camera* GetCamera();

		/**
		* Returns the scene used by this view
		*/
		virtual WpCore::SceneSystem::Scene* GetScene();

	private:
		WpCore::SceneSystem::SceneManager& m_sceneManager;
	};
}