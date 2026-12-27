/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include "WpPhysics/Entities/PhysicalObject.h"

namespace physx { class PxTriangleMesh; }

namespace WpPhysics::Entities
{
	/**
	* PhysicalObject with a triangle mesh shape (cooked from CPU geometry).
	* PhysX only supports triangle meshes as static geometry, so a PhysicalMesh is always
	* simulated as a static object, whatever its mass or its kinematic state.
	*/
	class PhysicalMesh : public PhysicalObject
	{
	public:
		/**
		* PhysicalMesh constructor (Internal transform management)
		* @param p_vertices
		* @param p_indices
		*/
		PhysicalMesh(const std::vector<WpMaths::FVector3>& p_vertices, const std::vector<std::uint32_t>& p_indices);

		/**
		* PhysicalMesh constructor without geometry (External transform management).
		* The collider exists as a shape-less static actor until SetMesh is called.
		* @param p_transform
		*/
		explicit PhysicalMesh(WpMaths::FTransform& p_transform);

		/**
		* PhysicalMesh constructor (External transform management)
		* @param p_transform
		* @param p_vertices
		* @param p_indices
		*/
		PhysicalMesh(WpMaths::FTransform& p_transform, const std::vector<WpMaths::FVector3>& p_vertices, const std::vector<std::uint32_t>& p_indices);

		/**
		* Destructor (Releases the cooked mesh)
		*/
		~PhysicalMesh();

		/**
		* Defines the geometry of the collider (Cooks the given geometry)
		* @param p_vertices
		* @param p_indices
		*/
		void SetMesh(const std::vector<WpMaths::FVector3>& p_vertices, const std::vector<std::uint32_t>& p_indices);

		/**
		* Returns true if the collider has a valid cooked mesh
		*/
		bool HasMesh() const;

		/**
		* Returns the amount of triangles of the collider
		*/
		std::uint32_t GetTriangleCount() const;

		/**
		* Returns false: PhysX does not support trigger shapes made of a triangle mesh
		*/
		virtual bool SupportsTrigger() const override;

	protected:
		virtual void CreateShape() override;
		virtual void UpdateShapeGeometry() override;
		virtual bool SupportsDynamicSimulation() const override;

	private:
		void AttachShape();

	private:
		physx::PxTriangleMesh* m_triangleMesh = nullptr;
		std::uint32_t m_triangleCount = 0;
	};
}
