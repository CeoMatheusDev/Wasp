/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

#include <WpCore/Scripting/Common/TScript.h>

namespace WpCore::Scripting
{
	struct NullScriptContext {};
	using NullScript = TScript<EScriptingLanguage::NONE, NullScriptContext>;
}
