/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <source_location>
#include <string>

#ifdef NDEBUG
// Keep evaluating the condition in release builds: several call sites
// perform Vulkan/API calls with side effects inside WPASSERT.
#define WPASSERT(condition, message) static_cast<void>(condition)
#else
#define WPASSERT(condition, message) \
	static_cast<bool>(condition) ? \
	static_cast<void>(0) : \
	WpDebug::_Assert(#condition, message, std::source_location::current());
#endif

namespace WpDebug
{
	void _Assert(
		const char* p_expression,
		const std::string_view p_message,
		const std::source_location& p_location
	);
}