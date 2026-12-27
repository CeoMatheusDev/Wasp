/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <span>

#include <WpRendering/Graphics/Texture.h>
#include <WpTools/Utils/OptRef.h>
#include <WpTools/Eventing/Event.h>

namespace WpRendering::Utils::ResourceTracking
{
	/**
	* Structure describing a texture registry entry.
	*/
	struct TextureRegistryEntryDesc
	{
		const uint32_t id;
		const Graphics::Texture* texture;
	};

	extern WpTools::Eventing::Event<const TextureRegistryEntryDesc&> TextureAddedEvent;
	extern WpTools::Eventing::Event<const TextureRegistryEntryDesc&> TextureRemovedEvent;

	/**
	* Start tracking resource events
	* @note Kept for API compatibility: tracking is now driven directly by
	* WpRendering::Graphics::Texture (Vulkan), this call is a no-op anchor.
	*/
	void TrackResources();

	/**
	* Notifies the tracker that a texture was created (called by Graphics::Texture)
	*/
	void NotifyTextureCreated(const Graphics::Texture& p_texture);

	/**
	* Notifies the tracker that a texture was destroyed (called by Graphics::Texture)
	*/
	void NotifyTextureDestroyed(const Graphics::Texture& p_texture);

	/**
	* Returns the texture associated with the given id
	* @param p_id
	*/
	WpTools::Utils::OptRef<const Graphics::Texture> GetTexture(uint32_t p_id);

	/**
	* Returns all the texture ids
	*/
	std::span<const uint32_t> GetTextureIDs();
}
