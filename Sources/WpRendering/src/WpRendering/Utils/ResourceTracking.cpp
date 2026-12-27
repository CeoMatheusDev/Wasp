/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <ranges>
#include <unordered_map>
#include <vector>

#include <WpDebug/Assertion.h>

#include <WpRendering/Utils/ResourceTracking.h>

namespace WpRendering::Utils::ResourceTracking
{
	WpTools::Eventing::Event<const TextureRegistryEntryDesc&> TextureAddedEvent;
	WpTools::Eventing::Event<const TextureRegistryEntryDesc&> TextureRemovedEvent;
}

namespace
{
	std::unordered_map<uint32_t, const WpRendering::Graphics::Texture*> m_textures;
	std::vector<uint32_t> m_quickAccessTextureIDs;
}

namespace WpRendering::Utils::ResourceTracking
{
	void TrackResources()
	{
		// Texture tracking is driven by Graphics::Texture itself (Vulkan backend
		// has no global debug event handler like baregl did).
	}

	void NotifyTextureCreated(const Graphics::Texture& p_texture)
	{
		const auto id = p_texture.GetID();
		if (id != 0 && !m_textures.contains(id))
		{
			m_quickAccessTextureIDs.push_back(id);
			m_textures[id] = &p_texture;
			TextureAddedEvent.Invoke({ id, &p_texture });
		}
	}

	void NotifyTextureDestroyed(const Graphics::Texture& p_texture)
	{
		const auto id = p_texture.GetID();
		if (id != 0 && m_textures.contains(id))
		{
			m_quickAccessTextureIDs.erase(std::ranges::find(m_quickAccessTextureIDs, id));
			m_textures.erase(id);
			TextureRemovedEvent.Invoke({ id, &p_texture });
		}
	}

	WpTools::Utils::OptRef<const Graphics::Texture> GetTexture(uint32_t p_id)
	{
		if (m_textures.contains(p_id))
		{
			return WpTools::Utils::OptRef<const Graphics::Texture>(*m_textures.at(p_id));
		}

		return std::nullopt;
	}

	std::span<const uint32_t> GetTextureIDs()
	{
		return m_quickAccessTextureIDs;
	}
}
