/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <filesystem>
#include <variant>

#include <WpRendering/Graphics/Buffer.h>

#include <WpAudio/Core/AudioEngine.h>
#include <WpCore/ResourceManagement/MaterialManager.h>
#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/ResourceManagement/ShaderManager.h>
#include <WpCore/ResourceManagement/SoundManager.h>
#include <WpCore/ResourceManagement/TextureManager.h>
#include <WpCore/SceneSystem/SceneManager.h>
#include <WpCore/Scripting/ScriptEngine.h>
#include <WpEditor/Core/EditorResources.h>
#include <WpPhysics/Core/PhysicsEngine.h>
#include <WpTools/Filesystem/IniFile.h>
#include <WpWindowing/Window.h>
#include <WpUI/Core/UIManager.h>
#include <WpWindowing/Context/Device.h>
#include <WpWindowing/Inputs/InputActionMap.h>
#include <WpWindowing/Inputs/InputManager.h>

#include <WpCore/AssetSystem/AssetDatabase.h>

namespace WpEditor::Core
{
	/**
	* The Context handle the engine features setup
	*/
	class Context
	{
	public:
		struct ActorCopyBuffer
		{
			uint64_t guid = 0;
		};

		using CopyBuffer = std::variant<std::monostate, ActorCopyBuffer>;

		/**
		* Constructor
		* @param p_projectFolder (including the .wpproject file)
		*/
		Context(const std::filesystem::path& p_projectFolder);

		/**
		* Destructor
		*/
		virtual ~Context();

		/**
		* Reset project settings ini file
		*/
		void ResetProjectSettings();

		/**
		* Verify that project settings are complete (No missing key).
		* Returns true if the integrity is verified
		*/
		bool IsProjectSettingsIntegrityVerified();

		/**
		* Apply project settings to the ini file
		*/
		void ApplyProjectSettings();

	public:
		const std::filesystem::path projectFolder;
		const std::filesystem::path projectFile;
		const std::filesystem::path engineAssetsPath;
		const std::filesystem::path projectAssetsPath;
		const std::filesystem::path editorAssetsPath;

		std::unique_ptr<WpWindowing::Context::Device> device;
		std::unique_ptr<WpWindowing::Window> window;
		std::unique_ptr<WpWindowing::Inputs::InputManager> inputManager;
		std::unique_ptr<WpWindowing::Inputs::InputActionMap> inputActionMap;
		std::unique_ptr<WpRendering::Context::Driver> driver;
		std::unique_ptr<WpUI::Core::UIManager> uiManager;
		std::unique_ptr<WpPhysics::Core::PhysicsEngine> physicsEngine;
		std::unique_ptr<WpAudio::Core::AudioEngine> audioEngine;
		std::unique_ptr<WpEditor::Core::EditorResources> editorResources;

		std::unique_ptr<WpCore::Scripting::ScriptEngine> scriptEngine;

		std::unique_ptr<WpCore::AssetSystem::AssetDatabase> assetDatabase;

		WpCore::SceneSystem::SceneManager sceneManager;

		WpCore::ResourceManagement::ModelManager modelManager;
		WpCore::ResourceManagement::TextureManager textureManager;
		WpCore::ResourceManagement::ShaderManager shaderManager;
		WpCore::ResourceManagement::MaterialManager materialManager;
		WpCore::ResourceManagement::SoundManager soundManager;

		WpWindowing::Settings::WindowSettings windowSettings;

		WpTools::Filesystem::IniFile projectSettings;

		CopyBuffer copyBuffer;
	};
}
