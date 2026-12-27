/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>

#include <WpMaths/FVector3.h>

#include <WpPhysics/Settings/CollisionMatrix.h>

namespace WpPhysics::Settings
{
	/**
	* Data structure to give to the PhysicsEngine constructor to setup its settings
	*/
	struct PhysicsSettings
	{
		WpMaths::FVector3 gravity = { 0.0f, -9.81f, 0.f };

		/**
		* Defines which collision layers interact with each other
		*/
		CollisionMatrix collisionMatrix;

		/**
		* Duration of a single simulation step (in seconds). The physics always steps with this
		* exact duration, no matter the frame rate, so the simulation stays deterministic.
		*/
		float fixedTimeStep = 1.0f / 60.0f;

		/**
		* Maximum amount of fixed steps a single Update call is allowed to simulate.
		* Prevents an endless simulation loop (and a frozen game) when the frame rate drops
		* below the physics frequency.
		*/
		std::uint32_t maxSubSteps = 8;
	};
}
