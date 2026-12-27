/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpRendering/Entities/Camera.h>
#include <WpRendering/Features/DebugShapeRenderFeature.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/SceneSystem/SceneManager.h>
#include <WpCore/ECS/Components/CModelRenderer.h>
#include <WpCore/Resources/Material.h>
#include <WpCore/ECS/Components/CAmbientBoxLight.h>
#include <WpCore/ECS/Components/CAmbientSphereLight.h>
#include <WpCore/Rendering/SceneRenderer.h>
#include "WpEditor/Core/GizmoBehaviour.h"

#include "WpEditor/Core/Context.h"

namespace WpEditor::Panels { class AView; }

namespace WpEditor::Rendering
{
	/**
	* Provide a debug layer on top of the default scene renderer to see "invisible" entities such as
	* lights, cameras, 
	*/
	class DebugSceneRenderer : public WpCore::Rendering::SceneRenderer
	{
	public:
		struct DebugSceneDescriptor
		{
			WpEditor::Core::EGizmoOperation gizmoOperation;
			WpTools::Utils::OptRef<WpCore::ECS::Actor> highlightedActor;
			WpTools::Utils::OptRef<WpCore::ECS::Actor> selectedActor;
			std::optional<WpEditor::Core::GizmoBehaviour::EDirection> highlightedGizmoDirection;
		};

		/**
		* Constructor of the Renderer
		* @param p_driver
		*/
		DebugSceneRenderer(WpRendering::Context::Driver& p_driver);
	};
}