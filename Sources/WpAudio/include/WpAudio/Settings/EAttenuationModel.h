/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

namespace WpAudio::Settings
{
	/**
	* Spatial sound attenuation models
	*/
	enum class EAttenuationModel : uint8_t
	{
		NONE,
		INVERSE_DISTANCE,
		LINEAR_DISTANCE,
		EXPONENTIAL_DISTANCE
	};
}
