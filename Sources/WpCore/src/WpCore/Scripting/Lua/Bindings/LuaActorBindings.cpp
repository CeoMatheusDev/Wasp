/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#include <filesystem>
#include <format>

#include <sol/sol.hpp>

#include <WpCore/ECS/Actor.h>  
#include <WpCore/ECS/Components/CAmbientBoxLight.h>  
#include <WpCore/ECS/Components/CAmbientSphereLight.h>  
#include <WpCore/ECS/Components/CAudioListener.h>  
#include <WpCore/ECS/Components/CAudioSource.h>  
#include <WpCore/ECS/Components/CCamera.h>  
#include <WpCore/ECS/Components/CCharacterController.h>  
#include <WpCore/ECS/Components/CJoint.h>  
#include <WpCore/ECS/Components/CDirectionalLight.h>  
#include <WpCore/ECS/Components/CMaterialRenderer.h>  
#include <WpCore/ECS/Components/CModelRenderer.h>  
#include <WpCore/ECS/Components/CPhysicalBox.h>  
#include <WpCore/ECS/Components/CPhysicalCapsule.h>  
#include <WpCore/ECS/Components/CPhysicalConvex.h>  
#include <WpCore/ECS/Components/CPhysicalMesh.h>  
#include <WpCore/ECS/Components/CPhysicalSphere.h>  
#include <WpCore/ECS/Components/CPointLight.h>  
#include <WpCore/ECS/Components/CPostProcessStack.h>  
#include <WpCore/ECS/Components/CReflectionProbe.h>  
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>  
#include <WpCore/ECS/Components/CSpotLight.h>  
#include <WpCore/Scripting/Lua/LuaScript.h>
#include <WpCore/Scripting/Lua/LuaScriptEngine.h>

void BindLuaActor(sol::state& p_luaState)
{
	using namespace WpCore::ECS;
	using namespace WpCore::ECS::Components;

	p_luaState.new_usertype<Actor>("Actor",
		/* Methods */
		"GetName", &Actor::GetName,
		"SetName", &Actor::SetName,
		"GetTag", &Actor::GetTag,
		"GetChildren", &Actor::GetChildren,
		"FindChild", &Actor::FindChild,
		"SetTag", &Actor::SetTag,
		"GetID", &Actor::GetID,
		"GetGUID", [](Actor& p_actor) { return std::format("{:016X}", p_actor.GetGUID()); },
		"GetParent", &Actor::GetParent,
		"SetParent", &Actor::SetParent,
		"DetachFromParent", &Actor::DetachFromParent,
		"Destroy", &Actor::MarkAsDestroy,
		"IsSelfActive", &Actor::IsSelfActive,
		"IsActive", &Actor::IsActive,
		"SetActive", &Actor::SetActive,
		"IsDescendantOf", &Actor::IsDescendantOf,

		/* Components Getters */
		"GetTransform", &Actor::GetComponent<CTransform>,
		"GetPhysicalObject", &Actor::GetComponent<CPhysicalObject>,
		"GetPhysicalBox", &Actor::GetComponent<CPhysicalBox>,
		"GetPhysicalSphere", &Actor::GetComponent<CPhysicalSphere>,
		"GetPhysicalCapsule", &Actor::GetComponent<CPhysicalCapsule>,
		"GetPhysicalMesh", &Actor::GetComponent<CPhysicalMesh>,
		"GetPhysicalConvex", &Actor::GetComponent<CPhysicalConvex>,
		"GetCharacterController", &Actor::GetComponent<CCharacterController>,
		"GetJoint", &Actor::GetComponent<CJoint>,
		"GetCamera", &Actor::GetComponent<CCamera>,
		"GetLight", &Actor::GetComponent<CLight>,
		"GetPointLight", &Actor::GetComponent<CPointLight>,
		"GetSpotLight", &Actor::GetComponent<CSpotLight>,
		"GetDirectionalLight", &Actor::GetComponent<CDirectionalLight>,
		"GetAmbientBoxLight", &Actor::GetComponent<CAmbientBoxLight>,
		"GetAmbientSphereLight", &Actor::GetComponent<CAmbientSphereLight>,
		"GetModelRenderer", &Actor::GetComponent<CModelRenderer>,
		"GetMaterialRenderer", &Actor::GetComponent<CMaterialRenderer>,
		"GetSkinnedMeshRenderer", &Actor::GetComponent<CSkinnedMeshRenderer>,
		"GetAudioSource", &Actor::GetComponent<CAudioSource>,
		"GetAudioListener", &Actor::GetComponent<CAudioListener>,
		"GetPostProcessStack", & Actor::GetComponent<CPostProcessStack>,
		"GetReflectionProbe", &Actor::GetComponent<CReflectionProbe>,

		/* Behaviours relatives */
		"GetBehaviour", [](Actor& p_this, const std::string& p_name) -> sol::table {
			// First try matching by script name (stem without path or extension)
			WpCore::ECS::Components::Behaviour* behaviour = nullptr;
			for (auto& [key, b] : p_this.GetBehaviours())
			{
				if (std::filesystem::path(b.name).stem().string() == p_name)
				{
					behaviour = &b;
					break;
				}
			}

			// Fall back to path-based match: try as-is, then with .lua appended if no extension given
			if (!behaviour)
			{
				behaviour = p_this.GetBehaviour(p_name);
			}

			if (!behaviour && std::filesystem::path(p_name).extension().empty())
			{
				behaviour = p_this.GetBehaviour(p_name + ".lua");
			}

			if (behaviour)
			{
				if (auto script = behaviour->GetScript())
				{
					return *static_cast<WpCore::Scripting::LuaScript&>(script.value()).GetContext().table;
				}
			}
			return sol::nil;
		},

		/* Components Creators */
		"AddTransform", &Actor::AddComponent<CTransform>,
		"AddModelRenderer", &Actor::AddComponent<CModelRenderer>,
		"AddPhysicalBox", &Actor::AddComponent<CPhysicalBox>,
		"AddPhysicalSphere", &Actor::AddComponent<CPhysicalSphere>,
		"AddPhysicalCapsule", &Actor::AddComponent<CPhysicalCapsule>,
		"AddPhysicalMesh", &Actor::AddComponent<CPhysicalMesh>,
		"AddPhysicalConvex", &Actor::AddComponent<CPhysicalConvex>,
		"AddCharacterController", &Actor::AddComponent<CCharacterController>,
		"AddJoint", &Actor::AddComponent<CJoint>,
		"AddCamera", &Actor::AddComponent<CCamera>,
		"AddPointLight", &Actor::AddComponent<CPointLight>,
		"AddSpotLight", &Actor::AddComponent<CSpotLight>,
		"AddDirectionalLight", &Actor::AddComponent<CDirectionalLight>,
		"AddAmbientBoxLight", &Actor::AddComponent<CAmbientBoxLight>,
		"AddAmbientSphereLight", &Actor::AddComponent<CAmbientSphereLight>,
		"AddMaterialRenderer", &Actor::AddComponent<CMaterialRenderer>,
		"AddSkinnedMeshRenderer", &Actor::AddComponent<CSkinnedMeshRenderer>,
		"AddAudioSource", &Actor::AddComponent<CAudioSource>,
		"AddAudioListener", &Actor::AddComponent<CAudioListener>,
		"AddPostProcessStack", & Actor::AddComponent<CPostProcessStack>,
		"AddReflectionProbe", &Actor::AddComponent<CReflectionProbe>,

		/* Components Destructors */
		"RemwpeModelRenderer", &Actor::RemwpeComponent<CModelRenderer>,
		"RemwpePhysicalBox", &Actor::RemwpeComponent<CPhysicalBox>,
		"RemwpePhysicalSphere", &Actor::RemwpeComponent<CPhysicalSphere>,
		"RemwpePhysicalCapsule", &Actor::RemwpeComponent<CPhysicalCapsule>,
		"RemwpePhysicalMesh", &Actor::RemwpeComponent<CPhysicalMesh>,
		"RemwpePhysicalConvex", &Actor::RemwpeComponent<CPhysicalConvex>,
		"RemwpeCharacterController", &Actor::RemwpeComponent<CCharacterController>,
		"RemwpeJoint", &Actor::RemwpeComponent<CJoint>,
		"RemwpeCamera", &Actor::RemwpeComponent<CCamera>,
		"RemwpePointLight", &Actor::RemwpeComponent<CPointLight>,
		"RemwpeSpotLight", &Actor::RemwpeComponent<CSpotLight>,
		"RemwpeDirectionalLight", &Actor::RemwpeComponent<CDirectionalLight>,
		"RemwpeAmbientBoxLight", &Actor::RemwpeComponent<CAmbientBoxLight>,
		"RemwpeAmbientSphereLight", &Actor::RemwpeComponent<CAmbientSphereLight>,
		"RemwpeMaterialRenderer", &Actor::RemwpeComponent<CMaterialRenderer>,
		"RemwpeSkinnedMeshRenderer", &Actor::RemwpeComponent<CSkinnedMeshRenderer>,
		"RemwpeAudioSource", &Actor::RemwpeComponent<CAudioSource>,
		"RemwpeAudioListener", &Actor::RemwpeComponent<CAudioListener>,
		"RemwpePostProcessStack", & Actor::RemwpeComponent<CPostProcessStack>,
		"RemwpeReflectionProbe", &Actor::RemwpeComponent<CReflectionProbe>,

		/* Behaviour management */
		"AddBehaviour", &Actor::AddBehaviour,
		"RemwpeBehaviour", sol::wperload(
			sol::resolve<bool(Behaviour&)>(&Actor::RemwpeBehaviour),
			sol::resolve<bool(const std::string&)>(&Actor::RemwpeBehaviour)
		)
	);
}
