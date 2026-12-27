/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpRendering/Resources/Mesh.h>
#include <WpRendering/Resources/Model.h>
#include <WpCore/Utils/MeshGeometry.h>

bool WpCore::Utils::MeshGeometry::IsEmpty() const
{
	return positions.empty() || indices.size() < 3;
}

std::uint32_t WpCore::Utils::MeshGeometry::GetTriangleCount() const
{
	return static_cast<std::uint32_t>(indices.size() / 3);
}

void WpCore::Utils::MeshGeometry::Append(const WpRendering::Resources::Mesh& p_mesh)
{
	const auto& meshPositions = p_mesh.GetPositions();
	const auto& meshIndices = p_mesh.GetIndices();

	const std::uint32_t offset = static_cast<std::uint32_t>(positions.size());

	positions.insert(positions.end(), meshPositions.begin(), meshPositions.end());

	for (const auto index : meshIndices)
		indices.push_back(index + offset);
}

WpCore::Utils::MeshGeometry WpCore::Utils::MeshGeometry::FromModel(const WpRendering::Resources::Model& p_model, int p_meshIndex)
{
	MeshGeometry geometry;

	const auto& meshes = p_model.GetMeshes();

	for (std::size_t i = 0; i < meshes.size(); ++i)
	{
		if (p_meshIndex >= 0 && static_cast<std::size_t>(p_meshIndex) != i)
			continue;

		if (const auto* mesh = meshes[i])
			geometry.Append(*mesh);
	}

	return geometry;
}
