/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cstdint>
#include <string>

#include <WpDebug/Logger.h>
#include <WpPhysics/Entities/ContactInfo.h>
#include <WpMaths/FVector2.h>
#include <WpMaths/FVector3.h>
#include <WpTools/Utils/PathParser.h>
#include <WpTools/Utils/Random.h>

#include "WpCore/ECS/Actor.h"
#include "WpCore/ECS/PhysicsWrapper.h"
#include "WpCore/Global/ServiceLocator.h"
#include "WpCore/Helpers/InputHelpers.h"
#include "WpCore/SceneSystem/SceneManager.h"
#include "WpCore/ResourceManagement/ModelManager.h"
#include "WpCore/ResourceManagement/ShaderManager.h"
#include "WpCore/ResourceManagement/TextureManager.h"
#include "WpCore/ResourceManagement/MaterialManager.h"
#include "WpCore/ResourceManagement/SoundManager.h"
#include "WpCore/Scripting/Common/ScriptPropertyValue.h"

#include <WpPhysics/Entities/PhysicalObject.h>

#include <WpWindowing/Cursor/ECursorShape.h>
#include <WpWindowing/Inputs/EGamepadAxis.h>
#include <WpWindowing/Inputs/EGamepadButton.h>
#include <WpWindowing/Inputs/InputActionMap.h>
#include <WpWindowing/Inputs/InputBinding.h>
#include <WpWindowing/Inputs/InputManager.h>

#include <sol/sol.hpp>

void BindLuaGlobal(sol::state& p_luaState)
{
	using namespace WpWindowing;
	using namespace WpWindowing::Inputs;
	using namespace WpMaths;
	using namespace WpCore::Scripting;
	using namespace WpCore::ECS;
	using namespace WpCore::SceneSystem;
	using namespace WpCore::ResourceManagement;

	// Asset reference type, used in script local tables to declare asset properties.
	// The inspector renders an asset picker for any field initialised with one of the
	// factory functions below (Model(), Texture(), Shader(), Material(), Sound(), Prefab()).
	p_luaState.new_usertype<AssetRef>("AssetRef",
		"path", &AssetRef::path
	);

	using EFT = WpTools::Utils::PathParser::EFileType;
	p_luaState["Model"]    = []() { return AssetRef{EFT::MODEL,    ""}; };
	p_luaState["Texture"]  = []() { return AssetRef{EFT::TEXTURE,  ""}; };
	p_luaState["Shader"]   = []() { return AssetRef{EFT::SHADER,   ""}; };
	p_luaState["Material"] = []() { return AssetRef{EFT::MATERIAL, ""}; };
	p_luaState["Sound"]    = []() { return AssetRef{EFT::SOUND,    ""}; };
	p_luaState["Prefab"]   = []() { return AssetRef{EFT::PREFAB,   ""}; };

	// ActorRef is a C++-only internal sentinel type. It is registered so that sol2 can
	// identify it via is<ActorRef>() in GetDefaultProperties. The Lua-visible factory is
	// named "Actor" (overrides the non-callable Actor usertype with a factory lambda) so
	// scripts can write: actor = Actor()
	// After the inspector resolves the field, self.actor becomes the real Actor*.
	p_luaState.new_usertype<ActorRef>("_ActorRef",
		"guid", &ActorRef::guid
	);

	// Override "Actor" global with a factory that returns a sentinel ActorRef{0}.
	// The Actor metatable (registered by LuaActorBindings) remains intact on Actor* values.
	p_luaState["Actor"] = []() { return ActorRef{0}; };

	p_luaState.new_usertype<Scene>("Scene",
		"FindActorByName", &Scene::FindActorByName,
		"FindActorByTag", &Scene::FindActorByTag,
		"FindActorsByName", &Scene::FindActorsByName,
		"FindActorsByTag", &Scene::FindActorsByTag,
		"CreateActor", sol::overload(
			sol::resolve<Actor&(void)>(&Scene::CreateActor),
			sol::resolve<Actor&(const std::string&, const std::string&)>(&Scene::CreateActor)),
		"InstantiatePrefab", sol::overload(
			[](Scene& p_scene, const AssetRef& p_prefab) -> Actor*
			{
				return p_scene.InstantiatePrefab(p_prefab.path);
			},
			[](Scene& p_scene, const AssetRef& p_prefab, Actor& p_parent) -> Actor*
			{
				return p_scene.InstantiatePrefab(p_prefab.path, p_parent);
			})
	);

	p_luaState.new_enum<EKey>("Key", {
		{"UNKNOWN",			EKey::KEY_UNKNOWN},
		{"SPACE",			EKey::KEY_SPACE},
		{"APOSTROPHE",		EKey::KEY_APOSTROPHE},
		{"COMMA",			EKey::KEY_COMMA},
		{"MINUS",			EKey::KEY_MINUS},
		{"PERIOD",			EKey::KEY_PERIOD},
		{"SLASH",			EKey::KEY_SLASH},
		{"ALPHA_0",			EKey::KEY_0},
		{"ALPHA_1",			EKey::KEY_1},
		{"ALPHA_2",			EKey::KEY_2},
		{"ALPHA_3",			EKey::KEY_3},
		{"ALPHA_4",			EKey::KEY_4},
		{"ALPHA_5",			EKey::KEY_5},
		{"ALPHA_6",			EKey::KEY_6},
		{"ALPHA_7",			EKey::KEY_7},
		{"ALPHA_8",			EKey::KEY_8},
		{"ALPHA_9",			EKey::KEY_9},
		{"SEMICOLON",		EKey::KEY_SEMICOLON},
		{"EQUAL",			EKey::KEY_EQUAL},
		{"A",				EKey::KEY_A},
		{"B",				EKey::KEY_B},
		{"C",				EKey::KEY_C},
		{"D",				EKey::KEY_D},
		{"E",				EKey::KEY_E},
		{"F",				EKey::KEY_F},
		{"G",				EKey::KEY_G},
		{"H",				EKey::KEY_H},
		{"I",				EKey::KEY_I},
		{"J",				EKey::KEY_J},
		{"K",				EKey::KEY_K},
		{"L",				EKey::KEY_L},
		{"M",				EKey::KEY_M},
		{"N",				EKey::KEY_N},
		{"O",				EKey::KEY_O},
		{"P",				EKey::KEY_P},
		{"Q",				EKey::KEY_Q},
		{"R",				EKey::KEY_R},
		{"S",				EKey::KEY_S},
		{"T",				EKey::KEY_T},
		{"U",				EKey::KEY_U},
		{"V",				EKey::KEY_V},
		{"W",				EKey::KEY_W},
		{"X",				EKey::KEY_X},
		{"Y",				EKey::KEY_Y},
		{"Z",				EKey::KEY_Z},
		{"LEFT_BRACKET",	EKey::KEY_LEFT_BRACKET},
		{"BACKSLASH",		EKey::KEY_BACKSLASH},
		{"RIGHT_BRACKET",	EKey::KEY_RIGHT_BRACKET},
		{"GRAVE_ACCENT",	EKey::KEY_GRAVE_ACCENT},
		{"WORLD_1",			EKey::KEY_WORLD_1},
		{"WORLD_2",			EKey::KEY_WORLD_2},
		{"ESCAPE",			EKey::KEY_ESCAPE},
		{"ENTER",			EKey::KEY_ENTER},
		{"TAB",				EKey::KEY_TAB},
		{"BACKSPACE",		EKey::KEY_BACKSPACE},
		{"INSERT",			EKey::KEY_INSERT},
		{"DELETE",			EKey::KEY_DELETE},
		{"RIGHT",			EKey::KEY_RIGHT},
		{"LEFT",			EKey::KEY_LEFT},
		{"DOWN",			EKey::KEY_DOWN},
		{"UP",				EKey::KEY_UP},
		{"PAGE_UP",			EKey::KEY_PAGE_UP},
		{"PAGE_DOWN",		EKey::KEY_PAGE_DOWN},
		{"HOME",			EKey::KEY_HOME},
		{"END",				EKey::KEY_END},
		{"CAPS_LOCK",		EKey::KEY_CAPS_LOCK},
		{"SCROLL_LOCK",		EKey::KEY_SCROLL_LOCK},
		{"NUM_LOCK",		EKey::KEY_NUM_LOCK},
		{"PRINT_SCREEN",	EKey::KEY_PRINT_SCREEN},
		{"PAUSE",			EKey::KEY_PAUSE},
		{"F1",				EKey::KEY_F1},
		{"F2",				EKey::KEY_F2},
		{"F3",				EKey::KEY_F3},
		{"F4",				EKey::KEY_F4},
		{"F5",				EKey::KEY_F5},
		{"F6",				EKey::KEY_F6},
		{"F7",				EKey::KEY_F7},
		{"F8",				EKey::KEY_F8},
		{"F9",				EKey::KEY_F9},
		{"F10",				EKey::KEY_F10},
		{"F11",				EKey::KEY_F11},
		{"F12",				EKey::KEY_F12},
		{"F13",				EKey::KEY_F13},
		{"F14",				EKey::KEY_F14},
		{"F15",				EKey::KEY_F15},
		{"F16",				EKey::KEY_F16},
		{"F17",				EKey::KEY_F17},
		{"F18",				EKey::KEY_F18},
		{"F19",				EKey::KEY_F19},
		{"F20",				EKey::KEY_F20},
		{"F21",				EKey::KEY_F21},
		{"F22",				EKey::KEY_F22},
		{"F23",				EKey::KEY_F23},
		{"F24",				EKey::KEY_F24},
		{"F25",				EKey::KEY_F25},
		{"KP_0",			EKey::KEY_KP_0},
		{"KP_1",			EKey::KEY_KP_1},
		{"KP_2",			EKey::KEY_KP_2},
		{"KP_3",			EKey::KEY_KP_3},
		{"KP_4",			EKey::KEY_KP_4},
		{"KP_5",			EKey::KEY_KP_5},
		{"KP_6",			EKey::KEY_KP_6},
		{"KP_7",			EKey::KEY_KP_7},
		{"KP_8",			EKey::KEY_KP_8},
		{"KP_9",			EKey::KEY_KP_9},
		{"KP_DECIMAL",		EKey::KEY_KP_DECIMAL},
		{"KP_DIVIDE",		EKey::KEY_KP_DIVIDE},
		{"KP_MULTIPLY",		EKey::KEY_KP_MULTIPLY},
		{"KP_SUBTRACT",		EKey::KEY_KP_SUBTRACT},
		{"KP_ADD",			EKey::KEY_KP_ADD},
		{"KP_ENTER",		EKey::KEY_KP_ENTER},
		{"KP_EQUAL",		EKey::KEY_KP_EQUAL},
		{"LEFT_SHIFT",		EKey::KEY_LEFT_SHIFT},
		{"LEFT_CONTROL",	EKey::KEY_LEFT_CONTROL},
		{"LEFT_ALT",		EKey::KEY_LEFT_ALT},
		{"LEFT_SUPER",		EKey::KEY_LEFT_SUPER},
		{"RIGHT_SHIFT",		EKey::KEY_RIGHT_SHIFT},
		{"RIGHT_CONTROL",	EKey::KEY_RIGHT_CONTROL},
		{"RIGHT_ALT",		EKey::KEY_RIGHT_ALT},
		{"RIGHT_SUPER",		EKey::KEY_RIGHT_SUPER},
		{"MENU",			EKey::KEY_MENU}
	});

	p_luaState.new_enum<EMouseButton>("MouseButton", {
		{"BUTTON_1",		EMouseButton::MOUSE_BUTTON_1},
		{"BUTTON_2",		EMouseButton::MOUSE_BUTTON_2},
		{"BUTTON_3",		EMouseButton::MOUSE_BUTTON_3},
		{"BUTTON_4",		EMouseButton::MOUSE_BUTTON_4},
		{"BUTTON_5",		EMouseButton::MOUSE_BUTTON_5},
		{"BUTTON_6",		EMouseButton::MOUSE_BUTTON_6},
		{"BUTTON_7",		EMouseButton::MOUSE_BUTTON_7},
		{"BUTTON_8",		EMouseButton::MOUSE_BUTTON_8},
		{"BUTTON_LEFT",		EMouseButton::MOUSE_BUTTON_LEFT},
		{"BUTTON_RIGHT",	EMouseButton::MOUSE_BUTTON_RIGHT},
		{"BUTTON_MIDDLE",	EMouseButton::MOUSE_BUTTON_MIDDLE},
	});

	p_luaState.new_enum<Cursor::ECursorShape>("CursorShape", {
		{"ARROW",		Cursor::ECursorShape::ARROW},
		{"IBEAM",		Cursor::ECursorShape::IBEAM},
		{"CROSSHAIR",	Cursor::ECursorShape::CROSSHAIR},
		{"HAND",		Cursor::ECursorShape::HAND},
		{"HRESIZE",		Cursor::ECursorShape::HRESIZE},
		{"VRESIZE",		Cursor::ECursorShape::VRESIZE}
	});

	p_luaState.new_enum<EGamepadButton>("GamepadButton", {
		{"SOUTH",			EGamepadButton::SOUTH},
		{"EAST",			EGamepadButton::EAST},
		{"WEST",			EGamepadButton::WEST},
		{"NORTH",			EGamepadButton::NORTH},
		{"BACK",			EGamepadButton::BACK},
		{"GUIDE",			EGamepadButton::GUIDE},
		{"START",			EGamepadButton::START},
		{"LEFT_STICK",		EGamepadButton::LEFT_STICK},
		{"RIGHT_STICK",		EGamepadButton::RIGHT_STICK},
		{"LEFT_SHOULDER",	EGamepadButton::LEFT_SHOULDER},
		{"RIGHT_SHOULDER",	EGamepadButton::RIGHT_SHOULDER},
		{"DPAD_UP",			EGamepadButton::DPAD_UP},
		{"DPAD_DOWN",		EGamepadButton::DPAD_DOWN},
		{"DPAD_LEFT",		EGamepadButton::DPAD_LEFT},
		{"DPAD_RIGHT",		EGamepadButton::DPAD_RIGHT},
		{"MISC1",			EGamepadButton::MISC1},
		{"RIGHT_PADDLE_1",	EGamepadButton::RIGHT_PADDLE_1},
		{"LEFT_PADDLE_1",	EGamepadButton::LEFT_PADDLE_1},
		{"RIGHT_PADDLE_2",	EGamepadButton::RIGHT_PADDLE_2},
		{"LEFT_PADDLE_2",	EGamepadButton::LEFT_PADDLE_2},
		{"TOUCHPAD",		EGamepadButton::TOUCHPAD}
	});

	p_luaState.new_enum<EGamepadAxis>("GamepadAxis", {
		{"LEFT_X",			EGamepadAxis::LEFT_X},
		{"LEFT_Y",			EGamepadAxis::LEFT_Y},
		{"RIGHT_X",			EGamepadAxis::RIGHT_X},
		{"RIGHT_Y",			EGamepadAxis::RIGHT_Y},
		{"LEFT_TRIGGER",		EGamepadAxis::LEFT_TRIGGER},
		{"RIGHT_TRIGGER",	EGamepadAxis::RIGHT_TRIGGER}
	});

	p_luaState.create_named_table("Debug",
		"Log", [](const std::string& p_message) { WPLOG(p_message); },
		"LogInfo", [](const std::string& p_message) { WPLOG_INFO(p_message); },
		"LogWarning", [](const std::string& p_message) { WPLOG_WARNING(p_message); },
		"LogError", [](const std::string& p_message) { WPLOG_ERROR(p_message); }
	);

	/* The action map is optional (it is provided by the editor/game contexts): the
	 * action helpers degrade to "no action" instead of failing when it is absent */
	const auto getActionMap = []() -> InputActionMap*
	{
		return WpCore::Global::ServiceLocator::TryGet<InputActionMap>();
	};

	p_luaState.create_named_table("Inputs",
		"GetKeyDown", [](EKey p_key) { return WPSERVICE(InputManager).IsKeyPressed(p_key); },
		"GetKeyUp", [](EKey p_key) { return WPSERVICE(InputManager).IsKeyReleased(p_key); },
		"GetKey", [](EKey p_key) { return WPSERVICE(InputManager).GetKeyState(p_key) == EKeyState::KEY_DOWN; },
		"GetMouseButtonDown", [](EMouseButton p_button) { return WPSERVICE(InputManager).IsMouseButtonPressed(p_button); },
		"GetMouseButtonUp", [](EMouseButton p_button) { return WPSERVICE(InputManager).IsMouseButtonReleased(p_button); },
		"GetMouseButton", [](EMouseButton p_button) { return WPSERVICE(InputManager).GetMouseButtonState(p_button) == EMouseButtonState::MOUSE_DOWN; },
		"GetMousePos", []() { return WpCore::Helpers::InputHelpers::GetMousePosition(); },
		"GetViewportSize", []() { return WpCore::Helpers::InputHelpers::GetViewportSize(); },
		"GetMouseScroll", []() {
			const auto scroll = WPSERVICE(InputManager).GetMouseScroll();
			return FVector2(static_cast<float>(scroll.first), static_cast<float>(scroll.second));
		},
		/* Touch: the position is normalized to the window (0..1 on both axes),
		 * exactly like SDL reports it. Multiply by Inputs.GetViewportSize() to get
		 * pixels. Fingers are addressed by index (0..GetTouchCount()-1), which is
		 * what a script iterating over the active touches needs; the raw finger ids
		 * stay in C++ (Inputs.IsFingerPressed/GetTouch) */
		"IsTouchAvailable", []() { return WPSERVICE(InputManager).IsTouchAvailable(); },
		"GetTouchCount", []() { return WPSERVICE(InputManager).GetActiveTouchCount(); },
		"GetTouchPos", [](int p_index) {
			const auto touches = WPSERVICE(InputManager).GetActiveTouches();
			if (p_index < 0 || static_cast<size_t>(p_index) >= touches.size())
				return FVector2(0.0f, 0.0f);
			const auto& touch = touches[static_cast<size_t>(p_index)];
			return FVector2(touch.x, touch.y);
		},
		"GetTouchDelta", [](int p_index) {
			const auto touches = WPSERVICE(InputManager).GetActiveTouches();
			if (p_index < 0 || static_cast<size_t>(p_index) >= touches.size())
				return FVector2(0.0f, 0.0f);
			const auto& touch = touches[static_cast<size_t>(p_index)];
			return FVector2(touch.dx, touch.dy);
		},
		"GetTouchPressure", [](int p_index) {
			const auto touches = WPSERVICE(InputManager).GetActiveTouches();
			if (p_index < 0 || static_cast<size_t>(p_index) >= touches.size())
				return 0.0f;
			return touches[static_cast<size_t>(p_index)].pressure;
		},
		"LockMouse", []() { return WPSERVICE(Window).SetCursorMode(Cursor::ECursorMode::DISABLED); },
		"UnlockMouse", []() { return WPSERVICE(Window).SetCursorMode(Cursor::ECursorMode::NORMAL); },
		"SetCursorShape", [](Cursor::ECursorShape p_shape) { WPSERVICE(Window).SetCursorShape(p_shape); },
		"IsGamepadConnected", []() { return WPSERVICE(InputManager).IsGamepadConnected(); },
		"GetGamepadCount", []() { return WPSERVICE(InputManager).GetGamepadCount(); },
		"GetGamepadName", []() { return WPSERVICE(InputManager).GetGamepadName(); },
		"GetGamepadButton", [](EGamepadButton p_button) { return WPSERVICE(InputManager).GetGamepadButtonState(p_button); },
		"GetGamepadButtonDown", [](EGamepadButton p_button) { return WPSERVICE(InputManager).IsGamepadButtonPressed(p_button); },
		"GetGamepadButtonUp", [](EGamepadButton p_button) { return WPSERVICE(InputManager).IsGamepadButtonReleased(p_button); },
		"GetGamepadAxis", [](EGamepadAxis p_axis) { return WPSERVICE(InputManager).GetGamepadAxisValue(p_axis); },
		"SetGamepadVibration", [](float p_lowFrequency, float p_highFrequency, int p_durationMs) {
			return WPSERVICE(InputManager).SetGamepadVibration(
				p_lowFrequency,
				p_highFrequency,
				p_durationMs < 0 ? 0u : static_cast<uint32_t>(p_durationMs)
			);
		},
		/* The input map can be read/written from a script, which is what a mod or a
		 * settings screen needs; the format is documented in InputMapFormat */
		"LoadInputMap", [getActionMap](const std::string& p_path) {
			auto* actionMap = getActionMap();
			if (!actionMap)
				return false;

			const auto report = actionMap->LoadFromFile(p_path);

			for (const auto& issue : report.issues)
				WPLOG_WARNING("Input map " + p_path + ": " + issue);

			return report.success;
		},
		"SaveInputMap", [getActionMap](const std::string& p_path) {
			auto* actionMap = getActionMap();
			return actionMap != nullptr && actionMap->SaveToFile(p_path);
		},
		"GetActions", [getActionMap]() {
			auto* actionMap = getActionMap();
			return actionMap ? actionMap->GetActions() : std::vector<std::string>{};
		},
		"BindKeyAction", [getActionMap](const std::string& p_action, EKey p_key) {
			if (auto* actionMap = getActionMap())
				actionMap->Bind(p_action, InputBinding::Key(p_key));
		},
		"BindMouseAction", [getActionMap](const std::string& p_action, EMouseButton p_button) {
			if (auto* actionMap = getActionMap())
				actionMap->Bind(p_action, InputBinding::MouseButton(p_button));
		},
		"BindGamepadButtonAction", [getActionMap](const std::string& p_action, EGamepadButton p_button) {
			if (auto* actionMap = getActionMap())
				actionMap->Bind(p_action, InputBinding::GamepadButton(p_button));
		},
		"BindGamepadAxisAction", sol::overload(
			[getActionMap](const std::string& p_action, EGamepadAxis p_axis) {
				if (auto* actionMap = getActionMap())
					actionMap->Bind(p_action, InputBinding::GamepadAxis(p_axis));
			},
			[getActionMap](const std::string& p_action, EGamepadAxis p_axis, float p_direction) {
				if (auto* actionMap = getActionMap())
					actionMap->Bind(p_action, InputBinding::GamepadAxis(p_axis, p_direction));
			},
			[getActionMap](const std::string& p_action, EGamepadAxis p_axis, float p_direction, float p_threshold) {
				if (auto* actionMap = getActionMap())
					actionMap->Bind(p_action, InputBinding::GamepadAxis(p_axis, p_direction, p_threshold));
			}
		),
		"UnbindAction", [getActionMap](const std::string& p_action) {
			return getActionMap() ? getActionMap()->UnbindAll(p_action) : false;
		},
		"IsActionBound", [getActionMap](const std::string& p_action) {
			return getActionMap() ? getActionMap()->IsBound(p_action) : false;
		},
		"GetActionDown", [getActionMap](const std::string& p_action) {
			return getActionMap() ? getActionMap()->IsActionDown(p_action) : false;
		},
		"GetActionPressed", [getActionMap](const std::string& p_action) {
			return getActionMap() ? getActionMap()->IsActionPressed(p_action) : false;
		},
		"GetActionReleased", [getActionMap](const std::string& p_action) {
			return getActionMap() ? getActionMap()->IsActionReleased(p_action) : false;
		},
		"GetActionValue", [getActionMap](const std::string& p_action) {
			return getActionMap() ? getActionMap()->GetActionValue(p_action) : 0.0f;
		}
	);

	p_luaState.create_named_table("Scenes",
		"GetCurrentScene", []() -> Scene& { return *WPSERVICE(SceneManager).GetCurrentScene(); },
		"Load", [](const std::string& p_path) { WPSERVICE(SceneManager).LoadAndPlayDelayed(p_path); }
	);

	p_luaState.create_named_table("Resources",
		"GetModel", [](const std::string& p_resPath) { return WPSERVICE(ModelManager).GetResource(p_resPath); },
		"GetShader", [](const std::string& p_resPath) { return WPSERVICE(ShaderManager).GetResource(p_resPath); },
		"GetTexture", [](const std::string& p_resPath) { return WPSERVICE(TextureManager).GetResource(p_resPath); },
		"GetMaterial", [](const std::string& p_resPath) { return WPSERVICE(MaterialManager).GetResource(p_resPath); },
		"GetSound", [](const std::string& p_resPath) { return WPSERVICE(SoundManager).GetResource(p_resPath); }
	);

	p_luaState.create_named_table("Math",
		"RandomInt", [](int p_min, int p_max) { return WpTools::Utils::Random::Generate(p_min, p_max); },
		"RandomFloat", [](float p_min, float p_max) { return WpTools::Utils::Random::Generate(p_min, p_max); },
		"CheckPercentage", [](float p_percentage) { return WpTools::Utils::Random::CheckPercentage(p_percentage); },
		"Lerp", [](float a, float b, float t) -> float { return a + t * (b - a); }
	);

	p_luaState.new_usertype<WpPhysics::Entities::ContactInfo>("Contact",
		"Position", sol::property([](const WpPhysics::Entities::ContactInfo& p_contact) { return p_contact.position; }),
		"Normal", sol::property([](const WpPhysics::Entities::ContactInfo& p_contact) { return p_contact.normal; }),
		"Impulse", sol::property([](const WpPhysics::Entities::ContactInfo& p_contact) { return p_contact.impulse; }),
		"Separation", sol::property([](const WpPhysics::Entities::ContactInfo& p_contact) { return p_contact.separation; })
	);

	p_luaState.new_usertype<PhysicsWrapper::RaycastHit>("RaycastHit",
		"FirstResultObject", &PhysicsWrapper::RaycastHit::FirstResultObject,
		"ResultObjects", &PhysicsWrapper::RaycastHit::ResultObjects
	);

	p_luaState.create_named_table("Physics",
		"Raycast", [](const WpMaths::FVector3& p_origin, const WpMaths::FVector3& p_direction, float p_distance) { return PhysicsWrapper::Raycast(p_origin, p_direction, p_distance); }
	);
}
