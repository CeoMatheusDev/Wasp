/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Resources/Loaders/TextureLoader.h>

#include "WpCore/ResourceManagement/AResourceManager.h"

namespace WpCore::ResourceManagement
{
	/**
	* ResourceManager of textures
	*/
	class TextureManager : public AResourceManager<WpRendering::Resources::Texture>
	{
	public:
		/**
		* Create the resource identified by the given path
		* @param p_path
		*/
		virtual WpRendering::Resources::Texture* CreateResource(const std::filesystem::path & p_path) wperride;

		/**
		* Destroy the given resource
		* @param p_resource
		*/
		virtual void DestroyResource(WpRendering::Resources::Texture* p_resource) wperride;

		/**
		* Reload the given resource
		* @param p_resource
		* @param p_path
		*/
		virtual void ReloadResource(WpRendering::Resources::Texture* p_resource, const std::filesystem::path& p_path) wperride;
	};
}