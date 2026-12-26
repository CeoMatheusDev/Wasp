/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Resources/Loaders/ShaderLoader.h>

#include "WpCore/ResourceManagement/AResourceManager.h"

namespace WpCore::ResourceManagement
{
	/**
	* ResourceManager of shaders
	*/
	class ShaderManager : public AResourceManager<WpRendering::Resources::Shader>
	{
	public:
		/**
		* Create the resource identified by the given path
		* @param p_path
		*/
		virtual WpRendering::Resources::Shader* CreateResource(const std::filesystem::path & p_path) wperride;

		/**
		* Destroy the given resource
		* @param p_resource
		*/
		virtual void DestroyResource(WpRendering::Resources::Shader* p_resource) wperride;

		/**
		* Reload the given resource
		* @param p_resource
		* @param p_path
		*/
		virtual void ReloadResource(WpRendering::Resources::Shader* p_resource, const std::filesystem::path& p_path) wperride;
	};
}