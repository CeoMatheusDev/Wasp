/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpEditor/Core/EditorActions.h>

namespace WpEditor::Core
{
	template<typename T>
	inline WpCore::ECS::Actor & EditorActions::CreateMonoComponentActor(bool p_focusOnCreation, WpCore::ECS::Actor* p_parent)
	{
		auto& instance = CreateEmptyActor(false, p_parent);

		T& component = instance.AddComponent<T>();

		instance.SetName(component.GetName());

		if (p_focusOnCreation)
			SelectActor(instance);

		return instance;
	}
}
