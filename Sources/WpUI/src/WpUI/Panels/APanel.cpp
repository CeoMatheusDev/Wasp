/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>

#include "WpUI/Panels/APanel.h"

uint64_t WpUI::Panels::APanel::__PANEL_ID_INCREMENT = 0;

WpUI::Panels::APanel::APanel()
{
	m_panelID = "##" + std::to_string(__PANEL_ID_INCREMENT++);
}

void WpUI::Panels::APanel::Draw()
{
	if (enabled)
	{
		_Draw_Impl();
	}
}

const std::string & WpUI::Panels::APanel::GetPanelID() const
{
	return m_panelID;
}
