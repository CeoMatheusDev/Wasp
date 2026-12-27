/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include <WpCore/Scripting/Common/TScriptEngine.h>

namespace WpCore::ECS::Components
{
	class Behaviour;
}

namespace sol
{
	class state;
}

namespace WpCore::Scripting
{
	/**
	* Lua script engine context
	*/
	struct LuaScriptEngineContext
	{
		std::unique_ptr<sol::state> luaState;
		std::filesystem::path projectAssetsPath;
		std::filesystem::path engineAssetsPath;
		std::vector<std::reference_wrapper<WpCore::ECS::Components::Behaviour>> behaviours;
		uint32_t errorCount;
	};

	using LuaScriptEngineBase = TScriptEngine<EScriptingLanguage::LUA, LuaScriptEngineContext>;

	/**
	* Lua script engine implementation
	*/
	class LuaScriptEngine : public LuaScriptEngineBase
	{
	public:
		/**
		* Constructor of the lua script engine
		* @param p_projectAssetsPath
		* @param p_engineAssetsPath
		*/
		LuaScriptEngine(
			const std::filesystem::path& p_projectAssetsPath,
			const std::filesystem::path& p_engineAssetsPath
		);

		/**
		* Destructor of the Lua script engine
		*/
		virtual ~LuaScriptEngine();

		/**
		* Create the Lua state
		*/
		void CreateContext();

		/**
		* Destroy the lua state
		*/
		void DestroyContext();
	};
}
