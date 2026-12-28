/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#define _CRT_SECURE_NO_WARNINGS

#include <filesystem>
#include <fstream>

#include <WpEditor/Core/ProjectHub.h>
#include <WpEditor/Settings/EditorSettings.h>
#include <WpEditor/Utils/FileSystem.h>
#include <WpEditor/Utils/ProjectManagement.h>

#include <WpTools/Utils/PathParser.h>
#include <WpTools/Utils/SystemCalls.h>

#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/InputFields/InputText.h>
#include <WpUI/Widgets/Layout/Columns.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Layout/Spacing.h>
#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/Visual/Separator.h>

#include <WpWindowing/Dialogs/MessageBox.h>
#include <WpWindowing/Dialogs/OpenFileDialog.h>
#include <WpWindowing/Dialogs/SaveFileDialog.h>

namespace WpEditor::Core
{
	class ProjectHubPanel : public WpUI::Panels::PanelWindow
	{
	public:
		ProjectHubPanel() : PanelWindow("Wasp - Project Hub", true)
		{
			resizable = false;
			movable = false;
			titleBar = false;

			std::filesystem::create_directories(Utils::FileSystem::kEditorDataPath);

			SetSize({ 1000, 580 });
			SetPosition({ 0.f, 0.f });

			auto& actionBar = CreateWidget<WpUI::Widgets::Layout::Group>();
			actionBar.horizontal = true;
			actionBar.stretchWidget = 2;

			auto& openProjectButton = actionBar.CreateWidget<WpUI::Widgets::Buttons::Button>("Open Project");
			auto& newProjectButton = actionBar.CreateWidget<WpUI::Widgets::Buttons::Button>("New Project");
			auto& pathField = actionBar.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
			m_goButton = &actionBar.CreateWidget<WpUI::Widgets::Buttons::Button>("GO");

			pathField.ContentChangedEvent += [this, &pathField](std::string p_content) {
				pathField.content = std::filesystem::path{
					p_content
				}.make_preferred().string();

				_UpdateGoButton(pathField.content);
			};

			_UpdateGoButton({});

			openProjectButton.backgroundColor = WPUI_STYLE(WarningButton);
			openProjectButton.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
			openProjectButton.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);
			newProjectButton.backgroundColor = WPUI_STYLE(SuccessButton);
			newProjectButton.hoveredBackgroundColor = WPUI_STYLE(SuccessButtonHovered);
			newProjectButton.clickedBackgroundColor = WPUI_STYLE(SuccessButtonActive);

			openProjectButton.ClickedEvent += [this] {
				WpWindowing::Dialogs::OpenFileDialog dialog("Open project");
				dialog.AddFileType("WaspEngine Project", "*.wpproject");
				dialog.Show();

				const std::filesystem::path projectFile = dialog.GetSelectedFilePath();
				const std::filesystem::path projectFolder = projectFile.parent_path();

				if (dialog.HasSucceeded())
				{
					if (!_TryFinish({ projectFolder }))
					{
						_OnFailedToOpenCorruptedProject(projectFolder);
					}
				}
			};

			newProjectButton.ClickedEvent += [this, &pathField] {
				WpWindowing::Dialogs::SaveFileDialog dialog("New project location");
				dialog.DefineExtension("WaspEngine Project", "..");
				dialog.Show();
				if (dialog.HasSucceeded())
				{
					std::string selectedFile = dialog.GetSelectedFilePath();

					if (selectedFile.ends_with(".."))
					{
						selectedFile.erase(selectedFile.size() - 2);
					}

					pathField.content = selectedFile;

					_UpdateGoButton(pathField.content);
				}
			};

			m_goButton->ClickedEvent += [this, &pathField] {
				const std::filesystem::path path = pathField.content;

				if (!Utils::ProjectManagement::CreateProject(path) || !_TryFinish({ path }))
				{
					_OnFailedToCreateProject(path);
				}
			};

			openProjectButton.lineBreak = false;
			newProjectButton.lineBreak = false;
			pathField.lineBreak = false;

			CreateWidget<WpUI::Widgets::Layout::Spacing>();
			CreateWidget<WpUI::Widgets::Visual::Separator>();
			CreateWidget<WpUI::Widgets::Layout::Spacing>();

			auto& columns = CreateWidget<WpUI::Widgets::Layout::Columns<2>>();

			columns.widths = { -1, 0 };

			// Sanitize the project registry before displaying it, so we avoid showing
			// corrupted/deleted projects.
			Utils::ProjectManagement::SanitizeProjectRegistry();
			const auto registeredProjects = Utils::ProjectManagement::GetRegisteredProjects();

			for (const auto& project : registeredProjects)
			{
				auto& text = columns.CreateWidget<WpUI::Widgets::Texts::Text>(project.string());
				auto& actions = columns.CreateWidget<WpUI::Widgets::Layout::Group>();
				auto& openButton = actions.CreateWidget<WpUI::Widgets::Buttons::Button>("Open");
				auto& deleteButton = actions.CreateWidget<WpUI::Widgets::Buttons::Button>("Delete");

				openButton.backgroundColor = WPUI_STYLE(WarningButton);
				openButton.hoveredBackgroundColor = WPUI_STYLE(WarningButtonHovered);
				openButton.clickedBackgroundColor = WPUI_STYLE(WarningButtonActive);
				deleteButton.backgroundColor = WPUI_STYLE(DangerButton);
				deleteButton.hoveredBackgroundColor = WPUI_STYLE(DangerButtonHovered);
				deleteButton.clickedBackgroundColor = WPUI_STYLE(DangerButtonActive);

				openButton.ClickedEvent += [this, &text, &actions, project] {
					if (!_TryFinish({ project }))
					{
						text.Destroy();
						actions.Destroy();
						_OnFailedToOpenCorruptedProject(project);
					}
				};

			deleteButton.ClickedEvent += [this, &text, &actions, project] {
				text.Destroy();
				actions.Destroy();
				Utils::ProjectManagement::UnregisterProject(project);
			};

			openButton.lineBreak = false;
			}
		}
		
		std::optional<ProjectHubResult> GetResult() const
		{
			return m_result;
		}

		void Draw() override
		{
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 50.f, 50.f });
			WpUI::Panels::PanelWindow::Draw();
			ImGui::PopStyleVar(1);
		}

	private:
		void _UpdateGoButton(const std::string& p_path)
		{
			const bool validPath = !p_path.empty();
			m_goButton->backgroundColor = validPath ? WPUI_STYLE(SuccessButton) : WPUI_STYLE(Button);
			m_goButton->hoveredBackgroundColor = validPath ? WPUI_STYLE(SuccessButtonHovered) : WPUI_STYLE(ButtonHovered);
			m_goButton->clickedBackgroundColor = validPath ? WPUI_STYLE(SuccessButtonActive) : WPUI_STYLE(ButtonActive);
			m_goButton->disabled = !validPath;
		}

		void _OnFailedToOpenCorruptedProject(const std::filesystem::path& p_projectPath)
		{
			Utils::ProjectManagement::UnregisterProject(p_projectPath);

			_ShowError(
				"Invalid project",
				"The selected project is invalid or corrupted.\nPlease select another project."
			);
		}

		void _OnFailedToCreateProject(const std::filesystem::path& p_projectPath)
		{
			_ShowError(
				"Project creation failed",
				"Something went wrong while creating the project.\nPlease ensure the path is valid and you have the necessary permissions."
			);
		}

		void _ShowError(const std::string& p_title, const std::string& p_message)
		{
			using namespace WpWindowing::Dialogs;

			MessageBox errorMessage(
				p_title,
				p_message,
				MessageBox::EMessageType::ERROR,
				MessageBox::EButtonLayout::OK
			);
		}

		bool _ValidateResult(ProjectHubResult& p_result)
		{
			return Utils::ProjectManagement::IsValidProjectDirectory(p_result.projectPath);
		}

		bool _TryFinish(ProjectHubResult p_result)
		{
			if (_ValidateResult(p_result))
			{
				m_result = p_result;
				Close();
				return true;
			}

			return false;
		}

	private:
		std::optional<ProjectHubResult> m_result;
		WpUI::Widgets::Buttons::Button* m_goButton = nullptr;
	};
}

WpEditor::Core::ProjectHub::ProjectHub()
{
	SetupContext();
}

std::optional<WpEditor::Core::ProjectHubResult> WpEditor::Core::ProjectHub::Run()
{
	ProjectHubPanel panel;

	m_uiManager->SetCanvas(m_canvas);
	m_canvas.AddPanel(panel);

	while (!m_window->ShouldClose())
	{
		m_device->PollEvents();
		m_uiManager->Render();
		m_window->SwapBuffers();
		m_driver->OnFrameCompleted();

		if (!panel.IsOpened())
		{
			m_window->SetShouldClose(true);
		}
	}

	return panel.GetResult();
}

void WpEditor::Core::ProjectHub::SetupContext()
{
	/* Settings */
	WpWindowing::Settings::DeviceSettings deviceSettings;
	WpWindowing::Settings::WindowSettings windowSettings;
	windowSettings.title = "Wasp - Project Hub";
	windowSettings.width = 1000;
	windowSettings.height = 580;
	windowSettings.maximized = false;
	windowSettings.resizable = false;
	windowSettings.decorated = true;

	/* Window creation */
	m_device = std::make_unique<WpWindowing::Context::Device>(deviceSettings);
	m_window = std::make_unique<WpWindowing::Window>(*m_device, windowSettings);
	m_window->MakeCurrentContext();

	auto [monWidth, monHeight] = m_device->GetMonitorSize();
	auto [winWidth, winHeight] = m_window->GetSize();
	m_window->SetPosition(monWidth / 2 - winWidth / 2, monHeight / 2 - winHeight / 2);

	/* Graphics context creation */
	WpRendering::Settings::DriverSettings driverSettings;
	driverSettings.debugMode = false;
	driverSettings.window = m_window.get();
	/* The hub and the editor share the cache file: the pipelines compiled here
	 * are the same ones the editor reuses */
	driverSettings.pipelineCachePath = WpEditor::Utils::FileSystem::kPipelineCacheFilePath.string();
	m_driver = std::make_unique<WpRendering::Context::Driver>(driverSettings);

	// DPI awareness BETA option
	const auto windowContentScale = m_window->GetContentScale();
	const auto unifiedWindowContentScale = std::max(windowContentScale.first, windowContentScale.second);

	if (!Settings::EditorSettings::BetaDpiAwarenessDialogPresented.Get() && unifiedWindowContentScale > 1.0f)
	{
		Settings::EditorSettings::BetaDpiAwarenessDialogPresented.Set(true);
		const auto dpiAwarenessDialog = WpWindowing::Dialogs::MessageBox(
			"High DPI Monitor Detected",
			"Wasp has detected that you might be running the editor from a high DPI monitor.\n\n"
			"Support for automatic DPI-scaling is currently in BETA and might result in weird spacings, "
			"icon sizes, layouts, and window sizes.\n\n"
			"Do you want to enable automatic DPI scaling anyway?\n\n"
			"(You can change this setting anytime from the menu bar: Settings > Appearance)",
			WpWindowing::Dialogs::MessageBox::EMessageType::QUESTION,
			WpWindowing::Dialogs::MessageBox::EButtonLayout::YES_NO
		);
		switch (dpiAwarenessDialog.GetUserAction())
		{
			case WpWindowing::Dialogs::MessageBox::EUserAction::YES:
				Settings::EditorSettings::UIScale.Set(0);
			default: break;
		}
	}

	m_uiManager = std::make_unique<WpUI::Core::UIManager>(
		*m_window,
		static_cast<WpUI::Styling::EStyle>(WpEditor::Settings::EditorSettings::ColorTheme.Get())
	);

	const auto fontPath = std::filesystem::current_path() / "Data" / "Editor" / "Fonts" / "Roboto-Regular.ttf";

	m_uiManager->LoadFont("Roboto", fontPath, 18.0f);
	m_uiManager->UseFont("Roboto");
	const int uiScale = Settings::EditorSettings::UIScale.Get();
	m_uiManager->SetScale(uiScale == 0 ? std::nullopt : std::make_optional(uiScale / 100.0f));
	m_uiManager->EnableEditorLayoutSave(false);
	m_uiManager->EnableDocking(false);
}

