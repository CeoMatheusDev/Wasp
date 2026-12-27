/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <filesystem>

#include <WpCore/Scripting/Null/NullScriptEngine.h>
#include <unordered_set>

template<>
WpCore::Scripting::NullScriptEngineBase::TScriptEngine(
	const std::filesystem::path& p_projectAssetsPath,
	const std::filesystem::path& p_engineAssetsPath
) {}

template<>
WpCore::Scripting::NullScriptEngineBase::~TScriptEngine() {}

template<>
bool WpCore::Scripting::NullScriptEngineBase::CreateProjectFiles(const std::filesystem::path& p_projectFolder, bool p_force) { return true; }

template<>
std::string WpCore::Scripting::NullScriptEngineBase::GetDefaultExtension()
{
	return ".ovscript";
}

template<>
std::unordered_set<std::string> WpCore::Scripting::NullScriptEngineBase::GetValidExtensions()
{
	return { GetDefaultExtension() };
}

template<>
std::string WpCore::Scripting::NullScriptEngineBase::GetDefaultScriptContent(const std::string& p_name)
{
	return "class " + p_name + " {\n}";
}

template<>
void WpCore::Scripting::NullScriptEngineBase::AddBehaviour(WpCore::ECS::Components::Behaviour& p_toAdd)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::RemoveBehaviour(WpCore::ECS::Components::Behaviour& p_toRemove)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::Reload()
{
}

template<>
bool WpCore::Scripting::NullScriptEngineBase::IsOk() const
{
	return true;
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnAwake(WpCore::ECS::Components::Behaviour& p_target)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnStart(WpCore::ECS::Components::Behaviour& p_target)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnEnable(WpCore::ECS::Components::Behaviour& p_target)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnDisable(WpCore::ECS::Components::Behaviour& p_target)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnDestroy(WpCore::ECS::Components::Behaviour& p_target)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnFixedUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnLateUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnCollisionEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnCollisionStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnCollisionExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnContactEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnContactStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnContactExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnTriggerEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnTriggerStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
}

template<>
void WpCore::Scripting::NullScriptEngineBase::OnTriggerExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
}
