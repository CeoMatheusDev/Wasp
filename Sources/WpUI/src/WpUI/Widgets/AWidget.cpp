/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#include <WpUI/Widgets/AWidget.h>

#include <imgui.h>
#include <imgui_internal.h>

uint64_t WpUI::Widgets::AWidget::__WIDGET_ID_INCREMENT = 0;

WpUI::Widgets::AWidget::AWidget()
{
	m_widgetID = "##" + std::to_string(__WIDGET_ID_INCREMENT++);
}

void WpUI::Widgets::AWidget::LinkTo(const AWidget& p_widget)
{
	m_widgetID = p_widget.m_widgetID;
}

void WpUI::Widgets::AWidget::Destroy()
{
	m_destroyed = true;
}

bool WpUI::Widgets::AWidget::IsDestroyed() const
{
	return m_destroyed;
}

void WpUI::Widgets::AWidget::SetParent(Internal::WidgetContainer * p_parent)
{
	m_parent = p_parent;
}

bool WpUI::Widgets::AWidget::HasParent() const
{
	return m_parent;
}

WpUI::Internal::WidgetContainer * WpUI::Widgets::AWidget::GetParent()
{
	return m_parent;
}

void WpUI::Widgets::AWidget::BeginDisableWperride()
{
	if (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled && neverDisabled)
	{
		ImGui::BeginDisabledWperrideReenable();
		m_isInDisableWperrideScope = true;
	}
}

void WpUI::Widgets::AWidget::EndDisableWperride()
{
	if (m_isInDisableWperrideScope)
	{
		ImGui::EndDisabledWperrideReenable();
		m_isInDisableWperrideScope = false;
	}
}

void WpUI::Widgets::AWidget::Draw()
{
	if (enabled)
	{
		if (disabled)
		{
			ImGui::BeginDisabled();
		}

		BeginDisableWperride();

		_Draw_Impl();

		if (!tooltip.empty())
		{
			if (ImGui::IsItemHwpered(ImGuiHwperedFlags_AllowWhenDisabled))
			{
				ImGui::SetTooltip("%s", tooltip.c_str());
			}
		}

		EndDisableWperride();

		if (disabled)
		{
			ImGui::EndDisabled();
		}

		if (m_autoExecutePlugins)
			ExecutePlugins(Plugins::EPluginExecutionContext::WIDGET);

		if (!lineBreak)
		{
			ImGui::SameLine();
		}
	}
}
