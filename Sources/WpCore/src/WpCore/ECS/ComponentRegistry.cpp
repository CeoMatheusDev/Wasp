/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <map>
#include <string_view>

#include <WpDebug/Logger.h>
#include <WpCore/ECS/ComponentRegistry.h>
#include <WpCore/ECS/Actor.h>

#include <WpCore/ECS/Components/CAmbientBoxLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/ECS/Components/CAudioListener.h>
#include <WpCore/ECS/Components/CAudioSource.h>
#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>
#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/ECS/Components/CCharacterController.h>
#include <WpCore/ECS/Components/CJoint.h>
#include <WpCore/ECS/Components/CPhysicalBox.h>
#include <WpCore/ECS/Components/CPhysicalConvex.h>
#include <WpCore/ECS/Components/CPhysicalMesh.h>
#include <WpCore/ECS/Components/CPhysicalCapsule.h>
#include <WpCore/ECS/Components/CPhysicalSphere.h>
#include <WpCore/ECS/Components/CPointLight.h>
#include <WpCore/ECS/Components/CPostProcessStack.h>
#include <WpCore/ECS/Components/CReflectionProbe.h>
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>
#include <WpCore/ECS/Components/CSpotLight.h>
#include <WpCore/ECS/Components/CTransform.h>

namespace
{
	using Registry = std::map<std::string, WpCore::ECS::ComponentRegistry::Entry>;

	Registry& GetStorage()
	{
		static Registry registry;
		return registry;
	}

	bool g_builtinComponentsRegistered = false;

	template<typename T>
	void RegisterComponent(const std::string& p_displayName, int p_priority)
	{
		WpCore::ECS::ComponentRegistry::Register(
			std::string{ WpCore::ECS::Components::ComponentTraits<T>::Name },
			p_displayName,
			[](WpCore::ECS::Actor& p_actor) -> WpCore::ECS::Components::AComponent*
			{
				return &p_actor.AddComponent<T>();
			},
			p_priority
		);
	}
}

void WpCore::ECS::ComponentRegistry::Register(
	const std::string& p_typeName,
	const std::string& p_displayName,
	Factory p_factory,
	int p_priority
)
{
	if (p_typeName.empty() || !p_factory)
	{
		WPLOG_ERROR("Failed to register a component type: name and factory are required.");
		return;
	}

	if (auto found = GetStorage().find(p_typeName); found != GetStorage().end())
	{
		WPLOG_WARNING("Component type \"" + p_typeName + "\" is already registered, replacing the previous registration.");
	}

	GetStorage()[p_typeName] = Entry{ p_typeName, p_displayName, std::move(p_factory), p_priority };
}

bool WpCore::ECS::ComponentRegistry::Unregister(const std::string& p_typeName)
{
	return GetStorage().erase(p_typeName) > 0;
}

bool WpCore::ECS::ComponentRegistry::IsRegistered(const std::string& p_typeName)
{
	RegisterBuiltinComponents();
	return GetStorage().contains(p_typeName);
}

const WpCore::ECS::ComponentRegistry::Entry* WpCore::ECS::ComponentRegistry::GetEntry(const std::string& p_typeName)
{
	RegisterBuiltinComponents();

	const auto found = GetStorage().find(p_typeName);
	return found != GetStorage().end() ? &found->second : nullptr;
}

std::vector<WpCore::ECS::ComponentRegistry::Entry> WpCore::ECS::ComponentRegistry::GetEntries()
{
	RegisterBuiltinComponents();

	std::vector<Entry> entries;
	entries.reserve(GetStorage().size());

	for (const auto& [name, entry] : GetStorage())
	{
		static_cast<void>(name);
		entries.push_back(entry);
	}

	std::sort(entries.begin(), entries.end(), [](const Entry& p_lhs, const Entry& p_rhs)
	{
		if (p_lhs.priority != p_rhs.priority)
		{
			return p_lhs.priority < p_rhs.priority;
		}

		return p_lhs.displayName < p_rhs.displayName;
	});

	return entries;
}

WpCore::ECS::Components::AComponent* WpCore::ECS::ComponentRegistry::Create(const std::string& p_typeName, Actor& p_owner)
{
	const auto* entry = GetEntry(p_typeName);

	if (!entry)
	{
		WPLOG_WARNING("Cannot create component \"" + p_typeName + "\": type is not registered.");
		return nullptr;
	}

	auto* component = entry->factory(p_owner);

	if (!component)
	{
		WPLOG_ERROR("The factory of component \"" + p_typeName + "\" returned nullptr.");
	}

	return component;
}

void WpCore::ECS::ComponentRegistry::RegisterBuiltinComponents()
{
	if (g_builtinComponentsRegistered)
	{
		return;
	}

	g_builtinComponentsRegistered = true;

	/* The transform is created with the actor, its factory must return the existing instance */
	Register(
		std::string{ Components::ComponentTraits<Components::CTransform>::Name },
		"Transform",
		[](Actor& p_actor) -> Components::AComponent* { return &p_actor.transform; },
		0
	);

	RegisterComponent<Components::CModelRenderer>("Model Renderer", 10);
	RegisterComponent<Components::CMaterialRenderer>("Material Renderer", 11);
	RegisterComponent<Components::CSkinnedMeshRenderer>("Skinned Mesh Renderer", 12);
	RegisterComponent<Components::CCamera>("Camera", 20);
	RegisterComponent<Components::CDirectionalLight>("Directional Light", 30);
	RegisterComponent<Components::CPointLight>("Point Light", 31);
	RegisterComponent<Components::CSpotLight>("Spot Light", 32);
	RegisterComponent<Components::CAmbientBoxLight>("Ambient Box Light", 33);
	RegisterComponent<Components::CAmbientSphereLight>("Ambient Sphere Light", 34);
	RegisterComponent<Components::CPhysicalBox>("Physical Box", 40);
	RegisterComponent<Components::CPhysicalSphere>("Physical Sphere", 41);
	RegisterComponent<Components::CPhysicalCapsule>("Physical Capsule", 42);
	RegisterComponent<Components::CPhysicalMesh>("Physical Mesh", 43);
	RegisterComponent<Components::CPhysicalConvex>("Physical Convex", 44);
	RegisterComponent<Components::CCharacterController>("Character Controller", 45);
	RegisterComponent<Components::CJoint>("Joint", 46);
	RegisterComponent<Components::CAudioSource>("Audio Source", 50);
	RegisterComponent<Components::CAudioListener>("Audio Listener", 51);
	RegisterComponent<Components::CPostProcessStack>("Post Process Stack", 60);
	RegisterComponent<Components::CReflectionProbe>("Reflection Probe", 61);
}

bool WpCore::ECS::ComponentRegistry::AreBuiltinComponentsRegistered()
{
	return g_builtinComponentsRegistered;
}
