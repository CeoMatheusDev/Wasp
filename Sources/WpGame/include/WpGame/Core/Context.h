/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpPhysics/Core/PhysicsEngine.h>

#include <WpWindowing/Context/Device.h>
#include <WpWindowing/Inputs/InputActionMap.h>
#include <WpWindowing/Inputs/InputManager.h>
#include <WpWindowing/Window.h>

#include <WpUI/Core/UIManager.h>

#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/ResourceManagement/TextureManager.h>
#include <WpCore/ResourceManagement/ShaderManager.h>
#include <WpCore/ResourceManagement/MaterialManager.h>
#include <WpCore/ResourceManagement/SoundManager.h>
#include <WpCore/SceneSystem/SceneManager.h>
#include <WpCore/Scripting/ScriptEngine.h>

#include <WpAudio/Core/AudioEngine.h>

#include <WpTools/Filesystem/IniFile.h>

namespace WpGame::Core
{
	/**
	* The Context handle the engine features setup
	*/
	class Context
	{
	public:
		/**
		* Constructor
		*/
		Context();

		/**
		* Destructor
		*/
		~Context();

	public:
		const std::filesystem::path engineAssetsPath;
		const std::filesystem::path projectAssetsPath;

		std::unique_ptr<WpWindowing::Context::Device> device;
		std::unique_ptr<WpWindowing::Window> window;
		std::unique_ptr<WpWindowing::Inputs::InputManager> inputManager;
		std::unique_ptr<WpWindowing::Inputs::InputActionMap> inputActionMap;
		std::unique_ptr<WpRendering::Context::Driver> driver;
		std::unique_ptr<WpUI::Core::UIManager> uiManager;
		std::unique_ptr<WpPhysics::Core::PhysicsEngine> physicsEngine;
		std::unique_ptr<WpAudio::Core::AudioEngine> audioEngine;
		std::unique_ptr<WpCore::Scripting::ScriptEngine> scriptEngine;
		std::unique_ptr<WpRendering::Graphics::Framebuffer> framebuffer;

		WpCore::SceneSystem::SceneManager sceneManager;

		WpCore::ResourceManagement::ModelManager modelManager;
		WpCore::ResourceManagement::TextureManager textureManager;
		WpCore::ResourceManagement::ShaderManager shaderManager;
		WpCore::ResourceManagement::MaterialManager materialManager;
		WpCore::ResourceManagement::SoundManager soundManager;
		
		WpTools::Filesystem::IniFile projectSettings;
	};
}
