/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpEditor/Panels/Hierarchy.h"
#include "WpEditor/Core/EditorActions.h"

#include <algorithm>
#include <cstdint>

#include <WpUI/Styling/Style.h>
#include <WpUI/Widgets/Buttons/Button.h>
#include <WpUI/Widgets/Selection/CheckBox.h>
#include <WpUI/Widgets/Visual/Separator.h>
#include <WpUI/Plugins/DDSource.h>
#include <WpUI/Plugins/DDTarget.h>

#include <WpDebug/Logger.h>

#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/GUIHelpers.h>
#include <WpCore/Helpers/GUIDrawer.h>

#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/ECS/Components/CPointLight.h>
#include <WpCore/ECS/Components/CDirectionalLight.h>
#include <WpCore/ECS/Components/CSpotLight.h>
#include <WpCore/ECS/Components/CAmbientBoxLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/ECS/Components/CPhysicalBox.h>
#include <WpCore/ECS/Components/CPhysicalSphere.h>
#include <WpCore/ECS/Components/CPhysicalCapsule.h>
#include <WpCore/ECS/Components/CAudioSource.h>
#include <WpCore/ECS/Components/CAudioListener.h>

#include <WpUI/Plugins/ContextualMenu.h>
#include <WpWindowing/Dialogs/MessageBox.h>
#include <WpWindowing/Dialogs/SaveFileDialog.h>

#include <WpTools/Utils/PathParser.h>

#include "WpEditor/Core/EditorResources.h"
#include "WpEditor/Utils/ActorCreationMenu.h"

namespace
{
	const WpCore::ECS::Actor* GetPrefabInstanceRoot(const WpCore::ECS::Actor& p_actor)
	{
		const WpCore::ECS::Actor* current = &p_actor;

		while (current)
		{
			if (current->HasPrefabSource())
			{
				return current;
			}

			current = current->GetParent();
		}

		return nullptr;
	}

	bool IsPartOfPrefabInstance(const WpCore::ECS::Actor& p_actor)
	{
		return GetPrefabInstanceRoot(p_actor) != nullptr;
	}
}

class ActorContextualMenu : public WpUI::Plugins::ContextualMenu
{
public:
	ActorContextualMenu(WpCore::ECS::Actor* p_target, WpUI::Widgets::Layout::TreeNode* p_treeNode = nullptr, bool p_panelMenu = false) :
		m_targetActor(p_target),
		m_treeNode(p_treeNode)
	{
		using namespace WpUI::Panels;
		using namespace WpUI::Widgets;
		using namespace WpUI::Widgets::Menu;
		using namespace WpCore::ECS::Components;

		if (m_targetActor)
		{
			auto& focusButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Focus");
			focusButton.ClickedEvent += [this]
			{
				if (auto* target = GetTargetActor())
				{
					EDITOR_EXEC(MoveToTarget(*target));
				}
			};

			auto& copyButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Copy");
			copyButton.ClickedEvent += [this]
			{
				if (auto* target = GetTargetActor())
				{
					EDITOR_EXEC(CopyActor(*target));
				}
			};

			auto& duplicateButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Duplicate");
			duplicateButton.ClickedEvent += [this]
			{
				if (auto* target = GetTargetActor())
				{
					EDITOR_EXEC(DelayAction(EDITOR_BIND(DuplicateActor, std::ref(*target), nullptr, true, true), 0));
				}
			};

			auto& pasteButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Paste");
			pasteButton.ClickedEvent += [this]
			{
				if (auto* target = GetTargetActor())
				{
					EDITOR_EXEC(DelayAction(EDITOR_BIND(PasteActor, target), 0));
				}
			};
			
			auto& saveAsPrefabButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Save as Prefab...");
			saveAsPrefabButton.ClickedEvent += [this]
			{
				auto* target = GetTargetActor();
				if (!target)
				{
					return;
				}

				WpWindowing::Dialogs::SaveFileDialog dialog("Save Prefab");
				dialog.SetInitialDirectory(EDITOR_CONTEXT(projectAssetsPath).string());
				dialog.SetInitialFilename(target->GetName());
				dialog.DefineExtension("WaspEngine Prefab", ".wpprefab");
				dialog.Show();

				if (!dialog.HasSucceeded())
				{
					return;
				}

				if (dialog.IsFileExisting())
				{
					WpWindowing::Dialogs::MessageBox message(
						"File already exists!",
						"The file \"" + dialog.GetSelectedFileName() + "\" already exists.\n\nOverwriting this file will replace the previous prefab content.\n\nAre you ok with that?",
						WpWindowing::Dialogs::MessageBox::EMessageType::WARNING,
						WpWindowing::Dialogs::MessageBox::EButtonLayout::YES_NO,
						true
					);

					if (message.GetUserAction() != WpWindowing::Dialogs::MessageBox::EUserAction::YES)
					{
						return;
					}
				}

				EDITOR_EXEC(SaveActorAsPrefab(*target, dialog.GetSelectedFilePath()));
			};

			auto& applyToPrefabButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Apply to Prefab");
			m_applyToPrefabButton = &applyToPrefabButton;
			applyToPrefabButton.ClickedEvent += [this]
			{
				if (auto* target = GetTargetActor())
				{
					EDITOR_EXEC(ApplyActorToPrefab(*target));
				}
			};

			auto& revertToPrefabButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Revert to Prefab");
			m_revertToPrefabButton = &revertToPrefabButton;
			revertToPrefabButton.ClickedEvent += [this]
			{
				if (auto* target = GetTargetActor())
				{
					EDITOR_EXEC(RevertActorToPrefab(*target));
				}
			};

			auto& deleteButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Delete");
			deleteButton.ClickedEvent += [this]
			{
				if (auto* target = GetTargetActor())
				{
					EDITOR_EXEC(DestroyActor(std::ref(*target)));
				}
			};

			auto& renameMenu = CreateWidget<WpUI::Widgets::Menu::MenuList>("Rename to...");

			auto& nameEditor = renameMenu.CreateWidget<WpUI::Widgets::InputFields::InputText>("");
			nameEditor.selectAllOnClick = true;

			renameMenu.ClickedEvent += [this, &nameEditor]
			{
				if (auto* target = GetTargetActor())
				{
					nameEditor.content = target->GetName();
				}
			};

			nameEditor.EnterPressedEvent += [this](std::string p_newName)
			{
				if (auto* target = GetTargetActor())
				{
					target->SetName(p_newName);
				}
			};
		}
		else
		{
			auto& pasteButton = CreateWidget<WpUI::Widgets::Menu::MenuItem>("Paste");
			pasteButton.ClickedEvent += [this]
			{
				EDITOR_EXEC(DelayAction(EDITOR_BIND(PasteActor, nullptr), 0));
			};
		}

		auto& createActor = CreateWidget<WpUI::Widgets::Menu::MenuList>("Create...");

		const auto onItemClicked =
			m_treeNode ?
			std::make_optional<std::function<void()>>(
				std::bind(&WpUI::Widgets::Layout::TreeNode::Open, m_treeNode)
			) :
			std::nullopt;

		WpEditor::Utils::ActorCreationMenu::GenerateActorCreationMenu(
			createActor,
			m_targetActor,
			onItemClicked
		);
	}

	virtual void Execute(WpUI::Plugins::EPluginExecutionContext p_context) override
	{
		if (m_applyToPrefabButton || m_revertToPrefabButton)
		{
			auto* target = GetTargetActor();
			const bool canEditPrefab = target && GetPrefabInstanceRoot(*target) != nullptr;

			if (m_applyToPrefabButton)
			{
				m_applyToPrefabButton->enabled = canEditPrefab;
			}

			if (m_revertToPrefabButton)
			{
				m_revertToPrefabButton->enabled = canEditPrefab;
			}
		}

		if (m_widgets.size() > 0)
			WpUI::Plugins::ContextualMenu::Execute(p_context);
	}

private:
	WpCore::ECS::Actor* GetTargetActor() const
	{
		if (!m_targetActor)
		{
			return nullptr;
		}

		auto* currentScene = EDITOR_CONTEXT(sceneManager).GetCurrentScene();
		if (!currentScene)
		{
			return nullptr;
		}

		const auto& actors = currentScene->GetActors();
		const bool actorIsStillInScene =
			std::find(actors.begin(), actors.end(), m_targetActor) != actors.end();

		return actorIsStillInScene ? m_targetActor : nullptr;
	}

	WpCore::ECS::Actor* m_targetActor = nullptr;
	WpUI::Widgets::Layout::TreeNode* m_treeNode;
	WpUI::Widgets::Menu::MenuItem* m_applyToPrefabButton = nullptr;
	WpUI::Widgets::Menu::MenuItem* m_revertToPrefabButton = nullptr;
};

void ExpandTreeNode(WpUI::Widgets::Layout::TreeNode& p_toExpand)
{
	p_toExpand.Open();

	if (p_toExpand.HasParent())
	{
		if (auto parent = dynamic_cast<WpUI::Widgets::Layout::TreeNode*>(p_toExpand.GetParent()); parent)
		{
			ExpandTreeNode(*parent);
		}
	}
}

std::vector<WpUI::Widgets::Layout::TreeNode*> nodesToCollapse;
std::vector<WpUI::Widgets::Layout::TreeNode*> founds;

void ExpandTreeNodeAndEnable(WpUI::Widgets::Layout::TreeNode& p_toExpand)
{
	if (!p_toExpand.IsOpened())
	{
		p_toExpand.Open();
		nodesToCollapse.push_back(&p_toExpand);
	}

	p_toExpand.enabled = true;

	if (p_toExpand.HasParent())
	{
		if (auto parent = dynamic_cast<WpUI::Widgets::Layout::TreeNode*>(p_toExpand.GetParent()); parent)
		{
			ExpandTreeNodeAndEnable(*parent);
		}
	}
}

WpEditor::Panels::Hierarchy::Hierarchy
(
	const std::string & p_title,
	bool p_opened,
	const WpUI::Settings::PanelWindowSettings& p_windowSettings
) :
	PanelWindow(p_title, p_opened, p_windowSettings),
	m_actions(CreateWidget<WpUI::Widgets::Layout::Group>()),
	m_actors(CreateWidget<WpUI::Widgets::Layout::Group>())
{
	const uint32_t searchIconID = []{
		if (auto* tex = EDITOR_CONTEXT(editorResources)->GetTexture("Search"))
			return tex->GetTexture().GetID();
		return 0u;
	}();

	auto& searchBar = WpCore::Helpers::GUIDrawer::DrawSearchBar(m_actions, searchIconID);
	searchBar.ContentChangedEvent += [this](const std::string& p_content)
	{
		founds.clear();
		auto content = p_content;
		std::transform(content.begin(), content.end(), content.begin(), ::tolower);

		for (auto& [actor, item] : m_widgetActorLink)
		{
			if (!p_content.empty())
			{
				auto itemName = item->name;
				std::transform(itemName.begin(), itemName.end(), itemName.begin(), ::tolower);

				if (itemName.find(content) != std::string::npos)
				{
					founds.push_back(item);
				}

				item->enabled = false;
			}
			else
			{
				item->enabled = true;
			}
		}

		for (auto node : founds)
		{
			node->enabled = true;

			if (node->HasParent())
			{
				if (auto parent = dynamic_cast<WpUI::Widgets::Layout::TreeNode*>(node->GetParent()); parent)
				{
					ExpandTreeNodeAndEnable(*parent);
				}
			}
		}

		if (p_content.empty())
		{
			for (auto node : nodesToCollapse)
			{
				node->Close();
			}

			nodesToCollapse.clear();
		}
	};

	auto& windowDDTarget = AddPlugin<WpUI::Plugins::DDTarget<std::pair<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*>>>("Actor");
	windowDDTarget.showYellowRect = false;
	windowDDTarget.DataReceivedEvent += [this](std::pair<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*> p_element)
	{
		if (p_element.second->HasParent())
		{
			p_element.second->GetParent()->UnconsiderWidget(*p_element.second);
		}

		ConsiderWidget(*p_element.second);

		p_element.first->DetachFromParent();

		EDITOR_CONTEXT(sceneManager).GetCurrentScene()->MoveActorToBack(*p_element.first);
	};

	AddPlugin<ActorContextualMenu>(nullptr, nullptr);

	// Subscribe to the editor/actor events and keep the listener IDs, so
	// the destructor can unregister them. Previously the IDs were discarded,
	// which meant a Hierarchy deleted before its actors left dangling
	// callbacks bound to `this` (use-after-free on the next event).
	m_unselectedListener = EDITOR_EVENT(ActorUnselectedEvent).AddListener(std::bind(&Hierarchy::UnselectActorsWidgets, this));
	m_sceneUnloadListener = EDITOR_CONTEXT(sceneManager).SceneUnloadEvent.AddListener(std::bind(&Hierarchy::Clear, this));
	m_createdListener = WpCore::ECS::Actor::CreatedEvent.AddListener(std::bind(&Hierarchy::AddActorByInstance, this, std::placeholders::_1));
	m_destroyedListener = WpCore::ECS::Actor::DestroyedEvent.AddListener(std::bind(&Hierarchy::DeleteActorByInstance, this, std::placeholders::_1));
	m_selectedListener = EDITOR_EVENT(ActorSelectedEvent).AddListener(std::bind(&Hierarchy::SelectActorByInstance, this, std::placeholders::_1));
	m_attachedListener = WpCore::ECS::Actor::AttachEvent.AddListener(std::bind(&Hierarchy::AttachActorToParent, this, std::placeholders::_1));
	m_detachedListener = WpCore::ECS::Actor::DettachEvent.AddListener(std::bind(&Hierarchy::DetachFromParent, this, std::placeholders::_1));
}

WpEditor::Panels::Hierarchy::~Hierarchy()
{
	EDITOR_EVENT(ActorUnselectedEvent).RemoveListener(m_unselectedListener);
	EDITOR_EVENT(ActorSelectedEvent).RemoveListener(m_selectedListener);
	EDITOR_CONTEXT(sceneManager).SceneUnloadEvent.RemoveListener(m_sceneUnloadListener);
	WpCore::ECS::Actor::CreatedEvent.RemoveListener(m_createdListener);
	WpCore::ECS::Actor::DestroyedEvent.RemoveListener(m_destroyedListener);
	WpCore::ECS::Actor::AttachEvent.RemoveListener(m_attachedListener);
	WpCore::ECS::Actor::DettachEvent.RemoveListener(m_detachedListener);
}

void WpEditor::Panels::Hierarchy::Clear()
{
	EDITOR_EXEC(UnselectActor());

	m_actors.RemoveAllWidgets();
	m_widgetActorLink.clear();
}

void WpEditor::Panels::Hierarchy::UnselectActorsWidgets()
{
	for (auto& widget : m_widgetActorLink)
		widget.second->selected = false;
}

void WpEditor::Panels::Hierarchy::SelectActorByInstance(WpCore::ECS::Actor& p_actor)
{
	if (auto result = m_widgetActorLink.find(&p_actor); result != m_widgetActorLink.end())
		if (result->second)
			SelectActorByWidget(*result->second);
}

void WpEditor::Panels::Hierarchy::SelectActorByWidget(WpUI::Widgets::Layout::TreeNode & p_widget)
{
	UnselectActorsWidgets();

	p_widget.selected = true;

	if (p_widget.HasParent())
	{
		if (auto parent = dynamic_cast<WpUI::Widgets::Layout::TreeNode*>(p_widget.GetParent()); parent)
		{
			ExpandTreeNode(*parent);
		}
	}
}

void WpEditor::Panels::Hierarchy::AttachActorToParent(WpCore::ECS::Actor & p_actor)
{
	auto actorWidget = m_widgetActorLink.find(&p_actor);

	if (actorWidget != m_widgetActorLink.end())
	{
		auto widget = actorWidget->second;

		if (widget->HasParent())
		{
			widget->GetParent()->UnconsiderWidget(*widget);
		}

		if (p_actor.HasParent())
		{
			if (auto parentWidget = m_widgetActorLink.find(p_actor.GetParent()); parentWidget != m_widgetActorLink.end())
			{
				parentWidget->second->leaf = false;
				parentWidget->second->ConsiderWidget(*widget);
			}
		}
	}
}

void WpEditor::Panels::Hierarchy::DetachFromParent(WpCore::ECS::Actor & p_actor)
{
	if (auto actorWidget = m_widgetActorLink.find(&p_actor); actorWidget != m_widgetActorLink.end())
	{
		if (p_actor.HasParent() && p_actor.GetParent()->GetChildren().size() == 1)
		{
			if (auto parentWidget = m_widgetActorLink.find(p_actor.GetParent()); parentWidget != m_widgetActorLink.end())
			{
				parentWidget->second->leaf = true;
			}
		}

		auto widget = actorWidget->second;

		if (widget->HasParent())
		{
			widget->GetParent()->UnconsiderWidget(*widget);
		}

		ConsiderWidget(*widget);
	}
}

void WpEditor::Panels::Hierarchy::DeleteActorByInstance(WpCore::ECS::Actor& p_actor)
{
	if (auto result = m_widgetActorLink.find(&p_actor); result != m_widgetActorLink.end())
	{
		if (result->second)
		{
			result->second->Destroy();
		}

		if (p_actor.HasParent() && p_actor.GetParent()->GetChildren().size() == 1)
		{
			if (auto parentWidget = m_widgetActorLink.find(p_actor.GetParent()); parentWidget != m_widgetActorLink.end())
			{
				parentWidget->second->leaf = true;
			}
		}

		m_widgetActorLink.erase(result);
	}
}

void WpEditor::Panels::Hierarchy::AddActorByInstance(WpCore::ECS::Actor & p_actor)
{
	auto& textSelectable = m_actors.CreateWidget<WpUI::Widgets::Layout::TreeNode>(p_actor.GetName(), true);
	textSelectable.leaf = true;

	const uint32_t actorIconID = WpCore::Helpers::GUIHelpers::GetActorIconID();
	const uint32_t prefabIconID = WpCore::Helpers::GUIHelpers::GetIconForFileType(WpTools::Utils::PathParser::EFileType::PREFAB);

	textSelectable.iconTextureID = IsPartOfPrefabInstance(p_actor) && prefabIconID != 0 ? prefabIconID : actorIconID;

	textSelectable.AddPlugin<ActorContextualMenu>(&p_actor, &textSelectable);
	textSelectable.AddPlugin<WpUI::Plugins::DDSource<std::pair<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*>>>("Actor", "Attach to...", std::make_pair(&p_actor, &textSelectable));
	textSelectable.AddPlugin<WpUI::Plugins::DDTarget<std::pair<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*>>>("Actor").DataReceivedEvent += [&p_actor, &textSelectable](std::pair<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*> p_element)
	{
		if (&p_actor == p_element.first)
		{
			return;
		}

		if (p_actor.IsDescendantOf(p_element.first))
		{
			WPLOG_WARNING("Cannot attach \"" + p_element.first->GetName() + "\" to \"" + p_actor.GetName() + "\" because it is a descendant of the latter.");
			return;
		}

		p_element.first->SetParent(p_actor);

		EDITOR_CONTEXT(sceneManager).GetCurrentScene()->MoveActorToBack(*p_element.first);
	};
	auto& dispatcher = textSelectable.AddPlugin<WpUI::Plugins::DataDispatcher<std::string>>();

	WpCore::ECS::Actor* targetPtr = &p_actor;
	dispatcher.RegisterGatherer([targetPtr, &textSelectable, actorIconID, prefabIconID]
	{
		const bool isActive = targetPtr->IsActive();
		textSelectable.labelColor = isActive
			? WPUI_STYLE(Text)
			: WPUI_STYLE(TextDisabled);

		textSelectable.iconTextureID = IsPartOfPrefabInstance(*targetPtr) && prefabIconID != 0 ? prefabIconID : actorIconID;

		return targetPtr->GetName();
	});

	m_widgetActorLink[targetPtr] = &textSelectable;

	textSelectable.ClickedEvent += EDITOR_BIND(SelectActor, std::ref(p_actor));
	textSelectable.DoubleClickedEvent += EDITOR_BIND(MoveToTarget, std::ref(p_actor));
}
