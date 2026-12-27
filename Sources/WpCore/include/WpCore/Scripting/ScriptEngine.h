/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#if defined(LUA_SCRIPTING)
#include <WpCore/Scripting/Lua/LuaScript.h>
#include <WpCore/Scripting/Lua/LuaScriptEngine.h>
#else
#include <WpCore/Scripting/Null/NullScript.h>
#include <WpCore/Scripting/Null/NullScriptEngine.h>
#endif

namespace WpCore::Scripting
{
#if defined(LUA_SCRIPTING)
	using Script = LuaScript;
	using ScriptEngine = LuaScriptEngine;
#else
	using Script = NullScript;
	using ScriptEngine = NullScriptEngine;
#endif
}
