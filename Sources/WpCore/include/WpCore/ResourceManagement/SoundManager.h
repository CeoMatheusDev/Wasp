/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <WpAudio/Resources/Loaders/SoundLoader.h>

#include "WpCore/ResourceManagement/AResourceManager.h"

namespace WpCore::ResourceManagement
{
	/**
	* ResourceManager of sounds
	*/
	class SoundManager : public AResourceManager<WpAudio::Resources::Sound>
	{
	public:
		/**
		* Create the resource identified by the given path
		* @param p_path
		*/
		virtual WpAudio::Resources::Sound* CreateResource(const std::filesystem::path& p_path) wperride;

		/**
		* Destroy the given resource
		* @param p_resource
		*/
		virtual void DestroyResource(WpAudio::Resources::Sound* p_resource) wperride;

		/**
		* Reload the given resource
		* @param p_resource
		* @param p_path
		*/
		virtual void ReloadResource(WpAudio::Resources::Sound* p_resource, const std::filesystem::path& p_path) wperride;
	};
}