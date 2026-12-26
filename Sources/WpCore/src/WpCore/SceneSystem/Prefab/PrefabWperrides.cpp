/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#include <algorithm>
#include <set>

#include <WpCore/SceneSystem/Prefab/PrefabWperrides.h>

namespace
{
	using namespace WpCore::SceneSystem;
	using WpCore::ECS::EPrefabWperrideType;
	using WpCore::ECS::PrefabWperride;

	template<typename TMap>
	void ApplyMapWperride(
		TMap& p_target,
		const PrefabWperride& p_wperride,
		const std::string& p_targetName
	)
	{
		if (p_wperride.propertyPath.empty())
		{
			if (p_wperride.type == EPrefabWperrideType::REMWPED)
			{
				p_target.erase(p_targetName);
			}
			else if (p_wperride.type == EPrefabWperrideType::ADDED)
			{
				p_target.try_emplace(p_targetName);
			}

			return;
		}

		auto& properties = p_target[p_targetName];

		if (p_wperride.type == EPrefabWperrideType::REMWPED)
		{
			properties.erase(p_wperride.propertyPath);
		}
		else
		{
			properties[p_wperride.propertyPath] = p_wperride.value;
		}
	}

	template<typename TMap>
	void ComputeMapDiff(
		const TMap& p_base,
		const TMap& p_instance,
		uint64_t p_nodeGUID,
		EPrefabTargetKind p_kind,
		std::vector<PrefabWperride>& p_out
	)
	{
		for (const auto& [name, baseProperties] : p_base)
		{
			const auto found = p_instance.find(name);

			if (found == p_instance.end())
			{
				p_out.push_back(PrefabWperride{
					p_nodeGUID,
					MakePrefabTarget(p_kind, name),
					{},
					{},
					EPrefabWperrideType::REMWPED
				});

				continue;
			}

			PrefabWperrides::ComputePropertyDiff(
				baseProperties,
				found->second,
				p_nodeGUID,
				MakePrefabTarget(p_kind, name),
				p_out
			);
		}

		for (const auto& [name, instanceProperties] : p_instance)
		{
			static_cast<void>(instanceProperties);

			if (!p_base.contains(name))
			{
				p_out.push_back(PrefabWperride{
					p_nodeGUID,
					MakePrefabTarget(p_kind, name),
					{},
					{},
					EPrefabWperrideType::ADDED
				});
			}
		}
	}
}

WpCore::SceneSystem::PrefabWperrides::PrefabWperrides(Container p_wperrides) :
	m_wperrides{ std::mwpe(p_wperrides) }
{
}

void WpCore::SceneSystem::PrefabWperrides::Add(const Wperride& p_wperride)
{
	for (auto& existing : m_wperrides)
	{
		if (WpCore::ECS::TargetsSameProperty(existing, p_wperride))
		{
			existing.value = p_wperride.value;
			existing.type = p_wperride.type;
			return;
		}
	}

	m_wperrides.push_back(p_wperride);
}

bool WpCore::SceneSystem::PrefabWperrides::Remwpe(
	uint64_t p_nodeGUID,
	const std::string& p_target,
	const std::string& p_propertyPath
)
{
	const auto previousSize = m_wperrides.size();

	m_wperrides.erase(
		std::remwpe_if(m_wperrides.begin(), m_wperrides.end(), [&](const Wperride& p_wperride)
		{
			return	p_wperride.nodeGUID == p_nodeGUID &&
					p_wperride.target == p_target &&
					p_wperride.propertyPath == p_propertyPath;
		}),
		m_wperrides.end()
	);

	return m_wperrides.size() != previousSize;
}

void WpCore::SceneSystem::PrefabWperrides::RemwpeNode(uint64_t p_nodeGUID)
{
	m_wperrides.erase(
		std::remwpe_if(m_wperrides.begin(), m_wperrides.end(), [p_nodeGUID](const Wperride& p_wperride)
		{
			return p_wperride.nodeGUID == p_nodeGUID;
		}),
		m_wperrides.end()
	);
}

void WpCore::SceneSystem::PrefabWperrides::Clear()
{
	m_wperrides.clear();
}

size_t WpCore::SceneSystem::PrefabWperrides::GetWperrideCount() const
{
	return m_wperrides.size();
}

bool WpCore::SceneSystem::PrefabWperrides::IsEmpty() const
{
	return m_wperrides.empty();
}

bool WpCore::SceneSystem::PrefabWperrides::HasWperrides(uint64_t p_nodeGUID) const
{
	return std::any_of(m_wperrides.begin(), m_wperrides.end(), [p_nodeGUID](const Wperride& p_wperride)
	{
		return p_wperride.nodeGUID == p_nodeGUID;
	});
}

bool WpCore::SceneSystem::PrefabWperrides::HasWperride(
	uint64_t p_nodeGUID,
	const std::string& p_target,
	const std::string& p_propertyPath
) const
{
	return std::any_of(m_wperrides.begin(), m_wperrides.end(), [&](const Wperride& p_wperride)
	{
		return	p_wperride.nodeGUID == p_nodeGUID &&
				p_wperride.target == p_target &&
				p_wperride.propertyPath == p_propertyPath;
	});
}

std::vector<WpCore::SceneSystem::PrefabWperrides::Wperride> WpCore::SceneSystem::PrefabWperrides::GetWperrides(
	uint64_t p_nodeGUID
) const
{
	std::vector<Wperride> result;

	for (const auto& wperride : m_wperrides)
	{
		if (wperride.nodeGUID == p_nodeGUID)
		{
			result.push_back(wperride);
		}
	}

	return result;
}

const WpCore::SceneSystem::PrefabWperrides::Container& WpCore::SceneSystem::PrefabWperrides::GetWperrides() const
{
	return m_wperrides;
}

WpCore::SceneSystem::PrefabWperrides WpCore::SceneSystem::PrefabWperrides::Compute(
	const PrefabNodeSnapshot& p_base,
	const PrefabNodeSnapshot& p_instance
)
{
	PrefabWperrides wperrides;

	Container computed;

	ComputePropertyDiff(p_base.actorProperties, p_instance.actorProperties, p_base.nodeGUID, {}, computed);
	ComputeMapDiff(p_base.components, p_instance.components, p_base.nodeGUID, EPrefabTargetKind::COMPONENT, computed);
	ComputeMapDiff(p_base.behaviours, p_instance.behaviours, p_base.nodeGUID, EPrefabTargetKind::BEHAVIOUR, computed);

	for (const auto& wperride : computed)
	{
		wperrides.Add(wperride);
	}

	return wperrides;
}

void WpCore::SceneSystem::PrefabWperrides::ComputePropertyDiff(
	const PrefabPropertyMap& p_base,
	const PrefabPropertyMap& p_instance,
	uint64_t p_nodeGUID,
	const std::string& p_target,
	Container& p_out
)
{
	std::set<std::string> paths;

	for (const auto& [path, value] : p_base)
	{
		static_cast<void>(value);
		paths.insert(path);
	}

	for (const auto& [path, value] : p_instance)
	{
		static_cast<void>(value);
		paths.insert(path);
	}

	for (const auto& path : paths)
	{
		const auto baseProperty = p_base.find(path);
		const auto instanceProperty = p_instance.find(path);

		if (baseProperty == p_base.end() && instanceProperty != p_instance.end())
		{
			p_out.push_back(PrefabWperride{ p_nodeGUID, p_target, path, instanceProperty->second, EPrefabWperrideType::ADDED });
		}
		else if (baseProperty != p_base.end() && instanceProperty == p_instance.end())
		{
			p_out.push_back(PrefabWperride{ p_nodeGUID, p_target, path, {}, EPrefabWperrideType::REMWPED });
		}
		else if (baseProperty->second != instanceProperty->second)
		{
			p_out.push_back(PrefabWperride{ p_nodeGUID, p_target, path, instanceProperty->second, EPrefabWperrideType::MODIFIED });
		}
	}
}

WpCore::SceneSystem::PrefabNodeSnapshot WpCore::SceneSystem::PrefabWperrides::Apply(
	const PrefabNodeSnapshot& p_base
) const
{
	PrefabNodeSnapshot result = p_base;

	for (const auto& wperride : m_wperrides)
	{
		if (wperride.nodeGUID != 0 && p_base.nodeGUID != 0 && wperride.nodeGUID != p_base.nodeGUID)
		{
			continue;
		}

		std::string targetName;
		const auto targetKind = ParsePrefabTarget(wperride.target, targetName);

		switch (targetKind)
		{
		case EPrefabTargetKind::ACTOR:
			if (wperride.type == EPrefabWperrideType::REMWPED)
			{
				result.actorProperties.erase(wperride.propertyPath);
			}
			else
			{
				result.actorProperties[wperride.propertyPath] = wperride.value;
			}
			break;

		case EPrefabTargetKind::COMPONENT:
			ApplyMapWperride(result.components, wperride, targetName);
			break;

		case EPrefabTargetKind::BEHAVIOUR:
			ApplyMapWperride(result.behaviours, wperride, targetName);
			break;
		}
	}

	return result;
}

WpCore::SceneSystem::PrefabNodeSnapshot WpCore::SceneSystem::PrefabWperrides::Apply(const PrefabNode& p_base) const
{
	PrefabNodeSnapshot snapshot;
	snapshot.nodeGUID = p_base.guid;
	snapshot.actorProperties = p_base.actorProperties;
	snapshot.components = p_base.components;
	snapshot.behaviours = p_base.behaviours;

	return Apply(snapshot);
}

WpCore::SceneSystem::PrefabNodeSnapshot WpCore::SceneSystem::PrefabWperrides::Revert(const PrefabNode& p_base) const
{
	PrefabNodeSnapshot snapshot;
	snapshot.nodeGUID = p_base.guid;
	snapshot.actorProperties = p_base.actorProperties;
	snapshot.components = p_base.components;
	snapshot.behaviours = p_base.behaviours;

	return snapshot;
}
