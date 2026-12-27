/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <array>
#include <cctype>
#include <unordered_map>

#include <WpCore/AssetSystem/AssetType.h>

namespace
{
	struct ExtensionDescriptor
	{
		std::string_view extension;
		WpCore::AssetSystem::EAssetType type;
		bool textual;
	};

	/*
	* Single source of truth for the asset extensions supported by the engine.
	* Adding a new asset type only requires a new entry here.
	*/
	constexpr std::array<ExtensionDescriptor, 25> kExtensions = { {
		{ ".wpscene",  WpCore::AssetSystem::EAssetType::SCENE,       true  },
		{ ".wpprefab", WpCore::AssetSystem::EAssetType::PREFAB,      true  },
		{ ".wpmat",    WpCore::AssetSystem::EAssetType::MATERIAL,    true  },
		{ ".wpfx",     WpCore::AssetSystem::EAssetType::SHADER,      true  },
		{ ".ovanim",   WpCore::AssetSystem::EAssetType::ANIMATION,   true  },
		{ ".lua",      WpCore::AssetSystem::EAssetType::SCRIPT,      true  },
		{ ".glsl",     WpCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".vert",     WpCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".frag",     WpCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".geom",     WpCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".comp",     WpCore::AssetSystem::EAssetType::SHADER_PART, true  },
		{ ".fbx",      WpCore::AssetSystem::EAssetType::MODEL,       false },
		{ ".obj",      WpCore::AssetSystem::EAssetType::MODEL,       false },
		{ ".gltf",     WpCore::AssetSystem::EAssetType::MODEL,       false },
		{ ".glb",      WpCore::AssetSystem::EAssetType::MODEL,       false },
		{ ".png",      WpCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".jpg",      WpCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".jpeg",     WpCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".bmp",      WpCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".tga",      WpCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".hdr",      WpCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".exr",      WpCore::AssetSystem::EAssetType::TEXTURE,     false },
		{ ".wav",      WpCore::AssetSystem::EAssetType::SOUND,       false },
		{ ".mp3",      WpCore::AssetSystem::EAssetType::SOUND,       false },
		{ ".ogg",      WpCore::AssetSystem::EAssetType::SOUND,       false }
	} };

	constexpr std::array<std::string_view, 12> kTypeNames = {
		"Unknown", "Scene", "Prefab", "Material", "Model", "Texture",
		"Shader", "ShaderPart", "Sound", "Script", "Font", "Animation"
	};

	std::string NormalizeExtension(std::string_view p_extension)
	{
		std::string extension(p_extension);

		std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char p_character)
		{
			return static_cast<char>(std::tolower(p_character));
		});

		if (!extension.empty() && extension.front() != '.')
		{
			extension.insert(extension.begin(), '.');
		}

		return extension;
	}

	const ExtensionDescriptor* FindDescriptor(std::string_view p_extension)
	{
		const std::string extension = NormalizeExtension(p_extension);

		auto found = std::find_if(kExtensions.begin(), kExtensions.end(), [&extension](const ExtensionDescriptor& p_descriptor)
		{
			return p_descriptor.extension == extension;
		});

		return found != kExtensions.end() ? &(*found) : nullptr;
	}
}

WpCore::AssetSystem::EAssetType WpCore::AssetSystem::GetAssetTypeFromExtension(std::string_view p_extension)
{
	if (const auto* descriptor = FindDescriptor(p_extension))
	{
		return descriptor->type;
	}

	return EAssetType::UNKNOWN;
}

std::string_view WpCore::AssetSystem::GetAssetTypeName(EAssetType p_type)
{
	const auto index = static_cast<size_t>(p_type);

	return index < kTypeNames.size() ? kTypeNames[index] : std::string_view{ "Unknown" };
}

WpCore::AssetSystem::EAssetType WpCore::AssetSystem::GetAssetTypeFromName(std::string_view p_name)
{
	for (size_t index = 0; index < kTypeNames.size(); ++index)
	{
		if (kTypeNames[index] == p_name)
		{
			return static_cast<EAssetType>(index);
		}
	}

	return EAssetType::UNKNOWN;
}

bool WpCore::AssetSystem::IsKnownAssetExtension(std::string_view p_extension)
{
	return FindDescriptor(p_extension) != nullptr;
}

bool WpCore::AssetSystem::IsTextAssetType(EAssetType p_type)
{
	const auto found = std::find_if(kExtensions.begin(), kExtensions.end(), [p_type](const ExtensionDescriptor& p_descriptor)
	{
		return p_descriptor.type == p_type && p_descriptor.textual;
	});

	return found != kExtensions.end();
}

bool WpCore::AssetSystem::CanBeReferenced(EAssetType p_type)
{
	return p_type != EAssetType::UNKNOWN;
}
