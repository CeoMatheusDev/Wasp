/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <string>
#include <string_view>

#include <vulkan/vulkan.h>

namespace WpRendering::Utils::VulkanResult
{
	/**
	* Returns a human-readable name for the given VkResult
	* @param p_result
	*/
	std::string ToString(VkResult p_result);

	/**
	* Checks the result of a Vulkan call, reporting failures in every build
	* configuration.
	*
	* WPASSERT is a Debug-only diagnostic: in Release the condition is still
	* evaluated (calls with side effects keep working) but a failure is
	* silently ignored, which leaves the caller holding invalid handles.
	* Critical Vulkan operations must therefore use this check and handle the
	* false return value (skip the dependent work, keep the affected handle
	* invalid and/or abort the operation).
	*
	* Debug builds additionally break at the failing call through WPASSERT,
	* keeping the previous diagnostic behaviour.
	*
	* @param p_result Result returned by the Vulkan call
	* @param p_operation Human-readable description of the failed operation
	* @param p_details Optional extra context (resource name, size, ...)
	* @return true when the call succeeded
	*/
	bool Check(VkResult p_result, std::string_view p_operation, std::string_view p_details = {});
}
