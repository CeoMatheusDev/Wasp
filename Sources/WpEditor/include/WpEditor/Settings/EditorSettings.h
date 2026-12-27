/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <vector>

#include <WpTools/Eventing/Event.h>
#include <WpUI/Styling/EStyle.h>

namespace WpEditor::Settings
{
	/**
	* Accessible from anywhere editor settings
	*/
	class EditorSettings
	{
	public:
		template<typename T>
		class Property
		{
		public:
			/**
			* Creates the property with a default value
			* @param p_value
			*/
			Property(T p_value) : m_value(p_value) {}

			/**
			* Event called when the property value changes
			*/
			WpTools::Eventing::Event<T> OnValueChanged;

			/**
			* Assign a new value to the property
			* @param p_value
			*/
			inline T& operator=(T p_value)
			{
				Set(p_value);
				return m_value;
			}

			/**
			* Assign a new valeu to the property
			* @param p_value
			*/
			inline void Set(T p_value)
			{
				m_value = p_value;
				OnValueChanged.Invoke(m_value);
			}

			inline operator T()
			{
				return m_value;
			}

			/**
			* Returns the value of the property
			*/
			inline T Get() const
			{
				return m_value;
			}

		private:
			T m_value;
		};

		/**
		* No construction possible
		*/
		EditorSettings() = delete;

		/**
		* Returns the names of the plugins loaded at startup
		*/
		static std::vector<std::string> GetEnabledPluginNames();

		/**
		* Defines the names of the plugins loaded at startup
		* @param p_names
		*/
		static void SetEnabledPluginNames(const std::vector<std::string>& p_names);

		/**
		* Returns true if the given plugin is loaded at startup
		* @param p_name
		*/
		static bool IsPluginEnabledOnStartup(const std::string& p_name);

		/**
		* Defines if the given plugin is loaded at startup
		* @param p_name
		* @param p_enabled
		*/
		static void SetPluginEnabledOnStartup(const std::string& p_name, bool p_enabled);

		/**
		* Save the settings
		*/
		static void Save();

		/**
		* Load the settings
		*/
		static void Load();

		inline static Property<bool> ShowGeometryBounds = { false };
		inline static Property<bool> ShowLightBounds = { false };
		inline static Property<bool> EditorFrustumGeometryCulling = { true };
		inline static Property<bool> EditorFrustumLightCulling = { true };
		inline static Property<bool> DebugFrustumCulling = { false };
		inline static Property<float> LightBillboardScale = { 0.5f };
		inline static Property<float> ReflectionProbeScale = { 0.5f };
		inline static Property<float> TranslationSnapUnit = { 1.0f };
		inline static Property<float> RotationSnapUnit = { 15.0f };
		inline static Property<float> ScalingSnapUnit = { 1.0f };
		inline static Property<int> ColorTheme = { static_cast<int>(WpUI::Styling::EStyle::DEFAULT_DARK) };
		inline static Property<int> ConsoleMaxLogs = { 500 };
		inline static Property<int> UIScale = { 100 };
		inline static Property<bool> BetaDpiAwarenessDialogPresented = { false };
		inline static Property<std::string> CodeEditorCommand = { "code {workdir} --goto {path}" };
		inline static Property<bool> RegenerateScriptingProjectFilesOnStartup = { true };
		inline static Property<bool> PluginsEnabled = { true };
		inline static Property<std::string> EnabledPlugins = { "" };
	};
}
