/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <cstdint>
#include <string>
#include <memory>

#include <WpRendering/Graphics/Texture.h>
#include <WpRendering/Types/ETextureFilteringMode.h>

namespace WpRendering::Resources
{
	namespace Loaders { class TextureLoader; }

	/**
	* Texture saved on the disk
	*/
	class Texture
	{
		friend class Loaders::TextureLoader;

	public:
		/**
		* Returns the associated Graphics::Texture instance
		*/
		Graphics::Texture& GetTexture();

	private:
		Texture(const std::string p_path, std::unique_ptr<Graphics::Texture>&& p_texture);
		~Texture() = default;
		void SetTexture(std::unique_ptr<Graphics::Texture>&& p_texture);

	public:
		const std::string path;

	private:
		std::unique_ptr<Graphics::Texture> m_texture;
	};
}
