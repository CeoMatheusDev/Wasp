/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <filesystem>

#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/Helpers/GUIHelpers.h>
#include <WpDebug/Assertion.h>
#include <WpEditor/Core/EditorResources.h>
#include <WpRendering/Types/ETextureFilteringMode.h>
#include <WpTools/Utils/PathParser.h>

namespace
{
	template<WpRendering::Types::ETextureFilteringMode FilteringMode>
	auto CreateTexture(const std::filesystem::path& p_path)
	{
		return WpRendering::Resources::Loaders::TextureLoader::Create(
			p_path.string(),
			FilteringMode,
			FilteringMode,
			WpRendering::Types::ETextureWrapMode::REPEAT,
			WpRendering::Types::ETextureWrapMode::REPEAT,
			false
		);
	}

	auto CreateModel(const std::filesystem::path& p_path)
	{
		const auto modelParserFlags =
			WpRendering::Resources::Parsers::EModelParserFlags::TRIANGULATE |
			WpRendering::Resources::Parsers::EModelParserFlags::GEN_SMOOTH_NORMALS |
			WpRendering::Resources::Parsers::EModelParserFlags::OPTIMIZE_MESHES |
			WpRendering::Resources::Parsers::EModelParserFlags::FIND_INSTANCES |
			WpRendering::Resources::Parsers::EModelParserFlags::CALC_TANGENT_SPACE |
			WpRendering::Resources::Parsers::EModelParserFlags::JOIN_IDENTICAL_VERTICES |
			WpRendering::Resources::Parsers::EModelParserFlags::DEBONE |
			WpRendering::Resources::Parsers::EModelParserFlags::FIND_INVALID_DATA |
			WpRendering::Resources::Parsers::EModelParserFlags::IMPROVE_CACHE_LOCALITY |
			WpRendering::Resources::Parsers::EModelParserFlags::GEN_UV_COORDS |
			WpRendering::Resources::Parsers::EModelParserFlags::PRE_TRANSFORM_VERTICES |
			WpRendering::Resources::Parsers::EModelParserFlags::GLOBAL_SCALE;

		return WpRendering::Resources::Loaders::ModelLoader::Create(
			p_path.string(),
			modelParserFlags
		);
	}

	auto CreateShader(const std::filesystem::path& p_path, const std::filesystem::path& p_editorAssetsPath)
	{
		const auto engineAssetsPath = p_editorAssetsPath.parent_path() / "Engine";

		return WpRendering::Resources::Loaders::ShaderLoader::Create(
			p_path.string(),
			[p_editorAssetsPath, engineAssetsPath](const std::string& p_includePath)
			{
				const auto normalizedPath = WpTools::Utils::PathParser::MakeNonWindowsStyle(p_includePath);
				const auto includePath = std::filesystem::path{ normalizedPath };

				if (includePath.is_absolute())
				{
					return includePath.lexically_normal().string();
				}

				if (!normalizedPath.empty() && normalizedPath.front() == ':')
				{
					return (engineAssetsPath / normalizedPath.substr(1)).lexically_normal().string();
				}

				return (p_editorAssetsPath / includePath).lexically_normal().string();
			}
		);
	}

	template<typename T>
	auto ValidateResources(const std::unordered_map<std::string, T>& p_resources)
	{
		for (const auto& [id, resource] : p_resources)
		{
			WPASSERT(resource != nullptr, "Failed to load resource with ID: " + id);
		}
	}

	template<typename T>
	T TryGetResource(std::unordered_map<std::string, T>& p_resources, const std::string& p_id)
	{
		return
			p_resources.find(p_id) != p_resources.end() ?
			p_resources.at(p_id) :
			nullptr;
	}
}

WpEditor::Core::EditorResources::EditorResources(const std::string& p_editorAssetsPath)
{
	using namespace WpRendering::Resources::Loaders;
	using enum WpRendering::Types::ETextureFilteringMode;

	const auto editorAssetsPath = std::filesystem::path{ p_editorAssetsPath };
	const auto texturesFolder = editorAssetsPath / "Textures";
	const auto modelsFolder = editorAssetsPath / "Models";
	const auto shadersFolder = editorAssetsPath / "Shaders";

	m_textures = {
		{"Play", CreateTexture<LINEAR>(texturesFolder / "Play.png")},
		{"Pause", CreateTexture<LINEAR>(texturesFolder / "Pause.png")},
		{"Stop", CreateTexture<LINEAR>(texturesFolder / "Stop.png")},
		{"Next", CreateTexture<LINEAR>(texturesFolder / "Next.png")},
		{"Refresh", CreateTexture<LINEAR>(texturesFolder / "Refresh.png")},
		{"Move", CreateTexture<LINEAR>(texturesFolder / "Move.png")},
		{"Rotate", CreateTexture<LINEAR>(texturesFolder / "Rotate.png")},
		{"Scale", CreateTexture<LINEAR>(texturesFolder / "Scale.png")},
		{"File", CreateTexture<LINEAR>(texturesFolder / "File.png")},
		{"Folder", CreateTexture<LINEAR>(texturesFolder / "Folder.png")},
		{"Texture", CreateTexture<LINEAR>(texturesFolder / "Texture.png")},
		{"Model", CreateTexture<LINEAR>(texturesFolder / "Model.png")},
		{"Shader", CreateTexture<LINEAR>(texturesFolder / "Shader.png")},
		{"Shader_Part", CreateTexture<LINEAR>(texturesFolder / "Shader_Part.png")},
		{"Component", CreateTexture<LINEAR>(texturesFolder / "Component.png")},
		{"Material", CreateTexture<LINEAR>(texturesFolder / "Material.png")},
		{"Scene", CreateTexture<LINEAR>(texturesFolder / "Scene.png")},
		{"Prefab", CreateTexture<LINEAR>(texturesFolder / "Prefab.png")},
		{"Sound", CreateTexture<LINEAR>(texturesFolder / "Sound.png")},
		{"Script", CreateTexture<LINEAR>(texturesFolder / "Script.png")},
		{"Add_Script", CreateTexture<LINEAR>(texturesFolder / "Add_Script.png")},
		{"Font", CreateTexture<LINEAR>(texturesFolder / "Font.png")},
		{"Point_Light", CreateTexture<NEAREST>(texturesFolder / "Point_Light.png")},
		{"Spot_Light", CreateTexture<NEAREST>(texturesFolder / "Spot_Light.png")},
		{"Directional_Light", CreateTexture<NEAREST>(texturesFolder / "Directional_Light.png")},
		{"Ambient_Box_Light", CreateTexture<NEAREST>(texturesFolder / "Ambient_Box_Light.png")},
		{"Ambient_Sphere_Light", CreateTexture<NEAREST>(texturesFolder / "Ambient_Sphere_Light.png")},
		{"Empty_Texture", CreateTexture<LINEAR>(texturesFolder / "Empty_Texture.png")},
		{"Actor", CreateTexture<LINEAR>(texturesFolder / "Actor.png")},
		{"Search", CreateTexture<LINEAR>(texturesFolder / "Search.png")},
		{"Edit", CreateTexture<LINEAR>(texturesFolder / "Edit.png")}
	};

	m_models = {
		{"Cube", CreateModel(modelsFolder / "Cube.fbx")},
		{"Cylinder", CreateModel(modelsFolder / "Cylinder.fbx")},
		{"Plane", CreateModel(modelsFolder / "Plane.fbx")},
		{"Vertical_Plane", CreateModel(modelsFolder / "Vertical_Plane.fbx")},
		{"Roll", CreateModel(modelsFolder / "Roll.fbx")},
		{"Sphere", CreateModel(modelsFolder / "Sphere.fbx")},
		{"Arrow_Translate", CreateModel(modelsFolder / "Arrow_Translate.fbx")},
		{"Arrow_Rotate", CreateModel(modelsFolder / "Arrow_Rotate.fbx")},
		{"Arrow_Scale", CreateModel(modelsFolder / "Arrow_Scale.fbx")},
		{"Arrow_Picking", CreateModel(modelsFolder / "Arrow_Picking.fbx")},
		{"Camera", CreateModel(modelsFolder / "Camera.fbx")}
	};

	m_shaders = {
		{"Grid", CreateShader(shadersFolder / "Grid.wpfx", editorAssetsPath)},
		{"Gizmo", CreateShader(shadersFolder / "Gizmo.wpfx", editorAssetsPath)},
		{"Billboard", CreateShader(shadersFolder / "Billboard.wpfx", editorAssetsPath)},
		{"PickingFallback", CreateShader(shadersFolder / "PickingFallback.wpfx", editorAssetsPath)},
		{"OutlineFallback", CreateShader(shadersFolder / "OutlineFallback.wpfx", editorAssetsPath)}
	};

	// Ensure that all resources have been loaded successfully
	ValidateResources(m_textures);
	ValidateResources(m_models);
	ValidateResources(m_shaders);

	// Register the empty texture for the GUIDrawer to use it when a texture is missing
	WpCore::Helpers::GUIHelpers::ProvideEmptyTexture(*m_textures["Empty_Texture"]);
}

WpEditor::Core::EditorResources::~EditorResources()
{
	for (auto& [_, texture] : m_textures)
	{
		WpRendering::Resources::Loaders::TextureLoader::Destroy(texture);
	}

	for (auto& [_, mesh] : m_models)
	{
		WpRendering::Resources::Loaders::ModelLoader::Destroy(mesh);
	}

	for (auto& [_, shader] : m_shaders)
	{
		WpRendering::Resources::Loaders::ShaderLoader::Destroy(shader);
	}
}

WpRendering::Resources::Texture* WpEditor::Core::EditorResources::GetFileIcon(const std::string& p_filename)
{
	using namespace WpTools::Utils;

	const PathParser::EFileType fileType = PathParser::GetFileType(p_filename);

	return GetTexture(
		fileType == PathParser::EFileType::UNKNOWN ?
		"File" : // If the file type is unknown, we return the "File" icon
		PathParser::FileTypeToString(fileType) // Otherwise we return the icon corresponding to the file type
	);
}

WpRendering::Resources::Texture* WpEditor::Core::EditorResources::GetTexture(const std::string& p_id)
{
	return TryGetResource(m_textures, p_id);
}

WpRendering::Resources::Model* WpEditor::Core::EditorResources::GetModel(const std::string& p_id)
{
	return TryGetResource(m_models, p_id);
}

WpRendering::Resources::Shader* WpEditor::Core::EditorResources::GetShader(const std::string& p_id)
{
	return TryGetResource(m_shaders, p_id);
}
