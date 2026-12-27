/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/Scripting/Null/NullScript.h>

template<>
WpCore::Scripting::NullScript::TScript() {}

template<>
WpCore::Scripting::NullScript::~TScript() {}

template<>
bool WpCore::Scripting::NullScript::IsValid() const { return true; }

template<>
std::map<std::string, WpCore::Scripting::ScriptPropertyValue> WpCore::Scripting::NullScript::GetDefaultProperties() const { return {}; }

template<>
std::optional<WpCore::Scripting::ScriptPropertyValue> WpCore::Scripting::NullScript::GetProperty(const std::string&) const { return std::nullopt; }

template<>
void WpCore::Scripting::NullScript::SetProperty(const std::string&, const WpCore::Scripting::ScriptPropertyValue&) {}
