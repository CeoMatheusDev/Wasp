/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpRendering/Data/FeatureSet.h>

namespace WpRendering::Data
{
	size_t FeatureSetHash::operator()(const FeatureSet& fs) const
	{
		size_t hash = 0;

		for (const auto& feature : fs)
		{
			hash ^= std::hash<std::string>{}(feature);
		}

		return hash;
	}

	bool FeatureSetEqual::operator()(const FeatureSet& lhs, const FeatureSet& rhs) const
	{
		return lhs == rhs;
	};
}

WpRendering::Data::FeatureSet operator+(const WpRendering::Data::FeatureSet& p_lhs, const std::string& p_feature)
{
	WpRendering::Data::FeatureSet result = p_lhs;
	result.insert(p_feature);
	return result;
}

WpRendering::Data::FeatureSet operator-(const WpRendering::Data::FeatureSet& p_lhs, const std::string& p_feature)
{
	WpRendering::Data::FeatureSet result = p_lhs;
	result.erase(p_feature);
	return result;
}
