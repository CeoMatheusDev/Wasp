/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpWindowing/Context/Device.h>
#include <WpWindowing/Window.h>
#include <WpRendering/Context/Driver.h>
#include <WpUI/Core/UIManager.h>
#include <WpUI/Panels/PanelWindow.h>

namespace WpEditor::Core
{
	struct ProjectHubResult
	{
		std::filesystem::path projectPath;
	};

	/**
	* A simple panel that allow the user to select the project to launch
	*/
	class ProjectHub
	{
	public:
		/**
		* Constructor
		*/
		ProjectHub();

		/**
		* Run the project hub logic
		*/
		std::optional<ProjectHubResult> Run();

		/**
		* Setup the project hub specific context (minimalist context)
		*/
		void SetupContext();

	private:
		std::unique_ptr<WpWindowing::Context::Device> m_device;
		std::unique_ptr<WpWindowing::Window> m_window;
		std::unique_ptr<WpRendering::Context::Driver> m_driver;
		std::unique_ptr<WpUI::Core::UIManager> m_uiManager;
		WpUI::Modules::Canvas m_canvas;
	};
}