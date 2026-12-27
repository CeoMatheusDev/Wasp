/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>

#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Texts/Text.h>

namespace WpCore::BuildSystem
{
	class BuildReport;
}

namespace WpEditor::Panels
{
	/**
	* Displays the result of the last build: stages, timing and messages.
	*/
	class BuildReportPanel : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		BuildReportPanel(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Updates the displayed report (Does nothing when the report did not change)
		* @param p_report
		*/
		void SetReport(const WpCore::BuildSystem::BuildReport* p_report);

		/**
		* Refreshes the displayed report
		*/
		void Refresh();

	private:
		const WpCore::BuildSystem::BuildReport* m_report = nullptr;
		std::string m_lastSignature;
		WpUI::Widgets::Texts::Text& m_summary;
		WpUI::Widgets::Layout::Group& m_details;
	};
}
