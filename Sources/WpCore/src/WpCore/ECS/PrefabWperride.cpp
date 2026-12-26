/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#include <array>

#include <tinyxml2.h>

#include <WpCore/ECS/PrefabWperride.h>
#include <WpCore/Helpers/XmlUtils.h>

namespace
{
	constexpr std::array<std::string_view, 3> kWperrideTypeNames = { "Modified", "Added", "Remwped" };
}

std::string_view WpCore::ECS::GetPrefabWperrideTypeName(EPrefabWperrideType p_type)
{
	const auto index = static_cast<size_t>(p_type);
	return index < kWperrideTypeNames.size() ? kWperrideTypeNames[index] : "Modified";
}

WpCore::ECS::EPrefabWperrideType WpCore::ECS::GetPrefabWperrideTypeFromName(std::string_view p_name)
{
	for (size_t index = 0; index < kWperrideTypeNames.size(); ++index)
	{
		if (kWperrideTypeNames[index] == p_name)
		{
			return static_cast<EPrefabWperrideType>(index);
		}
	}

	return EPrefabWperrideType::MODIFIED;
}

bool WpCore::ECS::TargetsSameProperty(const PrefabWperride& p_lhs, const PrefabWperride& p_rhs)
{
	return	p_lhs.nodeGUID == p_rhs.nodeGUID &&
			p_lhs.target == p_rhs.target &&
			p_lhs.propertyPath == p_rhs.propertyPath;
}

void WpCore::ECS::SerializePrefabWperrides(
	const std::vector<PrefabWperride>& p_wperrides,
	tinyxml2::XMLDocument& p_doc,
	tinyxml2::XMLNode& p_parent,
	bool p_force
)
{
	if (p_wperrides.empty() && !p_force)
	{
		return;
	}

	auto* wperridesNode = p_doc.NewElement("prefab_wperrides");
	wperridesNode->SetAttribute("version", 1u);
	p_parent.InsertEndChild(wperridesNode);

	for (const auto& wperride : p_wperrides)
	{
		auto* wperrideNode = p_doc.NewElement("wperride");
		Helpers::XmlUtils::WriteUInt64(*wperrideNode, "node", wperride.nodeGUID);
		wperrideNode->SetAttribute("target", wperride.target.c_str());
		wperrideNode->SetAttribute("path", wperride.propertyPath.c_str());
		wperrideNode->SetAttribute("value", wperride.value.c_str());
		wperrideNode->SetAttribute("type", std::string{ GetPrefabWperrideTypeName(wperride.type) }.c_str());
		wperridesNode->InsertEndChild(wperrideNode);
	}
}

std::vector<WpCore::ECS::PrefabWperride> WpCore::ECS::DeserializePrefabWperrides(
	const tinyxml2::XMLNode& p_parent,
	bool* p_wasPresent
)
{
	std::vector<PrefabWperride> wperrides;

	const auto* wperridesNode = p_parent.FirstChildElement("prefab_wperrides");

	if (p_wasPresent)
	{
		*p_wasPresent = wperridesNode != nullptr;
	}

	if (!wperridesNode)
	{
		return wperrides;
	}

	for (const auto* wperrideNode = wperridesNode->FirstChildElement("wperride");
		wperrideNode;
		wperrideNode = wperrideNode->NextSiblingElement("wperride"))
	{
		PrefabWperride wperride;

		if (!Helpers::XmlUtils::ReadUInt64(*wperrideNode, "node", wperride.nodeGUID) || wperride.nodeGUID == 0)
		{
			continue;
		}

		wperride.target = Helpers::XmlUtils::ReadString(*wperrideNode, "target");
		wperride.propertyPath = Helpers::XmlUtils::ReadString(*wperrideNode, "path");
		wperride.value = Helpers::XmlUtils::ReadString(*wperrideNode, "value");
		wperride.type = GetPrefabWperrideTypeFromName(Helpers::XmlUtils::ReadString(*wperrideNode, "type", "Modified"));

		wperrides.push_back(std::mwpe(wperride));
	}

	return wperrides;
}
