/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <format>

#include <WpRendering/Graphics/Texture.h>

#include <WpCore/Global/ServiceLocator.h>
#include <WpDebug/Assertion.h>
#include <WpDebug/Logger.h>
#include <WpEditor/Panels/TextureDebugger.h>
#include <WpRendering/Utils/ResourceTracking.h>
#include <WpTools/Utils/EnumMapper.h>

template <>
struct WpTools::Utils::MappingFor<WpEditor::Panels::EScaleMode, std::string>
{
	static constexpr char one_to_one[] = "1:1";
	static constexpr char percentage_5[] = "5%";
	static constexpr char percentage_10[] = "10%";
	static constexpr char percentage_25[] = "25%";
	static constexpr char percentage_50[] = "50%";
	static constexpr char percentage_100[] = "100%";
	static constexpr char percentage_200[] = "200%";
	static constexpr char percentage_400[] = "400%";
	static constexpr char percentage_800[] = "800%";

	using enum WpEditor::Panels::EScaleMode;
	using type = std::tuple<
		EnumValuePair<ONE_TO_ONE, one_to_one>,
		EnumValuePair<PERCENTAGE_5, percentage_5>,
		EnumValuePair<PERCENTAGE_10, percentage_10>,
		EnumValuePair<PERCENTAGE_25, percentage_25>,
		EnumValuePair<PERCENTAGE_50, percentage_50>,
		EnumValuePair<PERCENTAGE_100, percentage_100>,
		EnumValuePair<PERCENTAGE_200, percentage_200>,
		EnumValuePair<PERCENTAGE_400, percentage_400>,
		EnumValuePair<PERCENTAGE_800, percentage_800>
	>;
};

template <>
struct WpTools::Utils::MappingFor<WpEditor::Panels::EScaleMode, float>
{
	using enum WpEditor::Panels::EScaleMode;
	using type = std::tuple<
		EnumValuePair<PERCENTAGE_5, 0.05f>,
		EnumValuePair<PERCENTAGE_10, 0.1f>,
		EnumValuePair<PERCENTAGE_25, 0.25f>,
		EnumValuePair<PERCENTAGE_50, 0.5f>,
		EnumValuePair<PERCENTAGE_100, 1.0f>,
		EnumValuePair<PERCENTAGE_200, 2.0f>,
		EnumValuePair<PERCENTAGE_400, 4.0f>,
		EnumValuePair<PERCENTAGE_800, 8.0f>
	>;
};

namespace
{
	void AddOption(WpUI::Widgets::Selection::ComboBox& p_selector, const WpRendering::Graphics::Texture& p_texture)
	{
		const auto id = p_texture.GetID();
		p_selector.choices[id] = std::format(
			"Texture {}: {}",
			id,
			p_texture.GetDebugName()
		);
	}

	float CalculateOneToOneScale(const WpMaths::FVector2& p_windowSize, const WpRendering::Graphics::Texture& p_texture)
	{
		constexpr float kPanelImageMarginX = 45.0f;
		constexpr float kPanelImageMarginY = 120.0f; // Based on the size of the settings above the image

		const auto& texDesc = p_texture.GetDesc();
		float safeSizeX = p_windowSize.x - kPanelImageMarginX;
		float safeSizeY = p_windowSize.y - kPanelImageMarginY;

		return std::min(safeSizeX / texDesc.width, safeSizeY / texDesc.height);
	}

	WpMaths::FVector2 CalculateImageSize(WpEditor::Panels::EScaleMode p_mode, const WpMaths::FVector2& p_windowSize, const WpRendering::Graphics::Texture& p_texture)
	{
		if (!p_texture.IsValid()) { return WpMaths::FVector2::Zero; }

		const float scale =
			p_mode == WpEditor::Panels::EScaleMode::ONE_TO_ONE ?
			CalculateOneToOneScale(p_windowSize, p_texture) :
			WpTools::Utils::ToValueImpl<WpEditor::Panels::EScaleMode, float>(p_mode);

		return {
			p_texture.GetDesc().width * scale,
			p_texture.GetDesc().height * scale
		};
	}

	bool IsValidTexture(const WpRendering::Graphics::Texture* p_texture)
	{
		return
			p_texture != nullptr &&
			p_texture->GetID() != 0 &&
			// Only 2D textures are supported in the debugger
			p_texture->GetType() == WpRendering::Types::ETextureType::TEXTURE_2D;
	}
}

namespace WpEditor::Panels 
{
	TextureDebugger::TextureDebugger(
		const std::string& p_title,
		bool p_opened,
		const WpUI::Settings::PanelWindowSettings& p_windowSettings
	) :
		PanelWindow(p_title, p_opened, p_windowSettings),
		m_image(CreateWidget<WpUI::Widgets::Visual::Image>(0, WpMaths::FVector2::Zero)),
		m_textureSelector(CreateWidget<WpUI::Widgets::Selection::ComboBox>()),
		m_scaleSelector(CreateWidget<WpUI::Widgets::Selection::ComboBox>())
	{
		allowHorizontalScrollbar = true;

		constexpr int kNoneTextureID = 0;

		m_textureSelector.choices = { {kNoneTextureID, "None"} };

		for (auto& textureID : WpRendering::Utils::ResourceTracking::GetTextureIDs())
		{
			if (auto texture = WpRendering::Utils::ResourceTracking::GetTexture(textureID); texture.has_value())
			{
				if (IsValidTexture(&texture.value()))
				{
					AddOption(m_textureSelector, texture.value());
				}
			}
		}

		m_textureSelector.ValueChangedEvent += [this](int p_selectedTextureID)
		{
			if (p_selectedTextureID == kNoneTextureID)
			{
				m_image.textureID = { 0U };
				m_image.size = WpMaths::FVector2::Zero;
			}
			else
			{
				if (auto texture = WpRendering::Utils::ResourceTracking::GetTexture(p_selectedTextureID))
				{
					m_selectedTexture = texture;
					m_image.textureID = { texture->GetID() };
					m_image.size = CalculateImageSize(m_scaleMode, GetSize(), texture.value());
				}
			}
		};

		// Selecting the last texture, by default
		if (m_textureSelector.choices.size() > 1ULL)
		{
			m_textureSelector.currentChoice = static_cast<int>(m_textureSelector.choices.size() - 1ULL);
			m_textureSelector.ValueChangedEvent.Invoke(m_textureSelector.currentChoice);
		}

		m_creationListenerID = WpRendering::Utils::ResourceTracking::TextureAddedEvent += [this](const auto& p_desc)
		{
			if (IsValidTexture(p_desc.texture))
			{
				AddOption(m_textureSelector, *p_desc.texture);
			}
		};

		m_destructionListenerID = WpRendering::Utils::ResourceTracking::TextureRemovedEvent += [this](const auto& p_desc)
		{
			if (p_desc.id != 0)
			{
				m_textureSelector.choices.erase(p_desc.id);
				if (m_textureSelector.currentChoice == p_desc.id)
				{
					m_textureSelector.currentChoice = 0;
					m_textureSelector.ValueChangedEvent.Invoke(0);
					m_selectedTexture = std::nullopt;
				}
			}
		};

		auto scaleEntry = [](auto p_mode) {
			return std::pair{
				static_cast<int>(p_mode),
				WpTools::Utils::ToValueImpl<EScaleMode, std::string>(p_mode)
			};
		};

		using enum EScaleMode;
		m_scaleSelector.choices = {
			scaleEntry(ONE_TO_ONE),
			scaleEntry(PERCENTAGE_5),
			scaleEntry(PERCENTAGE_10),
			scaleEntry(PERCENTAGE_25),
			scaleEntry(PERCENTAGE_50),
			scaleEntry(PERCENTAGE_100),
			scaleEntry(PERCENTAGE_200),
			scaleEntry(PERCENTAGE_400),
			scaleEntry(PERCENTAGE_800)
		};
		m_scaleSelector.currentChoice = 0;
		m_scaleSelector.ValueChangedEvent += [this](int p_selectedScale) {
			m_scaleMode = static_cast<EScaleMode>(p_selectedScale);
			// Reset the image size if no texture is selected
			if (m_selectedTexture)
			{
				m_image.size = CalculateImageSize(m_scaleMode, GetSize(), m_selectedTexture.value());
			}
			else
			{
				m_image.size = WpMaths::FVector2::Zero;
			}
		};
	}

	TextureDebugger::~TextureDebugger()
	{
		WpRendering::Utils::ResourceTracking::TextureAddedEvent -= m_creationListenerID;
		WpRendering::Utils::ResourceTracking::TextureRemovedEvent -= m_destructionListenerID;
	}

	void TextureDebugger::Update(float p_deltaTime)
	{
		if (m_selectedTexture)
		{
			m_image.size = CalculateImageSize(m_scaleMode, GetSize(), m_selectedTexture.value());
		}
	}
}
