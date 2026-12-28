/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpDebug/Assertion.h>
#include <WpDebug/Logger.h>

#include <cassert>
#include <format>

#if defined(_MSC_VER)
#   define WP_DEBUG_BREAK() __debugbreak()
#elif defined(__clang__) || defined(__GNUC__)
#   define WP_DEBUG_BREAK() __builtin_trap()
#else
#   define WP_DEBUG_BREAK() std::abort()
#endif

void WpDebug::_Assert(const char* p_expression, const std::string_view p_message, const std::source_location& p_location)
{
	WPLOG_ERROR(std::format(
		"Assertion failed: {}\n"
		"  Expression: {}\n"
		"  Function: {}\n"
		"  Location: {}:{}", 
		p_message, p_expression, p_location.function_name(), 
		p_location.file_name(), p_location.line()));
	WP_DEBUG_BREAK();
}

void WpDebug::_LogAssertFailure(const char* p_expression, const std::string_view p_message, const std::source_location& p_location)
{
	WPLOG_ERROR(std::format(
		"Assertion failed (release): {}\n"
		"  Expression: {}\n"
		"  Function: {}\n"
		"  Location: {}:{}",
		p_message, p_expression, p_location.function_name(),
		p_location.file_name(), p_location.line()));
}