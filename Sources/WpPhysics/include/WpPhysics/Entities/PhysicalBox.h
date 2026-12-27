/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include "WpPhysics/Entities/PhysicalObject.h"

namespace WpPhysics::Entities
{
	/**
	* PhysicalObject with a box shape
	*/
	class PhysicalBox : public PhysicalObject
	{
	public:
		/**
		* PhysicalBox constructor (Internal transform management)
		* @param p_size
		*/
		PhysicalBox(const WpMaths::FVector3& p_size = {0.5f, 0.5f, 0.5f});

		/**
		* PhysicalBox constructor (External transform management)
		* @param p_transform
		* @param p_size
		*/
		PhysicalBox(WpMaths::FTransform& p_transform, const WpMaths::FVector3& p_size = { 0.5f, 0.5f, 0.5f });

		/**
		* Defines the size of the physical box
		* @param p_size
		*/
		void SetSize(const WpMaths::FVector3& p_size);

		/**
		* Returns the size of the physical box
		*/
		WpMaths::FVector3 GetSize() const;

	private:
		void CreateCollisionShape(const WpMaths::FVector3& p_size);
		void RecreateCollisionShape(const WpMaths::FVector3& p_size);
		virtual void CreateShape() override;
		virtual void UpdateShapeGeometry() override;

	private:
		WpMaths::FVector3 m_size;
	};
}
