/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpTools/Utils/OptRef.h>

#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Texts/TextColored.h>
#include <WpUI/Widgets/Selection/CheckBox.h>
#include <WpUI/Widgets/Visual/Separator.h>

#include <WpEditor/Panels/AView.h>

#include <WpRendering/Data/FrameInfo.h>

namespace WpEditor::Panels
{
	struct FramerateStats
	{
		uint32_t elapsedFrames = 0;
		float elapsedTime = 0.0f;
	};

	class FrameInfo : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		FrameInfo(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Update frame info information
		* @param p_targetView
		* @param p_deltaTime
		*/
		void Update(WpTools::Utils::OptRef<AView> p_targetView, float p_deltaTime);

	private:
		FramerateStats m_framerateStats;
		WpUI::Widgets::Texts::Text& m_fpsText;
		WpUI::Widgets::Texts::Text& m_viewNameText;
		WpUI::Widgets::Visual::Separator& m_separator;
		WpUI::Widgets::Texts::Text& m_batchCountText;
		WpUI::Widgets::Texts::Text& m_instanceCountText;
		WpUI::Widgets::Texts::Text& m_polyCountText;
		WpUI::Widgets::Texts::Text& m_vertexCountText;
	};
}