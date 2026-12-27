/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <vector>

#include <WpMaths/FVector3.h>

namespace physx
{
	class PxPhysics;
	class PxTriangleMesh;
	class PxConvexMesh;
	class PxTolerancesScale;
}

namespace WpPhysics::Tools
{
	/**
	* Cooks CPU geometry (vertices and indices) into meshes usable by PhysX shapes.
	* Cooking is required by PhysX before a triangle or a convex mesh can be used as a collider.
	*/
	class Cooking
	{
	public:
		Cooking() = delete;

		/**
		* Cooks a triangle mesh (static world geometry)
		* Returns nullptr if the geometry is invalid or if the cooking failed.
		* @param p_physics
		* @param p_tolerancesScale
		* @param p_vertices
		* @param p_indices
		*/
		static physx::PxTriangleMesh* CreateTriangleMesh
		(
			physx::PxPhysics& p_physics,
			const physx::PxTolerancesScale& p_tolerancesScale,
			const std::vector<WpMaths::FVector3>& p_vertices,
			const std::vector<std::uint32_t>& p_indices
		);

		/**
		* Cooks the convex hull of the given points
		* Returns nullptr if the geometry is invalid or if the cooking failed.
		* @param p_physics
		* @param p_tolerancesScale
		* @param p_vertices
		*/
		static physx::PxConvexMesh* CreateConvexMesh
		(
			physx::PxPhysics& p_physics,
			const physx::PxTolerancesScale& p_tolerancesScale,
			const std::vector<WpMaths::FVector3>& p_vertices
		);
	};
}
