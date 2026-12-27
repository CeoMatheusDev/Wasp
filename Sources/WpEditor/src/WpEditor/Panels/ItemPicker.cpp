/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cctype>

#include <imgui.h>

#include <WpEditor/Panels/ItemPicker.h>
#include <WpEditor/Core/EditorActions.h>

#include <WpCore/Helpers/GUIDrawer.h>

#include <WpUI/Widgets/InputFields/InputText.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Texts/TextClickable.h>
#include <WpUI/Widgets/Visual/Image.h>
#include <WpUI/Widgets/Visual/Separator.h>

using namespace WpEditor::Panels;

namespace
{
	bool ContainsCaseInsensitive(const std::string& p_str, const std::string& p_search)
	{
		if (p_search.empty())
			return true;

		return std::search(
			p_str.begin(), p_str.end(),
			p_search.begin(), p_search.end(),
			[](char a, char b) {
				return std::tolower(static_cast<unsigned char>(a))
					== std::tolower(static_cast<unsigned char>(b));
			}
		) != p_str.end();
	}
}

ItemPicker::ItemPicker(
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings)
	: PanelWindow("", p_opened, p_windowSettings)
{
	minSize = { 250.f, 250.f };

	const uint32_t searchIconID = []{
		if (auto* tex = EDITOR_CONTEXT(editorResources)->GetTexture("Search"))
			return tex->GetTexture().GetID();
		return 0u;
	}();

	m_searchField = &WpCore::Helpers::GUIDrawer::DrawSearchBar(*this, searchIconID);
	m_searchField->ContentChangedEvent += [this](const std::string& p_text)
	{
		FilterList(p_text);
	};

	CreateWidget<WpUI::Widgets::Visual::Separator>();
	m_listGroup = &CreateWidget<WpUI::Widgets::Layout::Group>();
}

void ItemPicker::_Draw_Impl()
{
	if (m_usePivotAnchor)
	{
		// Anchor the bottom-left of the window to (m_anchorX, m_anchorY)
		// so the picker grows upward toward the button.
		ImGui::SetNextWindowPos({ m_anchorX, m_anchorY }, ImGuiCond_Always, { 0.f, 1.f });
		m_usePivotAnchor = false;
	}
	PanelWindow::_Draw_Impl();
	if (IsOpened() && IsFocused())
	{
		if (ImGui::IsKeyPressed(ImGuiKey_Escape))
		{
			Close();
		}
		else if (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))
		{
			const auto& items = m_items.Items();
			for (size_t i = 0; i < m_rows.size() && i < items.size(); ++i)
			{
				if (m_rows[i].widget->enabled)
				{
					items[i].onSelected();
					Close();
					break;
				}
			}
		}
	}
}

void ItemPicker::Open(WpCore::Helpers::GUIHelpers::PickerItemList p_items, std::string p_title)
{
	name = std::move(p_title);
	m_items = std::move(p_items);
	m_searchField->content = "";
	m_searchField->focusOnNextDraw = true;
	Populate();
	ScrollToTop();

	const ImVec2 display = ImGui::GetIO().DisplaySize;
	const ImVec2 buttonMin = ImGui::GetItemRectMin();
	const ImVec2 buttonMax = ImGui::GetItemRectMax();

	const float spaceBelow = display.y - buttonMax.y;
	const float spaceAbove = buttonMin.y;
	const bool placeBelow = spaceBelow >= spaceAbove;

	// Constrain the picker height so it never clips off-screen.
	maxSize.y = placeBelow ? spaceBelow : spaceAbove;

	// Try to align the left edge with the button, then clamp so the right
	// side of the minimum-width window stays within the display, and the
	// left side doesn't go negative.
	float x = buttonMin.x;
	x = std::min(x, display.x - minSize.x);
	x = std::max(0.f, x);

	// Constrain horizontal growth so the window can never overflow the right edge.
	maxSize.x = display.x - x;

	if (placeBelow)
	{
		SetPosition({ x, buttonMax.y });
	}
	else
	{
		// Use SetNextWindowPos with a bottom-left pivot so the window grows upward.
		// Don't call SetPosition() — that uses SetWindowPos (no pivot support).
		m_anchorX = x;
		m_anchorY = buttonMin.y;
		m_usePivotAnchor = true;
	}
	PanelWindow::Open();
	Focus();
}

void ItemPicker::Populate()
{
	m_listGroup->RemoveAllWidgets();
	m_rows.clear();

	for (const auto& item : m_items.Items())
	{
		auto& row = m_listGroup->CreateWidget<WpUI::Widgets::Layout::Group>();

		if (item.iconID != 0)
		{
			auto& icon = row.CreateWidget<WpUI::Widgets::Visual::Image>(item.iconID, WpMaths::FVector2{ 16.f, 16.f });
			icon.lineBreak = false;
		}

		auto& text = row.CreateWidget<WpUI::Widgets::Texts::TextClickable>(item.displayName);
		text.tooltip = item.tooltip;
		text.ClickedEvent += [this, onSelected = item.onSelected]
		{
			onSelected();
			Close();
		};

		m_rows.emplace_back(item.key, item.alwaysVisible, &row);
	}
}

void ItemPicker::FilterList(const std::string& p_search)
{
	for (auto& entry : m_rows)
		entry.widget->enabled = entry.alwaysVisible || ContainsCaseInsensitive(entry.key, p_search);
}

std::string ItemPicker::GetSearchText() const
{
	return m_searchField ? m_searchField->content : "";
}
