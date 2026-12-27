/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Geometry/BoundingSphere.h>
#include <WpRendering/Graphics/VertexArray.h>

namespace WpRendering::Resources
{
	/**
	* Interface for any mesh
	*/
	class IMesh
	{
	public:
		virtual void Bind() const = 0;
		virtual void Unbind() const = 0;
		virtual uint32_t GetVertexCount() const = 0;
		virtual uint32_t GetIndexCount() const = 0;
		virtual const WpRendering::Geometry::BoundingSphere& GetBoundingSphere() const = 0;

		/**
		* Returns the vertex array used to draw this mesh (nullptr if not supported)
		*/
		virtual const WpRendering::Graphics::VertexArray* GetVertexArray() const
		{
			return nullptr;
		}
	};
}
