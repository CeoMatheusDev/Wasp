/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpUI/Internal/Converter.h"

#include <unordered_map>

#include <WpRendering/Context/Driver.h>
#include <WpRendering/Graphics/Texture.h>

#include <imgui_impl_vulkan.h>

namespace
{
	struct ImGuiTextureEntry
	{
		VkImage image = VK_NULL_HANDLE;
		VkImageView imageView = VK_NULL_HANDLE;
		VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
	};

	std::unordered_map<WpRendering::Graphics::Texture*, ImGuiTextureEntry> g_imguiTextures;
}

ImVec4 WpUI::Internal::Converter::ToImVec4(const Types::Color & p_value)
{
	return ImVec4(p_value.r, p_value.g, p_value.b, p_value.a);
}

WpUI::Types::Color WpUI::Internal::Converter::ToColor(const ImVec4 & p_value)
{
	return Types::Color(p_value.x, p_value.y, p_value.z, p_value.w);
}

ImVec2 WpUI::Internal::Converter::ToImVec2(const WpMaths::FVector2 & p_value)
{
	return ImVec2(p_value.x, p_value.y);
}

WpMaths::FVector2 WpUI::Internal::Converter::ToFVector2(const ImVec2 & p_value)
{
	return WpMaths::FVector2(p_value.x, p_value.y);
}

ImTextureID WpUI::Internal::Converter::ToImTextureID(WpRendering::Graphics::Texture* p_texture)
{
	if (!p_texture)
		return ImTextureID(0);

	const VkImage image = p_texture->GetVkImage();
	const VkImageView imageView = p_texture->GetVkImageView();
	const VkSampler sampler = p_texture->GetVkSampler();
	if (image == VK_NULL_HANDLE || imageView == VK_NULL_HANDLE || sampler == VK_NULL_HANDLE)
		return ImTextureID(0);

	auto it = g_imguiTextures.find(p_texture);
	if (it != g_imguiTextures.end())
	{
		if (it->second.image == image && it->second.imageView == imageView)
			return reinterpret_cast<ImTextureID>(it->second.descriptorSet);

		/* The texture was recreated (e.g. framebuffer resize): retire the stale descriptor */
		ImGui_ImplVulkan_RemoveTexture(it->second.descriptorSet);
		g_imguiTextures.erase(it);
	}

	VkDescriptorSet descriptorSet = ImGui_ImplVulkan_AddTexture(sampler, imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	g_imguiTextures[p_texture] = { image, imageView, descriptorSet };
	return reinterpret_cast<ImTextureID>(descriptorSet);
}

ImTextureID WpUI::Internal::Converter::ToImTextureID(uint32_t p_textureID)
{
	auto* driver = WpRendering::Context::Driver::GetInstance();
	if (!driver)
		return ImTextureID(0);

	return ToImTextureID(driver->GetTextureByID(p_textureID));
}

void WpUI::Internal::Converter::ReleaseImTextureID(WpRendering::Graphics::Texture* p_texture)
{
	auto it = g_imguiTextures.find(p_texture);
	if (it == g_imguiTextures.end())
		return;

	if (it->second.descriptorSet != VK_NULL_HANDLE)
		ImGui_ImplVulkan_RemoveTexture(it->second.descriptorSet);

	g_imguiTextures.erase(it);
}

void WpUI::Internal::Converter::ReleaseAllImTextureIDs()
{
	for (auto& [texture, entry] : g_imguiTextures)
	{
		(void)texture;
		if (entry.descriptorSet != VK_NULL_HANDLE)
			ImGui_ImplVulkan_RemoveTexture(entry.descriptorSet);
	}
	g_imguiTextures.clear();
}
