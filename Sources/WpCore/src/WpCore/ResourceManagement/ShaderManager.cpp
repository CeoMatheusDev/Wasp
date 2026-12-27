/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpCore/ResourceManagement/ShaderManager.h"

WpRendering::Resources::Shader* WpCore::ResourceManagement::ShaderManager::CreateResource(const std::filesystem::path & p_path)
{
	std::string realPath = GetRealPath(p_path).string();
	auto pathParserCallback = [this](const std::string& s) { return GetRealPath(std::filesystem::path{s}).string(); };
	WpRendering::Resources::Shader* shader = WpRendering::Resources::Loaders::ShaderLoader::Create(realPath, pathParserCallback);
	if (shader)
	{
		const_cast<std::string&>(shader->path) = p_path.string(); // Force the resource path to fit the given path
	}

	return shader;
}

void WpCore::ResourceManagement::ShaderManager::DestroyResource(WpRendering::Resources::Shader* p_resource)
{
	WpRendering::Resources::Loaders::ShaderLoader::Destroy(p_resource);
}

void WpCore::ResourceManagement::ShaderManager::ReloadResource(WpRendering::Resources::Shader* p_resource, const std::filesystem::path& p_path)
{
	auto pathParserCallback = [this](const std::string& s) { return GetRealPath(std::filesystem::path{s}).string(); };
	WpRendering::Resources::Loaders::ShaderLoader::Recompile(*p_resource, p_path.string(), pathParserCallback);
}
