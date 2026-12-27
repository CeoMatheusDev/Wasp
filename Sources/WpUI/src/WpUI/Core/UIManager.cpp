/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpDebug/Logger.h"
#include <WpDebug/Assertion.h>
#include <WpRendering/Context/Driver.h>
#include <WpUI/Core/UIManager.h>
#include <WpUI/Internal/Converter.h>
#include <WpUI/Styling/Style.h>
#include <WpWindowing/Window.h>

#include <format>

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_vulkan.h>
#include <optional>

WpUI::Core::UIManager::UIManager(WpWindowing::Window& p_window, Styling::EStyle p_style) :
	m_window(p_window)
{
	ImGui::CreateContext();

	ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true; /* Disable moving windows by dragging another thing than the title bar */
	EnableDocking(false);

	ApplyStyle(p_style);

	// SDL3 + Vulkan backends. The Vulkan device objects come from the
	// rendering driver, which must be created before the UI manager.
	auto* driver = WpRendering::Context::Driver::GetInstance();
	WPASSERT(driver != nullptr, "Cannot initialize ImGui Vulkan backend without a valid Driver instance");

	ImGui_ImplSDL3_InitForVulkan(m_window.GetSdlWindow());

	ImGui_ImplVulkan_InitInfo initInfo = {};
	initInfo.ApiVersion = VK_API_VERSION_1_2;
	initInfo.Instance = driver->GetVkInstance();
	initInfo.PhysicalDevice = driver->GetVkPhysicalDevice();
	initInfo.Device = driver->GetVkDevice();
	initInfo.QueueFamily = driver->GetQueueFamily();
	initInfo.Queue = driver->GetVkQueue();
	initInfo.DescriptorPool = driver->GetDescriptorPool();
	initInfo.MinImageCount = 2;
	initInfo.ImageCount = driver->GetSwapchainImageCount();
	initInfo.PipelineInfoMain.RenderPass = driver->GetBackbufferRenderPass();
	initInfo.PipelineInfoMain.Subpass = 0;
	initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
	initInfo.UseDynamicRendering = false;
	initInfo.Allocator = nullptr;
	initInfo.CheckVkResultFn = [](VkResult err) {
		if (err != VK_SUCCESS)
			WPLOG_ERROR(std::format("ImGui Vulkan backend error: {}", static_cast<int>(err)));
	};

	ImGui_ImplVulkan_Init(&initInfo);

	/* Forward every SDL event to ImGui before it reaches the windows.
	 * The callback deliberately never consumes the event (always returns
	 * false): ImGui_ImplSDL3_ProcessEvent returns true for virtually every
	 * mouse/keyboard event, and swallowing them here would starve the
	 * engine's own Window/InputManager dispatch (IsKeyPressed, cursor
	 * motion, ...). Following the ImGui backend guidance instead, both
	 * ImGui and the engine receive every event; application code that must
	 * not react while the UI is capturing input checks
	 * ImGui::GetIO().WantCaptureMouse / WantCaptureKeyboard. */
	m_window.GetDevice().SetEventPreprocessCallback([](const SDL_Event& p_event)
	{
		ImGui_ImplSDL3_ProcessEvent(&p_event);
		return false;
	});

	m_contentScaleChangedListener = m_window.ContentScaleChangedEvent += [this](float x, float y) {
		if (m_dpiAware)
		{
			SetScale(); // Recompute scale based on content scale
		}
	};
}

WpUI::Core::UIManager::~UIManager()
{
	m_window.ContentScaleChangedEvent -= m_contentScaleChangedListener;

	m_window.GetDevice().SetEventPreprocessCallback(nullptr);
	Internal::Converter::ReleaseAllImTextureIDs();

	ImGui_ImplVulkan_Shutdown();
	ImGui_ImplSDL3_Shutdown();

	/* ImGui_ImplSDL3_InitForVulkan() fills the main viewport handles
	 * (PlatformHandle/PlatformHandleRaw) when the backend is initialized, but
	 * ImGui_ImplSDL3_Shutdown() does not clear them. ImGui::Shutdown(), called
	 * by DestroyContext(), asserts that every viewport was released, so the
	 * platform windows must be destroyed explicitly, as the ImGui
	 * documentation requires. */
	ImGui::DestroyPlatformWindows();

	if (ImGuiViewport* mainViewport = ImGui::GetMainViewport())
	{
		mainViewport->PlatformHandleRaw = nullptr;
	}

	ImGui::DestroyContext();
}

void WpUI::Core::UIManager::ApplyStyle(Styling::EStyle p_style)
{
	m_currentStyle = p_style;

	auto& style = Styling::Style::Get();
	using enum Styling::EStyle;
	switch (p_style)
	{
	case IM_CLASSIC_STYLE: style.ApplyImClassicStyle();   break;
	case IM_DARK_STYLE:    style.ApplyImDarkStyle();      break;
	case IM_LIGHT_STYLE:   style.ApplyImLightStyle();     break;
	case DUNE_DARK:        style.ApplyDuneDarkStyle();    break;
	case DEFAULT_DARK:     style.ApplyDefaultDarkStyle(); break;
	case EVEN_DARKER:      style.ApplyEvenDarkerStyle();  break;
	}

	style.ApplyToImGui(m_scale);
}

bool WpUI::Core::UIManager::LoadFont(const std::string& p_id, const std::filesystem::path& p_path, std::optional<float> p_fontSize)
{
	if (m_fonts.find(p_id) == m_fonts.end())
	{
		auto& io = ImGui::GetIO();
		const auto utf8Path = p_path.u8string();
		ImFont* fontInstance = io.Fonts->AddFontFromFileTTF(
			reinterpret_cast<const char*>(utf8Path.c_str()),
			p_fontSize.value_or(0.0f)
		);

		if (fontInstance)
		{
			m_fonts[p_id] = fontInstance;
			return true;
		}
	}
	
	return false;
}

bool WpUI::Core::UIManager::UnloadFont(const std::string & p_id)
{
	if (m_fonts.find(p_id) != m_fonts.end())
	{
		m_fonts.erase(p_id);
		return true;
	}

	return false;
}

bool WpUI::Core::UIManager::UseFont(const std::string & p_id)
{
	auto foundFont = m_fonts.find(p_id);

	if (foundFont != m_fonts.end())
	{
		ImGui::GetIO().FontDefault = foundFont->second;
		return true;
	}

	return false;
}

void WpUI::Core::UIManager::UseDefaultFont()
{
	ImGui::GetIO().FontDefault = nullptr;
}

void WpUI::Core::UIManager::SetScale(std::optional<float> p_scale)
{
	m_dpiAware = !p_scale.has_value();

	if (m_dpiAware)
	{
		const auto contentScale = m_window.GetContentScale();
		m_scale = std::max(contentScale.first, contentScale.second);
	}
	else
	{
		m_scale = p_scale.value();
	}

	if (m_scale < 1.0f)
	{
		WPLOG_WARNING("UI scale values lower than 1.0f are not supported!");
		m_scale = 1.0f;
	}

	ApplyStyle(m_currentStyle);
}

float WpUI::Core::UIManager::GetScale() const
{
	return m_scale;
}

void WpUI::Core::UIManager::EnableEditorLayoutSave(bool p_value)
{
	if (p_value)
		ImGui::GetIO().IniFilename = m_layoutSaveFilename.c_str();
	else
		ImGui::GetIO().IniFilename = nullptr;
}

bool WpUI::Core::UIManager::IsEditorLayoutSaveEnabled() const
{
	return ImGui::GetIO().IniFilename != nullptr;
}

void WpUI::Core::UIManager::SetEditorLayoutSaveFilename(const std::string & p_filename)
{
	m_layoutSaveFilename = p_filename;
	if (IsEditorLayoutSaveEnabled())
		ImGui::GetIO().IniFilename = m_layoutSaveFilename.c_str();
}

void WpUI::Core::UIManager::SetEditorLayoutAutosaveFrequency(float p_frequency)
{
	ImGui::GetIO().IniSavingRate = p_frequency;
}

float WpUI::Core::UIManager::GetEditorLayoutAutosaveFrequency() const
{
	return ImGui::GetIO().IniSavingRate;
}

void WpUI::Core::UIManager::EnableMouse(bool p_value)
{
	if (p_value)
		ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
	else
		ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouse;
}

void WpUI::Core::UIManager::EnableDocking(bool p_value)
{
	m_dockingState = p_value;

	if (p_value)
		ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	else
		ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_DockingEnable;
}

void WpUI::Core::UIManager::ResetLayout(const std::string& p_config) const
{
	ImGui::LoadIniSettingsFromDisk(p_config.c_str());
}

void WpUI::Core::UIManager::SaveLayout(const std::string& p_path) const
{
	ImGui::SaveIniSettingsToDisk(p_path.c_str());
}

bool WpUI::Core::UIManager::IsDockingEnabled() const
{
	return m_dockingState;
}

void WpUI::Core::UIManager::SetCanvas(Modules::Canvas& p_canvas)
{
	RemoveCanvas();

	m_currentCanvas = &p_canvas;
}

void WpUI::Core::UIManager::RemoveCanvas()
{
	m_currentCanvas = nullptr;
}

void WpUI::Core::UIManager::Render()
{
	if (m_currentCanvas)
	{
		m_currentCanvas->Draw();

		if (auto* driver = WpRendering::Context::Driver::GetInstance())
		{
			// Make sure a frame command buffer is recording even when no
			// renderer/view started one this tick (e.g. the Project Hub).
			if (driver->GetCommandBuffer() != VK_NULL_HANDLE)
			{
				bool isRecordingFrame = false;
				if (auto commandBuffer = driver->GetRecordCommandBuffer(isRecordingFrame))
				{
					driver->EnsureRenderPassStarted();
					ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);
				}
			}
		}
	}
}

