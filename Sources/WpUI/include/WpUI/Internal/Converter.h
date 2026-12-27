/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <imgui.h>

#include <cstdint>

#include <WpMaths/FVector2.h>
#include <WpMaths/FVector4.h>

#include <WpUI/Types/Color.h>

namespace WpRendering::Graphics
{
	class Texture;
}

namespace WpUI::Internal
{
	/**
	* Handles imgui conversion to/from overload types
	*/
	class Converter
	{
	public:
		/**
		* Disabled constructor
		*/
		Converter() = delete;

		/**
		* Convert the given Color to ImVec4
		* @param p_value
		*/
		static ImVec4 ToImVec4(const Types::Color& p_value);

		/**
		* Convert the given ImVec4 to Color
		* @param p_value
		*/
		static Types::Color ToColor(const ImVec4& p_value);

		/**
		* Convert the given FVector2 to ImVec2
		* @param p_value
		*/
		static ImVec2 ToImVec2(const WpMaths::FVector2& p_value);

		/**
		* Convert the given ImVec2 to FVector2
		* @param p_value
		*/
		static WpMaths::FVector2 ToFVector2(const ImVec2& p_value);

		/**
		* Returns the ImGui texture identifier for a rendering texture.
		* Registers a real Vulkan descriptor set with the ImGui Vulkan
		* backend (ImGui_ImplVulkan_AddTexture) and caches it; recreated
		* textures (new image view) transparently replace the stale entry.
		* @param p_texture
		*/
		static ImTextureID ToImTextureID(WpRendering::Graphics::Texture* p_texture);

		/**
		* Returns the ImGui texture identifier for the texture matching
		* the given rendering texture ID (0 if unknown / not allocated)
		* @param p_textureID
		*/
		static ImTextureID ToImTextureID(uint32_t p_textureID);

		/**
		* Releases a single registered ImGui texture descriptor
		* @param p_texture
		*/
		static void ReleaseImTextureID(WpRendering::Graphics::Texture* p_texture);

		/**
		* Releases every registered ImGui texture descriptor.
		* Must be called before ImGui_ImplVulkan_Shutdown.
		*/
		static void ReleaseAllImTextureIDs();
	};
}