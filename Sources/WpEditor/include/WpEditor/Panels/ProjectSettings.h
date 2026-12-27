/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cstdint>

#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Panels/PanelWindow.h>

#include <WpPhysics/Settings/CollisionMatrix.h>
#include <WpTools/Filesystem/IniFile.h>

namespace WpEditor::Panels
{
	class ProjectSettings : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		ProjectSettings
		(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Generate a gatherer that will get the value associated to the given key
		* @param p_keyName
		*/
		template <typename T>
		std::function<T()> GenerateGatherer(const std::string& p_keyName)
		{
			return std::bind(&WpTools::Filesystem::IniFile::Get<T>, &m_projectFile, p_keyName);
		}

		/**
		* Generate a provider that will set the value associated to the given key
		* @param p_keyName
		*/
		template <typename T>
		std::function<void(T)> GenerateProvider(const std::string& p_keyName)
		{
			return std::bind(&WpTools::Filesystem::IniFile::Set<T>, &m_projectFile, p_keyName, std::placeholders::_1);
		}

	private:
		/**
		* Returns the collision matrix stored in the project settings
		*/
		WpPhysics::Settings::CollisionMatrix GetCollisionMatrix() const;

		/**
		* Defines if two collision layers should interact, and stores the new matrix in the
		* project settings
		* @param p_layerA
		* @param p_layerB
		* @param p_enabled
		*/
		void SetLayerCollision(std::uint32_t p_layerA, std::uint32_t p_layerB, bool p_enabled);

	private:
		WpTools::Filesystem::IniFile& m_projectFile;
		int m_editedLayer = 0;
	};
}