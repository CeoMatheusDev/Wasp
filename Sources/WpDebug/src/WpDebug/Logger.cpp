/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cstdint>

#include "WpDebug/Logger.h"
#include "WpTools/Time/Date.h"

WpTools::Eventing::Event<const WpDebug::LogData&> WpDebug::Logger::LogEvent;

std::map<std::string, WpDebug::ConsoleHandler>	WpDebug::Logger::CONSOLE_HANDLER_MAP;
std::map<std::string, WpDebug::FileHandler>		WpDebug::Logger::FILE_HANDLER_MAP;
std::map<std::string, WpDebug::HistoryHandler>	WpDebug::Logger::HISTORY_HANDLER_MAP;

void WpDebug::Logger::Log(const std::string& p_message, ELogLevel p_logLevel, ELogMode p_logMode, std::string p_handlerId)
{
	LogData logData{ p_message, p_logLevel, WpTools::Time::Date::GetDateAsString() };

	switch (p_logMode)
	{
	case ELogMode::DEFAULT:
	case ELogMode::CONSOLE: LogToHandlerMap<ConsoleHandler>(CONSOLE_HANDLER_MAP, logData, p_handlerId); break;
	case ELogMode::FILE:	LogToHandlerMap<FileHandler>(FILE_HANDLER_MAP, logData, p_handlerId);		break;
	case ELogMode::HISTORY: LogToHandlerMap<HistoryHandler>(HISTORY_HANDLER_MAP, logData, p_handlerId);	break;
	case ELogMode::ALL:
		LogToHandlerMap<ConsoleHandler>(CONSOLE_HANDLER_MAP, logData, p_handlerId);
		LogToHandlerMap<FileHandler>(FILE_HANDLER_MAP, logData, p_handlerId);
		LogToHandlerMap<HistoryHandler>(HISTORY_HANDLER_MAP, logData, p_handlerId);
		break;
	}

	LogEvent.Invoke(logData);
}

WpDebug::ConsoleHandler& WpDebug::Logger::CreateConsoleHandler(std::string p_id)
{
	CONSOLE_HANDLER_MAP.emplace(p_id, WpDebug::ConsoleHandler());
	return CONSOLE_HANDLER_MAP[p_id];
}

WpDebug::FileHandler& WpDebug::Logger::CreateFileHandler(std::string p_id)
{
	FILE_HANDLER_MAP.emplace(p_id, WpDebug::FileHandler());
	return FILE_HANDLER_MAP[p_id];
}

WpDebug::HistoryHandler& WpDebug::Logger::CreateHistoryHandler(std::string p_id)
{
	HISTORY_HANDLER_MAP.emplace(p_id, WpDebug::HistoryHandler());
	return HISTORY_HANDLER_MAP[p_id];
}

WpDebug::ConsoleHandler& WpDebug::Logger::GetConsoleHandler(std::string p_id)
{
	return CONSOLE_HANDLER_MAP[p_id];
}

WpDebug::FileHandler& WpDebug::Logger::GetFileHandler(std::string p_id)
{
	return FILE_HANDLER_MAP[p_id];
}

WpDebug::HistoryHandler& WpDebug::Logger::GetHistoryHandler(std::string p_id)
{
	return HISTORY_HANDLER_MAP[p_id];
}
