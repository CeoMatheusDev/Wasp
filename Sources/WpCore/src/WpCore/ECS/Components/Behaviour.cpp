/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <format>
#include <limits>
#include <utility>

#include <tinyxml2.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/Behaviour.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/Helpers/GUIHelpers.h>
#include <WpCore/Scripting/ScriptEngine.h>

#include <WpTools/Utils/PathParser.h>

#include <WpDebug/Logger.h>

#include <WpCore/SceneSystem/SceneManager.h>

#include <WpUI/Plugins/DataDispatcher.h>
#include <WpUI/Plugins/DDTarget.h>
#include <WpUI/Widgets/Drags/DragSingleScalar.h>
#include <WpUI/Widgets/InputFields/ActorField.h>
#include <WpUI/Widgets/InputFields/AssetField.h>
#include <WpUI/Widgets/InputFields/InputText.h>
#include <WpUI/Widgets/Layout/Dummy.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Layout/TreeNode.h>
#include <WpUI/Widgets/Selection/CheckBox.h>
#include <WpUI/Widgets/Texts/TextColored.h>

#include <WpUI/Styling/Style.h>

WpCore::ECS::Components::Behaviour::Behaviour(ECS::Actor& p_owner, const std::string& p_name) :
	name(p_name), AComponent(p_owner)
{
	WPSERVICE(Scripting::ScriptEngine).AddBehaviour(*this);
}

WpCore::ECS::Components::Behaviour::~Behaviour()
{
	WPSERVICE(Scripting::ScriptEngine).RemoveBehaviour(*this);
}

std::string WpCore::ECS::Components::Behaviour::GetName()
{
	return "Behaviour";
}

std::string WpCore::ECS::Components::Behaviour::GetTypeName()
{
	return std::string{ComponentTraits<Behaviour>::Name};
}

void WpCore::ECS::Components::Behaviour::SetScript(std::unique_ptr<Scripting::Script> &&p_scriptContext)
{
	m_script = std::move(p_scriptContext);

	if (!m_script || !m_script->IsValid())
	{
		m_scriptDefaults.clear();
		return;
	}

	m_scriptDefaults = m_script->GetDefaultProperties();

	auto old = std::exchange(m_scriptProperties, {});
	auto oldUnlocked = std::exchange(m_unlockedProperties, {});

	for (const auto& [key, defaultVal] : m_scriptDefaults)
	{
		const bool wasUnlocked = oldUnlocked.contains(key);
		auto it = old.find(key);
		const bool canPreserve = wasUnlocked && it != old.end() && it->second.index() == defaultVal.index();

		m_scriptProperties[key] = canPreserve ? std::move(it->second) : defaultVal;

		if (wasUnlocked)
			m_unlockedProperties.insert(key);
	}

	// Push user overrides back into the live script.
	for (const auto& [key, val] : m_scriptProperties)
		m_script->SetProperty(key, val);
}

WpTools::Utils::OptRef<WpCore::Scripting::Script> WpCore::ECS::Components::Behaviour::GetScript()
{
	if (m_script)
	{
		return { *m_script };
	}

	return std::nullopt;
}

void WpCore::ECS::Components::Behaviour::RemoveScript()
{
	m_script.reset();
}

void WpCore::ECS::Components::Behaviour::OnAwake()
{
	WPSERVICE(Scripting::ScriptEngine).OnAwake(*this);
}

void WpCore::ECS::Components::Behaviour::OnStart()
{
	WPSERVICE(Scripting::ScriptEngine).OnStart(*this);
}

void WpCore::ECS::Components::Behaviour::OnEnable()
{
	WPSERVICE(Scripting::ScriptEngine).OnEnable(*this);
}

void WpCore::ECS::Components::Behaviour::OnDisable()
{
	WPSERVICE(Scripting::ScriptEngine).OnDisable(*this);
}

void WpCore::ECS::Components::Behaviour::OnDestroy()
{
	WPSERVICE(Scripting::ScriptEngine).OnDestroy(*this);
}

void WpCore::ECS::Components::Behaviour::OnUpdate(float p_deltaTime)
{
	WPSERVICE(Scripting::ScriptEngine).OnUpdate(*this, p_deltaTime);
}

void WpCore::ECS::Components::Behaviour::OnFixedUpdate(float p_deltaTime)
{
	WPSERVICE(Scripting::ScriptEngine).OnFixedUpdate(*this, p_deltaTime);
}

void WpCore::ECS::Components::Behaviour::OnLateUpdate(float p_deltaTime)
{
	WPSERVICE(Scripting::ScriptEngine).OnLateUpdate(*this, p_deltaTime);
}

void WpCore::ECS::Components::Behaviour::OnCollisionEnter(Components::CPhysicalObject& p_otherObject)
{
	WPSERVICE(Scripting::ScriptEngine).OnCollisionEnter(*this, p_otherObject);
}

void WpCore::ECS::Components::Behaviour::OnCollisionStay(Components::CPhysicalObject& p_otherObject)
{
	WPSERVICE(Scripting::ScriptEngine).OnCollisionStay(*this, p_otherObject);
}

void WpCore::ECS::Components::Behaviour::OnCollisionExit(Components::CPhysicalObject& p_otherObject)
{
	WPSERVICE(Scripting::ScriptEngine).OnCollisionExit(*this, p_otherObject);
}

void WpCore::ECS::Components::Behaviour::OnContactEnter(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	WPSERVICE(Scripting::ScriptEngine).OnContactEnter(*this, p_otherObject, p_contact);
}

void WpCore::ECS::Components::Behaviour::OnContactStay(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	WPSERVICE(Scripting::ScriptEngine).OnContactStay(*this, p_otherObject, p_contact);
}

void WpCore::ECS::Components::Behaviour::OnContactExit(Components::CPhysicalObject& p_otherObject, const WpPhysics::Entities::ContactInfo& p_contact)
{
	WPSERVICE(Scripting::ScriptEngine).OnContactExit(*this, p_otherObject, p_contact);
}

void WpCore::ECS::Components::Behaviour::OnTriggerEnter(Components::CPhysicalObject& p_otherObject)
{
	WPSERVICE(Scripting::ScriptEngine).OnTriggerEnter(*this, p_otherObject);
}

void WpCore::ECS::Components::Behaviour::OnTriggerStay(Components::CPhysicalObject& p_otherObject)
{
	WPSERVICE(Scripting::ScriptEngine).OnTriggerStay(*this, p_otherObject);
}

void WpCore::ECS::Components::Behaviour::OnTriggerExit(Components::CPhysicalObject& p_otherObject)
{
	WPSERVICE(Scripting::ScriptEngine).OnTriggerExit(*this, p_otherObject);
}

void WpCore::ECS::Components::Behaviour::OnSerialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	if (m_unlockedProperties.empty()) return;
	if (!m_script->IsValid()) return;

	tinyxml2::XMLNode* propsNode = p_doc.NewElement("script_properties");
	p_node->InsertEndChild(propsNode);

	for (const auto& [fieldKey, fieldValue] : m_scriptProperties)
	{
		if (!m_unlockedProperties.contains(fieldKey)) continue;

		tinyxml2::XMLElement* elem = p_doc.NewElement(fieldKey.c_str());

		std::visit([elem]<typename T>(const T& v) {
			if constexpr (std::is_same_v<T, bool>)
				{ elem->SetAttribute("type", "bool");   elem->SetText(v); }
			else if constexpr (std::is_same_v<T, double>)
				{ elem->SetAttribute("type", "number"); elem->SetText(v); }
			else if constexpr (std::is_same_v<T, WpCore::Scripting::AssetRef>)
				{ elem->SetAttribute("type", "asset"); elem->SetAttribute("assetType", WpTools::Utils::PathParser::FileTypeToString(v.fileType).c_str()); elem->SetText(v.path.c_str()); }
			else if constexpr (std::is_same_v<T, WpCore::Scripting::ActorRef>)
				{ elem->SetAttribute("type", "actor"); elem->SetText(std::to_string(v.guid).c_str()); }
			else
				{ elem->SetAttribute("type", "string"); elem->SetText(v.c_str()); }
		}, fieldValue);

		propsNode->InsertEndChild(elem);
	}
}

void WpCore::ECS::Components::Behaviour::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	const tinyxml2::XMLElement* propsNode = p_node->FirstChildElement("script_properties");
	if (!propsNode) return;

	for (const tinyxml2::XMLElement* elem = propsNode->FirstChildElement(); elem; elem = elem->NextSiblingElement())
	{
		const char* const name = elem->Name();
		const char* const type = elem->Attribute("type");
		if (!name || !type) continue;

		auto it = m_scriptProperties.find(name);
		if (it == m_scriptProperties.end()) continue;

		const std::string_view typeStr{type};
		auto& val = it->second;

		if (typeStr == "bool" && std::holds_alternative<bool>(val))
		{
			bool v = false;
			elem->QueryBoolText(&v);
			val = v;
		}
		else if (typeStr == "number" && std::holds_alternative<double>(val))
		{
			double v = 0.0;
			elem->QueryDoubleText(&v);
			val = v;
		}
		else if (typeStr == "string" && std::holds_alternative<std::string>(val))
			val = elem->GetText() ? elem->GetText() : "";
		else if (typeStr == "asset" && std::holds_alternative<WpCore::Scripting::AssetRef>(val))
		{
			const char* assetTypeStr = elem->Attribute("assetType");
			val = WpCore::Scripting::AssetRef{
				assetTypeStr ? WpTools::Utils::PathParser::StringToFileType(assetTypeStr)
				             : std::get<WpCore::Scripting::AssetRef>(val).fileType,
				elem->GetText() ? elem->GetText() : ""
			};
		}
		else if (typeStr == "actor" && std::holds_alternative<WpCore::Scripting::ActorRef>(val))
		{
			uint64_t guid = 0;
			if (const char* text = elem->GetText())
				guid = std::stoull(text);
			val = WpCore::Scripting::ActorRef{guid};
		}
		else
			continue;

		m_unlockedProperties.insert(name);

		if (m_script)
			m_script->SetProperty(name, val);
	}
}

void WpCore::ECS::Components::Behaviour::OnInspector(WpUI::Internal::WidgetContainer & p_root)
{
	using namespace WpCore::Helpers;

	if (!m_script)
	{
		p_root.CreateWidget<WpUI::Widgets::Texts::TextColored>("No scripting context", WPUI_STYLE(TextDisabled));
		p_root.CreateWidget<WpUI::Widgets::Layout::Dummy>();
	}
	else if (m_script->IsValid())
	{
		p_root.CreateWidget<WpUI::Widgets::Texts::TextColored>("Ready", WPUI_STYLE(Success));
		p_root.CreateWidget<WpUI::Widgets::Texts::TextColored>("Script properties will appear below", WPUI_STYLE(TextDisabled));

		for (const auto& [fieldKey, fieldValue] : m_scriptProperties)
		{
			const bool isUnlocked = m_unlockedProperties.contains(fieldKey);

			std::visit([&, key = fieldKey, unlocked = isUnlocked]<typename T>(const T&) {
				auto getter = [this, key]() -> T {
					if (auto live = m_script->GetProperty(key))
						if (auto* val = std::get_if<T>(&*live))
							return *val;
					auto it = m_scriptProperties.find(key);
					return it != m_scriptProperties.end() ? std::get<T>(it->second) : T{};
				};
				auto setter = [this, key](T newVal) {
					m_scriptProperties[key] = newVal;
					if (m_script) m_script->SetProperty(key, std::move(newVal));
				};

				// Label row: [unlock checkbox] [field title], grouped together
				auto& labelGroup = p_root.CreateWidget<WpUI::Widgets::Layout::Group>();
				auto& unlockBox = labelGroup.CreateWidget<WpUI::Widgets::Selection::CheckBox>(unlocked);
				unlockBox.lineBreak = false;
				labelGroup.CreateWidget<WpUI::Widgets::Texts::TextColored>(key, WPUI_STYLE(InspectorTitle));

				// Input widget on the row below
				WpUI::Widgets::AWidget* inputPtr = nullptr;
				if constexpr (std::is_same_v<T, bool>)
				{
					auto& w = p_root.CreateWidget<WpUI::Widgets::Selection::CheckBox>();
					auto& d = w.template AddPlugin<WpUI::Plugins::DataDispatcher<bool>>();
					d.RegisterGatherer([getter]() { bool v = getter(); return reinterpret_cast<bool&>(v); });
					d.RegisterProvider([setter](bool v) { setter(reinterpret_cast<bool&>(v)); });
					inputPtr = &w;
				}
				else if constexpr (std::is_same_v<T, double>)
				{
					auto& w = p_root.CreateWidget<WpUI::Widgets::Drags::DragSingleScalar<double>>(
						GUIDrawer::GetDataType<double>(),
						std::numeric_limits<double>::lowest(), std::numeric_limits<double>::max(),
						static_cast<double>(0), 1.f, "", GUIDrawer::GetFormat<double>()
					);
					auto& d = w.template AddPlugin<WpUI::Plugins::DataDispatcher<double>>();
					d.RegisterGatherer(getter);
					d.RegisterProvider(setter);
					inputPtr = &w;
				}
				else if constexpr (std::is_same_v<T, WpCore::Scripting::AssetRef>)
				{
					const auto fileType = getter().fileType;

					auto pathGatherer = [getter]() { return getter().path; };
					auto pathProvider = [setter, getter](std::string newPath) {
						auto ref = getter();
						ref.path = std::move(newPath);
						setter(std::move(ref));
					};

					// Create the AssetField directly (without a GUIDrawer title, since the
					// label row above already serves that purpose).
					auto& w = p_root.CreateWidget<WpUI::Widgets::InputFields::AssetField>(pathGatherer());
					w.iconTextureID = WpCore::Helpers::GUIHelpers::GetIconForFileType(fileType);
					w.displayFormatter = &WpCore::Helpers::GUIDrawer::GetAssetDisplayName;
					w.tooltipFormatter = &WpCore::Helpers::GUIDrawer::GetAssetTooltip;

					auto widgetPtr = std::shared_ptr<WpUI::Widgets::InputFields::AssetField>(&w, [](void*) {});
					w.template AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>().RegisterGatherer(pathGatherer);

					w.template AddPlugin<WpUI::Plugins::DDTarget<std::pair<std::string, WpUI::Widgets::Layout::Group*>>>("File").DataReceivedEvent +=
						[widgetPtr, pathProvider, fileType](auto p_receivedData)
					{
						const bool typeMatch = fileType == WpTools::Utils::PathParser::EFileType::UNKNOWN
							|| WpTools::Utils::PathParser::GetFileType(p_receivedData.first) == fileType;
						if (typeMatch)
						{
							widgetPtr->content = p_receivedData.first;
							pathProvider(p_receivedData.first);
						}
					};

					auto token = std::make_shared<bool>(true);
					w.ClickedEvent += [widgetPtr, pathProvider, fileType, token]()
					{
						std::weak_ptr<bool> weak = token;
						WpCore::Helpers::GUIHelpers::OpenAssetPicker(fileType,
							[widgetPtr, pathProvider, weak](const std::string& p_path)
							{
								if (!weak.expired())
								{
									widgetPtr->content = p_path;
									pathProvider(p_path);
								}
							}, true, true);
					};

					w.DoubleClickedEvent += [widgetPtr] { WpCore::Helpers::GUIHelpers::Open(widgetPtr->content); };

					inputPtr = &w;
				}
				else if constexpr (std::is_same_v<T, WpCore::Scripting::ActorRef>)
				{
					// Determine display name and tooltip from the scene.
					auto resolveDisplayName = [](uint64_t guid) -> std::string {
						if (guid == 0) return "";
						auto* scene = WPSERVICE(WpCore::SceneSystem::SceneManager).GetCurrentScene();
						auto* actor = scene ? scene->FindActorByGUID(guid) : nullptr;
						return actor ? actor->GetName() : "(Missing)";
					};

					const WpCore::Scripting::ActorRef initial = getter();
					auto& w = p_root.CreateWidget<WpUI::Widgets::InputFields::ActorField>(initial.guid);
					w.iconTextureID = WpCore::Helpers::GUIHelpers::GetActorIconID();
					w.displayFormatter = [resolveDisplayName](uint64_t guid) { return resolveDisplayName(guid); };
					w.tooltipFormatter = [](uint64_t guid) -> std::string {
						return guid != 0 ? std::format("GUID: {:016X}", guid) : "";
					};

					auto widgetPtr = std::shared_ptr<WpUI::Widgets::InputFields::ActorField>(&w, [](void*) {});

					w.template AddPlugin<WpUI::Plugins::DataDispatcher<uint64_t>>().RegisterGatherer(
						[getter]() -> uint64_t { return getter().guid; }
					);

					// Drag-drop: accept an actor dropped from the hierarchy.
					using ActorPayload = std::pair<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*>;
					w.template AddPlugin<WpUI::Plugins::DDTarget<ActorPayload>>("Actor").DataReceivedEvent +=
						[widgetPtr, setter](ActorPayload p_payload)
					{
						if (p_payload.first)
						{
							widgetPtr->content = p_payload.first->GetGUID();
							setter(WpCore::Scripting::ActorRef{widgetPtr->content});
						}
					};

					// Double-click: select the referenced actor in the hierarchy.
					w.DoubleClickedEvent += [widgetPtr]()
					{
						WpCore::Helpers::GUIHelpers::SelectActor(widgetPtr->content);
					};

					// Picker button: list all scene actors.
					auto token = std::make_shared<bool>(true);
					w.ClickedEvent += [widgetPtr, setter, token]()
					{
						auto* scene = WPSERVICE(WpCore::SceneSystem::SceneManager).GetCurrentScene();
						if (!scene) return;

						std::weak_ptr<bool> weak = token;
						WpCore::Helpers::GUIHelpers::PickerItemList items;
						items.Add({ "__none__", "None", "Clear the current selection", 0u,
							[widgetPtr, setter, weak]()
							{
								if (weak.expired()) return;
								widgetPtr->content = 0;
								setter(WpCore::Scripting::ActorRef{0});
							}
						});
						for (auto& actor : scene->GetActors())
						{
							const uint64_t guid = actor->GetGUID();
							items.Add({
								std::to_string(guid),
								actor->GetName(),
								"GUID: " + std::format("{:016X}", guid),
								WpCore::Helpers::GUIHelpers::GetActorIconID(),
								[widgetPtr, setter, guid, weak]()
								{
									if (!weak.expired())
									{
										widgetPtr->content = guid;
										setter(WpCore::Scripting::ActorRef{guid});
									}
								}
							});
						}

						WpCore::Helpers::GUIHelpers::OpenPicker(std::move(items), "Select Actor");
					};

					inputPtr = &w;
				}
				else
				{
					auto& w = p_root.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
					auto& d = w.template AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>();
					d.RegisterGatherer(getter);
					d.RegisterProvider(setter);
					inputPtr = &w;
				}

				auto& inputWidget = *inputPtr;
				inputWidget.disabled = !unlocked;

				unlockBox.ValueChangedEvent += [this, key, &inputWidget](bool checked) {
					if (checked)
					{
						m_unlockedProperties.insert(key);
					}
					else
					{
						m_unlockedProperties.erase(key);
						if (auto it = m_scriptDefaults.find(key); it != m_scriptDefaults.end())
						{
							m_scriptProperties[key] = it->second;
							if (m_script) m_script->SetProperty(key, it->second);
						}
					}
					inputWidget.disabled = !checked;
				};
			}, fieldValue);
		}
	}
	else
	{
		p_root.CreateWidget<WpUI::Widgets::Texts::TextColored>("Invalid Script", WPUI_STYLE(Danger));
		p_root.CreateWidget<WpUI::Widgets::Texts::TextColored>("Check the console for more information.", WPUI_STYLE(TextDisabled));
	}
}
