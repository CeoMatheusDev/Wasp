/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpMaths/FVector3.h>

namespace WpPhysics::Settings
{
	/**
	* Specifies the settings of a physical body
	*/
	struct BodySettings
	{
		WpMaths::FVector3 linearVelocity = WpMaths::FVector3::Zero;
		WpMaths::FVector3 angularVelocity = WpMaths::FVector3::Zero;
		WpMaths::FVector3 linearFactor = WpMaths::FVector3::One;
		WpMaths::FVector3 angularFactor = WpMaths::FVector3::One;
		float restitution = 0.f;
		float friction = 0.5f;
		bool isTrigger = false;
		bool isKinematic = false;
	};
}