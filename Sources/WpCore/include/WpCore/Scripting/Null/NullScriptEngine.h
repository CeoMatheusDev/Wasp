/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <WpCore/Scripting/Common/TScriptEngine.h>

namespace WpCore::Scripting
{
	struct NullScriptEngineContext {};
	using NullScriptEngineBase = TScriptEngine<EScriptingLanguage::NONE, NullScriptEngineContext>;
	using NullScriptEngine = NullScriptEngineBase;
}
