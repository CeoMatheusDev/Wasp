/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <imgui.h>

#include <WpUI/Panels/APanel.h>
#include <WpUI/Plugins/ContextualMenu.h>

void WpUI::Plugins::ContextualMenu::Execute(EPluginExecutionContext p_context)
{
	if (p_context == EPluginExecutionContext::PANEL ? ImGui::BeginPopupContextWindow() : ImGui::BeginPopupContextItem())
	{
		DrawWidgets();
		ImGui::EndPopup();
	}
}

void WpUI::Plugins::ContextualMenu::Close()
{
	ImGui::CloseCurrentPopup();
}
