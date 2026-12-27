/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <format>
#include <ranges>

#include <tracy/Tracy.hpp>

#include <WpDebug/Assertion.h>
#include <WpRendering/Resources/Shader.h>

namespace
{
	void ValidateVariants(const WpRendering::Resources::Shader::Variants& p_variants)
	{
		WPASSERT(p_variants.contains({}), "Missing default pass.");
		WPASSERT(p_variants.at({}).size() > 0 && p_variants.at({}).contains({}), "Missing default program.");
	}
}

WpRendering::Graphics::ShaderProgram& WpRendering::Resources::Shader::GetVariant(std::optional<const std::string_view> p_pass, const Data::FeatureSet& p_featureSet)
{
	ZoneScoped;

	const std::string pass{ p_pass.value_or("") };

	auto passIt = m_variants.find(pass);
	if (passIt == m_variants.end())
	{
		auto defaultPassIt = m_variants.find("");
		WPASSERT(defaultPassIt != m_variants.end() && defaultPassIt->second.contains({}), "No default program found for the default pass");
		return *defaultPassIt->second.at({});
	}

	auto featureIt = passIt->second.find(p_featureSet);
	if (featureIt == passIt->second.end())
	{
		auto defaultFeatureIt = passIt->second.find({});
		WPASSERT(defaultFeatureIt != passIt->second.end(), std::format("No default program found for pass: {}", pass));
		return *defaultFeatureIt->second;
	}

	return *featureIt->second;
}

const WpRendering::Data::FeatureSet& WpRendering::Resources::Shader::GetFeatures() const
{
	return m_features;
}

const WpRendering::Data::FeatureSet& WpRendering::Resources::Shader::GetEngineFeatures() const
{
	return m_engineFeatures;
}

const std::unordered_set<std::string>& WpRendering::Resources::Shader::GetPasses() const
{
	return m_passes;
}

WpRendering::Resources::Shader::Shader(
	const std::string p_path,
	Variants&& p_variants,
	Data::FeatureSet p_engineFeatures
) : path(p_path)
{
	SetVariants(std::move(p_variants), std::move(p_engineFeatures));
}

void WpRendering::Resources::Shader::SetVariants(Variants&& p_variants, Data::FeatureSet p_engineFeatures)
{
	ValidateVariants(p_variants);
	m_variants = std::move(p_variants);
	m_engineFeatures = std::move(p_engineFeatures);

	m_passes.clear();
	m_features.clear();

	// Find all passes & user features based on the compiled variants (engine features are excluded)
	for (const auto& [pass, featureVariants] : m_variants)
	{
		m_passes.insert(pass);

		for (const auto& featureSet : featureVariants | std::views::keys)
		{
			for (const auto& feature : featureSet)
			{
				if (!m_engineFeatures.contains(feature))
				{
					m_features.insert(feature);
				}
			}
		}
	}
}

const WpRendering::Resources::Shader::Variants& WpRendering::Resources::Shader::GetVariants() const
{
	return m_variants;
}
