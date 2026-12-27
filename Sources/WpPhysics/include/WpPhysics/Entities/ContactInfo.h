/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpMaths/FVector3.h>

namespace WpPhysics::Entities
{
	/**
	* Information about a contact between two physical objects.
	* Every value is expressed in world space, and is relative to the object receiving the contact.
	*/
	struct ContactInfo
	{
		/**
		* World position of the contact point
		*/
		WpMaths::FVector3 position = WpMaths::FVector3::Zero;

		/**
		* World contact normal, pointing from the other object toward the object receiving this contact
		*/
		WpMaths::FVector3 normal = WpMaths::FVector3{ 0.0f, 1.0f, 0.0f };

		/**
		* World contact impulse applied on the object receiving this contact
		*/
		WpMaths::FVector3 impulse = WpMaths::FVector3::Zero;

		/**
		* Separation of the shapes at the contact point (A negative value denotes a penetration)
		*/
		float separation = 0.0f;
	};
}
