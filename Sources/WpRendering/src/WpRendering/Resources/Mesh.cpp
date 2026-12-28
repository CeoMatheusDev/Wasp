/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include <WpDebug/Logger.h>
#include <WpRendering/Resources/Mesh.h>

namespace
{
	template<typename TVertex>
	WpRendering::Geometry::BoundingSphere ComputeBoundingSphere(std::span<const TVertex> p_vertices)
	{
		WpRendering::Geometry::BoundingSphere sphere{};
		sphere.position = WpMaths::FVector3::Zero;
		sphere.radius = 0.0f;

		if (!p_vertices.empty())
		{
			float minX = std::numeric_limits<float>::max();
			float minY = std::numeric_limits<float>::max();
			float minZ = std::numeric_limits<float>::max();

			float maxX = std::numeric_limits<float>::lowest();
			float maxY = std::numeric_limits<float>::lowest();
			float maxZ = std::numeric_limits<float>::lowest();

			for (const auto& vertex : p_vertices)
			{
				minX = std::min(minX, vertex.position[0]);
				minY = std::min(minY, vertex.position[1]);
				minZ = std::min(minZ, vertex.position[2]);

				maxX = std::max(maxX, vertex.position[0]);
				maxY = std::max(maxY, vertex.position[1]);
				maxZ = std::max(maxZ, vertex.position[2]);
			}

			sphere.position = WpMaths::FVector3{ minX + maxX, minY + maxY, minZ + maxZ } / 2.0f;

			for (const auto& vertex : p_vertices)
			{
				const auto& position = reinterpret_cast<const WpMaths::FVector3&>(vertex.position);
				sphere.radius = std::max(sphere.radius, WpMaths::FVector3::Distance(sphere.position, position));
			}
		}

		return sphere;
	}
}

WpRendering::Resources::Mesh::Mesh(
	std::span<const Geometry::Vertex> p_vertices,
	std::span<const uint32_t> p_indices,
	uint32_t p_materialIndex
) :
	m_vertexCount(static_cast<uint32_t>(p_vertices.size())),
	m_indicesCount(static_cast<uint32_t>(p_indices.size())),
	m_materialIndex(p_materialIndex),
	m_hasSkinningData(false)
{
	Upload(p_vertices, p_indices);
	m_boundingSphere = ComputeBoundingSphere(p_vertices);
}

WpRendering::Resources::Mesh::Mesh(
	std::span<const Geometry::SkinnedVertex> p_vertices,
	std::span<const uint32_t> p_indices,
	uint32_t p_materialIndex
) :
	m_vertexCount(static_cast<uint32_t>(p_vertices.size())),
	m_indicesCount(static_cast<uint32_t>(p_indices.size())),
	m_materialIndex(p_materialIndex),
	m_hasSkinningData(true)
{
	Upload(p_vertices, p_indices);
	m_boundingSphere = ComputeBoundingSphere(p_vertices);
}

void WpRendering::Resources::Mesh::Bind() const
{
	// Vulkan has no VAO binding state: the driver binds buffers per draw.
}

void WpRendering::Resources::Mesh::Unbind() const
{
}

const WpRendering::Graphics::VertexArray* WpRendering::Resources::Mesh::GetVertexArray() const
{
	return &m_vertexArray;
}

uint32_t WpRendering::Resources::Mesh::GetVertexCount() const
{
	return m_vertexCount;
}

uint32_t WpRendering::Resources::Mesh::GetIndexCount() const
{
	return m_indicesCount;
}

const WpRendering::Geometry::BoundingSphere& WpRendering::Resources::Mesh::GetBoundingSphere() const
{
	return m_boundingSphere;
}

uint32_t WpRendering::Resources::Mesh::GetMaterialIndex() const
{
	return m_materialIndex;
}

bool WpRendering::Resources::Mesh::HasSkinningData() const
{
	return m_hasSkinningData;
}

const std::vector<WpMaths::FVector3>& WpRendering::Resources::Mesh::GetPositions() const
{
	return m_positions;
}

const std::vector<uint32_t>& WpRendering::Resources::Mesh::GetIndices() const
{
	return m_indices;
}

void WpRendering::Resources::Mesh::Upload(std::span<const Geometry::Vertex> p_vertices, std::span<const uint32_t> p_indices)
{
	m_positions.clear();
	m_positions.reserve(p_vertices.size());

	for (const auto& vertex : p_vertices)
		m_positions.emplace_back(vertex.position[0], vertex.position[1], vertex.position[2]);

	m_indices.assign(p_indices.begin(), p_indices.end());

	if (m_vertexBuffer.Allocate(
		p_vertices.size_bytes(),
		Types::EAccessSpecifier::STATIC_DRAW,
		Types::EBufferMemory::DEVICE_LOCAL,
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
	))
	{
		m_vertexBuffer.Upload(p_vertices.data());

		if (m_indexBuffer.Allocate(
			p_indices.size_bytes(),
			Types::EAccessSpecifier::STATIC_DRAW,
			Types::EBufferMemory::DEVICE_LOCAL,
			VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
		))
		{
			m_indexBuffer.Upload(p_indices.data());
			m_vertexArray.SetLayout({
				Graphics::FloatVertexAttribute{ 3 }, // position
				Graphics::FloatVertexAttribute{ 2 }, // texCoords
				Graphics::FloatVertexAttribute{ 3 }, // normal
				Graphics::FloatVertexAttribute{ 3 }, // tangent
				Graphics::FloatVertexAttribute{ 3 }, // bitangent
			}, m_vertexBuffer, m_indexBuffer);
		}
		else
		{
			WPLOG_WARNING("Empty index buffer!");
		}
	}
	else
	{
		WPLOG_WARNING("Empty vertex buffer!");
	}
}

void WpRendering::Resources::Mesh::Upload(std::span<const Geometry::SkinnedVertex> p_vertices, std::span<const uint32_t> p_indices)
{
	m_positions.clear();
	m_positions.reserve(p_vertices.size());

	for (const auto& vertex : p_vertices)
		m_positions.emplace_back(vertex.position[0], vertex.position[1], vertex.position[2]);

	m_indices.assign(p_indices.begin(), p_indices.end());

	if (m_vertexBuffer.Allocate(
		p_vertices.size_bytes(),
		Types::EAccessSpecifier::STATIC_DRAW,
		Types::EBufferMemory::DEVICE_LOCAL,
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
	))
	{
		m_vertexBuffer.Upload(p_vertices.data());

		if (m_indexBuffer.Allocate(
			p_indices.size_bytes(),
			Types::EAccessSpecifier::STATIC_DRAW,
			Types::EBufferMemory::DEVICE_LOCAL,
			VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT
		))
		{
			m_indexBuffer.Upload(p_indices.data());
			m_vertexArray.SetLayout({
				Graphics::FloatVertexAttribute{ 3 }, // position
				Graphics::FloatVertexAttribute{ 2 }, // texCoords
				Graphics::FloatVertexAttribute{ 3 }, // normal
				Graphics::FloatVertexAttribute{ 3 }, // tangent
				Graphics::FloatVertexAttribute{ 3 }, // bitangent
				Graphics::IntegerVertexAttribute{ 4 }, // boneIDs
				Graphics::FloatVertexAttribute{ 4 }  // boneWeights
			}, m_vertexBuffer, m_indexBuffer);
		}
		else
		{
			WPLOG_WARNING("Empty index buffer!");
		}
	}
	else
	{
		WPLOG_WARNING("Empty vertex buffer!");
	}
}


