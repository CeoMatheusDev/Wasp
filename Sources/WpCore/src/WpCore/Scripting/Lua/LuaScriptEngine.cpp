/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/Scripting/Lua/LuaScript.h>
#include <WpCore/Scripting/Lua/LuaScriptEngine.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <sol/sol.hpp>
#include <tracy/Tracy.hpp>

#include <WpDebug/Logger.h>
#include <WpDebug/Assertion.h>
#include <WpCore/Scripting/ScriptEngine.h>
#include <WpCore/ECS/Components/Behaviour.h>
#include <WpCore/ECS/Actor.h>
#include <WpTools/Utils/String.h>

void BindLuaActor(sol::state& p_state);
void BindLuaComponents(sol::state& p_state);
void BindLuaGlobal(sol::state& p_state);
void BindLuaMath(sol::state& p_state);
void BindLuaProfiler(sol::state& p_state);

namespace
{
	template<typename... Args>
	void ExecuteLuaFunction(WpCore::ECS::Components::Behaviour& p_behaviour, const std::string& p_functionName, Args&& ...p_args)
	{
		auto context = p_behaviour.GetScript();

		WPASSERT(context.has_value(), "The given context is null");
		WPASSERT(context->IsValid(), "The given context is invalid");

		const sol::table& table = *static_cast<WpCore::Scripting::LuaScript&>(context.value()).GetContext().table;

		try
		{
			if (table[p_functionName].valid())
			{
				sol::protected_function pfr = table[p_functionName];
				auto pfrResult = pfr.call(table, std::forward<Args>(p_args)...);
				if (!pfrResult.valid())
				{
					sol::error err = pfrResult;
					WPLOG_ERROR(err.what());
				}
			}
		}
		catch (const sol::error& p_error)
		{
			WPLOG_ERROR(p_error.what());
		}
	}

	sol::table LoadScript(sol::state& p_luaState, const std::string& p_scriptName)
	{
		using namespace WpCore::Scripting;

		const auto result = p_luaState.safe_script_file(p_scriptName, &sol::script_pass_on_error);

		if (!result.valid())
		{
			sol::error err = result;
			WPLOG_ERROR(err.what());
			return {};
		}
		else
		{
			if (result.return_count() == 1 && result[0].is<sol::table>())
			{
				return result[0];
			}
			else
			{
				WPLOG_ERROR("'" + p_scriptName + "' missing return expression");
				return {};
			}
		}
	}

	bool RegisterBehaviour(sol::state& p_luaState, WpCore::ECS::Components::Behaviour& p_behaviour, const std::string& p_scriptName)
	{
		auto table = LoadScript(p_luaState, p_scriptName);

		p_behaviour.SetScript(std::make_unique<WpCore::Scripting::LuaScript>(table));

		// Update the script context to add the owner reference
		if (auto context = p_behaviour.GetScript(); context.has_value() && context->IsValid())
		{
			auto& luaScript = static_cast<WpCore::Scripting::LuaScript&>(context.value());
			luaScript.SetOwner(p_behaviour.owner);
			return true;
		}

		return false;
	}

	std::string GetLuarcFileContent(
		const std::filesystem::path& p_engineResourcesFolder
	)
	{
		const auto absolutePath = std::filesystem::absolute(p_engineResourcesFolder);

		return std::format(
			"{{\n"
			"  \"workspace.library\": [\"{}\"],\n"
			"  \"runtime.version\": \"Lua {}.{}\",\n"
			"  \"runtime.builtin\": {{\n"
			"    \"basic\": \"enable\",\n"
			"    \"math\": \"enable\",\n"
			"    \"string\": \"disable\",\n"
			"    \"table\": \"disable\",\n"
			"    \"io\": \"disable\",\n"
			"    \"os\": \"disable\",\n"
			"    \"package\": \"disable\",\n"
			"    \"coroutine\": \"disable\"\n"
			"  }}\n"
			"}}\n",
			absolutePath.string(),
			LUA_VERSION_MAJOR,
			LUA_VERSION_MINOR
		);
	}
}

template<>
WpCore::Scripting::LuaScriptEngineBase::TScriptEngine(
	const std::filesystem::path& p_projectAssetsPath,
	const std::filesystem::path& p_engineAssetsPath
)
{
	m_context.projectAssetsPath = p_projectAssetsPath;
	m_context.engineAssetsPath = p_engineAssetsPath;
}

template<>
WpCore::Scripting::LuaScriptEngineBase::~TScriptEngine() {}

template<>
bool WpCore::Scripting::LuaScriptEngineBase::CreateProjectFiles(const std::filesystem::path& p_projectFolder, bool p_force)
{
	// Create a .luarc.json file at the root of the user's project.
	// This file will allow Lua LSPs to properly discover Lua symbols exposed by WaspEngine.
	const std::filesystem::path luarcPath = p_projectFolder / ".luarc.json";

	// Prevent the .luarc.json from being overrided UNLESS p_force is used
	if (!p_force && std::filesystem::exists(luarcPath))
	{
		return true;
	}

	std::ofstream luarc(luarcPath);
	luarc << GetLuarcFileContent(m_context.engineAssetsPath);
	return true;
}

template<>
std::string WpCore::Scripting::LuaScriptEngineBase::GetDefaultExtension()
{
	return ".lua";
}

template<>
std::unordered_set<std::string> WpCore::Scripting::LuaScriptEngineBase::GetValidExtensions()
{
	return { GetDefaultExtension() };
}

template<>
std::string WpCore::Scripting::LuaScriptEngineBase::GetDefaultScriptContent(const std::string& p_name)
{
	std::string scriptTableName = p_name;
	WpTools::Utils::String::ReplaceAll(scriptTableName, " ", "_");

	return
		"---@class " + scriptTableName + " : Behaviour\n"
		"local " + scriptTableName + " =\n"
		"{\n"
		"}\n"
		"\n"
		"function " + scriptTableName + ":OnStart()\n"
		"end\n"
		"\n"
		"function " + scriptTableName + ":OnUpdate(deltaTime)\n"
		"end\n"
		"\n"
		"return " + scriptTableName;
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::AddBehaviour(WpCore::ECS::Components::Behaviour& p_toAdd)
{
	WPASSERT(m_context.luaState != nullptr, "No valid Lua context");

	m_context.behaviours.push_back(std::ref(p_toAdd));

	const auto scriptPath = m_context.projectAssetsPath / p_toAdd.name;

	if (!RegisterBehaviour(*m_context.luaState, p_toAdd, scriptPath.string()))
	{
		++m_context.errorCount;
	}
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::Reload()
{
	static_cast<LuaScriptEngine&>(*this).DestroyContext();
	static_cast<LuaScriptEngine&>(*this).CreateContext();
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::RemoveBehaviour(WpCore::ECS::Components::Behaviour& p_toRemove)
{
	if (m_context.luaState)
	{
		p_toRemove.RemoveScript();
	}

	m_context.behaviours.erase(
		std::remove_if(m_context.behaviours.begin(), m_context.behaviours.end(),
			[&p_toRemove](std::reference_wrapper< WpCore::ECS::Components::Behaviour> behaviour) {
				return &p_toRemove == &behaviour.get();
			}
		)
	);

	// Unconsidering a script is impossible with Lua, we have to reparse every behaviours
	// @note this might be costly, we should look into it more seriously.
	Reload(); 
}

template<>
bool WpCore::Scripting::LuaScriptEngineBase::IsOk() const
{
	return m_context.luaState && m_context.errorCount == 0;
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnAwake(WpCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnAwake");
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnStart(WpCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnStart");
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnEnable(WpCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnEnable");
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnDisable(WpCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnDisable");
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnDestroy(WpCore::ECS::Components::Behaviour& p_target)
{
	ExecuteLuaFunction(p_target, "OnDestroy");
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
	ExecuteLuaFunction(p_target, "OnUpdate", p_deltaTime);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnFixedUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
	ExecuteLuaFunction(p_target, "OnFixedUpdate", p_deltaTime);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnLateUpdate(WpCore::ECS::Components::Behaviour& p_target, float p_deltaTime)
{
	ExecuteLuaFunction(p_target, "OnLateUpdate", p_deltaTime);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnCollisionEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnCollisionEnter", p_otherObject);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnCollisionStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnCollisionStay", p_otherObject);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnCollisionExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnCollisionExit", p_otherObject);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnContactEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	ExecuteLuaFunction(p_target, "OnCollisionEnter", p_otherObject, p_contact);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnContactStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	ExecuteLuaFunction(p_target, "OnCollisionStay", p_otherObject, p_contact);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnContactExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	ExecuteLuaFunction(p_target, "OnCollisionExit", p_otherObject, p_contact);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnTriggerEnter(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnTriggerEnter", p_otherObject);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnTriggerStay(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnTriggerStay", p_otherObject);
}

template<>
void WpCore::Scripting::LuaScriptEngineBase::OnTriggerExit(WpCore::ECS::Components::Behaviour& p_target, WpCore::ECS::Components::CPhysicalObject& p_otherObject)
{
	ExecuteLuaFunction(p_target, "OnTriggerExit", p_otherObject);
}

WpCore::Scripting::LuaScriptEngine::LuaScriptEngine(
	const std::filesystem::path& p_projectAssetsPath,
	const std::filesystem::path& p_engineAssetsPath
) : WpCore::Scripting::LuaScriptEngineBase(
	p_projectAssetsPath,
	p_engineAssetsPath
)
{
	CreateContext();
}

WpCore::Scripting::LuaScriptEngine::~LuaScriptEngine()
{
	DestroyContext();
}

void WpCore::Scripting::LuaScriptEngine::CreateContext()
{
	WPASSERT(m_context.luaState == nullptr, "A Lua context already exists!");

	m_context.luaState = std::make_unique<sol::state>();
	m_context.luaState->open_libraries(sol::lib::base, sol::lib::math);

	BindLuaActor(*m_context.luaState);
	BindLuaComponents(*m_context.luaState);
	BindLuaGlobal(*m_context.luaState);
	BindLuaMath(*m_context.luaState);
	BindLuaProfiler(*m_context.luaState);

	m_context.errorCount = 0;

	std::for_each(m_context.behaviours.begin(), m_context.behaviours.end(),
		[this](std::reference_wrapper<WpCore::ECS::Components::Behaviour> behaviour) {
			const auto scriptPath = m_context.projectAssetsPath / behaviour.get().name;
			if (!RegisterBehaviour(*m_context.luaState, behaviour.get(), scriptPath.string()))
			{
				++m_context.errorCount;
			}
		}
	);

	if (m_context.errorCount > 0)
	{
		const std::string message = std::to_string(m_context.errorCount) + " script(s) failed to register";
		WPLOG_ERROR(message);
	}
}

void WpCore::Scripting::LuaScriptEngine::DestroyContext()
{
	WPASSERT(m_context.luaState != nullptr, "No valid Lua context");

	std::for_each(m_context.behaviours.begin(), m_context.behaviours.end(),
		[this](std::reference_wrapper<WpCore::ECS::Components::Behaviour> behaviour)
		{
			behaviour.get().RemoveScript();
		}
	);

	m_context.luaState.reset();
}
