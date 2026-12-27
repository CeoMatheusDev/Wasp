/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <array>
#include <filesystem>
#include <memory>

#include <WpTools/Utils/PathParser.h>

#include <WpCore/Helpers/GUIHelpers.h>

#include <WpUI/Widgets/Texts/TextColored.h>
#include <WpUI/Widgets/Drags/DragSingleScalar.h>
#include <WpUI/Widgets/Drags/DragMultipleScalars.h>
#include <WpUI/Widgets/InputFields/InputText.h>
#include <WpUI/Widgets/InputFields/AssetField.h>
#include <WpUI/Widgets/Selection/ColorEdit.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Layout/Columns.h>
#include <WpUI/Widgets/Selection/CheckBox.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Buttons/Toggle.h>
#include <WpUI/Plugins/DDTarget.h>
#include <WpUI/Styling/Style.h>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/ResourceManagement/TextureManager.h>
#include <WpCore/ResourceManagement/ShaderManager.h>
#include <WpCore/ResourceManagement/MaterialManager.h>
#include <WpCore/ResourceManagement/SoundManager.h>

#include "WpCore/Helpers/GUIDrawer.h"

const float WpCore::Helpers::GUIDrawer::_MIN_FLOAT = -999999999.f;
const float WpCore::Helpers::GUIDrawer::_MAX_FLOAT = +999999999.f;

void WpCore::Helpers::GUIDrawer::CreateTitle(WpUI::Internal::WidgetContainer& p_root, const std::string & p_name)
{
	p_root.CreateWidget<WpUI::Widgets::Texts::TextColored>(p_name, WPUI_STYLE(InspectorTitle));
}

void WpCore::Helpers::GUIDrawer::DrawBoolean(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, bool & p_data)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Selection::CheckBox>();
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<bool>>();
	dispatcher.RegisterReference(reinterpret_cast<bool&>(p_data));
}

void WpCore::Helpers::GUIDrawer::DrawVec2(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, WpMaths::FVector2 & p_data, float p_step, float p_min, float p_max)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 2>>(GetDataType<float>(), p_min, p_max, 0.f, p_step, "", GetFormat<float>());
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 2>>>();
	dispatcher.RegisterReference(reinterpret_cast<std::array<float, 2>&>(p_data));
}

void WpCore::Helpers::GUIDrawer::DrawVec3(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, WpMaths::FVector3 & p_data, float p_step, float p_min, float p_max)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 3>>(GetDataType<float>(), p_min, p_max, 0.f, p_step, "", GetFormat<float>());
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 3>>>();
	dispatcher.RegisterReference(reinterpret_cast<std::array<float, 3>&>(p_data));
}

void WpCore::Helpers::GUIDrawer::DrawVec4(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, WpMaths::FVector4& p_data, float p_step, float p_min, float p_max)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 4>>(GetDataType<float>(), p_min, p_max, 0.f, p_step, "", GetFormat<float>());
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 4>>>();
	dispatcher.RegisterReference(reinterpret_cast<std::array<float, 4>&>(p_data));
}

namespace
{
	template <size_t N>
	requires (N == 3 || N == 4)
	void DrawHybridVecNImpl(
		WpUI::Internal::WidgetContainer& p_root,
		const std::string& p_name,
		float* p_data,
		float p_step,
		float p_min,
		float p_max)
	{
		using namespace WpUI::Widgets;
		using namespace WpUI::Plugins;

		constexpr bool kHasAlpha = N == 4;

		WpCore::Helpers::GUIDrawer::CreateTitle(p_root, p_name);

		auto& rightSide = p_root.CreateWidget<Layout::Group>();
		rightSide.horizontal = true;
		rightSide.stretchWidget = 0;

		auto& inputField = rightSide.CreateWidget<Layout::Group>();

		auto& vecWidget = inputField.CreateWidget<Drags::DragMultipleScalars<float, N>>(
			WpCore::Helpers::GUIDrawer::GetDataType<float>(), p_min, p_max, 0.f, p_step, "", WpCore::Helpers::GUIDrawer::GetFormat<float>());
		vecWidget.template AddPlugin<DataDispatcher<std::array<float, N>>>()
			.RegisterReference(reinterpret_cast<std::array<float, N>&>(*p_data));

		WpUI::Types::Color initialColor;
		if constexpr (N == 3)
			initialColor = { p_data[0], p_data[1], p_data[2] };
		else
			initialColor = { p_data[0], p_data[1], p_data[2], p_data[3] };

		auto& colorWidget = inputField.CreateWidget<Selection::ColorEdit>(kHasAlpha, initialColor);
		auto& colorDispatcher = colorWidget.AddPlugin<DataDispatcher<WpUI::Types::Color>>();
		if constexpr (N == 3)
		{
			colorDispatcher.RegisterGatherer([p_data]() -> WpUI::Types::Color { return { p_data[0], p_data[1], p_data[2] }; });
			colorDispatcher.RegisterProvider([p_data](WpUI::Types::Color c) { p_data[0] = c.r; p_data[1] = c.g; p_data[2] = c.b; });
		}
		else
		{
			colorDispatcher.RegisterReference(reinterpret_cast<WpUI::Types::Color&>(*p_data));
		}
		colorWidget.enabled = false;

		auto& toggle = rightSide.CreateWidget<Buttons::Toggle>("VEC", "COL");
		toggle.tooltip = "Toggle between vector and color display";
		toggle.neverDisabled = true;
		toggle.StateChangedEvent += [&vecWidget, &colorWidget](bool colorMode) {
			vecWidget.enabled   = !colorMode;
			colorWidget.enabled =  colorMode;
		};
	}
}

void WpCore::Helpers::GUIDrawer::DrawHybridVec3(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpMaths::FVector3& p_data, float p_step, float p_min, float p_max)
{
	DrawHybridVecNImpl<3>(p_root, p_name, &p_data.x, p_step, p_min, p_max);
}

void WpCore::Helpers::GUIDrawer::DrawHybridVec4(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpMaths::FVector4& p_data, float p_step, float p_min, float p_max)
{
	DrawHybridVecNImpl<4>(p_root, p_name, &p_data.x, p_step, p_min, p_max);
}

void WpCore::Helpers::GUIDrawer::DrawQuat(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, WpMaths::FQuaternion & p_data, float p_step, float p_min, float p_max)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 4>>(GetDataType<float>(), p_min, p_max, 0.f, p_step, "", GetFormat<float>());
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 4>>>();
	dispatcher.RegisterReference(reinterpret_cast<std::array<float, 4>&>(p_data));
}

void WpCore::Helpers::GUIDrawer::DrawString(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, std::string & p_data)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>();
	dispatcher.RegisterReference(p_data);
}

void WpCore::Helpers::GUIDrawer::DrawColor(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, WpUI::Types::Color & p_color, bool p_hasAlpha)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Selection::ColorEdit>(p_hasAlpha);
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<WpUI::Types::Color>>();
	dispatcher.RegisterReference(p_color);
}

std::string WpCore::Helpers::GUIDrawer::GetAssetDisplayName(const std::string& p_path)
{
	if (p_path.empty())
		return "";
	const std::string friendly = WpTools::Utils::PathParser::GetFriendlyPath(p_path);
	const std::string stem = friendly.empty() ? "" : std::filesystem::path(friendly).stem().string();
	if (!GUIHelpers::AssetExists(p_path))
		return stem.empty() ? "(Missing Reference)" : stem + " (Missing Reference)";
	return stem;
}

std::string WpCore::Helpers::GUIDrawer::GetAssetTooltip(const std::string& p_path)
{
	return WpTools::Utils::PathParser::GetFriendlyPath(p_path);
}

namespace
{

	/**
	* Helper to attach an asset picker to a widget's click event.
	* The picker will be available only if the callback is still alive when invoked.
	*/
	void AddSelectButton(
		WpTools::Eventing::Event<>& p_clickedEvent,
		WpTools::Utils::PathParser::EFileType p_fileType,
		std::function<void(const std::string&)> p_onSelect)
	{
		auto token = std::make_shared<bool>(true);
		p_clickedEvent += [p_fileType, p_onSelect = std::move(p_onSelect), token = std::move(token)]
		{
			std::weak_ptr<bool> weak = token;
			WpCore::Helpers::GUIHelpers::OpenAssetPicker(p_fileType, [p_onSelect, weak](const std::string& p_path)
			{
				if (!weak.expired()) p_onSelect(p_path);
			}, true, true);
		};
	}

	/**
	* Generic asset field widget for resources with drag-drop and file selection support.
	* Handles resource loading via the service locator and optional change notifications.
	*/
	template<typename TResource, typename TResourceManager>
	WpUI::Widgets::InputFields::AssetField& DrawResourceWidget(
		WpUI::Internal::WidgetContainer& p_root,
		const std::string& p_name,
		TResource*& p_data,
		WpTools::Utils::PathParser::EFileType p_fileType,
		WpTools::Eventing::Event<>* p_updateNotifier)
	{
		WpCore::Helpers::GUIDrawer::CreateTitle(p_root, p_name);

		const std::string displayedText = p_data ? p_data->path : std::string{};
		auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::AssetField>(displayedText);
		widget.iconTextureID = WpCore::Helpers::GUIHelpers::GetIconForFileType(p_fileType);
		widget.displayFormatter = &WpCore::Helpers::GUIDrawer::GetAssetDisplayName;
		widget.tooltipFormatter = &WpCore::Helpers::GUIDrawer::GetAssetTooltip;

		// Create a shared widget reference for safe access in captured lambdas
		auto widgetPtr = std::shared_ptr<WpUI::Widgets::InputFields::AssetField>(&widget, [](void*) {});

		widget.AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>("File").DataReceivedEvent +=
			[widgetPtr, &p_data, p_updateNotifier, p_fileType](auto p_receivedData)
		{
			if (WpTools::Utils::PathParser::GetFileType(p_receivedData.first) == p_fileType)
			{
				if (auto resource = WPSERVICE(TResourceManager).GetResource(p_receivedData.first); resource)
				{
					p_data = resource;
					widgetPtr->content = p_receivedData.first;
					if (p_updateNotifier)
						p_updateNotifier->Invoke();
				}
			}
		};

		AddSelectButton(widget.ClickedEvent, p_fileType, [widgetPtr, &p_data, p_updateNotifier](const std::string& p_path)
		{
			if (p_path.empty())
			{
				p_data = nullptr;
				widgetPtr->content.clear();
				if (p_updateNotifier)
					p_updateNotifier->Invoke();
				return;
			}
			if (auto resource = WPSERVICE(TResourceManager).GetResource(p_path); resource)
			{
				p_data = resource;
				widgetPtr->content = p_path;
				if (p_updateNotifier)
					p_updateNotifier->Invoke();
			}
		});

		widget.DoubleClickedEvent += [widgetPtr] { WpCore::Helpers::GUIHelpers::Open(widgetPtr->content); };

		return widget;
	}
}

WpUI::Widgets::InputFields::AssetField& WpCore::Helpers::GUIDrawer::DrawMesh(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpRendering::Resources::Model*& p_data, WpTools::Eventing::Event<>* p_updateNotifier)
{
	return DrawResourceWidget<WpRendering::Resources::Model, WpCore::ResourceManagement::ModelManager>(p_root, p_name, p_data, WpTools::Utils::PathParser::EFileType::MODEL, p_updateNotifier);
}

WpUI::Widgets::InputFields::AssetField& WpCore::Helpers::GUIDrawer::DrawTexture(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpRendering::Resources::Texture*& p_data, WpTools::Eventing::Event<>* p_updateNotifier)
{
	CreateTitle(p_root, p_name);

	auto getPreviewID = [&]() -> uint32_t
	{
		if (p_data) return p_data->GetTexture().GetID();
		auto* empty = GUIHelpers::GetEmptyTexture();
		return empty ? empty->GetTexture().GetID() : 0;
	};

	auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::AssetField>(p_data ? p_data->path : std::string{});
	widget.iconTextureID = GUIHelpers::GetIconForFileType(WpTools::Utils::PathParser::EFileType::TEXTURE);
	widget.displayFormatter = &WpCore::Helpers::GUIDrawer::GetAssetDisplayName;
	widget.tooltipFormatter = &WpCore::Helpers::GUIDrawer::GetAssetTooltip;
	widget.previewTextureID = getPreviewID();

	// Create a shared widget reference for safe access in captured lambdas
	auto widgetPtr = std::shared_ptr<WpUI::Widgets::InputFields::AssetField>(&widget, [](void*) {});

	widget.AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>("File").DataReceivedEvent +=
		[widgetPtr, &p_data, p_updateNotifier, getPreviewID](auto p_receivedData)
	{
		if (WpTools::Utils::PathParser::GetFileType(p_receivedData.first) == WpTools::Utils::PathParser::EFileType::TEXTURE)
		{
			if (auto resource = WPSERVICE(WpCore::ResourceManagement::TextureManager).GetResource(p_receivedData.first); resource)
			{
				p_data = resource;
				widgetPtr->content = p_receivedData.first;
				widgetPtr->previewTextureID = resource->GetTexture().GetID();
				if (p_updateNotifier)
					p_updateNotifier->Invoke();
			}
		}
	};

	AddSelectButton(widget.ClickedEvent, WpTools::Utils::PathParser::EFileType::TEXTURE, [widgetPtr, &p_data, p_updateNotifier, getPreviewID](const std::string& p_path)
	{
		if (p_path.empty())
		{
			p_data = nullptr;
			widgetPtr->content.clear();
			widgetPtr->previewTextureID = getPreviewID();
			if (p_updateNotifier)
				p_updateNotifier->Invoke();
			return;
		}
		if (auto resource = WPSERVICE(WpCore::ResourceManagement::TextureManager).GetResource(p_path); resource)
		{
			p_data = resource;
			widgetPtr->content = p_path;
			widgetPtr->previewTextureID = resource->GetTexture().GetID();
			if (p_updateNotifier)
				p_updateNotifier->Invoke();
		}
	});

	widget.DoubleClickedEvent += [widgetPtr] { GUIHelpers::Open(widgetPtr->content); };

	return widget;
}

WpUI::Widgets::InputFields::AssetField& WpCore::Helpers::GUIDrawer::DrawShader(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpRendering::Resources::Shader*& p_data, WpTools::Eventing::Event<>* p_updateNotifier)
{
	return DrawResourceWidget<WpRendering::Resources::Shader, WpCore::ResourceManagement::ShaderManager>(p_root, p_name, p_data, WpTools::Utils::PathParser::EFileType::SHADER, p_updateNotifier);
}

WpUI::Widgets::InputFields::AssetField& WpCore::Helpers::GUIDrawer::DrawMaterial(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpCore::Resources::Material*& p_data, WpTools::Eventing::Event<>* p_updateNotifier)
{
	return DrawResourceWidget<WpCore::Resources::Material, WpCore::ResourceManagement::MaterialManager>(p_root, p_name, p_data, WpTools::Utils::PathParser::EFileType::MATERIAL, p_updateNotifier);
}

WpUI::Widgets::InputFields::AssetField& WpCore::Helpers::GUIDrawer::DrawSound(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpAudio::Resources::Sound*& p_data, WpTools::Eventing::Event<>* p_updateNotifier)
{
	return DrawResourceWidget<WpAudio::Resources::Sound, WpCore::ResourceManagement::SoundManager>(p_root, p_name, p_data, WpTools::Utils::PathParser::EFileType::SOUND, p_updateNotifier);
}

WpUI::Widgets::InputFields::AssetField& WpCore::Helpers::GUIDrawer::DrawAsset(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::string& p_data, WpTools::Eventing::Event<>* p_updateNotifier)
{
	CreateTitle(p_root, p_name);

	const std::string displayedText = p_data;
	auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::AssetField>(displayedText);
	widget.displayFormatter = &WpCore::Helpers::GUIDrawer::GetAssetDisplayName;
	widget.tooltipFormatter = &WpCore::Helpers::GUIDrawer::GetAssetTooltip;

	// Create a shared widget reference for safe access in captured lambdas
	auto widgetPtr = std::shared_ptr<WpUI::Widgets::InputFields::AssetField>(&widget, [](void*) {});

	widget.AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>("File").DataReceivedEvent += [widgetPtr, &p_data, p_updateNotifier](auto p_receivedData)
	{
		p_data = p_receivedData.first;
		widgetPtr->content = p_receivedData.first;
		if (p_updateNotifier)
			p_updateNotifier->Invoke();
	};

	AddSelectButton(widget.ClickedEvent, WpTools::Utils::PathParser::EFileType::UNKNOWN, [widgetPtr, &p_data, p_updateNotifier](const std::string& p_path)
	{
		p_data = p_path;
		widgetPtr->content = p_path;
		if (p_updateNotifier)
			p_updateNotifier->Invoke();
	});

	widget.DoubleClickedEvent += [widgetPtr] { GUIHelpers::Open(widgetPtr->content); };

	return widget;
}

WpUI::Widgets::InputFields::AssetField& WpCore::Helpers::GUIDrawer::DrawAsset(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<std::string()> p_gatherer, std::function<void(std::string)> p_provider, WpTools::Utils::PathParser::EFileType p_fileType)
{
	CreateTitle(p_root, p_name);

	auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::AssetField>(p_gatherer());
	widget.iconTextureID = GUIHelpers::GetIconForFileType(p_fileType);
	widget.displayFormatter = &WpCore::Helpers::GUIDrawer::GetAssetDisplayName;
	widget.tooltipFormatter = &WpCore::Helpers::GUIDrawer::GetAssetTooltip;

	auto widgetPtr = std::shared_ptr<WpUI::Widgets::InputFields::AssetField>(&widget, [](void*) {});

	widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>().RegisterGatherer(p_gatherer);

	widget.AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>("File").DataReceivedEvent +=
		[widgetPtr, p_provider, p_fileType](auto p_receivedData)
	{
		const bool fileTypeMatch = p_fileType == WpTools::Utils::PathParser::EFileType::UNKNOWN
			|| WpTools::Utils::PathParser::GetFileType(p_receivedData.first) == p_fileType;

		if (fileTypeMatch)
		{
			widgetPtr->content = p_receivedData.first;
			p_provider(p_receivedData.first);
		}
	};

	auto token = std::make_shared<bool>(true);
	widget.ClickedEvent += [widgetPtr, p_provider, p_fileType, token]()
	{
		std::weak_ptr<bool> weak = token;
		GUIHelpers::OpenAssetPicker(p_fileType, [widgetPtr, p_provider, weak](const std::string& p_path)
		{
			if (!weak.expired())
			{
				widgetPtr->content = p_path;
				p_provider(p_path);
			}
		}, true, true);
	};

	widget.DoubleClickedEvent += [widgetPtr] { GUIHelpers::Open(widgetPtr->content); };

	return widget;
}

WpUI::Widgets::InputFields::AssetField& WpCore::Helpers::GUIDrawer::DrawScene(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<std::string()> p_gatherer, std::function<void(std::string)> p_provider)
{
	CreateTitle(p_root, p_name);

	auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::AssetField>(p_gatherer());
	widget.iconTextureID = GUIHelpers::GetIconForFileType(WpTools::Utils::PathParser::EFileType::SCENE);
	widget.displayFormatter = &WpCore::Helpers::GUIDrawer::GetAssetDisplayName;
	widget.tooltipFormatter = &WpCore::Helpers::GUIDrawer::GetAssetTooltip;

	// Create a shared widget reference for safe access in captured lambdas
	auto widgetPtr = std::shared_ptr<WpUI::Widgets::InputFields::AssetField>(&widget, [](void*) {});

	widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>().RegisterGatherer(p_gatherer);

	widget.AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>("File").DataReceivedEvent +=
		[widgetPtr, p_provider](auto p_receivedData)
	{
		if (WpTools::Utils::PathParser::GetFileType(p_receivedData.first) == WpTools::Utils::PathParser::EFileType::SCENE)
		{
			widgetPtr->content = p_receivedData.first;
			p_provider(p_receivedData.first);
		}
	};

	auto token = std::make_shared<bool>(true);
	widget.ClickedEvent += [widgetPtr, p_provider, token]()
	{
		std::weak_ptr<bool> weak = token;
		GUIHelpers::OpenAssetPicker(WpTools::Utils::PathParser::EFileType::SCENE, [widgetPtr, p_provider, weak](const std::string& p_path)
		{
			if (!weak.expired())
			{
				widgetPtr->content = p_path;
				p_provider(p_path);
			}
		}, true, false);
	};

	widget.DoubleClickedEvent += [widgetPtr] { GUIHelpers::Open(widgetPtr->content); };

	return widget;
}

void WpCore::Helpers::GUIDrawer::DrawBoolean(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, std::function<bool(void)> p_gatherer, std::function<void(bool)> p_provider)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Selection::CheckBox>();
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<bool>>();

	dispatcher.RegisterGatherer([p_gatherer]()
	{
		bool value = p_gatherer();
		return reinterpret_cast<bool&>(value);
	});

	dispatcher.RegisterProvider([p_provider](bool p_value)
	{
		p_provider(reinterpret_cast<bool&>(p_value));
	});
}

void WpCore::Helpers::GUIDrawer::DrawVec2(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, std::function<WpMaths::FVector2(void)> p_gatherer, std::function<void(WpMaths::FVector2)> p_provider, float p_step, float p_min, float p_max)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 2>>(GetDataType<float>(), p_min, p_max, 0.f, p_step, "", GetFormat<float>());
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 2>>>();
	
	dispatcher.RegisterGatherer([p_gatherer]()
	{
		WpMaths::FVector2 value = p_gatherer();
		return reinterpret_cast<const std::array<float, 2>&>(value);
	});

	dispatcher.RegisterProvider([p_provider](std::array<float, 2> p_value)
	{
		p_provider(reinterpret_cast<WpMaths::FVector2&>(p_value));
	});
}

void WpCore::Helpers::GUIDrawer::DrawVec3(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, std::function<WpMaths::FVector3(void)> p_gatherer, std::function<void(WpMaths::FVector3)> p_provider, float p_step, float p_min, float p_max)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 3>>(GetDataType<float>(), p_min, p_max, 0.f, p_step, "", GetFormat<float>());
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 3>>>();

	dispatcher.RegisterGatherer([p_gatherer]()
	{
		WpMaths::FVector3 value = p_gatherer();
		return reinterpret_cast<const std::array<float, 3>&>(value);
	});

	dispatcher.RegisterProvider([p_provider](std::array<float, 3> p_value)
	{
		p_provider(reinterpret_cast<WpMaths::FVector3&>(p_value));
	});
}

void WpCore::Helpers::GUIDrawer::DrawVec4(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, std::function<WpMaths::FVector4(void)> p_gatherer, std::function<void(WpMaths::FVector4)> p_provider, float p_step, float p_min, float p_max)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 4>>(GetDataType<float>(), p_min, p_max, 0.f, p_step, "", GetFormat<float>());
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 4>>>();
	
	dispatcher.RegisterGatherer([p_gatherer]()
	{
		WpMaths::FVector4 value = p_gatherer();
		return reinterpret_cast<const std::array<float, 4>&>(value);
	});

	dispatcher.RegisterProvider([p_provider](std::array<float, 4> p_value)
	{
		p_provider(reinterpret_cast<WpMaths::FVector4&>(p_value));
	});
}

void WpCore::Helpers::GUIDrawer::DrawQuat(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, std::function<WpMaths::FQuaternion(void)> p_gatherer, std::function<void(WpMaths::FQuaternion)> p_provider, float p_step, float p_min, float p_max)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Drags::DragMultipleScalars<float, 4>>(GetDataType<float>(), p_min, p_max, 0.f, p_step, "", GetFormat<float>());
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::array<float, 4>>>();
	
	dispatcher.RegisterGatherer([p_gatherer]()
	{
		WpMaths::FQuaternion value = p_gatherer();
		return reinterpret_cast<const std::array<float, 4>&>(value);
	});

	dispatcher.RegisterProvider([&dispatcher, p_provider](std::array<float, 4> p_value)
	{
		p_provider(WpMaths::FQuaternion::Normalize(reinterpret_cast<WpMaths::FQuaternion&>(p_value)));
	});
}

void WpCore::Helpers::GUIDrawer::DrawDDString(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name,
	std::function<std::string()> p_gatherer, std::function<void(std::string)> p_provider,
	const std::string& p_identifier)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>();
	dispatcher.RegisterGatherer(p_gatherer);
	dispatcher.RegisterProvider(p_provider);

	auto& ddTarget = widget.AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>(p_identifier);
	ddTarget.DataReceivedEvent += [&widget, &dispatcher](std::pair<std::string, WpUI::Widgets::Layout::Group*> p_data)
	{
		widget.content = p_data.first;
		dispatcher.NotifyChange();
	};
}

void WpCore::Helpers::GUIDrawer::DrawString(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, std::function<std::string(void)> p_gatherer, std::function<void(std::string)> p_provider)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>();
	dispatcher.RegisterGatherer(p_gatherer);
	dispatcher.RegisterProvider(p_provider);
}

void WpCore::Helpers::GUIDrawer::DrawReadOnlyString(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<std::string(void)> p_gatherer)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
	widget.disabled = true;
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>();
	dispatcher.RegisterGatherer(p_gatherer);
}

void WpCore::Helpers::GUIDrawer::DrawColor(WpUI::Internal::WidgetContainer & p_root, const std::string & p_name, std::function<WpUI::Types::Color(void)> p_gatherer, std::function<void(WpUI::Types::Color)> p_provider, bool p_hasAlpha)
{
	CreateTitle(p_root, p_name);
	auto& widget = p_root.CreateWidget<WpUI::Widgets::Selection::ColorEdit>(p_hasAlpha);
	auto& dispatcher = widget.AddPlugin<WpUI::Plugins::DataDispatcher<WpUI::Types::Color>>();
	dispatcher.RegisterGatherer(p_gatherer);
	dispatcher.RegisterProvider(p_provider);
}

WpUI::Widgets::InputFields::InputText& WpCore::Helpers::GUIDrawer::DrawSearchBar(WpUI::Internal::WidgetContainer& p_root, uint32_t p_searchIconTextureID)
{
	auto& searchBar = p_root.CreateWidget<WpUI::Widgets::InputFields::InputText>();
	searchBar.fullWidth = true;
	searchBar.iconTextureID = p_searchIconTextureID;
	return searchBar;
}
