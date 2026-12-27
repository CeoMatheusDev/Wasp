/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <tracy/Tracy.hpp>

#include <WpCore/ECS/Components/CMaterialRenderer.h>
#include <WpCore/Rendering/EngineDrawableDescriptor.h>
#include <WpCore/Rendering/ReflectionRenderFeature.h>
#include <WpRendering/Context/Driver.h>
#include <WpDebug/Logger.h>
#include <WpRendering/Features/LightingRenderFeature.h>

namespace
{
	bool IsAffectedByReflectionProbe(
		const WpMaths::FMatrix4& p_modelMatrix,
		const WpRendering::Geometry::BoundingSphere& p_bounds,
		const WpCore::ECS::Components::CReflectionProbe& p_probe
	)
	{
		if (p_probe.GetInfluencePolicy() == WpCore::ECS::Components::CReflectionProbe::EInfluencePolicy::GLOBAL)
		{
			return true;
		}

		// Transform the bounding sphere to world space using the model matrix
		const auto worldSphereCenter = p_modelMatrix * WpMaths::FVector4(p_bounds.position, 1.0f);

		// Calculate the world space radius by applying the model matrix scale
		// Extract the scale from the model matrix (assuming uniform scaling for simplicity)
		const auto scaleX = WpMaths::FVector3::Length({ p_modelMatrix.data[0], p_modelMatrix.data[1], p_modelMatrix.data[2] });
		const auto scaleY = WpMaths::FVector3::Length({ p_modelMatrix.data[4], p_modelMatrix.data[5], p_modelMatrix.data[6] });
		const auto scaleZ = WpMaths::FVector3::Length({ p_modelMatrix.data[8], p_modelMatrix.data[9], p_modelMatrix.data[10] });
		const auto maxScale = std::max({ scaleX, scaleY, scaleZ });
		const auto worldSphereRadius = p_bounds.radius * maxScale;

		// Get the probe's transform to construct the OBB
		const auto& probeTransform = p_probe.owner.transform;
		// Get the probe's influence position
		const auto& probeInfluencePosition =
			probeTransform.GetWorldPosition() +
			p_probe.GetCapturePosition();
		// Get the rotation matrix from the probe's transform
		const auto probeRotation = probeTransform.GetWorldRotation();

		// Convert sphere center to probe's local space
		const auto sphereCenterLocal = WpMaths::FVector3{
			worldSphereCenter.x,
			worldSphereCenter.y,
			worldSphereCenter.z
		} - probeInfluencePosition;

		// Rotate the sphere center into the OBB's local coordinate system
		const auto rotationMatrix = WpMaths::FMatrix4::Rotation(probeRotation);
		const auto sphereCenterOBBLocal = WpMaths::FMatrix4::Transpose(rotationMatrix) * sphereCenterLocal;

		// Half extents of the OBB (the size is already expressed as half extents)
		const auto halfExtents = p_probe.GetInfluenceSize();

		// Find the closest point on the AABB (in OBB local space) to the sphere center
		auto closestPoint = sphereCenterOBBLocal;

		// Clamp to AABB bounds
		closestPoint.x = std::max(-halfExtents.x, std::min(halfExtents.x, closestPoint.x));
		closestPoint.y = std::max(-halfExtents.y, std::min(halfExtents.y, closestPoint.y));
		closestPoint.z = std::max(-halfExtents.z, std::min(halfExtents.z, closestPoint.z));

		// Calculate distance squared from sphere center to closest point on OBB
		const auto diff = sphereCenterOBBLocal - closestPoint;
		const auto distanceSquared = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;

		// Check if distance is less than sphere radius
		return distanceSquared <= (worldSphereRadius * worldSphereRadius);
	}

	// The best suited probe will always be local over global, and when multiple probes
	// are found, the closest one to the drawable will be selected.
	WpTools::Utils::OptRef<const WpCore::ECS::Components::CReflectionProbe> FindBestReflectionProbe(
		const WpRendering::Entities::Drawable& p_drawable,
		const WpCore::Rendering::EngineDrawableDescriptor& p_engineDrawableDesc,
		std::span<const std::reference_wrapper<WpCore::ECS::Components::CReflectionProbe>> p_probes)
	{
		// Stores the best local and global probes found so far.
		struct {
			WpTools::Utils::OptRef<const WpCore::ECS::Components::CReflectionProbe> probe;
			float distance = std::numeric_limits<float>::max();
		} bestLocal, bestGlobal;

		// Extract the drawable's world position from the model matrix
		const auto& modelMatrix = p_engineDrawableDesc.modelMatrix;
		const auto drawableWorldPosition = WpMaths::FVector3{
			modelMatrix.data[3], // Translation X
			modelMatrix.data[7], // Translation Y
			modelMatrix.data[11]  // Translation Z
		};

		// Process all probes to find influencing ones
		for (auto& probeRef : p_probes)
		{
			const auto& probe = probeRef.get();

			const auto& probeTransform = probe.owner.transform;
			const auto probeWorldPosition = probeTransform.GetWorldPosition() + probe.GetCapturePosition();
			const auto distance = WpMaths::FVector3::Distance(drawableWorldPosition, probeWorldPosition);

			const bool isLocal = probe.GetInfluencePolicy() == WpCore::ECS::Components::CReflectionProbe::EInfluencePolicy::LOCAL;
			const bool isGlobal = !isLocal;

			// If we already have a valid local probe, we can safely skip further global probes.
			if (isGlobal && bestLocal.probe.has_value())
			{
				continue;
			}

			auto& currentBest = isLocal ? bestLocal : bestGlobal;

			// Skip this probe if it's further than the best found so far.
			if (distance > currentBest.distance)
			{
				continue;
			}

			// Skip probes that don't affect this drawable
			if(!IsAffectedByReflectionProbe(
				p_engineDrawableDesc.modelMatrix,
				p_drawable.mesh->GetBoundingSphere(),
				probe))
			{
				continue;
			}

			// If we made it here, this probe is a candidate for the best probe.
			currentBest = { probe, distance };
		}

		return bestLocal.probe ? bestLocal.probe : bestGlobal.probe;
	}
}

WpCore::Rendering::ReflectionRenderFeature::ReflectionRenderFeature(
	WpRendering::Core::CompositeRenderer& p_renderer,
	WpRendering::Features::EFeatureExecutionPolicy p_executionPolicy
) :
	ARenderFeature(p_renderer, p_executionPolicy)
{
}

void WpCore::Rendering::ReflectionRenderFeature::PrepareProbe(WpCore::ECS::Components::CReflectionProbe& p_reflectionProbe)
{
	p_reflectionProbe._PrepareUBO();
}

void WpCore::Rendering::ReflectionRenderFeature::SendProbeData(
	WpRendering::Data::Material& p_material,
	WpTools::Utils::OptRef<const WpCore::ECS::Components::CReflectionProbe> p_reflectionProbe
)
{
	p_material.SetProperty(
		"_EnvironmentMap",
		p_reflectionProbe.has_value() ? p_reflectionProbe->GetCubemap().get() : static_cast<WpRendering::Graphics::Texture*>(nullptr),
		true
	);
}

void WpCore::Rendering::ReflectionRenderFeature::BindProbe(const WpCore::ECS::Components::CReflectionProbe& p_reflectionProbe)
{
	if (auto* driver = WpRendering::Context::Driver::GetInstance())
	{
		driver->UploadGlobalBuffer(
			WpRendering::Context::Driver::kGlobalBindingReflectionUBO,
			VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			p_reflectionProbe._GetUBOData(),
			WpCore::ECS::Components::CReflectionProbe::kUBODataSize
		);
	}
}

void WpCore::Rendering::ReflectionRenderFeature::OnBeginFrame(const WpRendering::Data::FrameDescriptor& p_frameDescriptor)
{
	WPASSERT(
		m_renderer.HasDescriptor<ReflectionRenderFeature::ReflectionDescriptor>(),
		"Cannot find ReflectionDescriptor attached to this renderer"
	);

	const auto& reflectionDescriptor = m_renderer.GetDescriptor<ReflectionRenderFeature::ReflectionDescriptor>();

	for (auto& probe : reflectionDescriptor.reflectionProbes)
	{
		PrepareProbe(probe.get());
	}
}

void WpCore::Rendering::ReflectionRenderFeature::OnBeforeDraw(WpRendering::Data::PipelineState& p_pso, const WpRendering::Entities::Drawable& p_drawable)
{
	ZoneScoped;

	auto& material = p_drawable.material.value();

	// Skip materials that aren't properly set to receive reflections.
	if (!material.IsReflectionReceiver() || !material.HasProperty("_EnvironmentMap"))
	{
		return;
	}

	WPASSERT(m_renderer.HasDescriptor<ReflectionRenderFeature::ReflectionDescriptor>(), "Cannot find ReflectionDescriptor attached to this renderer");
	WPASSERT(p_drawable.HasDescriptor<WpCore::Rendering::EngineDrawableDescriptor>(), "Cannot find EngineDrawableDescriptor attached to this drawable");

	const auto& reflectionDescriptor = m_renderer.GetDescriptor<ReflectionRenderFeature::ReflectionDescriptor>();
	const auto& engineDrawableDesc = p_drawable.GetDescriptor<WpCore::Rendering::EngineDrawableDescriptor>();

	// Find the probe that is best suited for this drawable.
	auto targetProbe = FindBestReflectionProbe(
		p_drawable,
		engineDrawableDesc,
		reflectionDescriptor.reflectionProbes
	);

	SendProbeData(material, targetProbe);

	if (targetProbe)
	{
		BindProbe(targetProbe.value());
	}
}
