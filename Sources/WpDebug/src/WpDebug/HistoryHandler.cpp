/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpDebug/HistoryHandler.h"

std::queue<WpDebug::LogData> WpDebug::HistoryHandler::LOG_QUEUE;

void WpDebug::HistoryHandler::Log(const LogData& p_logData)
{
	LOG_QUEUE.push(p_logData);
}

std::queue<WpDebug::LogData>& WpDebug::HistoryHandler::GetLogQueue()
{
	return LOG_QUEUE;
}