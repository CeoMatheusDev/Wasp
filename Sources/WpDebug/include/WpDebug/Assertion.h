/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <source_location>
#include <string>

#ifdef NDEBUG
// Release builds still evaluate the condition exactly once: several call
// sites perform Vulkan/API calls with side effects inside WPASSERT, so the
// expression must never be optimized away. A failed condition is logged
// (but does not abort) so release failures stay diagnosable.
#define WPASSERT(condition, message) \
	static_cast<bool>(condition) ? \
	static_cast<void>(0) : \
	WpDebug::_LogAssertFailure(#condition, message, std::source_location::current())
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

	// Release counterpart of _Assert: logs the failure without aborting.
	void _LogAssertFailure(
		const char* p_expression,
		const std::string_view p_message,
		const std::source_location& p_location
	);
}