/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Resources/Loaders/TextureLoader.h>
#include <WpRendering/Entities/Camera.h>

#include <WpCore/SceneSystem/SceneManager.h>

#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Layout/Group.h>
#include <WpUI/Widgets/Layout/TreeNode.h>

#include <WpTools/Eventing/Event.h>

namespace WpEditor::Panels
{
	class Hierarchy : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		Hierarchy
		(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Destructor. Unregisters every listener this panel attached to the
		* editor/actor events, so events fired after the panel is gone can
		* never call into a destroyed Hierarchy.
		*/
		~Hierarchy();
		
		/**
		* Clear hierarchy nodes
		*/
		void Clear();

		/**
		* Unselect every widgets
		*/
		void UnselectActorsWidgets();

		/**
		* Select the widget corresponding to the given actor
		* @param p_actor
		*/
		void SelectActorByInstance(WpCore::ECS::Actor& p_actor);

		/**
		* Select the widget
		* @param p_actor
		*/
		void SelectActorByWidget(WpUI::Widgets::Layout::TreeNode& p_widget);

		/**
		* Attach the given actor linked widget to its parent widget
		* @param p_actor
		*/
		void AttachActorToParent(WpCore::ECS::Actor& p_actor);

		/**
		* Detach the given actor linked widget from its parent widget
		* @param p_actor
		*/
		void DetachFromParent(WpCore::ECS::Actor& p_actor);

		/**
		* Delete the widget referencing the given actor
		* @param p_actor
		*/
		void DeleteActorByInstance(WpCore::ECS::Actor& p_actor);

		/**
		* Add a widget referencing the given actor
		* @param p_actor
		*/
		void AddActorByInstance(WpCore::ECS::Actor& p_actor);

	public:
		WpTools::Eventing::Event<WpCore::ECS::Actor&> ActorSelectedEvent;
		WpTools::Eventing::Event<WpCore::ECS::Actor&> ActorUnselectedEvent;

	private:
		// Listener IDs returned when subscribing to the editor/actor events
		// in the constructor; removed again in the destructor.
		WpTools::Eventing::ListenerID m_unselectedListener = 0;
		WpTools::Eventing::ListenerID m_selectedListener = 0;
		WpTools::Eventing::ListenerID m_sceneUnloadListener = 0;
		WpTools::Eventing::ListenerID m_createdListener = 0;
		WpTools::Eventing::ListenerID m_destroyedListener = 0;
		WpTools::Eventing::ListenerID m_attachedListener = 0;
		WpTools::Eventing::ListenerID m_detachedListener = 0;

		std::unordered_map<WpCore::ECS::Actor*, WpUI::Widgets::Layout::TreeNode*> m_widgetActorLink;
		WpUI::Internal::WidgetContainer& m_actions;
		WpUI::Internal::WidgetContainer& m_actors;
	};
}