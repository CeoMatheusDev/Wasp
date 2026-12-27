/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpCore/ResourceManagement/SoundManager.h"

WpAudio::Resources::Sound* WpCore::ResourceManagement::SoundManager::CreateResource(const std::filesystem::path& p_path)
{
	std::string realPath = GetRealPath(p_path).string();
	WpAudio::Resources::Sound* sound = WpAudio::Resources::Loaders::SoundLoader::Create(realPath);
	if (sound)
	{
		const_cast<std::string&>(sound->path) = p_path.string(); // Force the resource path to fit the given path
	}

	return sound;
}

void WpCore::ResourceManagement::SoundManager::DestroyResource(WpAudio::Resources::Sound* p_resource)
{
	WpAudio::Resources::Loaders::SoundLoader::Destroy(p_resource);
}

void WpCore::ResourceManagement::SoundManager::ReloadResource(WpAudio::Resources::Sound* p_resource, const std::filesystem::path& p_path)
{
}
