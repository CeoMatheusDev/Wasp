/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <sol/sol.hpp>

#include <WpCore/ECS/Actor.h>  
#include <WpCore/ECS/Components/CAmbientBoxLight.h>  
#include <WpCore/ECS/Components/CAmbientSphereLight.h>  
#include <WpCore/ECS/Components/CAudioListener.h>  
#include <WpCore/ECS/Components/CAudioSource.h>  
#include <WpCore/ECS/Components/CCamera.h>  
#include <WpCore/ECS/Components/CCharacterController.h>  
#include <WpCore/ECS/Components/CJoint.h>  
#include <WpCore/ECS/Components/CDirectionalLight.h>  
#include <WpCore/ECS/Components/CMaterialRenderer.h>  
#include <WpCore/ECS/Components/CModelRenderer.h>  
#include <WpCore/ECS/Components/CPhysicalBox.h>  
#include <WpCore/ECS/Components/CPhysicalCapsule.h>  
#include <WpCore/ECS/Components/CPhysicalConvex.h>  
#include <WpCore/ECS/Components/CPhysicalMeshCollider.h>  
#include <WpCore/ECS/Components/CPhysicalMesh.h>  
#include <WpCore/ECS/Components/CPhysicalSphere.h>  
#include <WpCore/ECS/Components/CPointLight.h>  
#include <WpCore/ECS/Components/CPostProcessStack.h>  
#include <WpCore/ECS/Components/CReflectionProbe.h>  
#include <WpCore/ECS/Components/CSkinnedMeshRenderer.h>  
#include <WpCore/ECS/Components/CSpotLight.h>  
#include <WpCore/ECS/Components/CTransform.h>

void BindLuaComponents(sol::state& p_luaState)
{
	using namespace WpMaths;
	using namespace WpCore::ECS;
	using namespace WpCore::ECS::Components;

	p_luaState.new_usertype<AComponent>("Component",
		"GetOwner", [](AComponent& p_component) -> Actor& { return p_component.owner; }
	);

	p_luaState.new_usertype<CTransform>("Transform",
		sol::base_classes, sol::bases<AComponent>(),
		"SetPosition", &CTransform::SetLocalPosition,
		"SetRotation", &CTransform::SetLocalRotation,
		"SetScale", &CTransform::SetLocalScale,
		"SetLocalPosition", &CTransform::SetLocalPosition,
		"SetLocalRotation", &CTransform::SetLocalRotation,
		"SetLocalScale", &CTransform::SetLocalScale,
		"SetWorldPosition", &CTransform::SetWorldPosition,
		"SetWorldRotation", &CTransform::SetWorldRotation,
		"SetWorldScale", &CTransform::SetWorldScale,
		"GetPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldPosition(); },
		"GetRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetWorldRotation(); },
		"GetScale", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldScale(); },
		"GetLocalPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetLocalPosition(); },
		"GetLocalRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetLocalRotation(); },
		"GetLocalScale", [](CTransform& p_this) -> FVector3 { return p_this.GetLocalScale(); },
		"GetWorldPosition", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldPosition(); },
		"GetWorldRotation", [](CTransform& p_this) -> FQuaternion { return p_this.GetWorldRotation(); },
		"GetWorldScale", [](CTransform& p_this) -> FVector3 { return p_this.GetWorldScale(); },
		"GetForward", &CTransform::GetWorldForward,
		"GetUp", &CTransform::GetWorldUp,
		"GetRight", &CTransform::GetWorldRight,
		"GetLocalForward", &CTransform::GetLocalForward,
		"GetLocalUp", &CTransform::GetLocalUp,
		"GetLocalRight", &CTransform::GetLocalRight,
		"GetWorldForward", &CTransform::GetWorldForward,
		"GetWorldUp", &CTransform::GetWorldUp,
		"GetWorldRight", &CTransform::GetWorldRight
	);

	p_luaState.new_enum<WpCore::ECS::Components::CModelRenderer::EFrustumBehaviour>("FrustumBehaviour", {
		{"DISABLED", WpCore::ECS::Components::CModelRenderer::EFrustumBehaviour::DISABLED},
		// {"DEPRECATED_MODEL_BOUNDS", WpCore::ECS::Components::CModelRenderer::EFrustumBehaviour::DEPRECATED_MODEL_BOUNDS},
		{"MESH_BOUNDS", WpCore::ECS::Components::CModelRenderer::EFrustumBehaviour::MESH_BOUNDS},
		{"CUSTOM_BOUNDS", WpCore::ECS::Components::CModelRenderer::EFrustumBehaviour::CUSTOM_BOUNDS}
	});

	p_luaState.new_usertype<CModelRenderer>("ModelRenderer",
		sol::base_classes, sol::bases<AComponent>(),
		"GetModel", &CModelRenderer::GetModel,
		"SetModel", [](CModelRenderer& p_this, WpRendering::Resources::Model* p_model)
		{
			p_this.SetModel(p_model);
		},
		"GetFrustumBehaviour", &CModelRenderer::GetFrustumBehaviour,
		"SetFrustumBehaviour", &CModelRenderer::SetFrustumBehaviour
	);

	p_luaState.new_usertype<CMaterialRenderer>("MaterialRenderer",
		sol::base_classes, sol::bases<AComponent>(),
		"SetMaterial", &CMaterialRenderer::SetMaterialAtIndex,
		"SetUserMatrixElement", &CMaterialRenderer::SetUserMatrixElement,
		"GetUserMatrixElement", &CMaterialRenderer::GetUserMatrixElement
	);

	p_luaState.new_usertype<CSkinnedMeshRenderer>("SkinnedMeshRenderer",
		sol::base_classes, sol::bases<AComponent>(),
		"GetLayerCount", &CSkinnedMeshRenderer::GetLayerCount,
		"AddLayer", &CSkinnedMeshRenderer::AddLayer,
		"RemoveLayer", &CSkinnedMeshRenderer::RemoveLayer,
		"Play", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Play(p_layer.value_or(0)); },
		"Pause", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Pause(p_layer.value_or(0)); },
		"Stop", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { p_this.Stop(p_layer.value_or(0)); },
		"IsPlaying", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsPlaying(p_layer.value_or(0)); },
		"SetLooping", [](CSkinnedMeshRenderer& p_this, bool p_value, std::optional<uint32_t> p_layer) { p_this.SetLooping(p_value, p_layer.value_or(0)); },
		"IsLooping", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsLooping(p_layer.value_or(0)); },
		"SetPlaybackSpeed", [](CSkinnedMeshRenderer& p_this, float p_value, std::optional<uint32_t> p_layer) { p_this.SetPlaybackSpeed(p_value, p_layer.value_or(0)); },
		"GetPlaybackSpeed", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetPlaybackSpeed(p_layer.value_or(0)); },
		"SetLayerWeight", [](CSkinnedMeshRenderer& p_this, float p_value, std::optional<uint32_t> p_layer) { p_this.SetLayerWeight(p_value, p_layer.value_or(0)); },
		"GetLayerWeight", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetLayerWeight(p_layer.value_or(0)); },
		"SetMeshBoundsScale", &CSkinnedMeshRenderer::SetMeshBoundsScale,
		"GetMeshBoundsScale", &CSkinnedMeshRenderer::GetMeshBoundsScale,
		"SetTime", [](CSkinnedMeshRenderer& p_this, float p_timeSeconds, std::optional<uint32_t> p_layer) { p_this.SetTime(p_timeSeconds, p_layer.value_or(0)); },
		"GetTime", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetTime(p_layer.value_or(0)); },
		"SetAnimationSourceModel", [](CSkinnedMeshRenderer& p_this, WpRendering::Resources::Model* p_model, std::optional<uint32_t> p_layer) { p_this.SetAnimationSourceModel(p_model, p_layer.value_or(0)); },
		"GetAnimationSourceModel", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetAnimationSourceModel(p_layer.value_or(0)); },
		"IsAnimationSourceCompatible", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.IsAnimationSourceCompatible(p_layer.value_or(0)); },
		"GetAnimationCount", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetAnimationCount(p_layer.value_or(0)); },
		"GetAnimationName", [](CSkinnedMeshRenderer& p_this, uint32_t p_index, std::optional<uint32_t> p_layer) { return p_this.GetAnimationName(p_index, p_layer.value_or(0)); },
		"SetAnimation", sol::overload(
			[](CSkinnedMeshRenderer& p_this, const std::string& p_name, std::optional<uint32_t> p_layer)
			{
				return p_this.SetAnimation(p_name, p_layer.value_or(0));
			},
			[](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_index, std::optional<uint32_t> p_layer)
			{
				return p_this.SetAnimation(p_index, p_layer.value_or(0));
			}
		),
		"GetActiveAnimationIndex", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetActiveAnimationIndex(p_layer.value_or(0)); },
		"GetActiveAnimationName", [](CSkinnedMeshRenderer& p_this, std::optional<uint32_t> p_layer) { return p_this.GetActiveAnimationName(p_layer.value_or(0)); },
		"GetBoneCount", &CSkinnedMeshRenderer::GetBoneCount,
		"GetBoneName", &CSkinnedMeshRenderer::GetBoneName,
		"GetBoneIndex", &CSkinnedMeshRenderer::GetBoneIndex,
		"GetBoneLocalPosition", &CSkinnedMeshRenderer::GetBoneLocalPosition,
		"GetBoneLocalRotation", &CSkinnedMeshRenderer::GetBoneLocalRotation,
		"GetBoneLocalScale", &CSkinnedMeshRenderer::GetBoneLocalScale,
		"GetBoneGlobalPosition", &CSkinnedMeshRenderer::GetBoneGlobalPosition,
		"GetBoneGlobalRotation", &CSkinnedMeshRenderer::GetBoneGlobalRotation,
		"GetBoneGlobalScale", &CSkinnedMeshRenderer::GetBoneGlobalScale,
		"SetBoneLocalPosition", &CSkinnedMeshRenderer::SetBoneLocalPosition,
		"SetBoneLocalRotation", &CSkinnedMeshRenderer::SetBoneLocalRotation,
		"SetBoneLocalScale", &CSkinnedMeshRenderer::SetBoneLocalScale
	);

	p_luaState.new_enum<WpPhysics::Entities::PhysicalObject::ECollisionDetectionMode>("CollisionDetectionMode", {
		{"DISCRETE", WpPhysics::Entities::PhysicalObject::ECollisionDetectionMode::DISCRETE},
		{"CONTINUOUS", WpPhysics::Entities::PhysicalObject::ECollisionDetectionMode::CONTINUOUS}
	});

	p_luaState.new_usertype<CPhysicalObject>("PhysicalObject",
		sol::base_classes, sol::bases<AComponent>(),
		"GetMass", &CPhysicalObject::GetMass,
		"SetMass", &CPhysicalObject::SetMass,
		"GetFriction", &CPhysicalObject::GetFriction,
		"SetFriction", &CPhysicalObject::SetFriction,
		"GetBounciness", &CPhysicalObject::GetBounciness,
		"SetBounciness", &CPhysicalObject::SetBounciness,
		"SetLinearVelocity", &CPhysicalObject::SetLinearVelocity,
		"SetAngularVelocity", &CPhysicalObject::SetAngularVelocity,
		"GetLinearVelocity", &CPhysicalObject::GetLinearVelocity,
		"GetAngularVelocity", &CPhysicalObject::GetAngularVelocity,
		"SetLinearFactor", &CPhysicalObject::SetLinearFactor,
		"SetAngularFactor", &CPhysicalObject::SetAngularFactor,
		"GetLinearFactor", &CPhysicalObject::GetLinearFactor,
		"GetAngularFactor", &CPhysicalObject::GetAngularFactor,
		"IsTrigger", &CPhysicalObject::IsTrigger,
		"SetTrigger", &CPhysicalObject::SetTrigger,
		"AddForce", &CPhysicalObject::AddForce,
		"AddImpulse", &CPhysicalObject::AddImpulse,
		"ClearForces", &CPhysicalObject::ClearForces,
		"SetCollisionDetectionMode", &CPhysicalObject::SetCollisionDetectionMode,
		"GetCollisionMode", &CPhysicalObject::GetCollisionDetectionMode,
		"SetKinematic", &CPhysicalObject::SetKinematic,
		"GetLayer", &CPhysicalObject::GetLayer,
		"SetLayer", &CPhysicalObject::SetLayer,
		"AddBoxShape", [](CPhysicalObject& p_object, const WpMaths::FVector3& p_size, sol::optional<WpMaths::FVector3> p_position, sol::optional<FQuaternion> p_rotation)
		{
			return p_object.AddBoxShape(p_size, p_position.value_or(WpMaths::FVector3::Zero), p_rotation.value_or(FQuaternion::Identity));
		},
		"AddSphereShape", [](CPhysicalObject& p_object, float p_radius, sol::optional<WpMaths::FVector3> p_position)
		{
			return p_object.AddSphereShape(p_radius, p_position.value_or(WpMaths::FVector3::Zero));
		},
		"AddCapsuleShape", [](CPhysicalObject& p_object, float p_radius, float p_height, sol::optional<WpMaths::FVector3> p_position)
		{
			return p_object.AddCapsuleShape(p_radius, p_height, p_position.value_or(WpMaths::FVector3::Zero));
		},
		"RemoveShape", &CPhysicalObject::RemoveShape,
		"HasShape", &CPhysicalObject::HasShape,
		"GetShapeIds", &CPhysicalObject::GetShapeIds,
		"SetShapePosition", &CPhysicalObject::SetShapePosition,
		"SetShapeRotation", &CPhysicalObject::SetShapeRotation,
		"SetShapeSize", &CPhysicalObject::SetShapeSize,
		"SetShapeRadius", &CPhysicalObject::SetShapeRadius,
		"SetShapeHeight", &CPhysicalObject::SetShapeHeight
	);

	p_luaState.new_usertype<CPhysicalBox>("PhysicalBox",
		sol::base_classes, sol::bases<CPhysicalObject>(),
		"GetSize", &CPhysicalBox::GetSize,
		"SetSize", &CPhysicalBox::SetSize
	);

	p_luaState.new_usertype<CPhysicalSphere>("PhysicalSphere",
		sol::base_classes, sol::bases<CPhysicalObject>(),
		"GetRadius", &CPhysicalSphere::GetRadius,
		"SetRadius", &CPhysicalSphere::SetRadius
	);

	p_luaState.new_usertype<CPhysicalCapsule>("PhysicalCapsule",
		sol::base_classes, sol::bases<CPhysicalObject>(),
		"GetRadius", &CPhysicalCapsule::GetRadius,
		"SetRadius", &CPhysicalCapsule::SetRadius,
		"GetHeight", &CPhysicalCapsule::GetHeight,
		"SetHeight", &CPhysicalCapsule::SetHeight
	);

	p_luaState.new_usertype<CPhysicalMeshCollider>("PhysicalMeshCollider",
		sol::base_classes, sol::bases<CPhysicalObject>(),
		"GetMeshIndex", &CPhysicalMeshCollider::GetMeshIndex,
		"SetMeshIndex", &CPhysicalMeshCollider::SetMeshIndex,
		"HasCollisionMesh", &CPhysicalMeshCollider::HasCollisionMesh,
		"GetTriangleCount", &CPhysicalMeshCollider::GetTriangleCount,
		"UpdateCollisionMesh", [](CPhysicalMeshCollider& p_this) { return p_this.UpdateCollisionMesh(); }
	);

	p_luaState.new_usertype<CPhysicalMesh>("PhysicalMesh",
		sol::base_classes, sol::bases<CPhysicalObject, CPhysicalMeshCollider>()
	);

	p_luaState.new_usertype<CPhysicalConvex>("PhysicalConvex",
		sol::base_classes, sol::bases<CPhysicalObject, CPhysicalMeshCollider>()
	);

	p_luaState.new_usertype<CCharacterController>("CharacterController",
		sol::base_classes, sol::bases<AComponent>(),
		"SetMovement", &CCharacterController::SetMovement,
		"GetMovement", &CCharacterController::GetMovement,
		"Move", &CCharacterController::Move,
		"Jump", &CCharacterController::Jump,
		"Teleport", &CCharacterController::Teleport,
		"GetPosition", &CCharacterController::GetPosition,
		"IsGrounded", &CCharacterController::IsGrounded,
		"GetRadius", &CCharacterController::GetRadius,
		"SetRadius", &CCharacterController::SetRadius,
		"GetHeight", &CCharacterController::GetHeight,
		"SetHeight", &CCharacterController::SetHeight,
		"GetSlopeLimit", &CCharacterController::GetSlopeLimit,
		"SetSlopeLimit", &CCharacterController::SetSlopeLimit,
		"GetStepOffset", &CCharacterController::GetStepOffset,
		"SetStepOffset", &CCharacterController::SetStepOffset,
		"GetGravity", &CCharacterController::GetGravity,
		"SetGravity", &CCharacterController::SetGravity,
		"GetJumpHeight", &CCharacterController::GetJumpHeight,
		"SetJumpHeight", &CCharacterController::SetJumpHeight,
		"GetSpeed", &CCharacterController::GetSpeed,
		"SetSpeed", &CCharacterController::SetSpeed,
		"GetLayer", &CCharacterController::GetLayer,
		"SetLayer", &CCharacterController::SetLayer
	);

	p_luaState.new_enum<WpPhysics::Settings::EJointType>("JointType", {
		{"FIXED", WpPhysics::Settings::EJointType::FIXED},
		{"DISTANCE", WpPhysics::Settings::EJointType::DISTANCE},
		{"REVOLUTE", WpPhysics::Settings::EJointType::REVOLUTE},
		{"PRISMATIC", WpPhysics::Settings::EJointType::PRISMATIC},
		{"SPHERICAL", WpPhysics::Settings::EJointType::SPHERICAL}
		});

	p_luaState.new_usertype<CJoint>("Joint",
		sol::base_classes, sol::bases<AComponent>(),
		"GetType", &CJoint::GetType,
		"SetType", &CJoint::SetType,
		"GetConnectedActorGUID", &CJoint::GetConnectedActorGUID,
		"GetConnectedActor", &CJoint::GetConnectedActor,
		"IsConnected", &CJoint::IsConnected,
		"GetLocalAnchor", &CJoint::GetLocalAnchor,
		"SetLocalAnchor", &CJoint::SetLocalAnchor,
		"GetConnectedLocalAnchor", &CJoint::GetConnectedLocalAnchor,
		"SetConnectedLocalAnchor", &CJoint::SetConnectedLocalAnchor,
		"GetAxis", &CJoint::GetAxis,
		"SetAxis", &CJoint::SetAxis,
		"GetMinLimit", &CJoint::GetMinLimit,
		"SetMinLimit", &CJoint::SetMinLimit,
		"GetMaxLimit", &CJoint::GetMaxLimit,
		"SetMaxLimit", &CJoint::SetMaxLimit,
		"IsLimitEnabled", &CJoint::IsLimitEnabled,
		"SetLimitEnabled", &CJoint::SetLimitEnabled,
		"AreCollisionsEnabled", &CJoint::AreCollisionsEnabled,
		"SetCollisionsEnabled", &CJoint::SetCollisionsEnabled,
		"GetWorldAnchor", &CJoint::GetWorldAnchor,
		"GetConnectedWorldAnchor", &CJoint::GetConnectedWorldAnchor
	);

	p_luaState.new_enum<WpRendering::Settings::EProjectionMode>("ProjectionMode", {
		{"ORTHOGRAPHIC", WpRendering::Settings::EProjectionMode::ORTHOGRAPHIC},
		{"PERSPECTIVE", WpRendering::Settings::EProjectionMode::PERSPECTIVE}
		});

	p_luaState.new_usertype<CCamera>("Camera",
		sol::base_classes, sol::bases<AComponent>(),
		"GetFov", &CCamera::GetFov,
		"GetSize", &CCamera::GetSize,
		"GetNear", &CCamera::GetNear,
		"GetFar", &CCamera::GetFar,
		"GetClearColor", &CCamera::GetClearColor,
		"SetFov", &CCamera::SetFov,
		"SetSize", &CCamera::SetSize,
		"SetNear", &CCamera::SetNear,
		"SetFar", &CCamera::SetFar,
		"SetClearColor", &CCamera::SetClearColor,
		"HasFrustumGeometryCulling", &CCamera::HasFrustumGeometryCulling,
		"HasFrustumLightCulling", &CCamera::HasFrustumLightCulling,
		"GetProjectionMode", &CCamera::GetProjectionMode,
		"SetFrustumGeometryCulling", &CCamera::SetFrustumGeometryCulling,
		"SetFrustumLightCulling", &CCamera::SetFrustumLightCulling,
		"SetProjectionMode", &CCamera::SetProjectionMode
	);

	p_luaState.new_usertype<CLight>("Light",
		sol::base_classes, sol::bases<AComponent>(),
		"GetColor", &CPointLight::GetColor,
		"GetIntensity", &CPointLight::GetIntensity,
		"SetColor", &CPointLight::SetColor,
		"SetIntensity", &CPointLight::SetIntensity
	);

	p_luaState.new_usertype<CPointLight>("PointLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetConstant", &CPointLight::GetConstant,
		"GetLinear", &CPointLight::GetLinear,
		"GetQuadratic", &CPointLight::GetQuadratic,
		"SetConstant", &CPointLight::SetConstant,
		"SetLinear", &CPointLight::SetLinear,
		"SetQuadratic", &CPointLight::SetQuadratic
	);

	p_luaState.new_usertype<CSpotLight>("SpotLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetConstant", &CSpotLight::GetConstant,
		"GetLinear", &CSpotLight::GetLinear,
		"GetQuadratic", &CSpotLight::GetQuadratic,
		"GetCutOff", &CSpotLight::GetCutoff,
		"GetOuterCutOff", &CSpotLight::GetOuterCutoff,
		"SetConstant", &CSpotLight::SetConstant,
		"SetLinear", &CSpotLight::SetLinear,
		"SetQuadratic", &CSpotLight::SetQuadratic,
		"SetCutOff", &CSpotLight::SetCutoff,
		"SetOuterCutOff", &CSpotLight::SetOuterCutoff,
		"GetCastShadow", &CSpotLight::GetCastShadows,
		"SetCastShadow", &CSpotLight::SetCastShadows,
		"GetShadowMapResolution", &CSpotLight::GetShadowMapResolution,
		"SetShadowMapResolution", &CSpotLight::SetShadowMapResolution
	);

	p_luaState.new_usertype<CAmbientBoxLight>("AmbientBoxLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetSize", &CAmbientBoxLight::GetSize,
		"SetSize", &CAmbientBoxLight::SetSize
	);

	p_luaState.new_usertype<CAmbientSphereLight>("AmbientSphereLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetRadius", &CAmbientSphereLight::GetRadius,
		"SetRadius", &CAmbientSphereLight::SetRadius
	);

	p_luaState.new_usertype<CDirectionalLight>("DirectionalLight",
		sol::base_classes, sol::bases<CLight>(),
		"GetCastShadow", &CDirectionalLight::GetCastShadows,
		"SetCastShadow", &CDirectionalLight::SetCastShadows,
		"GetShadowAreaSize", &CDirectionalLight::GetShadowAreaSize,
		"SetShadowAreaSize", &CDirectionalLight::SetShadowAreaSize,
		"GetShadowFollowCamera", &CDirectionalLight::GetShadowFollowCamera,
		"SetShadowFollowCamera", &CDirectionalLight::SetShadowFollowCamera,
		"GetShadowMapResolution", &CDirectionalLight::GetShadowMapResolution,
		"SetShadowMapResolution", &CDirectionalLight::SetShadowMapResolution
	);

	p_luaState.new_usertype<CAudioSource>("AudioSource",
		sol::base_classes, sol::bases<AComponent>(),
		"Play", &CAudioSource::Play,
		"Stop", &CAudioSource::Stop,
		"Pause", &CAudioSource::Pause,
		"Resume", &CAudioSource::Resume,
		"GetSound", &CAudioSource::GetSound,
		"GetVolume", &CAudioSource::GetVolume,
		"GetPan", &CAudioSource::GetPan,
		"IsLooped", &CAudioSource::IsLooped,
		"GetPitch", &CAudioSource::GetPitch,
		"IsPlaying", &CAudioSource::IsPlaying,
		"IsSpatial", &CAudioSource::IsSpatial,
		"GetAttenuationThreshold", &CAudioSource::GetAttenuationThreshold,
		"SetSound", &CAudioSource::SetSound,
		"SetVolume", &CAudioSource::SetVolume,
		"SetPan", &CAudioSource::SetPan,
		"SetLooped", &CAudioSource::SetLooped,
		"SetPitch", &CAudioSource::SetPitch,
		"SetSpatial", &CAudioSource::SetSpatial,
		"SetAttenuationThreshold", &CAudioSource::SetAttenuationThreshold
	);

	p_luaState.new_usertype<CAudioListener>("AudioListener",
		sol::base_classes, sol::bases<AComponent>()
	);

	p_luaState.new_usertype<WpCore::Rendering::PostProcess::EffectSettings>("EffectSettings",
		"Enabled", &WpCore::Rendering::PostProcess::EffectSettings::enabled
	);

	p_luaState.new_usertype<WpCore::Rendering::PostProcess::BloomSettings>("BloomSettings",
		sol::base_classes, sol::bases<WpCore::Rendering::PostProcess::EffectSettings>(),
		"Intensity", &WpCore::Rendering::PostProcess::BloomSettings::intensity,
		"Passes", &WpCore::Rendering::PostProcess::BloomSettings::passes,
		"Threshold", &WpCore::Rendering::PostProcess::BloomSettings::threshold,
		"SoftKnee", &WpCore::Rendering::PostProcess::BloomSettings::softKnee
	);

	p_luaState.new_usertype<WpCore::Rendering::PostProcess::AutoExposureSettings>("AutoExposureSettings",
		sol::base_classes, sol::bases<WpCore::Rendering::PostProcess::EffectSettings>(),
		"CenterWeightBias", &WpCore::Rendering::PostProcess::AutoExposureSettings::centerWeightBias,
		"MinLuminanceEV", &WpCore::Rendering::PostProcess::AutoExposureSettings::minLuminanceEV,
		"MaxLuminanceEV", &WpCore::Rendering::PostProcess::AutoExposureSettings::maxLuminanceEV,
		"ExposureCompensationEV", &WpCore::Rendering::PostProcess::AutoExposureSettings::exposureCompensationEV,
		"Progressive", &WpCore::Rendering::PostProcess::AutoExposureSettings::progressive,
		"SpeedDown", &WpCore::Rendering::PostProcess::AutoExposureSettings::speedDown,
		"SpeedUp", &WpCore::Rendering::PostProcess::AutoExposureSettings::speedUp
	);

	p_luaState.new_enum<WpCore::Rendering::PostProcess::ETonemappingMode>("TonemappingMode", {
		{"NEUTRAL", WpCore::Rendering::PostProcess::ETonemappingMode::NEUTRAL},
		{"REINHARD", WpCore::Rendering::PostProcess::ETonemappingMode::REINHARD},
		{"REINHARD_JODIE", WpCore::Rendering::PostProcess::ETonemappingMode::REINHARD_JODIE},
		{"UNCHARTED2", WpCore::Rendering::PostProcess::ETonemappingMode::UNCHARTED2},
		{"UNCHARTED2_FILMIC", WpCore::Rendering::PostProcess::ETonemappingMode::UNCHARTED2_FILMIC},
		{"ACES", WpCore::Rendering::PostProcess::ETonemappingMode::ACES}
		});

	p_luaState.new_usertype<WpCore::Rendering::PostProcess::TonemappingSettings>("TonemappingSettings",
		sol::base_classes, sol::bases<WpCore::Rendering::PostProcess::EffectSettings>(),
		"Exposure", &WpCore::Rendering::PostProcess::TonemappingSettings::exposure,
		"Mode", &WpCore::Rendering::PostProcess::TonemappingSettings::mode,
		"GammaCorrection", &WpCore::Rendering::PostProcess::TonemappingSettings::gammaCorrection
	);

	p_luaState.new_usertype<WpCore::Rendering::PostProcess::FXAASettings>("FXAASettings",
		sol::base_classes, sol::bases<WpCore::Rendering::PostProcess::EffectSettings>()
	);

	p_luaState.new_usertype<CPostProcessStack>("PostProcessStack",
		sol::base_classes, sol::bases<AComponent>(),
		"GetTonemappingSettings", &CPostProcessStack::GetTonemappingSettings,
		"GetBloomSettings", &CPostProcessStack::GetBloomSettings,
		"GetAutoExposureSettings", &CPostProcessStack::GetAutoExposureSettings,
		"GetFXAASettings", &CPostProcessStack::GetFXAASettings,
		"SetTonemappingSettings", &CPostProcessStack::SetTonemappingSettings,
		"SetBloomSettings", &CPostProcessStack::SetBloomSettings,
		"SetAutoExposureSettings", &CPostProcessStack::SetAutoExposureSettings,
		"SetFXAASettings", &CPostProcessStack::SetFXAASettings
	);

	p_luaState.new_enum<CReflectionProbe::ERefreshMode>("ReflectionProbeRefreshMode", {
		{ "REALTIME", CReflectionProbe::ERefreshMode::REALTIME },
		{ "ONCE", CReflectionProbe::ERefreshMode::ONCE },
		{ "ON_DEMAND", CReflectionProbe::ERefreshMode::ON_DEMAND }
	});

	p_luaState.new_enum<CReflectionProbe::ECaptureSpeed>("ReflectionProbeCaptureSpeed", {
		{ "ONE_FACE", CReflectionProbe::ECaptureSpeed::ONE_FACE },
		{ "TWO_FACES", CReflectionProbe::ECaptureSpeed::TWO_FACES },
		{ "THREE_FACES", CReflectionProbe::ECaptureSpeed::THREE_FACES },
		{ "SIX_FACES", CReflectionProbe::ECaptureSpeed::SIX_FACES }
	});

	p_luaState.new_enum<CReflectionProbe::EInfluencePolicy>("ReflectionProbeInfluencePolicy", {
		{ "GLOBAL", CReflectionProbe::EInfluencePolicy::GLOBAL },
		{ "LOCAL", CReflectionProbe::EInfluencePolicy::LOCAL }
	});

	// Add bindings for the new CReflectionProbe component
	p_luaState.new_usertype<CReflectionProbe>("ReflectionProbe",
		sol::base_classes, sol::bases<AComponent>(),
		"SetRefreshMode", &CReflectionProbe::SetRefreshMode,
		"GetRefreshMode", &CReflectionProbe::GetRefreshMode,
		"SetCaptureSpeed", &CReflectionProbe::SetCaptureSpeed,
		"GetCaptureSpeed", &CReflectionProbe::GetCaptureSpeed,
		"SetCubemapResolution", &CReflectionProbe::SetCubemapResolution,
		"GetCubemapResolution", &CReflectionProbe::GetCubemapResolution,
		"SetCapturePosition", &CReflectionProbe::SetCapturePosition,
		"GetCapturePosition", &CReflectionProbe::GetCapturePosition,
		"SetInfluencePolicy", &CReflectionProbe::SetInfluencePolicy,
		"GetInfluencePolicy", &CReflectionProbe::GetInfluencePolicy,
		"SetInfluenceSize", &CReflectionProbe::SetInfluenceSize,
		"GetInfluenceSize", &CReflectionProbe::GetInfluenceSize,
		"SetBoxProjection", &CReflectionProbe::SetBoxProjection,
		"IsBoxProjectionEnabled", &CReflectionProbe::IsBoxProjectionEnabled,
		"RequestCapture", &CReflectionProbe::RequestCapture,
		"GetCubemap", &CReflectionProbe::GetCubemap
	);
}
