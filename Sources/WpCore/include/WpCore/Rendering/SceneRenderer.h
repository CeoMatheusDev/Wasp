/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <map>

#include <WpRendering/Graphics/Buffer.h>

#include <WpRendering/Core/CompositeRenderer.h>
#include <WpRendering/Data/Frustum.h>
#include <WpRendering/Entities/Drawable.h>
#include <WpRendering/Resources/Mesh.h>

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CCamera.h>
#include <WpCore/Rendering/EVisibilityFlags.h>
#include <WpCore/Resources/Material.h>
#include <WpCore/SceneSystem/Scene.h>

namespace WpCore::Rendering
{
	/**
	* Extension of the CompositeRenderer adding support for the scene system (parsing/drawing entities)
	*/
	class SceneRenderer : public WpRendering::Core::CompositeRenderer
	{
	public:
		enum class EOrderingMode
		{
			BACK_TO_FRONT,
			FRONT_TO_BACK,
		};

		template<EOrderingMode OrderingMode, bool BatchMaterial>
		struct DrawOrder
		{
			const int order;
			const uintptr_t materialKey;
			const float distance;

			/**
			* Determines the order of the drawables.
			* @param p_other
			*/
			bool operator<(const DrawOrder& p_other) const
			{
				if (order == p_other.order)
				{
					if constexpr (BatchMaterial)
					{
						if (materialKey != p_other.materialKey)
						{
							return materialKey < p_other.materialKey;
						}
					}

					if constexpr (OrderingMode == EOrderingMode::BACK_TO_FRONT)
					{
						return distance > p_other.distance;
					}
					else
					{
						return distance < p_other.distance;
					}
				}
				else
				{
					return order < p_other.order;
				}
			}
		};

		template<EOrderingMode OrderingMode, bool BatchMaterial = false>
		using DrawableMap = std::multimap<DrawOrder<OrderingMode, BatchMaterial>, WpRendering::Entities::Drawable>;

		/**
		* Input data for the scene renderer.
		*/
		struct SceneDescriptor
		{
			WpCore::SceneSystem::Scene& scene;
			WpTools::Utils::OptRef<const WpRendering::Data::Frustum> frustumOverride;
			WpTools::Utils::OptRef<WpRendering::Data::Material> overrideMaterial;
			WpTools::Utils::OptRef<WpRendering::Data::Material> fallbackMaterial;
		};

		struct SceneParsingInput
		{
			WpCore::SceneSystem::Scene& scene;
		};

		/**
		* Result of the scene parsing, containing the drawables to be rendered.
		*/
		struct SceneDrawablesDescriptor
		{
			std::vector<WpRendering::Entities::Drawable> drawables;
		};

		/**
		* Additional information for a drawable computed by the scene renderer.
		*/
		struct SceneDrawableDescriptor
		{
			WpCore::ECS::Actor& actor;
			EVisibilityFlags visibilityFlags = EVisibilityFlags::NONE;
			std::optional<WpRendering::Geometry::BoundingSphere> bounds;
		};

		/**
		* Filtered drawables for the scene, categorized by their render pass, and sorted by their draw order.
		*/
		struct SceneFilteredDrawablesDescriptor
		{
			DrawableMap<EOrderingMode::FRONT_TO_BACK, true> opaques;
			DrawableMap<EOrderingMode::BACK_TO_FRONT> transparents;
			DrawableMap<EOrderingMode::BACK_TO_FRONT> ui;
		};

		struct SceneDrawablesFilteringInput
		{
			const WpRendering::Entities::Camera& camera;
			WpTools::Utils::OptRef<const WpRendering::Data::Frustum> frustumOverride;
			WpTools::Utils::OptRef<WpRendering::Data::Material> overrideMaterial;
			WpTools::Utils::OptRef<WpRendering::Data::Material> fallbackMaterial;
			EVisibilityFlags requiredVisibilityFlags = EVisibilityFlags::NONE;
			bool includeUI = true; // Whether to include UI drawables in the filtering
			bool includeTransparent = true; // Whether to include transparent drawables in the filtering
			bool includeOpaque = true; // Whether to include opaque drawables in the filtering
		};

		/**
		* Constructor of the Renderer
		* @param p_driver
		* @param p_stencilWrite (if set to true, also write all the scene geometry to the stencil buffer)
		*/
		SceneRenderer(WpRendering::Context::Driver& p_driver, bool p_stencilWrite = false);

		/**
		* Begin Frame
		* @param p_frameDescriptor
		*/
		virtual void BeginFrame(const WpRendering::Data::FrameDescriptor& p_frameDescriptor) override;

		/**
		* Draw a model with a single material
		* @param p_pso
		* @param p_model
		* @param p_material
		* @param p_modelMatrix
		*/
		virtual void DrawModelWithSingleMaterial(
			WpRendering::Data::PipelineState p_pso,
			WpRendering::Resources::Model& p_model,
			WpRendering::Data::Material& p_material,
			const WpMaths::FMatrix4& p_modelMatrix
		);

		/**
		* Parse the scene (as defined in the SceneDescriptor) to find the drawables to render.
		* @param p_sceneDescriptor
		* @param p_options
		*/
		SceneDrawablesDescriptor ParseScene(
			const SceneParsingInput& p_input
		);

		/**
		* Filter and prepare drawables based on the given context.
		* This is where culling and sorting happens.
		* @param p_drawables
		* @param p_filteringInput
		*/
		SceneFilteredDrawablesDescriptor FilterDrawables(
			const SceneDrawablesDescriptor& p_drawables,
			const SceneDrawablesFilteringInput& p_filteringInput
		);
	};
}
