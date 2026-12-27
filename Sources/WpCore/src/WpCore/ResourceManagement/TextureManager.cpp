/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <filesystem>
#include <format>
#include <optional>

#include <WpDebug/Assertion.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/ResourceManagement/TextureManager.h>
#include <WpRendering/Resources/Parsers/EmbeddedAssetPath.h>
#include <WpRendering/Settings/DriverSettings.h>

#include <WpTools/Filesystem/IniFile.h>

namespace
{
	struct TextureMetadata
	{
		WpRendering::Types::ETextureFilteringMode minFilter = WpRendering::Types::ETextureFilteringMode::LINEAR_MIPMAP_LINEAR;
		WpRendering::Types::ETextureFilteringMode magFilter = WpRendering::Types::ETextureFilteringMode::LINEAR;
		WpRendering::Types::ETextureWrapMode horizontalWrap = WpRendering::Types::ETextureWrapMode::REPEAT;
		WpRendering::Types::ETextureWrapMode verticalWrap = WpRendering::Types::ETextureWrapMode::REPEAT;
		bool generateMipmap = true;
	};

	TextureMetadata LoadTextureMetadata(const std::string_view p_filePath)
	{
		const auto metaFile = WpTools::Filesystem::IniFile(std::format("{}.meta", p_filePath));
		auto metadata = TextureMetadata{};

		metadata.minFilter = static_cast<WpRendering::Types::ETextureFilteringMode>(metaFile.GetOrDefault("MIN_FILTER", static_cast<int>(metadata.minFilter)));
		metadata.magFilter = static_cast<WpRendering::Types::ETextureFilteringMode>(metaFile.GetOrDefault("MAG_FILTER", static_cast<int>(metadata.magFilter)));
		metadata.horizontalWrap = static_cast<WpRendering::Types::ETextureWrapMode>(metaFile.GetOrDefault("HORIZONTAL_WRAP", static_cast<int>(metadata.horizontalWrap)));
		metadata.verticalWrap = static_cast<WpRendering::Types::ETextureWrapMode>(metaFile.GetOrDefault("VERTICAL_WRAP", static_cast<int>(metadata.verticalWrap)));
		metadata.generateMipmap = metaFile.GetOrDefault("ENABLE_MIPMAPPING", metadata.generateMipmap);

		return metadata;
	}

	struct EmbeddedTextureContext
	{
		const WpRendering::Resources::EmbeddedTextureData& textureData;
	};

	std::optional<EmbeddedTextureContext> ResolveEmbeddedTextureContext(const std::filesystem::path& p_path)
	{
		using namespace WpRendering::Resources::Parsers;

		const auto embeddedAssetPath = ParseEmbeddedAssetPath(p_path.string());
		if (!embeddedAssetPath)
		{
			return std::nullopt;
		}

		const auto textureIndex = ParseEmbeddedTextureIndex(embeddedAssetPath->assetName);
		if (!textureIndex)
		{
			return std::nullopt;
		}

		auto* model = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ModelManager>().GetResource(embeddedAssetPath->modelPath);
		if (!model)
		{
			return std::nullopt;
		}

		const auto embeddedTexture = model->GetEmbeddedTexture(textureIndex.value());
		if (!embeddedTexture)
		{
			return std::nullopt;
		}

		return EmbeddedTextureContext{
			.textureData = embeddedTexture.value()
		};
	}

	WpRendering::Resources::Texture* CreateEmbeddedTexture(
		const std::filesystem::path& p_resourcePath,
		const EmbeddedTextureContext& p_context
	)
	{
		const auto settings = TextureMetadata{};
		const auto& textureData = p_context.textureData;
		using SourceType = WpRendering::Resources::EmbeddedTextureData::ESourceType;

		WpRendering::Resources::Texture* texture = nullptr;

		switch (textureData.sourceType)
		{
		case SourceType::EXTERNAL_FILE:
			WPASSERT(false, "External embedded textures should resolve to regular texture resources.");
			break;

		case SourceType::EMBEDDED_COMPRESSED:
			if (!textureData.compressedData.empty())
			{
				texture = WpRendering::Resources::Loaders::TextureLoader::CreateFromEncodedMemory(
					textureData.compressedData.data(),
					textureData.compressedData.size(),
					settings.minFilter,
					settings.magFilter,
					settings.horizontalWrap,
					settings.verticalWrap,
					settings.generateMipmap
				);
			}
			break;

		case SourceType::EMBEDDED_RAW_RGBA8:
			if (!textureData.rawRGBAData.empty() && textureData.width > 0 && textureData.height > 0)
			{
				texture = WpRendering::Resources::Loaders::TextureLoader::CreateFromMemory(
					textureData.rawRGBAData.data(),
					textureData.width,
					textureData.height,
					settings.minFilter,
					settings.magFilter,
					settings.horizontalWrap,
					settings.verticalWrap,
					settings.generateMipmap
				);
			}
			break;
		}

		if (texture)
		{
			const_cast<std::string&>(texture->path) = p_resourcePath.string();
		}

		return texture;
	}

	void ReloadEmbeddedTexture(
		WpRendering::Resources::Texture& p_texture,
		const EmbeddedTextureContext& p_context
	)
	{
		const auto settings = TextureMetadata{};
		const auto& textureData = p_context.textureData;
		using SourceType = WpRendering::Resources::EmbeddedTextureData::ESourceType;

		switch (textureData.sourceType)
		{
		case SourceType::EXTERNAL_FILE:
			WPASSERT(false, "External embedded textures should resolve to regular texture resources.");
			break;

		case SourceType::EMBEDDED_COMPRESSED:
			if (!textureData.compressedData.empty())
			{
				WpRendering::Resources::Loaders::TextureLoader::ReloadFromEncodedMemory(
					p_texture,
					textureData.compressedData.data(),
					textureData.compressedData.size(),
					settings.minFilter,
					settings.magFilter,
					settings.horizontalWrap,
					settings.verticalWrap,
					settings.generateMipmap
				);
			}
			break;

		case SourceType::EMBEDDED_RAW_RGBA8:
			if (!textureData.rawRGBAData.empty() && textureData.width > 0 && textureData.height > 0)
			{
				WpRendering::Resources::Loaders::TextureLoader::ReloadFromMemory(
					p_texture,
					textureData.rawRGBAData.data(),
					textureData.width,
					textureData.height,
					settings.minFilter,
					settings.magFilter,
					settings.horizontalWrap,
					settings.verticalWrap,
					settings.generateMipmap
				);
			}
			break;
		}
	}
}

WpRendering::Resources::Texture* WpCore::ResourceManagement::TextureManager::CreateResource(const std::filesystem::path & p_path)
{
	if (const auto embeddedTextureContext = ResolveEmbeddedTextureContext(p_path))
	{
		return CreateEmbeddedTexture(p_path, embeddedTextureContext.value());
	}

	std::string realPath = GetRealPath(p_path).string();

	const auto metadata = LoadTextureMetadata(realPath);

	WpRendering::Resources::Texture* texture = WpRendering::Resources::Loaders::TextureLoader::Create(
		realPath,
		metadata.minFilter,
		metadata.magFilter,
		metadata.horizontalWrap,
		metadata.verticalWrap,
		metadata.generateMipmap
	);

	if (texture)
	{
		const_cast<std::string&>(texture->path) = p_path.string(); // Force the resource path to fit the given path
	}

	return texture;
}

void WpCore::ResourceManagement::TextureManager::DestroyResource(WpRendering::Resources::Texture* p_resource)
{
	WpRendering::Resources::Loaders::TextureLoader::Destroy(p_resource);
}

void WpCore::ResourceManagement::TextureManager::ReloadResource(WpRendering::Resources::Texture* p_resource, const std::filesystem::path& p_path)
{
	if (const auto embeddedTextureContext = ResolveEmbeddedTextureContext(p_path))
	{
		ReloadEmbeddedTexture(*p_resource, embeddedTextureContext.value());
		return;
	}

	std::string realPath = GetRealPath(p_path).string();

	const auto metadata = LoadTextureMetadata(realPath);

	WpRendering::Resources::Loaders::TextureLoader::Reload(
		*p_resource,
		realPath,
		metadata.minFilter,
		metadata.magFilter,
		metadata.horizontalWrap,
		metadata.verticalWrap,
		metadata.generateMipmap
	);
}
