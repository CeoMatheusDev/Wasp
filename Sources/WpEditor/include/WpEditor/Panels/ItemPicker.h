/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <string>
#include <vector>

#include <WpCore/Helpers/GUIHelpers.h>
#include <WpUI/Panels/PanelWindow.h>

namespace WpUI::Widgets
{
	namespace InputFields { class InputText; }
	namespace Layout { class Group; }
}

namespace WpEditor::Panels
{
	/**
	* A floating search-and-pick panel.
	* Fully generic: open it with any pre-built PickerItemList and it will
	* display the items with their icons, filter them as the user types, and
	* invoke each item's onSelected callback on click.
	*
	* Use WpEditor::Helpers::PickerHelpers::AddFileItems() (and similar helpers)
	* to build the list before opening.
	*/
	class ItemPicker : public WpUI::Panels::PanelWindow
	{
	public:
		ItemPicker(
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Open the picker with the given item list.
		* The window title is updated to p_title and it is positioned near
		* the widget that triggered the click.
		* @param p_items
		* @param p_title  Title displayed in the window's title bar
		*/
		void Open(WpCore::Helpers::GUIHelpers::PickerItemList p_items, std::string p_title);

		/**
		* Returns the current text in the search field.
		*/
		std::string GetSearchText() const;

	private:
		void _Draw_Impl() override;
		void Populate();
		void FilterList(const std::string& p_search);

	private:
		/* When true, _Draw_Impl will inject SetNextWindowPos with a pivot
		   (bottom-anchor) before calling the parent, then clear the flag. */
		bool m_usePivotAnchor = false;
		float m_anchorX = 0.f;
		float m_anchorY = 0.f;  // bottom-left Y when m_usePivotAnchor is true

	private:
		WpCore::Helpers::GUIHelpers::PickerItemList m_items;

		WpUI::Widgets::InputFields::InputText* m_searchField = nullptr;
		WpUI::Widgets::Layout::Group* m_listGroup = nullptr;

		/* Each entry: search key, always-visible flag, and row widget */
		struct RowEntry
		{
			std::string key;
			bool alwaysVisible;
			WpUI::Widgets::Layout::Group* widget;
		};
		std::vector<RowEntry> m_rows;
	};
}
