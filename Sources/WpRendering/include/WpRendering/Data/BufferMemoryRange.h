/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace WpRendering::Data
{
	/**
	* Struct representing a range of memory in a buffer.
	*/
	struct BufferMemoryRange
	{
		uint64_t offset;
		uint64_t size;
	};
}
