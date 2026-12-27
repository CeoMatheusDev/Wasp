/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <WpUI/Types/ColorEffector.h>
#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/AWidget.h>

namespace WpUI::Widgets::Layout
{
	/**
	* Widget used to display a scrollable list of selectable text logs
	*/
	class TextLogs : public AWidget
	{
	public:
		struct Entry
		{
			std::string header;
			std::string content;
			Types::ColorEffector contentColor = WPUI_STYLE(Text);
			uint32_t count = 1;
		};

	protected:
		void _Draw_Impl() override;

	private:
		void ProcessScrollRequest();
		static unsigned int GetRowBackgroundColor(int p_index);
		static float CalculateRowHeight(const std::string& p_message);

	public:
		/**
		* Request a scroll-to-bottom over a few frames to handle the first overflow frame correctly
		* @param p_frames
		*/
		void RequestScrollToBottom(uint8_t p_frames = 2);

		std::vector<Entry> entries;
		std::string emptyText = "No entries.";
		float badgeColumnWidth = 40.0f;

	private:
		uint8_t m_scrollToBottomFrames = 0;
		bool m_wasScrolledToBottom = true;
	};
}
