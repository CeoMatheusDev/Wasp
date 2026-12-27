/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <WpDebug/Logger.h>

#include <WpUI/Panels/PanelWindow.h>

namespace WpUI::Widgets::InputFields
{
	class InputText;
}

namespace WpUI::Widgets::Layout
{
	class TextLogs;
}

namespace WpEditor::Panels
{
	class Console : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		Console
		(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Method called when a log event occured
		* @param p_logData
		*/
		void OnLogIntercepted(const WpDebug::LogData& p_logData);

		/**
		* Called when the scene plays. It will clear the console if the "Clear on play" settings is on
		*/
		void ClearOnPlay();

		/**
		* Clear the console
		*/
		void Clear();

		/**
		* Filter logs using defined filters
		*/
		void FilterLogs();

		/**
		* Verify if a given log level is allowed by the current filter
		* @param p_logLevel
		*/
		bool IsAllowedByFilter(WpDebug::ELogLevel p_logLevel) const;

		/**
		* Truncate the logs if the number of logs is greater than the max logs
		*/
		void TruncateLogs();

	private:
		struct LogEntry
		{
			WpDebug::LogData data;
		};

		struct VisibleLogEntry
		{
			size_t latestRawIndex = 0;
			uint32_t count = 0;
		};

	private:
		void SetShowDefaultLogs(bool p_value);
		void SetShowInfoLogs(bool p_value);
		void SetShowWarningLogs(bool p_value);
		void SetShowErrorLogs(bool p_value);
		void SetCollapseIdenticalLogs(bool p_value);
		void RebuildVisibleLogs();
		void RefreshDisplayedLogs();
		bool MatchesSearch(const LogEntry& p_logEntry) const;

	private:
		std::vector<LogEntry> m_logs;
		std::vector<VisibleLogEntry> m_visibleLogs;

		WpUI::Widgets::InputFields::InputText* m_searchField = nullptr;
		WpUI::Widgets::Layout::TextLogs* m_logsWidget = nullptr;

		bool m_clearOnPlay = true;
		bool m_showDefaultLog = true;
		bool m_showInfoLog = true;
		bool m_showWarningLog = true;
		bool m_showErrorLog = true;
		bool m_collapseIdenticalLogs = false;

		std::string m_defaultLogEmptyText;
	};
}
