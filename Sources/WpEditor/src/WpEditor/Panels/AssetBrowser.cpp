/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <format>
#include <fstream>
#include <iostream>
#include <regex>
#include <utility>
#include <vector>
#include <tinyxml2.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/Helpers/GUIHelpers.h>
#include <WpCore/ResourceManagement/MaterialManager.h>
#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/ResourceManagement/ShaderManager.h>
#include <WpCore/ResourceManagement/TextureManager.h>

#include <WpDebug/Logger.h>

#include <WpEditor/Core/EditorActions.h>
#include <WpEditor/Core/EditorResources.h>
#include <WpEditor/Panels/AssetBrowser.h>
#include <WpEditor/Panels/AssetProperties.h>
#include <WpEditor/Panels/Inspector.h>
#include <WpEditor/Panels/MaterialEditor.h>
#include <WpEditor/Settings/EditorSettings.h>

#include <WpRendering/Resources/Parsers/EmbeddedAssetPath.h>

#include <WpTools/Utils/PathParser.h>
#include <WpTools/Utils/String.h>
#include <WpTools/Utils/SystemCalls.h>

#include <WpUI/Plugins/ContextualMenu.h>
#include <WpUI/Plugins/DDSource.h>
#include <WpUI/Plugins/DDTarget.h>
#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Texts/TextClickable.h>
#include <WpUI/Widgets/Texts/TextColored.h>
#include <WpUI/Widgets/Visual/Image.h>
#include <WpUI/Widgets/Visual/Separator.h>

#include <WpWindowing/Dialogs/MessageBox.h>
#include <WpWindowing/Dialogs/OpenFileDialog.h>
#include <WpWindowing/Dialogs/SaveFileDialog.h>

using namespace WpUI::Panels;
using namespace WpUI::Widgets;

namespace
{
	constexpr std::string_view kAllowedFilenameChars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-_=+ 0123456789()[]";

	std::filesystem::path GetAssociatedMetaFile(const std::filesystem::path& p_assetPath)
	{
		return p_assetPath.string() + ".meta";
	}

	void RenameAsset(const std::filesystem::path& p_prev, const std::filesystem::path& p_new)
	{
		std::filesystem::rename(p_prev, p_new);

		if (const auto previousMetaPath = GetAssociatedMetaFile(p_prev); std::filesystem::exists(previousMetaPath))
		{
			if (const auto newMetaPath = GetAssociatedMetaFile(p_new); !std::filesystem::exists(newMetaPath))
			{
				std::filesystem::rename(previousMetaPath, newMetaPath);
			}
			else
			{
				WPLOG_ERROR(std::format("{} is already existing, .meta creation failed", newMetaPath.string()));
			}
		}
	}

	void RemoveAsset(const std::string& p_toDelete)
	{
		std::filesystem::remove(p_toDelete);

		if (const auto metaPath = GetAssociatedMetaFile(p_toDelete); std::filesystem::exists(metaPath))
		{
			std::filesystem::remove(metaPath);
		}
	}

	std::filesystem::path FindAvailableFilePath(const std::filesystem::path& p_path)
	{
		if (!std::filesystem::exists(p_path))
		{
			return p_path;
		}

		// Split the path into directory, filename, and extension
		const std::filesystem::path dir = p_path.parent_path();
		const std::string filename = p_path.stem().string();
		const std::string extension = p_path.extension().string();

		std::optional<std::string> baseName;
		std::optional<uint32_t> increment;

		const std::regex pattern(R"((.*?)(?:-(\d+))?)");
		std::smatch matches;

		if (std::regex_match(filename, matches, pattern))
		{
			baseName = matches[1].str();

			if (matches[2].matched)
			{
				increment = std::atoi(matches[2].str().c_str());
			}
		}

		constexpr uint32_t kMaxAttempts = 256;

		for (uint32_t i = increment.value_or(1); i < kMaxAttempts; ++i)
		{
			const auto newPath = dir / std::format("{}-{}{}", baseName.value_or("new_file"), i, extension);

			if (!std::filesystem::exists(newPath))
			{
				return newPath;
			}
		}

		WPASSERT(false, "Failed to generate a unique file name.");
		return p_path;
	}

	bool IsPathSameOrDescendant(const std::filesystem::path& p_path, const std::filesystem::path& p_ancestor)
	{
		const std::filesystem::path relativePath = p_path.lexically_normal().lexically_relative(p_ancestor.lexically_normal());
		return !relativePath.empty() && *relativePath.begin() != "..";
	}

	bool ValidateFolderPath(const std::filesystem::path& p_path, const std::string& p_actionName)
	{
		if (std::filesystem::exists(p_path) && std::filesystem::is_directory(p_path))
			return true;

		WPLOG_ERROR(std::format("Cannot perform '{}' because the target folder was deleted externally", p_actionName));
		return false;
	}

	class TexturePreview : public WpUI::Plugins::IPlugin
	{
	private:
		constexpr static float kTexturePreviewSize = 80.0f;

	public:
		TexturePreview() : image(0, { kTexturePreviewSize, kTexturePreviewSize }) { }

		void SetPath(const std::string& p_path)
		{
			texture = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::TextureManager>()[p_path];
		}

		virtual void Execute(WpUI::Plugins::EPluginExecutionContext p_context) override
		{
			if (ImGui::IsItemHovered())
			{
				if (texture)
				{
					image.textureID.id = texture->GetTexture().GetID();
				}

				ImGui::BeginTooltip();
				image.Draw();
				ImGui::EndTooltip();
			}
		}

		WpRendering::Resources::Texture* texture = nullptr;
		WpUI::Widgets::Visual::Image image;
	};

	class BrowserItemContextualMenu : public WpUI::Plugins::ContextualMenu
	{
	public:
		BrowserItemContextualMenu(const std::string p_filePath, bool p_protected = false) : m_protected(p_protected), filePath(p_filePath) {}

		virtual void CreateList()
		{
			if (!m_protected)
			{
				auto& deleteAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Delete");
				deleteAction.ClickedEvent += [this] { DeleteItem(); };

				auto& renameMenu = CreateWidget<WpUI::Widgets::Menu::MenuList>("Rename to...");

				auto& nameEditor = renameMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				nameEditor.selectAllOnClick = true;

				renameMenu.ClickedEvent +=[this, &nameEditor] {
					// Check if the item still exists before allowing rename
					if (!std::filesystem::exists(filePath))
					{
						WPLOG_ERROR("Cannot rename this item because it was deleted externally");
						return;
					}

					nameEditor.content = filePath.stem().string();

					if (!std::filesystem::is_directory(filePath))
					{
						if (size_t pos = nameEditor.content.rfind('.'); pos != std::string::npos)
						{
							nameEditor.content = nameEditor.content.substr(0, pos);
						}
					}
				};

				nameEditor.EnterPressedEvent += [this](std::string p_newName)
				{
					if (!std::filesystem::exists(filePath))
					{
						WPLOG_ERROR("Cannot complete rename because the item was deleted externally");
						return;
					}

					if (!std::filesystem::is_directory(filePath))
					{
						p_newName += filePath.extension().string();
					}

					// Remove non-allowed characters.
					std::erase_if(p_newName, [](char c) {
						return kAllowedFilenameChars.find(c) >= kAllowedFilenameChars.size();
					});

					const std::filesystem::path parentFolder = std::filesystem::path{ filePath }.parent_path();
					const std::filesystem::path newPath = parentFolder / p_newName;
					const std::filesystem::path oldPath = filePath;

					if (filePath != newPath && !std::filesystem::exists(newPath))
					{
						filePath = newPath;
					}

					RenamedEvent.Invoke(oldPath, newPath);
				};
			}
		}

		virtual void Execute(WpUI::Plugins::EPluginExecutionContext p_context) override
		{
			if (m_widgets.size() > 0)
			{
				WpUI::Plugins::ContextualMenu::Execute(p_context);
			}
		}

		virtual void DeleteItem() = 0;

	public:
		bool m_protected;
		std::filesystem::path filePath;
		WpTools::Eventing::Event<std::filesystem::path> DestroyedEvent;
		WpTools::Eventing::Event<std::filesystem::path, std::filesystem::path> RenamedEvent;
	};

	class FolderContextualMenu : public BrowserItemContextualMenu
	{
	public:
		FolderContextualMenu(const std::string& p_filePath, bool p_protected = false) : BrowserItemContextualMenu(p_filePath, p_protected) {}

		void CreateScript(const std::string& p_name, const std::string& p_path)
		{
			const std::string fileContent = EDITOR_CONTEXT(scriptEngine)->GetDefaultScriptContent(p_name);

			std::ofstream outfile(p_path);
			outfile << fileContent << std::endl;

			ItemAddedEvent.Invoke(p_path);
			Close();
		}

		void CreateNewShader(const std::string& p_shaderName, std::optional<const std::string_view> p_type)
		{
			if (!ValidateFolderPath(filePath, "Create shader"))
				return;

			const auto finalPath = FindAvailableFilePath(filePath / (p_shaderName + ".wpfx"));

			if (p_type.has_value())
			{
				std::filesystem::copy_file(
					std::filesystem::path(EDITOR_CONTEXT(engineAssetsPath)) /
					"Shaders" /
					std::format("{}.wpfx", p_type.value()),
					finalPath
				);
			}
			else
			{
				// Empty shader.
				std::ofstream outfile(finalPath);
			}

			ItemAddedEvent.Invoke(finalPath.string());
			Close();
		}

		void CreateNewShaderCallback(
			WpUI::Widgets::InputFields::InputText& p_inputText,
			std::optional<const std::string_view> p_type = std::nullopt
		)
		{
			p_inputText.EnterPressedEvent += std::bind(
				&FolderContextualMenu::CreateNewShader,
				this, std::placeholders::_1,
				p_type
			);
		}

		void CreateNewMaterial(
			const std::string& p_materialName,
			std::optional<const std::string_view> p_type,
			std::optional<std::function<void(WpCore::Resources::Material&)>> p_setupCallback
		)
		{
			if (!ValidateFolderPath(filePath, "Create material"))
				return;

			WpCore::Resources::Material material;

			if (p_type.has_value())
			{
				const std::string shaderPath = std::format(":Shaders\\{}.wpfx", p_type.value());

				if (auto shader = EDITOR_CONTEXT(shaderManager)[shaderPath])
				{
					material.SetShader(shader);
				}
			}

			if (p_setupCallback.has_value())
			{
				p_setupCallback.value()(material);
			}

			const auto finalPath = FindAvailableFilePath(filePath / (p_materialName + ".wpmat"));
			WpCore::Resources::Loaders::MaterialLoader::Save(material, finalPath.string());

			ItemAddedEvent.Invoke(finalPath);

			WpCore::Helpers::GUIHelpers::Open(EDITOR_EXEC(GetResourcePath(finalPath.string())));

			Close();
		}

		void CreateNewMaterialCallback(
			WpUI::Widgets::InputFields::InputText& p_inputText,
			std::optional<const std::string_view> p_type = std::nullopt,
			std::optional<std::function<void(WpCore::Resources::Material&)>> p_setupCallback = std::nullopt
		)
		{
			p_inputText.EnterPressedEvent += std::bind(
				&FolderContextualMenu::CreateNewMaterial,
				this, std::placeholders::_1,
				p_type,
				p_setupCallback
			);
		}

		virtual void CreateList() override
		{
			auto& showInExplorer = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Show in explorer");
			showInExplorer.ClickedEvent += [this]
			{
				if (!ValidateFolderPath(filePath, "Show in explorer"))
					return;
				WpTools::Utils::SystemCalls::ShowInExplorer(filePath.string());
			};

			if (!m_protected)
			{
				auto& importAssetHere = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Import Here...");
				importAssetHere.ClickedEvent += [this]
				{
					if (!ValidateFolderPath(filePath, "Import"))
						return;

					if (EDITOR_EXEC(ImportAssetAtLocation(filePath.string())))
					{
						WpUI::Widgets::Layout::TreeNode* pluginOwner = reinterpret_cast<WpUI::Widgets::Layout::TreeNode*>(userData);
						pluginOwner->Close();
						EDITOR_EXEC(DelayAction(std::bind(&WpUI::Widgets::Layout::TreeNode::Open, pluginOwner)));
					}
				};

				auto& createMenu = CreateWidget<WpUI::Widgets::Menu::MenuList>("Create..");

				auto& createFolderMenu = createMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Folder");
				auto& createSceneMenu = createMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Scene");
				auto& createScriptMenu = createMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Script");
				auto& createShaderMenu = createMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Shader");
				auto& createMaterialMenu = createMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Material");

				auto& createEmptyShaderMenu = createShaderMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Empty");
				auto& createPartialShaderMenu = createShaderMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Partial");
				auto& createStandardShaderMenu = createShaderMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Standard template");
				auto& createUnlitShaderMenu = createShaderMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Unlit template");
				auto& createSkysphereShaderMenu = createShaderMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Skysphere template");
				auto& createAtmosphereShaderMenu = createShaderMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Atmosphere template");

				auto& createEmptyMaterialMenu = createMaterialMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Empty");
				auto& createStandardMaterialMenu = createMaterialMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Standard");
				auto& createUnlitMaterialMenu = createMaterialMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Unlit");
				auto& createSkysphereMaterialMenu = createMaterialMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Skysphere");
				auto& createAtmosphereMaterialMenu = createMaterialMenu.CreateWidget<WpUI::Widgets::Menu::MenuList>("Atmosphere");

				auto& createFolder = createFolderMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createScene = createSceneMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createScript = createScriptMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");

				auto& createEmptyMaterial = createEmptyMaterialMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createStandardMaterial = createStandardMaterialMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createUnlitMaterial = createUnlitMaterialMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createSkysphereMaterial = createSkysphereMaterialMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createAtmosphereMaterial = createAtmosphereMaterialMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");

				auto& createEmptyShader = createEmptyShaderMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createPartialShader = createPartialShaderMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createStandardShader = createStandardShaderMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createUnlitShader = createUnlitShaderMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createSkysphereShader = createSkysphereShaderMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
				auto& createAtmosphereShader = createAtmosphereShaderMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");

				createFolderMenu.ClickedEvent += [&createFolder] { createFolder.content = ""; };
				createSceneMenu.ClickedEvent += [&createScene] { createScene.content = ""; };
				createScriptMenu.ClickedEvent += [&createScript] { createScript.content = ""; };
				createStandardShaderMenu.ClickedEvent += [&createStandardShader] { createStandardShader.content = ""; };
				createUnlitShaderMenu.ClickedEvent += [&createUnlitShader] { createUnlitShader.content = ""; };
				createSkysphereShaderMenu.ClickedEvent += [&createSkysphereShader] { createSkysphereShader.content = ""; };
				createAtmosphereShaderMenu.ClickedEvent += [&createAtmosphereShader] { createAtmosphereShader.content = ""; };
				createEmptyMaterialMenu.ClickedEvent += [&createEmptyMaterial] { createEmptyMaterial.content = ""; };
				createEmptyShaderMenu.ClickedEvent += [&createEmptyShader] { createEmptyShader.content = ""; };
				createPartialShaderMenu.ClickedEvent += [&createPartialShader] { createPartialShader.content = ""; };
				createStandardMaterialMenu.ClickedEvent += [&createStandardMaterial] { createStandardMaterial.content = ""; };
				createUnlitMaterialMenu.ClickedEvent += [&createUnlitMaterial] { createUnlitMaterial.content = ""; };
				createSkysphereMaterialMenu.ClickedEvent += [&createSkysphereMaterial] { createSkysphereMaterial.content = ""; };
				createAtmosphereMaterialMenu.ClickedEvent += [&createAtmosphereMaterial] { createAtmosphereMaterial.content = ""; };

				createFolder.EnterPressedEvent += [this](std::string newFolderName) {
					if (!ValidateFolderPath(filePath, "Create folder"))
						return;
					const auto finalPath = FindAvailableFilePath(filePath / newFolderName);
					std::filesystem::create_directory(finalPath);
					ItemAddedEvent.Invoke(finalPath);
					Close();
				};

				createScene.EnterPressedEvent += [this](std::string newSceneName) {
					if (!ValidateFolderPath(filePath, "Create scene"))
						return;
					const auto finalPath = FindAvailableFilePath(filePath / (newSceneName + ".wpscene"));

					auto emptyScene = WpCore::SceneSystem::Scene{};
					emptyScene.AddDefaultCamera();
					emptyScene.AddDefaultLights();

					EDITOR_EXEC(SaveSceneToDisk(emptyScene, finalPath.string()));

					ItemAddedEvent.Invoke(finalPath);
					Close();
				};

				createPartialShader.EnterPressedEvent += [this](std::string newShaderName) {
					if (!ValidateFolderPath(filePath, "Create shader"))
						return;
					const auto finalPath = FindAvailableFilePath(filePath / (newShaderName + ".wpfxh"));

					{
						std::ofstream outfile(finalPath);
					}

					ItemAddedEvent.Invoke(finalPath);
					Close();
				};

				createScript.EnterPressedEvent += [this](std::string p_newName) {
					if (!ValidateFolderPath(filePath, "Create script"))
						return;
					std::erase_if(p_newName, [](char c) {
						return std::find(kAllowedFilenameChars.begin(), kAllowedFilenameChars.end(), c) == kAllowedFilenameChars.end();
					});

					const auto extension = EDITOR_CONTEXT(scriptEngine)->GetDefaultExtension();
					const auto newPath = FindAvailableFilePath(filePath / (p_newName + extension));

					if (!p_newName.empty())
					{
						CreateScript(p_newName, newPath.string());
					}
				};

				CreateNewShaderCallback(createEmptyShader);
				CreateNewShaderCallback(createStandardShader, "Standard");
				CreateNewShaderCallback(createUnlitShader, "Unlit");
				CreateNewShaderCallback(createSkysphereShader, "Skysphere");
				CreateNewShaderCallback(createAtmosphereShader, "Atmosphere");

				CreateNewMaterialCallback(createEmptyMaterial);
				CreateNewMaterialCallback(createStandardMaterial, "Standard");
				CreateNewMaterialCallback(createUnlitMaterial, "Unlit");
				CreateNewMaterialCallback(createSkysphereMaterial, "Skysphere", [](WpCore::Resources::Material& material) {
					// A default skysphere material should have backface culling disabled
					// And frontface culling enabled (renders the inside of the sphere).
					material.SetDrawOrder(100);
					material.SetDepthTest(false);
					material.SetDepthWriting(false);
					material.SetBackfaceCulling(false);
					material.SetFrontfaceCulling(true);
				});
				CreateNewMaterialCallback(createAtmosphereMaterial, "Atmosphere", [](WpCore::Resources::Material& material) {
					// A default atmosphere material should have backface culling disabled
					// And frontface culling enabled (renders the inside of the cube).
					material.SetDrawOrder(10);
					material.SetDepthTest(false);
					material.SetDepthWriting(false);
					material.SetBackfaceCulling(false);
					material.SetFrontfaceCulling(true);
				});

				BrowserItemContextualMenu::CreateList();
			}
		}

		virtual void DeleteItem() override
		{
			using namespace WpWindowing::Dialogs;
			MessageBox message(
				"Delete folder",
				std::format(
					"Deleting a folder (and all its content) is irreversible, are you sure that you want to delete \"{}\"?",
					filePath.string()
				),
				MessageBox::EMessageType::WARNING,
				MessageBox::EButtonLayout::YES_NO
			);

			if (message.GetUserAction() == MessageBox::EUserAction::YES)
			{
				if (std::filesystem::exists(filePath) == true)
				{
					EDITOR_EXEC(PropagateFolderDestruction(filePath.string()));
					std::filesystem::remove_all(filePath);
				}
				
				DestroyedEvent.Invoke(filePath);
			}
		}

	public:
		WpTools::Eventing::Event<std::filesystem::path> ItemAddedEvent;
	};

	class FileContextualMenu : public BrowserItemContextualMenu
	{
	public:
		FileContextualMenu(const std::string& p_filePath, bool p_protected = false) : BrowserItemContextualMenu(p_filePath, p_protected) {}

		virtual void CreateList() override
		{
			auto& openAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Open");

			openAction.ClickedEvent += [this] {
				WpCore::Helpers::GUIHelpers::Open(EDITOR_EXEC(GetResourcePath(filePath.string(), m_protected)));
			};

			auto& openExternallyAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Open Externally...");

			openExternallyAction.ClickedEvent += [this] {
				WpTools::Utils::SystemCalls::OpenFile(filePath.string());
			};

			if (!m_protected)
			{
				auto& duplicateAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Duplicate");

				duplicateAction.ClickedEvent += [this] {
					const auto finalPath = FindAvailableFilePath(filePath);
					std::filesystem::copy(filePath, finalPath);
					DuplicateEvent.Invoke(finalPath);
				};
			}

			BrowserItemContextualMenu::CreateList();

			auto& editMetadata = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Properties");

			editMetadata.ClickedEvent += [this] {
				auto& panel = EDITOR_PANEL(WpEditor::Panels::AssetProperties, "Asset Properties");
				const std::string resourcePath = EDITOR_EXEC(GetResourcePath(filePath.string(), m_protected));
				panel.SetTarget(resourcePath);
				panel.Open();
				panel.Focus();
			};
		}

		virtual void DeleteItem() override
		{
			using namespace WpWindowing::Dialogs;
			MessageBox message(
				"Delete file",
				std::format("Deleting a file is irreversible, are you sure that you want to delete \"{}\"?",
					filePath.string()
				),
				MessageBox::EMessageType::WARNING,
				MessageBox::EButtonLayout::YES_NO
			);

			if (message.GetUserAction() == MessageBox::EUserAction::YES)
			{
				RemoveAsset(filePath.string());
				DestroyedEvent.Invoke(filePath);
				EDITOR_EXEC(PropagateFileRename(filePath.string(), "?"));
			}
		}

	public:
		WpTools::Eventing::Event<std::filesystem::path> DuplicateEvent;
	};

	class ShaderContextualMenu : public FileContextualMenu
	{
	public:
		ShaderContextualMenu(const std::string& p_filePath, bool p_protected = false) : FileContextualMenu(p_filePath, p_protected) {}

		virtual void CreateList() override
		{
			FileContextualMenu::CreateList();

			auto& compileAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Compile");

			compileAction.ClickedEvent += [this] {
				const std::string resourcePath = EDITOR_EXEC(GetResourcePath(filePath.string(), m_protected));
				EDITOR_EXEC(CompileShader(resourcePath));
			};
		}
	};

	class ModelContextualMenu : public FileContextualMenu
	{
	public:
		ModelContextualMenu(const std::string& p_filePath, bool p_protected = false) : FileContextualMenu(p_filePath, p_protected) {}

		void CreateMaterialFiles(const std::string_view p_shaderType)
		{
			auto& modelManager = WPSERVICE(WpCore::ResourceManagement::ModelManager);
			const std::string resourcePath = EDITOR_EXEC(GetResourcePath(filePath.string(), m_protected));

			if (auto model = modelManager.GetResource(resourcePath))
			{
				for (const std::string& materialName : model->GetMaterialNames())
				{
					const auto finalPath = FindAvailableFilePath(filePath.parent_path() / (materialName + ".wpmat"));

					const std::string fileContent = std::format(
						"<root><shader>:Shaders\\{}.wpfx</shader></root>",
						p_shaderType
					);

					{
						std::ofstream outputFile(finalPath);
						outputFile << fileContent << std::endl;
					}

					DuplicateEvent.Invoke(finalPath);
				}
			}
		}

		void ExtractMaterialFiles()
		{
			auto& modelManager = WPSERVICE(WpCore::ResourceManagement::ModelManager);
			auto& materialManager = WPSERVICE(WpCore::ResourceManagement::MaterialManager);
			const std::string resourcePath = EDITOR_EXEC(GetResourcePath(filePath.string(), m_protected));

			if (auto model = modelManager.GetResource(resourcePath))
			{
				const auto& embeddedMaterials = model->GetEmbeddedMaterials();
				const auto& materialNames = model->GetMaterialNames();

				for (size_t materialIndex = 0; materialIndex < embeddedMaterials.size(); ++materialIndex)
				{
					const std::string embeddedMaterialPath = WpRendering::Resources::Parsers::MakeEmbeddedMaterialPath(
						resourcePath,
						static_cast<uint32_t>(materialIndex)
					);

					auto* embeddedMaterial = materialManager.GetResource(embeddedMaterialPath);
					if (!embeddedMaterial)
					{
						continue;
					}

					const bool hasNamedSlot = materialIndex < materialNames.size() && !materialNames[materialIndex].empty();
					const std::string materialName = hasNamedSlot
						? materialNames[materialIndex]
						: std::format("embedded_material_{}", materialIndex);

					const auto finalPath = FindAvailableFilePath(filePath.parent_path() / (materialName + ".wpmat"));
					WpCore::Resources::Loaders::MaterialLoader::Save(*embeddedMaterial, finalPath.string());
					DuplicateEvent.Invoke(finalPath);
				}
			}
		}

		void CreateMaterialCreationOption(WpUI::Internal::WidgetContainer& p_root, const std::string_view p_materialName)
		{
			const std::string materialName{ p_materialName };
			p_root.CreateWidget<WpUI::Widgets::Menu::MenuItem>(materialName).ClickedEvent += [this, materialName]
			{
				CreateMaterialFiles(materialName);
			};
		}

		virtual void CreateList() override
		{
			auto& reloadAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Reload");

			reloadAction.ClickedEvent += [this]
			{
				auto& modelManager = WPSERVICE(WpCore::ResourceManagement::ModelManager);
				std::string resourcePath = EDITOR_EXEC(GetResourcePath(filePath.string(), m_protected));
				if (modelManager.IsResourceRegistered(resourcePath))
				{
					modelManager.AResourceManager::ReloadResource(resourcePath);
					EDITOR_PANEL(WpEditor::Panels::Inspector, "Inspector").Refresh();
					EDITOR_PANEL(WpEditor::Panels::MaterialEditor, "Material Editor").Refresh();
				}
			};

			if (!m_protected)
			{
				auto& generateMaterialsMenu = CreateWidget<WpUI::Widgets::Menu::MenuList>("Generate materials...");
				auto& extractMaterialsAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Extract materials");

				CreateMaterialCreationOption(generateMaterialsMenu, "Standard");
				CreateMaterialCreationOption(generateMaterialsMenu, "Unlit");

				extractMaterialsAction.ClickedEvent += [this]
				{
					ExtractMaterialFiles();
				};
			}

			FileContextualMenu::CreateList();
		}
	};

	class TextureContextualMenu : public FileContextualMenu
	{
	public:
		TextureContextualMenu(const std::string& p_filePath, bool p_protected = false) : FileContextualMenu(p_filePath, p_protected) {}

		virtual void CreateList() override
		{
			auto& reloadAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Reload");

			reloadAction.ClickedEvent += [this]
			{
				auto& textureManager = WPSERVICE(WpCore::ResourceManagement::TextureManager);
				const std::string resourcePath = EDITOR_EXEC(GetResourcePath(filePath.string(), m_protected));
				if (textureManager.IsResourceRegistered(resourcePath))
				{
					/* Trying to recompile */
					textureManager.AResourceManager::ReloadResource(resourcePath);
					EDITOR_PANEL(WpEditor::Panels::MaterialEditor, "Material Editor").Refresh();
				}
			};

			FileContextualMenu::CreateList();
		}
	};

	class MaterialContextualMenu : public FileContextualMenu
	{
	public:
		MaterialContextualMenu(const std::string& p_filePath, bool p_protected = false) : FileContextualMenu(p_filePath, p_protected) {}

		virtual void CreateList() override
		{
			auto& reload = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Reload");
			reload.ClickedEvent += [this]
			{
				auto materialManager = WPSERVICE(WpCore::ResourceManagement::MaterialManager);
				auto resourcePath = EDITOR_EXEC(GetResourcePath(filePath.string(), m_protected));
				WpCore::Resources::Material* material = materialManager[resourcePath];
				if (material)
				{
					materialManager.AResourceManager::ReloadResource(resourcePath);
					EDITOR_PANEL(WpEditor::Panels::MaterialEditor, "Material Editor").Refresh();
				}
			};

			FileContextualMenu::CreateList();
		}
	};

	class EmbeddedFileContextualMenu : public WpUI::Plugins::ContextualMenu
	{
	public:
		EmbeddedFileContextualMenu(std::string p_resourcePath) : m_resourcePath(std::move(p_resourcePath)) {}

		void CreateList()
		{
			auto& openAction = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Open");
			openAction.ClickedEvent += [this] {
				WpCore::Helpers::GUIHelpers::Open(m_resourcePath);
			};
		}

		virtual void Execute(WpUI::Plugins::EPluginExecutionContext p_context) override
		{
			if (!m_widgets.empty())
			{
				WpUI::Plugins::ContextualMenu::Execute(p_context);
			}
		}

	protected:
		std::string m_resourcePath;
	};

	void CreateEmbeddedModelAssetEntry(
		WpUI::Widgets::Layout::TreeNode& p_root,
		const std::string& p_resourcePath,
		WpTools::Utils::PathParser::EFileType p_fileType
	)
	{
		const auto embeddedPath = WpRendering::Resources::Parsers::ParseEmbeddedAssetPath(p_resourcePath);
		if (!embeddedPath)
		{
			return;
		}

		const std::string itemName = embeddedPath->assetName;
		auto& itemGroup = p_root.CreateWidget<Layout::Group>();
		const uint32_t iconTextureID = EDITOR_CONTEXT(editorResources)->GetFileIcon(itemName)->GetTexture().GetID();
		itemGroup.CreateWidget<Visual::Image>(iconTextureID, WpMaths::FVector2{ 16, 16 }).lineBreak = false;

		auto& clickableText = itemGroup.CreateWidget<Texts::TextClickable>(itemName);
		clickableText.AddPlugin<WpUI::Plugins::DDSource<std::pair<std::string, Layout::Group*>>>(
			"File",
			WpTools::Utils::PathParser::GetFriendlyPath(p_resourcePath),
			std::make_pair(p_resourcePath, &itemGroup)
		);

		if (p_fileType == WpTools::Utils::PathParser::EFileType::TEXTURE)
		{
			auto& texturePreview = clickableText.AddPlugin<TexturePreview>();
			texturePreview.SetPath(p_resourcePath);
		}

		auto& contextMenu = clickableText.AddPlugin<EmbeddedFileContextualMenu>(p_resourcePath);
		contextMenu.CreateList();

		clickableText.DoubleClickedEvent += [resourcePath = p_resourcePath] {
			WpCore::Helpers::GUIHelpers::Open(resourcePath);
		};
	}

	FileContextualMenu& CreateFileContextualMenu(
		WpUI::Widgets::AWidget& p_root,
		WpTools::Utils::PathParser::EFileType p_fileType,
		const std::string_view p_path,
		const bool p_protected)
	{
		using enum WpTools::Utils::PathParser::EFileType;
		const std::string path{ p_path };

		switch (p_fileType)
		{
			case MODEL: return p_root.AddPlugin<ModelContextualMenu>(path, p_protected);
			case TEXTURE: return p_root.AddPlugin<TextureContextualMenu>(path, p_protected);
			case SHADER: return p_root.AddPlugin<ShaderContextualMenu>(path, p_protected);
			case MATERIAL: return p_root.AddPlugin<MaterialContextualMenu>(path, p_protected);
			default: return p_root.AddPlugin<FileContextualMenu>(path, p_protected);
		}
	}
}

WpEditor::Panels::AssetBrowser::AssetBrowser
(
	const std::string& p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) : PanelWindow(p_title, p_opened, p_windowSettings)
{
	using namespace WpWindowing::Dialogs;

	if (std::filesystem::create_directories(EDITOR_CONTEXT(projectAssetsPath)))
	{
		MessageBox message(
			"Assets folder not found",
			"The \"Assets/\" folders hasn't been found in your project directory.\nIt has been automatically generated",
			MessageBox::EMessageType::WARNING,
			MessageBox::EButtonLayout::OK
		);
	}

	EDITOR_EXEC(MigrateScripts());

	auto& refreshButton = CreateWidget<Buttons::Button>("Refresh");
	refreshButton.ClickedEvent += std::bind(&AssetBrowser::Refresh, this);
	refreshButton.lineBreak = false;
	refreshButton.backgroundColor = WPUI_STYLE(SuccessButton);
	refreshButton.hoveredBackgroundColor = WPUI_STYLE(SuccessButtonHovered);
	refreshButton.clickedBackgroundColor = WPUI_STYLE(SuccessButtonActive);

	auto& importButton = CreateWidget<Buttons::Button>("Import Asset");
	importButton.ClickedEvent += EDITOR_BIND(ImportAsset, EDITOR_CONTEXT(projectAssetsPath).string());
	importButton.backgroundColor = WPUI_STYLE(WarningButton);
	importButton.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
	importButton.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);
	importButton.lineBreak = false;

	auto& codeEditorButton = CreateWidget<Buttons::Button>("Open Code Editor");
	codeEditorButton.ClickedEvent += [this] { EDITOR_EXEC(OpenInCodeEditor(EDITOR_CONTEXT(projectFolder))); };
	codeEditorButton.backgroundColor = WPUI_STYLE(AccentButton);
	codeEditorButton.hoveredBackgroundColor = WPUI_STYLE(AccentButtonHovered);
	codeEditorButton.clickedBackgroundColor = WPUI_STYLE(AccentButtonActive);

	m_assetList = &CreateWidget<Layout::Group>();

	Fill();
}

void WpEditor::Panels::AssetBrowser::Fill()
{
	m_assetList->CreateWidget<WpUI::Widgets::Visual::Separator>();
	ConsiderItem(nullptr, std::filesystem::directory_entry(EDITOR_CONTEXT(engineAssetsPath)), true);
	m_assetList->CreateWidget<WpUI::Widgets::Visual::Separator>();
	ConsiderItem(nullptr, std::filesystem::directory_entry(EDITOR_CONTEXT(projectAssetsPath)), false);
}

void WpEditor::Panels::AssetBrowser::Clear()
{
	m_assetList->RemoveAllWidgets();
}

void WpEditor::Panels::AssetBrowser::Refresh()
{
	Clear();
	Fill();
}

void WpEditor::Panels::AssetBrowser::ParseFolder(Layout::TreeNode& p_root, const std::filesystem::directory_entry& p_directory, bool p_isEngineItem)
{
	// Collect all entries first
	std::vector<std::filesystem::directory_entry> entries;
	for (auto& item : std::filesystem::directory_iterator(p_directory))
	{
		entries.push_back(item);
	}

	// Sort entries alphabetically by filename
	std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
		return a.path().filename().string() < b.path().filename().string();
	});

	// Display directories first, in alphabetical order
	for (auto& item : entries)
	{
		if (item.is_directory())
		{
			ConsiderItem(&p_root, item, p_isEngineItem);
		}
	}

	// Display files second, in alphabetical order
	for (auto& item : entries)
	{
		if (!item.is_directory())
		{
			ConsiderItem(&p_root, item, p_isEngineItem);
		}
	}
}

void WpEditor::Panels::AssetBrowser::ConsiderItem(WpUI::Widgets::Layout::TreeNode* p_root, const std::filesystem::directory_entry& p_entry, bool p_isEngineItem, bool p_autoOpen)
{
	const bool isDirectory = p_entry.is_directory();
	const std::string itemname = WpTools::Utils::PathParser::GetElementName(p_entry.path().string());
	const auto fileType = WpTools::Utils::PathParser::GetFileType(itemname);

	// Unknown file, so we skip it
	if (!isDirectory && fileType == WpTools::Utils::PathParser::EFileType::UNKNOWN)
	{
		return;
	}

	const std::string path = p_entry.path().string();

	const std::string resourceFormatPath = EDITOR_EXEC(GetResourcePath(path, p_isEngineItem));
	const bool protectedItem = !p_root || p_isEngineItem;

	/* If there is a given treenode (p_root) we attach the new widget to it */
	auto& itemGroup = p_root ? p_root->CreateWidget<Layout::Group>() : m_assetList->CreateWidget<Layout::Group>();

	/* Find the icon to apply to the item */
	const uint32_t iconTextureID = isDirectory ? EDITOR_CONTEXT(editorResources)->GetTexture("Folder")->GetTexture().GetID() : EDITOR_CONTEXT(editorResources)->GetFileIcon(itemname)->GetTexture().GetID();

	itemGroup.CreateWidget<Visual::Image>(iconTextureID, WpMaths::FVector2{ 16, 16 }).lineBreak = false;

	/* If the entry is a directory, the content must be a tree node, otherwise (= is a file), a text will suffice */
	if (isDirectory)
	{
		auto& treeNode = itemGroup.CreateWidget<Layout::TreeNode>(itemname);

		if (p_autoOpen)
		{
			treeNode.Open();
		}

		auto& ddSource = treeNode.AddPlugin<WpUI::Plugins::DDSource<std::pair<std::string, Layout::Group*>>>("Folder", WpTools::Utils::PathParser::GetFriendlyPath(resourceFormatPath), std::make_pair(resourceFormatPath, &itemGroup));
		
		if (!p_root)
		{
			treeNode.RemoveAllPlugins();
		}

		auto& contextMenu = treeNode.AddPlugin<FolderContextualMenu>(path, protectedItem && resourceFormatPath != "");
		contextMenu.userData = static_cast<void*>(&treeNode);

		contextMenu.ItemAddedEvent += [this, &treeNode, p_isEngineItem] (std::filesystem::path p_path) {
			treeNode.Open();
			treeNode.RemoveAllWidgets();
			ParseFolder(
				treeNode,
				std::filesystem::directory_entry(p_path.parent_path()),
				p_isEngineItem
			);
		};

		if (!p_isEngineItem) /* Prevent engine item from being DDTarget (Can't Drag and drop to engine folder) */
			{
			treeNode.AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, Layout::Group*>>>("Folder").DataReceivedEvent += [this, &treeNode, path, p_isEngineItem](std::pair<std::string, Layout::Group*> p_data)
			{
			if (!p_data.first.empty())
			{
				const std::filesystem::path folderReceivedPath = EDITOR_EXEC(GetRealPath(p_data.first));
				const std::filesystem::path folderName = folderReceivedPath.filename();
				const std::filesystem::path prevPath = folderReceivedPath;
				const std::filesystem::path correctPath = m_pathUpdate.find(&treeNode) != m_pathUpdate.end() ? m_pathUpdate.at(&treeNode) : std::filesystem::path(path);
				const std::filesystem::path newPath = correctPath / folderName;

				std::error_code equivalenceError;
				if (std::filesystem::equivalent(folderReceivedPath, correctPath, equivalenceError))
				{
					return;
				}

				if (IsPathSameOrDescendant(correctPath, prevPath))
				{
					WPLOG_WARNING(
						std::format(
							"Cannot move folder \"{}\" to \"{}\" because the destination is inside the source folder.",
							prevPath.string(),
							correctPath.string()
						)
					);
					return;
				}

				if (!std::filesystem::exists(newPath))
				{
					const bool isEngineFolder = !p_data.first.empty() && p_data.first[0] == ':';							// Copy dd folder from Engine resources
							if (isEngineFolder)
							{
								std::filesystem::copy(prevPath, newPath, std::filesystem::copy_options::recursive);
							}
							else
							{
								RenameAsset(prevPath.string(), newPath.string());
								EDITOR_EXEC(PropagateFolderRename(prevPath.string(), newPath.string()));
							}

							treeNode.Open();
							treeNode.RemoveAllWidgets();
							ParseFolder(treeNode, std::filesystem::directory_entry(correctPath), p_isEngineItem);

							if (!isEngineFolder)
							{
								p_data.second->Destroy();
							}
						}
						else if (prevPath != newPath)
						{
							using namespace WpWindowing::Dialogs;
							MessageBox errorMessage(
								"Folder already exists",
								"You can't move this folder to this location because the name is already taken",
								MessageBox::EMessageType::ERROR,
								MessageBox::EButtonLayout::OK
							);
						}
					}
				};

			treeNode.AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, Layout::Group*>>>("File").DataReceivedEvent += [this, &treeNode, path, p_isEngineItem](std::pair<std::string, Layout::Group*> p_data)
			{
				if (!p_data.first.empty())
				{
					std::filesystem::path fileReceivedPath = EDITOR_EXEC(GetRealPath(p_data.first));

					const auto fileName = fileReceivedPath.filename();
					const auto prevPath = fileReceivedPath;
					const auto correctPath = m_pathUpdate.find(&treeNode) != m_pathUpdate.end() ? m_pathUpdate.at(&treeNode) : std::filesystem::path(path);
					const auto newPath = correctPath / fileName;						if (!std::filesystem::exists(newPath))
						{
							bool isEngineFile = p_data.first.at(0) == ':';

							// Copy dd file from Engine resources
							if (isEngineFile)
							{
								std::filesystem::copy_file(prevPath, newPath);
							}
							else
							{
								RenameAsset(prevPath, newPath);
								EDITOR_EXEC(PropagateFileRename(prevPath.string(), newPath.string()));
							}

							treeNode.Open();
							treeNode.RemoveAllWidgets();
							ParseFolder(treeNode, std::filesystem::directory_entry(correctPath), p_isEngineItem);

							if (!isEngineFile)
							{
								p_data.second->Destroy();
							}
						}
						else if (prevPath != newPath)
						{
							using namespace WpWindowing::Dialogs;

							MessageBox errorMessage(
								"File already exists",
								"You can't move this file to this location because the name is already taken",
								MessageBox::EMessageType::ERROR,
								MessageBox::EButtonLayout::OK
							);
						}
					}
				};

			treeNode.AddPlugin<WpUI::Plugins::DDTarget<std::pair<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*>>>("Actor").DataReceivedEvent += [this, &treeNode, path, p_isEngineItem](std::pair<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*> p_data)
			{
				if (!p_data.first)
				{
					return;
				}

				const auto correctPath = m_pathUpdate.find(&treeNode) != m_pathUpdate.end() ? m_pathUpdate.at(&treeNode) : std::filesystem::path(path);
				if (!ValidateFolderPath(correctPath, "Create prefab"))
				{
					return;
				}

				const std::string actorName = p_data.first->GetName().empty() ? "Prefab" : p_data.first->GetName();
				const std::filesystem::path prefabPath = FindAvailableFilePath(correctPath / (actorName + ".wpprefab"));

				EDITOR_EXEC(SaveActorAsPrefab(*p_data.first, prefabPath.string()));

				treeNode.Open();
				treeNode.RemoveAllWidgets();
				ParseFolder(treeNode, std::filesystem::directory_entry(correctPath), p_isEngineItem);
			};
			}

			contextMenu.DestroyedEvent += [&itemGroup](const std::filesystem::path& p_deletedPath) { itemGroup.Destroy(); };

			contextMenu.RenamedEvent += [this, &treeNode, &ddSource, p_isEngineItem](
				const std::filesystem::path& p_prev,
				const std::filesystem::path& p_newPath
			) {
				if (!std::filesystem::exists(p_newPath)) // Do not rename a folder if it already exists
				{
					RenameAsset(p_prev, p_newPath);
					EDITOR_EXEC(PropagateFolderRename(p_prev.string(), p_newPath.string()));
					const auto elementName = p_newPath.filename();
					const auto data = std::filesystem::path{ ddSource.data.first }.parent_path() / elementName;
					ddSource.data.first = data.string();
					ddSource.tooltip = WpTools::Utils::PathParser::GetFriendlyPath(data.string());
					treeNode.name = elementName.string();
					treeNode.Open();
					treeNode.RemoveAllWidgets();
					ParseFolder(treeNode, std::filesystem::directory_entry(p_newPath), p_isEngineItem);
					m_pathUpdate[&treeNode] = p_newPath;
				}
				else
				{
					using namespace WpWindowing::Dialogs;

					MessageBox errorMessage(
						"Folder already exists",
						"You can't rename this folder because the given name is already taken",
						MessageBox::EMessageType::ERROR,
						MessageBox::EButtonLayout::OK
					);
				}
			};

			contextMenu.ItemAddedEvent += [this, &treeNode, p_isEngineItem](std::filesystem::path p_path) {
				treeNode.RemoveAllWidgets();
				ParseFolder(
					treeNode,
					std::filesystem::directory_entry(p_path.parent_path()),
					p_isEngineItem
				);
			};
		
		contextMenu.CreateList();

		treeNode.OpenedEvent += [this, &treeNode, path, p_isEngineItem] {
			treeNode.RemoveAllWidgets();
			std::filesystem::path updatedPath = std::filesystem::path{path}.parent_path() / treeNode.name;
			
			if (!std::filesystem::exists(updatedPath) || !std::filesystem::is_directory(updatedPath))
			{
				WPLOG_ERROR("Folder was deleted externally: " + updatedPath.string());
				return;
			}
			
			ParseFolder(treeNode, std::filesystem::directory_entry(updatedPath), p_isEngineItem);
		};

		treeNode.ClosedEvent += [this, &treeNode] {
			treeNode.RemoveAllWidgets();
		};
	}
	else
	{
		if (fileType == WpTools::Utils::PathParser::EFileType::MODEL)
		{
			auto& treeNode = itemGroup.CreateWidget<Layout::TreeNode>(itemname);

			FileContextualMenu& contextMenu = CreateFileContextualMenu(
				treeNode,
				fileType,
				path,
				protectedItem
			);

			contextMenu.CreateList();

			contextMenu.DestroyedEvent += [&itemGroup](std::filesystem::path p_deletedPath) {
				itemGroup.Destroy();

				if (EDITOR_CONTEXT(sceneManager).GetCurrentSceneSourcePath() == p_deletedPath)
				{
					EDITOR_CONTEXT(sceneManager).ForgetCurrentSceneSourcePath();
				}
			};

			auto& ddSource = treeNode.AddPlugin<WpUI::Plugins::DDSource<std::pair<std::string, Layout::Group*>>>(
				"File",
				WpTools::Utils::PathParser::GetFriendlyPath(resourceFormatPath),
				std::make_pair(resourceFormatPath, &itemGroup)
			);

			contextMenu.RenamedEvent += [&ddSource, &treeNode, fileType](
				std::filesystem::path p_prev,
				std::filesystem::path p_newPath
			) {
				if (p_newPath != p_prev)
				{
					if (!std::filesystem::exists(p_newPath))
					{
						RenameAsset(p_prev, p_newPath);
						const auto elementName = p_newPath.filename();
						ddSource.data.first = (std::filesystem::path{ ddSource.data.first }.parent_path() / elementName).string();
						ddSource.tooltip = WpTools::Utils::PathParser::GetFriendlyPath(ddSource.data.first);

						EDITOR_EXEC(PropagateFileRename(p_prev.string(), p_newPath.string()));

						if (fileType != WpTools::Utils::PathParser::EFileType::SCRIPT)
						{
							if (EDITOR_CONTEXT(sceneManager).GetCurrentSceneSourcePath() == p_prev)
							{
								EDITOR_CONTEXT(sceneManager).StoreCurrentSceneSourcePath(p_newPath.string());
							}
						}

						treeNode.name = elementName.string();
					}
					else
					{
						using namespace WpWindowing::Dialogs;

						MessageBox errorMessage(
							"File already exists",
							"You can't rename this file because the given name is already taken",
							MessageBox::EMessageType::ERROR,
							MessageBox::EButtonLayout::OK
						);
					}
				}
			};

			contextMenu.DuplicateEvent += [this, p_root, p_isEngineItem](std::filesystem::path newItem) {
				EDITOR_EXEC(DelayAction(std::bind(&AssetBrowser::ConsiderItem, this, p_root, std::filesystem::directory_entry{ newItem }, p_isEngineItem, false), 0));
			};

			treeNode.DoubleClickedEvent += [&contextMenu, p_isEngineItem] {
				WpCore::Helpers::GUIHelpers::Open(EDITOR_EXEC(GetResourcePath(contextMenu.filePath.string(), p_isEngineItem)));
			};

			treeNode.OpenedEvent += [this, &treeNode, &contextMenu, p_isEngineItem] {
				treeNode.RemoveAllWidgets();

				const std::string modelResourcePath = EDITOR_EXEC(GetResourcePath(contextMenu.filePath.string(), p_isEngineItem));
				const auto* model = WPSERVICE(WpCore::ResourceManagement::ModelManager).GetResource(modelResourcePath);
				if (!model)
				{
					return;
				}

				const auto& embeddedMaterials = model->GetEmbeddedMaterials();
				for (size_t materialIndex = 0; materialIndex < embeddedMaterials.size(); ++materialIndex)
				{
					const std::string materialPath = WpRendering::Resources::Parsers::MakeEmbeddedMaterialPath(modelResourcePath, static_cast<uint32_t>(materialIndex));
					CreateEmbeddedModelAssetEntry(treeNode, materialPath, WpTools::Utils::PathParser::EFileType::MATERIAL);
				}

				const auto& embeddedTextures = model->GetEmbeddedTextures();
				for (size_t textureIndex = 0; textureIndex < embeddedTextures.size(); ++textureIndex)
				{
					const auto& textureData = embeddedTextures[textureIndex];

					using ESourceType = WpRendering::Resources::EmbeddedTextureData::ESourceType;
					if (textureData.sourceType == ESourceType::EXTERNAL_FILE)
					{
						continue;
					}

					const std::string extension = textureData.extension.empty() ? "bin" : textureData.extension;
					const std::string texturePath = WpRendering::Resources::Parsers::MakeEmbeddedTexturePath(modelResourcePath, static_cast<uint32_t>(textureIndex), extension);
					CreateEmbeddedModelAssetEntry(treeNode, texturePath, WpTools::Utils::PathParser::EFileType::TEXTURE);
				}
			};

			treeNode.ClosedEvent += [&treeNode] {
				treeNode.RemoveAllWidgets();
			};
		}
		else
		{
			auto& clickableText = itemGroup.CreateWidget<Texts::TextClickable>(itemname);

			FileContextualMenu& contextMenu = CreateFileContextualMenu(
				clickableText,
				fileType,
				path,
				protectedItem
			);

			contextMenu.CreateList();

			contextMenu.DestroyedEvent += [&itemGroup](std::filesystem::path p_deletedPath) {
				itemGroup.Destroy();

				if (EDITOR_CONTEXT(sceneManager).GetCurrentSceneSourcePath() == p_deletedPath) // Modify current scene source path if the renamed file is the current scene
				{
					EDITOR_CONTEXT(sceneManager).ForgetCurrentSceneSourcePath();
				}
			};

			auto& ddSource = clickableText.AddPlugin<WpUI::Plugins::DDSource<std::pair<std::string, Layout::Group*>>>(
				"File",
				WpTools::Utils::PathParser::GetFriendlyPath(resourceFormatPath),
				std::make_pair(resourceFormatPath, &itemGroup)
			);

			contextMenu.RenamedEvent += [&ddSource, &clickableText, fileType](
				std::filesystem::path p_prev,
				std::filesystem::path p_newPath
			) {
				if (p_newPath != p_prev)
				{
					if (!std::filesystem::exists(p_newPath))
					{
						RenameAsset(p_prev, p_newPath);
						const auto elementName = p_newPath.filename();
						ddSource.data.first = (std::filesystem::path{ ddSource.data.first }.parent_path() / elementName).string();
						ddSource.tooltip = WpTools::Utils::PathParser::GetFriendlyPath(ddSource.data.first);

						EDITOR_EXEC(PropagateFileRename(p_prev.string(), p_newPath.string()));

						if (fileType != WpTools::Utils::PathParser::EFileType::SCRIPT)
						{
							if (EDITOR_CONTEXT(sceneManager).GetCurrentSceneSourcePath() == p_prev) // Modify current scene source path if the renamed file is the current scene
							{
								EDITOR_CONTEXT(sceneManager).StoreCurrentSceneSourcePath(p_newPath.string());
							}
						}

						clickableText.content = elementName.string();
					}
					else
					{
						using namespace WpWindowing::Dialogs;

						MessageBox errorMessage(
							"File already exists",
							"You can't rename this file because the given name is already taken",
							MessageBox::EMessageType::ERROR,
							MessageBox::EButtonLayout::OK
						);
					}
				}
			};

			contextMenu.DuplicateEvent += [this, &clickableText, p_root, p_isEngineItem] (std::filesystem::path newItem) {
				EDITOR_EXEC(DelayAction(std::bind(&AssetBrowser::ConsiderItem, this, p_root, std::filesystem::directory_entry{ newItem }, p_isEngineItem, false), 0));
			};

			if (fileType == WpTools::Utils::PathParser::EFileType::TEXTURE)
			{
				auto& texturePreview = clickableText.AddPlugin<TexturePreview>();
				texturePreview.SetPath(resourceFormatPath);
			}

			if (fileType != WpTools::Utils::PathParser::EFileType::UNKNOWN)
			{
				clickableText.DoubleClickedEvent += [&contextMenu, p_isEngineItem] {
					WpCore::Helpers::GUIHelpers::Open(EDITOR_EXEC(GetResourcePath(contextMenu.filePath.string(), p_isEngineItem)));
				};
			}
		}
	}
}
