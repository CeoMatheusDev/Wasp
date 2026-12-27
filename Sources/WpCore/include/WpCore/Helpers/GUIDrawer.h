/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <functional>
#include <string>

#include <WpTools/Utils/PathParser.h>

#include <WpMaths/FVector2.h>
#include <WpMaths/FVector3.h>
#include <WpMaths/FVector4.h>
#include <WpMaths/FQuaternion.h>

#include <WpUI/Internal/WidgetContainer.h>
#include <WpUI/Widgets/Texts/Text.h>
#include <WpUI/Widgets/Drags/DragSingleScalar.h>
#include <WpUI/Widgets/Drags/DragMultipleScalars.h>
#include <WpUI/Widgets/InputFields/InputText.h>
#include <WpUI/Widgets/InputFields/AssetField.h>
#include <WpUI/Types/Color.h>

namespace WpCore::Resources
{
	class Material;
}

namespace WpAudio::Resources
{
	class Sound;
}

namespace WpRendering::Resources
{
	class Model;
	class Shader;
	class Texture;
}

namespace WpCore::Helpers
{
	/**
	* Provides helpers to draw UI elements for common data types and asset resources.
	*/
	class GUIDrawer
	{
	public:
		static const float _MIN_FLOAT;
		static const float _MAX_FLOAT;

		static void CreateTitle(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name);
	
		template <typename T>
		static void DrawScalar(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, T& p_data, float p_step = 1.f, T p_min = std::numeric_limits<T>::min(), T p_max = std::numeric_limits<T>::max());
		static void DrawBoolean(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, bool& p_data);
		static void DrawVec2(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpMaths::FVector2& p_data, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawVec3(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpMaths::FVector3& p_data, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawVec4(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpMaths::FVector4& p_data, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawHybridVec3(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpMaths::FVector3& p_data, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawHybridVec4(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpMaths::FVector4& p_data, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawQuat(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpMaths::FQuaternion& p_data, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawString(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::string& p_data);
		static void DrawColor(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpUI::Types::Color& p_color, bool p_hasAlpha = false);
		static WpUI::Widgets::InputFields::AssetField& DrawMesh(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpRendering::Resources::Model*& p_data, WpTools::Eventing::Event<>* p_updateNotifier = nullptr);
		static WpUI::Widgets::InputFields::AssetField& DrawTexture(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpRendering::Resources::Texture*& p_data, WpTools::Eventing::Event<>* p_updateNotifier = nullptr);
		static WpUI::Widgets::InputFields::AssetField& DrawShader(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpRendering::Resources::Shader*& p_data, WpTools::Eventing::Event<>* p_updateNotifier = nullptr);
		static WpUI::Widgets::InputFields::AssetField& DrawMaterial(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpCore::Resources::Material*& p_data, WpTools::Eventing::Event<>* p_updateNotifier = nullptr);
		static WpUI::Widgets::InputFields::AssetField& DrawSound(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, WpAudio::Resources::Sound*& p_data, WpTools::Eventing::Event<>* p_updateNotifier = nullptr);
		static WpUI::Widgets::InputFields::AssetField& DrawAsset(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::string& p_data, WpTools::Eventing::Event<>* p_updateNotifier = nullptr);
		static WpUI::Widgets::InputFields::AssetField& DrawAsset(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<std::string()> p_gatherer, std::function<void(std::string)> p_provider, WpTools::Utils::PathParser::EFileType p_fileType = WpTools::Utils::PathParser::EFileType::UNKNOWN);

		/** Returns the display stem (filename without extension) for an asset path */
		static std::string GetAssetDisplayName(const std::string& p_path);

		/** Returns the friendly (project-relative) path for an asset, suitable as a tooltip */
		static std::string GetAssetTooltip(const std::string& p_path);

		static WpUI::Widgets::InputFields::AssetField& DrawScene(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<std::string()> p_gatherer, std::function<void(std::string)> p_provider);

		/**
		* Creates a full-width search bar with an optional search icon
		* @param p_root
		* @param p_searchIconTextureID
		*/
		static WpUI::Widgets::InputFields::InputText& DrawSearchBar(WpUI::Internal::WidgetContainer& p_root, uint32_t p_searchIconTextureID = 0);

		template <typename T>
		static void DrawScalar(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<T(void)> p_gatherer, std::function<void(T)> p_provider, float p_step = 1.f, T p_min = std::numeric_limits<T>::min(), T p_max = std::numeric_limits<T>::max());
		static void DrawBoolean(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<bool(void)> p_gatherer, std::function<void(bool)> p_provider);
		static void DrawVec2(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<WpMaths::FVector2(void)> p_gatherer, std::function<void(WpMaths::FVector2)> p_provider, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawVec3(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<WpMaths::FVector3(void)> p_gatherer, std::function<void(WpMaths::FVector3)> p_provider, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawVec4(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<WpMaths::FVector4(void)> p_gatherer, std::function<void(WpMaths::FVector4)> p_provider, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawQuat(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<WpMaths::FQuaternion(void)> p_gatherer, std::function<void(WpMaths::FQuaternion)> p_provider, float p_step = 1.f, float p_min = _MIN_FLOAT, float p_max = _MAX_FLOAT);
		static void DrawDDString(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<std::string(void)> p_gatherer, std::function<void(std::string)> p_provider, const std::string& p_identifier);
		static void DrawString(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<std::string(void)> p_gatherer, std::function<void(std::string)> p_provider);
		static void DrawReadOnlyString(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<std::string(void)> p_gatherer);
		static void DrawColor(WpUI::Internal::WidgetContainer& p_root, const std::string& p_name, std::function<WpUI::Types::Color(void)> p_gatherer, std::function<void(WpUI::Types::Color)> p_provider, bool p_hasAlpha = false);

		template <typename T>
		static ImGuiDataType_ GetDataType();

		template <typename T>
		static std::string GetFormat();
	};
}

#include "WpCore/Helpers/GUIDrawer.inl"
