/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Resources/Loaders/TextureLoader.h>

#include <WpUI/Panels/PanelWindow.h>
#include <WpUI/Widgets/Layout/GroupCollapsable.h>
#include <WpUI/Widgets/Visual/Separator.h>
#include <WpUI/Widgets/Selection/CheckBox.h>

#include "WpEditor/Panels/Hierarchy.h"
#include "WpEditor/Panels/AssetBrowser.h"

namespace WpEditor::Panels
{
	class Inspector : public WpUI::Panels::PanelWindow
	{
	public:
		/**
		* Constructor
		* @param p_title
		* @param p_opened
		* @param p_windowSettings
		*/
		Inspector
		(
			const std::string& p_title,
			bool p_opened,
			const WpUI::Settings::PanelWindowSettings& p_windowSettings
		);

		/**
		* Destructor
		*/
		~Inspector();

		/**
		* Focus the given actor
		* @param p_target
		*/
		void FocusActor(WpCore::ECS::Actor& p_target);

		/**
		* Unfocus the currently targeted actor
		*/
		void UnFocus();

		/**
		* Returns the currently selected actor
		*/
		WpTools::Utils::OptRef<WpCore::ECS::Actor> GetTargetActor() const;

		/**
		* Refresh the inspector
		*/
		void Refresh();

	private:
		void _Populate();
		void _PopulateActorInfo();
		void _PopulateActorComponents();
		void _PopulateActorBehaviours();
		void _DrawAddSection();
		void _DrawComponent(WpCore::ECS::Components::AComponent& p_component, int p_index, int p_total);
		void _DrawBehaviour(WpCore::ECS::Components::Behaviour& p_behaviour, int p_index, int p_total);

	private:
		WpTools::Utils::OptRef<WpCore::ECS::Actor> m_targetActor = std::nullopt;
		WpUI::Widgets::Layout::Group* m_content;

		uint64_t m_componentAddedListener	= 0;
		uint64_t m_componentRemovedListener = 0;
		uint64_t m_behaviourAddedListener	= 0;
		uint64_t m_behaviourRemovedListener = 0;
		uint64_t m_destroyedListener		= 0;
	};
}