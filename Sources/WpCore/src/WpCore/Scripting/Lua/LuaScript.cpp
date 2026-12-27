/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <sol/sol.hpp>

#include <WpDebug/Logger.h>
#include <WpDebug/Assertion.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/ResourceManagement/MaterialManager.h>
#include <WpCore/ResourceManagement/ModelManager.h>
#include <WpCore/ResourceManagement/ShaderManager.h>
#include <WpCore/ResourceManagement/SoundManager.h>
#include <WpCore/ResourceManagement/TextureManager.h>
#include <WpCore/SceneSystem/SceneManager.h>
#include <WpCore/Scripting/Lua/LuaScript.h>

template<>
WpCore::Scripting::LuaScriptBase::TScript() = default;

template<>
WpCore::Scripting::LuaScriptBase::~TScript() = default;

template<>
bool WpCore::Scripting::LuaScriptBase::IsValid() const
{
	return m_context.table && m_context.table->valid();
}

WpCore::Scripting::LuaScript::LuaScript(sol::table table)
{
	m_context.table = std::make_unique<sol::table>(table);
}

void WpCore::Scripting::LuaScript::SetOwner(WpCore::ECS::Actor& p_owner)
{
	(*m_context.table)["owner"] = &p_owner;
}

template<>
std::map<std::string, WpCore::Scripting::ScriptPropertyValue> WpCore::Scripting::LuaScriptBase::GetDefaultProperties() const
{
	std::map<std::string, ScriptPropertyValue> properties;

	if (!IsValid()) return properties;

	m_context.table->for_each([&](const sol::object& key, const sol::object& value) {
		if (!key.is<std::string>()) return;
		const std::string keyStr = key.as<std::string>();
		if (keyStr.starts_with('_')) return;

		switch (value.get_type())
		{
			case sol::type::boolean:  properties[keyStr] = value.as<bool>();        break;
			case sol::type::number:   properties[keyStr] = value.as<double>();      break;
			case sol::type::string:   properties[keyStr] = value.as<std::string>(); break;
			case sol::type::userdata:
				if (value.is<AssetRef>()) properties[keyStr] = value.as<AssetRef>();
				else if (value.is<ActorRef>()) properties[keyStr] = value.as<ActorRef>();
				break;
			default: break;
		}
	});

	return properties;
}

template<>
std::optional<WpCore::Scripting::ScriptPropertyValue> WpCore::Scripting::LuaScriptBase::GetProperty(const std::string& p_key) const
{
	if (!IsValid()) return std::nullopt;

	const sol::object obj = (*m_context.table)[p_key];

	switch (obj.get_type())
	{
		case sol::type::boolean:  return obj.as<bool>();
		case sol::type::number:   return obj.as<double>();
		case sol::type::string:   return obj.as<std::string>();
		case sol::type::userdata:
			if (obj.is<AssetRef>()) return obj.as<AssetRef>();
			if (obj.is<ActorRef>()) return obj.as<ActorRef>();
			return std::nullopt;
		default:                  return std::nullopt;
	}
}

template<>
void WpCore::Scripting::LuaScriptBase::SetProperty(const std::string& p_key, const WpCore::Scripting::ScriptPropertyValue& p_value)
{
	if (!IsValid()) return;

	std::visit([&](auto&& v) {
		using T = std::decay_t<decltype(v)>;
		if constexpr (std::is_same_v<T, AssetRef>)
		{
			// Resolve loadable assets to resources. Prefabs stay as AssetRef for Scene::InstantiatePrefab.
			using EFT = WpTools::Utils::PathParser::EFileType;
			if (v.path.empty())
			{
				(*m_context.table)[p_key] = sol::nil;
			}
			else
			{
				switch (v.fileType)
				{
				case EFT::MODEL:    (*m_context.table)[p_key] = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ModelManager>()[v.path];    break;
				case EFT::TEXTURE:  (*m_context.table)[p_key] = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::TextureManager>()[v.path];  break;
				case EFT::SHADER:   (*m_context.table)[p_key] = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::ShaderManager>()[v.path];   break;
				case EFT::MATERIAL: (*m_context.table)[p_key] = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::MaterialManager>()[v.path]; break;
				case EFT::SOUND:    (*m_context.table)[p_key] = WpCore::Global::ServiceLocator::Get<WpCore::ResourceManagement::SoundManager>()[v.path];    break;
				case EFT::PREFAB:   (*m_context.table)[p_key] = v; break;
				default:            (*m_context.table)[p_key] = sol::nil; break;
				}
			}
		}
		else if constexpr (std::is_same_v<T, ActorRef>)
		{
			// Resolve the GUID to the actual actor so Lua code can use the actor directly.
			if (v.guid == 0)
			{
				(*m_context.table)[p_key] = sol::nil;
			}
			else
			{
				auto* scene = WpCore::Global::ServiceLocator::Get<WpCore::SceneSystem::SceneManager>().GetCurrentScene();
				auto* actor = scene ? scene->FindActorByGUID(v.guid) : nullptr;
				if (actor)
					(*m_context.table)[p_key] = actor;
				else
					(*m_context.table)[p_key] = sol::nil;
			}
		}
		else
		{
			(*m_context.table)[p_key] = v;
		}
	}, p_value);
}
