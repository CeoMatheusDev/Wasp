/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>

#include <PxPhysicsAPI.h>

#include <WpDebug/Logger.h>
#include <WpPhysics/Entities/Joint.h>
#include <WpPhysics/Entities/PhysicalObject.h>
#include <WpPhysics/Tools/Conversion.h>

using namespace WpPhysics::Tools;
using namespace WpPhysics::Settings;

namespace
{
	/*
	* Builds the geometry of an additional shape, applying the scale of the physical object so
	* that compound shapes follow the transform of their owner, just like the main shape does.
	*/
	physx::PxGeometryHolder MakeShapeGeometry(const ShapeSettings& p_settings, const WpMaths::FVector3& p_scale)
	{
		const float scaleX = std::max(std::abs(p_scale.x), 0.001f);
		const float scaleY = std::max(std::abs(p_scale.y), 0.001f);
		const float scaleZ = std::max(std::abs(p_scale.z), 0.001f);

		switch (p_settings.type)
		{
		case EShapeType::SPHERE:
		{
			const float radiusScale = std::max(scaleX, std::max(scaleY, scaleZ));
			return physx::PxGeometryHolder(physx::PxSphereGeometry(std::max(p_settings.radius * radiusScale, 0.001f)));
		}

		case EShapeType::CAPSULE:
		{
			const float radiusScale = std::max(scaleX, scaleZ);
			return physx::PxGeometryHolder(physx::PxCapsuleGeometry
			(
				std::max(p_settings.radius * radiusScale, 0.001f),
				std::max(p_settings.height * 0.5f * scaleY, 0.001f)
			));
		}

		case EShapeType::BOX:
		default:
			return physx::PxGeometryHolder(physx::PxBoxGeometry
			(
				std::max(p_settings.size.x * scaleX, 0.001f),
				std::max(p_settings.size.y * scaleY, 0.001f),
				std::max(p_settings.size.z * scaleZ, 0.001f)
			));
		}
	}
}

physx::PxPhysics* WpPhysics::Entities::PhysicalObject::s_physics = nullptr;
physx::PxTolerancesScale WpPhysics::Entities::PhysicalObject::s_tolerancesScale;
WpPhysics::Settings::CollisionMatrix WpPhysics::Entities::PhysicalObject::s_collisionMatrix;

WpTools::Eventing::Event<WpPhysics::Entities::PhysicalObject&>	WpPhysics::Entities::PhysicalObject::CreatedEvent;
WpTools::Eventing::Event<WpPhysics::Entities::PhysicalObject&>	WpPhysics::Entities::PhysicalObject::DestroyedEvent;
WpTools::Eventing::Event<physx::PxRigidActor&>					WpPhysics::Entities::PhysicalObject::ConsiderEvent;
WpTools::Eventing::Event<physx::PxRigidActor&>					WpPhysics::Entities::PhysicalObject::UnconsiderEvent;

WpPhysics::Entities::PhysicalObject::PhysicalObject() :
	m_transform(new WpMaths::FTransform()),
	m_internalTransform(true)
{
}

WpPhysics::Entities::PhysicalObject::PhysicalObject(WpMaths::FTransform& p_transform) :
	m_transform(&p_transform),
	m_internalTransform(false)
{
}

WpPhysics::Entities::PhysicalObject::~PhysicalObject()
{
	/* Lets the physics engine know that the object is being destroyed, and that its listeners
	 * cannot be safely invoked anymore (see PhysicsEngine::Unconsider) */
	m_destroying = true;

	DestroyBody();

	/* Joints cannot outlive the objects they link */
	{
		const std::vector<Joint*> joints = m_joints;
		m_joints.clear();

		for (Joint* joint : joints)
			joint->OnObjectDestroyed(*this);
	}

	PhysicalObject::DestroyedEvent.Invoke(*this);

	if (m_internalTransform)
		delete m_transform;
}

void WpPhysics::Entities::PhysicalObject::Init()
{
	PhysicalObject::CreatedEvent.Invoke(*this);
	CreateBody({});
}

void WpPhysics::Entities::PhysicalObject::AddForce(const WpMaths::FVector3& p_force)
{
	if (IsBodyInScene())
		m_body->addForce(Conversion::ToPxVector3(p_force), physx::PxForceMode::eFORCE);
}

void WpPhysics::Entities::PhysicalObject::AddImpulse(const WpMaths::FVector3& p_impulse)
{
	if (IsBodyInScene())
	{
		/*
		* PhysX applies eIMPULSE forces through a per-step velocity modification, which means
		* the velocity only changes on the next simulate() call. Bullet's applyCentralImpulse
		* is instantaneous, so the impulse is converted to a velocity change right away.
		*/
		const physx::PxReal inverseMass = m_body->getInvMass();
		const physx::PxVec3 velocity = m_body->getLinearVelocity();
		m_body->setLinearVelocity(velocity + Conversion::ToPxVector3(p_impulse) * inverseMass);
	}
}

void WpPhysics::Entities::PhysicalObject::ClearForces()
{
	if (IsBodyInScene())
	{
		m_body->clearForce();
		m_body->clearTorque();
	}
}

float WpPhysics::Entities::PhysicalObject::GetMass() const
{
	return m_mass;
}

const WpPhysics::Entities::PhysicalObject::ECollisionDetectionMode& WpPhysics::Entities::PhysicalObject::GetCollisionDetectionMode() const
{
	return m_collisionMode;
}

float WpPhysics::Entities::PhysicalObject::GetBounciness() const
{
	return m_material ? m_material->getRestitution() : 0.0f;
}

float WpPhysics::Entities::PhysicalObject::GetFriction() const
{
	return m_material ? m_material->getDynamicFriction() : 0.0f;
}

WpMaths::FVector3 WpPhysics::Entities::PhysicalObject::GetLinearVelocity() const
{
	return m_body ? Conversion::ToWpVector3(m_body->getLinearVelocity()) : WpMaths::FVector3::Zero;
}

WpMaths::FVector3 WpPhysics::Entities::PhysicalObject::GetAngularVelocity() const
{
	return m_body ? Conversion::ToWpVector3(m_body->getAngularVelocity()) : WpMaths::FVector3::Zero;
}

WpMaths::FVector3 WpPhysics::Entities::PhysicalObject::GetLinearFactor() const
{
	return m_linearFactor;
}

WpMaths::FVector3 WpPhysics::Entities::PhysicalObject::GetAngularFactor() const
{
	return m_angularFactor;
}

bool WpPhysics::Entities::PhysicalObject::IsTrigger() const
{
	return m_trigger;
}

bool WpPhysics::Entities::PhysicalObject::IsKinematic() const
{
	return m_kinematic;
}

bool WpPhysics::Entities::PhysicalObject::IsStatic() const
{
	return !SupportsDynamicSimulation() || (!m_kinematic && m_mass <= 0.0f);
}

bool WpPhysics::Entities::PhysicalObject::SupportsDynamicSimulation() const
{
	return true;
}

bool WpPhysics::Entities::PhysicalObject::SupportsTrigger() const
{
	return true;
}

WpPhysics::Entities::PhysicalObject::EActivationState WpPhysics::Entities::PhysicalObject::GetActivationState() const
{
	return m_activationState;
}

std::uint32_t WpPhysics::Entities::PhysicalObject::GetLayer() const
{
	return m_layer;
}

WpMaths::FTransform& WpPhysics::Entities::PhysicalObject::GetTransform()
{
	return *m_transform;
}

void WpPhysics::Entities::PhysicalObject::SetMass(float p_mass)
{
	const bool wasStatic = IsStatic();

	m_mass = p_mass;

	/* PhysX needs a dedicated static actor when the mass reaches zero */
	if (IsStatic() != wasStatic)
		RecreateBody();
	else
		ApplyInertia();
}

void WpPhysics::Entities::PhysicalObject::SetCollisionDetectionMode(ECollisionDetectionMode p_mode)
{
	m_collisionMode = p_mode;

	if (m_body)
		m_body->setRigidBodyFlag(physx::PxRigidBodyFlag::eENABLE_CCD, p_mode == ECollisionDetectionMode::CONTINUOUS);
}

void WpPhysics::Entities::PhysicalObject::SetBounciness(float p_bounciness)
{
	if (m_material)
		m_material->setRestitution(p_bounciness);
}

void WpPhysics::Entities::PhysicalObject::SetFriction(float p_friction)
{
	if (m_material)
	{
		m_material->setDynamicFriction(p_friction);
		m_material->setStaticFriction(p_friction);
	}
}

void WpPhysics::Entities::PhysicalObject::SetLinearVelocity(const WpMaths::FVector3& p_linearVelocity)
{
	if (IsBodyInScene())
		m_body->setLinearVelocity(Conversion::ToPxVector3(p_linearVelocity));
}

void WpPhysics::Entities::PhysicalObject::SetAngularVelocity(const WpMaths::FVector3& p_angularVelocity)
{
	if (IsBodyInScene())
		m_body->setAngularVelocity(Conversion::ToPxVector3(p_angularVelocity));
}

void WpPhysics::Entities::PhysicalObject::SetLinearFactor(const WpMaths::FVector3& p_linearFactor)
{
	m_linearFactor = p_linearFactor;
	ApplyVelocityFactors();
}

void WpPhysics::Entities::PhysicalObject::SetAngularFactor(const WpMaths::FVector3& p_angularFactor)
{
	m_angularFactor = p_angularFactor;
	ApplyVelocityFactors();
}

void WpPhysics::Entities::PhysicalObject::SetTrigger(bool p_trigger)
{
	/*
	* PhysX does not accept every geometry as a trigger shape (Triangle meshes for instance).
	* PhysX would reject the trigger flag after the simulation flag has been disabled, leaving
	* the object without any collision at all, so the request is discarded instead.
	*/
	if (p_trigger && !SupportsTrigger())
	{
		WPLOG_WARNING("The shape of this physical object cannot be a trigger, the request is ignored");

		/* The shape has to keep its simulation flag, or the object would lose its collisions */
		m_trigger = false;

		if (m_shape)
			ApplyShapeFlags(*m_shape);

		for (ExtraShape& extraShape : m_extraShapes)
			if (extraShape.shape)
				ApplyShapeFlags(*extraShape.shape);

		return;
	}

	m_trigger = p_trigger;

	if (m_shape)
		ApplyShapeFlags(*m_shape);

	/* Every shape of a compound collider has to be a trigger */
	for (ExtraShape& extraShape : m_extraShapes)
		if (extraShape.shape)
			ApplyShapeFlags(*extraShape.shape);
}

void WpPhysics::Entities::PhysicalObject::ApplyShapeFlags(physx::PxShape& p_shape) const
{
	/* eSIMULATION_SHAPE and eTRIGGER_SHAPE are mutually exclusive */
	if (m_trigger)
	{
		p_shape.setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, false);
		p_shape.setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, true);
	}
	else
	{
		p_shape.setFlag(physx::PxShapeFlag::eTRIGGER_SHAPE, false);
		p_shape.setFlag(physx::PxShapeFlag::eSIMULATION_SHAPE, true);
	}
}

void WpPhysics::Entities::PhysicalObject::SetKinematic(bool p_kinematic)
{
	if (m_kinematic == p_kinematic)
		return;

	m_kinematic = p_kinematic;

	if (m_kinematic)
	{
		ClearForces();
		SetLinearVelocity(WpMaths::FVector3::Zero);
		SetAngularVelocity(WpMaths::FVector3::Zero);
	}

	/* Kinematic bodies are always dynamic: the actor has to be recreated */
	RecreateBody();
}

void WpPhysics::Entities::PhysicalObject::SetActivationState(EActivationState p_activationState)
{
	m_activationState = p_activationState;

	if (IsBodyInScene())
	{
		switch (p_activationState)
		{
		case EActivationState::ACTIVE:
			m_body->wakeUp();
			m_body->setSleepThreshold(m_defaultSleepThreshold);
			break;
		case EActivationState::SLEEPING:
			m_body->putToSleep();
			break;
		case EActivationState::LOOKING_FOR_SLEEP:
			m_body->wakeUp();
			m_body->setSleepThreshold(m_defaultSleepThreshold);
			break;
		case EActivationState::ALWAYS_ACTIVE:
			m_body->wakeUp();
			m_body->setSleepThreshold(0.0f);
			break;
		case EActivationState::ALWAYS_SLEEPING:
			m_body->putToSleep();
			break;
		}
	}
}

void WpPhysics::Entities::PhysicalObject::SetLayer(std::uint32_t p_layer)
{
	m_layer = std::min(p_layer, Settings::CollisionMatrix::kMaxLayers - 1);
	ApplyCollisionFilter();
}

void WpPhysics::Entities::PhysicalObject::SetEnabled(bool p_enabled)
{
	m_enabled = p_enabled;

	if (!m_enabled)
		Unconsider();
	else
		Consider();
}

bool WpPhysics::Entities::PhysicalObject::IsEnabled() const
{
	return m_enabled;
}

void WpPhysics::Entities::PhysicalObject::UpdatePhysicsTransform()
{
	if (!m_actor)
		return;

	const physx::PxTransform pose = Conversion::ToPxTransform(*m_transform);

	if (m_kinematic)
	{
		/* PhysX requires the body to be in a scene to receive a kinematic target */
		if (m_body && m_considered)
			m_body->setKinematicTarget(pose);
	}
	else
	{
		/* Only push the pose when it actually changed (e.g. an editor edit).
		 * Re-posing a simulated body every frame fights the solver and resets
		 * its contact state; UpdateFTransform keeps the cache in sync with
		 * the physics result. autowake stays disabled so pushing a pose for
		 * an idle body never wakes it. */
		const WpMaths::FVector3 position = Conversion::ToWpVector3(pose.p);
		const WpMaths::FQuaternion rotation = Conversion::ToWpQuaternion(pose.q);

		const bool unchanged = m_hasSyncedPose &&
			std::abs(position.x - m_lastSyncedPosition.x) < 1e-5f &&
			std::abs(position.y - m_lastSyncedPosition.y) < 1e-5f &&
			std::abs(position.z - m_lastSyncedPosition.z) < 1e-5f &&
			std::abs(rotation.x - m_lastSyncedRotation.x) < 1e-5f &&
			std::abs(rotation.y - m_lastSyncedRotation.y) < 1e-5f &&
			std::abs(rotation.z - m_lastSyncedRotation.z) < 1e-5f &&
			std::abs(rotation.w - m_lastSyncedRotation.w) < 1e-5f;

		if (!unchanged)
		{
			m_actor->setGlobalPose(pose, false);
			m_lastSyncedPosition = position;
			m_lastSyncedRotation = rotation;
			m_hasSyncedPose = true;
		}
	}

	if (WpMaths::FVector3::Distance(m_transform->GetWorldScale(), m_previousScale) >= 0.01f)
	{
		m_previousScale = m_transform->GetWorldScale();
		SetLocalScaling({ std::abs(m_previousScale.x), std::abs(m_previousScale.y), std::abs(m_previousScale.z) });
	}
}

void WpPhysics::Entities::PhysicalObject::UpdateFTransform()
{
	if (m_actor && !m_kinematic)
	{
		/* PhysX works with world transforms, so the result is written back the same way. Writing
		 * it as a local transform would shift any physical object that has a parent. */
		const physx::PxTransform& result = m_actor->getGlobalPose();

		if (m_transform->HasParent())
		{
			m_transform->SetWorldPosition(Conversion::ToWpVector3(result.p));
			m_transform->SetWorldRotation(Conversion::ToWpQuaternion(result.q));
		}
		else
		{
			m_transform->SetLocalPosition(Conversion::ToWpVector3(result.p));
			m_transform->SetLocalRotation(Conversion::ToWpQuaternion(result.q));
		}

		m_lastSyncedPosition = Conversion::ToWpVector3(result.p);
		m_lastSyncedRotation = Conversion::ToWpQuaternion(result.q);
		m_hasSyncedPose = true;

		ApplyVelocityFactors();
	}
}

void WpPhysics::Entities::PhysicalObject::SetLocalScaling(const WpMaths::FVector3& p_scaling)
{
	m_scale = p_scaling;

	if (m_shape)
	{
		UpdateShapeGeometry();
		UpdateExtraShapes();
		ApplyInertia();
	}
}

void WpPhysics::Entities::PhysicalObject::ApplyInertia()
{
	if (!m_body)
		return;

	if (m_kinematic)
	{
		/* Kinematic bodies have an infinite mass */
		m_body->setMass(0.0f);
		m_body->setMassSpaceInertiaTensor(physx::PxVec3(0.0f, 0.0f, 0.0f));
	}
	else
	{
		physx::PxRigidBodyExt::setMassAndUpdateInertia(*m_body, std::max(0.0f, m_mass));
	}
}

/*
* PhysX has no equivalent of Bullet's linear/angular factor (which scales the body's
* inverse mass per axis). The closest behaviour is to clamp the velocity components
* every frame, which locks an axis when its factor is 0 and leaves the body untouched
* when all the factors are 1.
*/
void WpPhysics::Entities::PhysicalObject::ApplyVelocityFactors()
{
	if (!IsBodyInScene() || m_kinematic)
		return;

	physx::PxVec3 linearVelocity = m_body->getLinearVelocity();
	linearVelocity.x *= m_linearFactor.x;
	linearVelocity.y *= m_linearFactor.y;
	linearVelocity.z *= m_linearFactor.z;
	m_body->setLinearVelocity(linearVelocity, false);

	physx::PxVec3 angularVelocity = m_body->getAngularVelocity();
	angularVelocity.x *= m_angularFactor.x;
	angularVelocity.y *= m_angularFactor.y;
	angularVelocity.z *= m_angularFactor.z;
	m_body->setAngularVelocity(angularVelocity, false);
}

/*
* PhysX decides whether two shapes interact through their simulation filter data. The first
* word holds the layer of the shape (as a single bit) and the second one the mask of every
* layer it is allowed to collide with, taken from the collision matrix of the engine. The
* filter shader only has to check both words to know if a pair is allowed.
*/
void WpPhysics::Entities::PhysicalObject::ApplyCollisionFilter()
{
	if (m_shape)
		ApplyShapeFilter(*m_shape);

	/* Every shape of a compound collider shares the layer of its owner */
	for (ExtraShape& extraShape : m_extraShapes)
		if (extraShape.shape)
			ApplyShapeFilter(*extraShape.shape);
}

void WpPhysics::Entities::PhysicalObject::ApplyShapeFilter(physx::PxShape& p_shape) const
{
	const std::uint32_t layer = std::min(m_layer, Settings::CollisionMatrix::kMaxLayers - 1);

	physx::PxFilterData filterData;
	filterData.word0 = 1u << layer;
	filterData.word1 = s_collisionMatrix.GetCollisionMask(layer);
	filterData.word2 = 0;
	filterData.word3 = 0;

	p_shape.setSimulationFilterData(filterData);
	p_shape.setQueryFilterData(filterData);
}

/*
* Additional shapes are attached to the same rigid actor as the main shape, which is what
* turns a physical object into a compound collider. They are created from the settings of
* the shape and keep the actor owning them (Just like the main shape).
*/
physx::PxShape* WpPhysics::Entities::PhysicalObject::CreateExtraShape(const Settings::ShapeSettings& p_shapeSettings) const
{
	if (!s_physics || !m_material)
		return nullptr;

	return s_physics->createShape(MakeShapeGeometry(p_shapeSettings, m_scale).any(), *m_material, true);
}

void WpPhysics::Entities::PhysicalObject::ApplyExtraShapeGeometry(physx::PxShape& p_shape, const Settings::ShapeSettings& p_shapeSettings) const
{
	p_shape.setGeometry(MakeShapeGeometry(p_shapeSettings, m_scale).any());

	const WpMaths::FVector3 scaledPosition = WpMaths::FVector3
	{
		p_shapeSettings.position.x * m_scale.x,
		p_shapeSettings.position.y * m_scale.y,
		p_shapeSettings.position.z * m_scale.z
	};

	physx::PxQuat rotation = Conversion::ToPxQuaternion(p_shapeSettings.rotation);

	/* The capsules of the engine are aligned along the Y axis, while PhysX aligns them along X */
	if (p_shapeSettings.type == EShapeType::CAPSULE)
		rotation = rotation * physx::PxQuat(physx::PxHalfPi, physx::PxVec3(0.0f, 0.0f, 1.0f));

	p_shape.setLocalPose(physx::PxTransform(Conversion::ToPxVector3(scaledPosition), rotation));
}

void WpPhysics::Entities::PhysicalObject::AttachExtraShapes()
{
	if (!m_actor)
		return;

	for (ExtraShape& extraShape : m_extraShapes)
	{
		physx::PxShape* shape = CreateExtraShape(extraShape.settings);

		if (!shape)
		{
			WPLOG_WARNING("Failed to create an additional shape for a PhysicalObject");
			continue;
		}

		ApplyExtraShapeGeometry(*shape, extraShape.settings);
		ApplyShapeFilter(*shape);
		ApplyShapeFlags(*shape);

		shape->userData = this;

		m_actor->attachShape(*shape);
		shape->release(); // The actor now owns the shape

		extraShape.shape = shape;
	}
}

void WpPhysics::Entities::PhysicalObject::UpdateExtraShapes()
{
	for (ExtraShape& extraShape : m_extraShapes)
		if (extraShape.shape)
			ApplyExtraShapeGeometry(*extraShape.shape, extraShape.settings);
}

std::uint32_t WpPhysics::Entities::PhysicalObject::AddShape(const Settings::ShapeSettings& p_shapeSettings)
{
	const std::uint32_t id = m_nextShapeId++;

	ExtraShape extraShape;
	extraShape.id = id;
	extraShape.settings = p_shapeSettings;
	extraShape.shape = nullptr;

	/* The shape is created right away when the body exists, and attached by AttachExtraShapes
	 * when the body is (re)created */
	if (m_actor)
	{
		if (physx::PxShape* shape = CreateExtraShape(p_shapeSettings))
		{
			ApplyExtraShapeGeometry(*shape, p_shapeSettings);
			ApplyShapeFilter(*shape);
			ApplyShapeFlags(*shape);
			shape->userData = this;

			m_actor->attachShape(*shape);
			shape->release();

			extraShape.shape = shape;

			ApplyInertia();
		}
		else
		{
			WPLOG_WARNING("Failed to create an additional shape for a PhysicalObject");
		}
	}

	m_extraShapes.push_back(extraShape);

	return id;
}

void WpPhysics::Entities::PhysicalObject::RemoveShape(std::uint32_t p_shapeId)
{
	const auto it = std::find_if(m_extraShapes.begin(), m_extraShapes.end(), [p_shapeId](const ExtraShape& p_shape)
	{
		return p_shape.id == p_shapeId;
	});

	if (it == m_extraShapes.end())
		return;

	if (m_actor && it->shape)
		m_actor->detachShape(*it->shape); // The shape is released along with its detached data

	m_extraShapes.erase(it);

	ApplyInertia();
}

void WpPhysics::Entities::PhysicalObject::SetShape(std::uint32_t p_shapeId, const Settings::ShapeSettings& p_shapeSettings)
{
	const auto it = std::find_if(m_extraShapes.begin(), m_extraShapes.end(), [p_shapeId](const ExtraShape& p_shape)
	{
		return p_shape.id == p_shapeId;
	});

	if (it == m_extraShapes.end())
	{
		WPLOG_WARNING("Trying to edit an unknown shape of a PhysicalObject");
		return;
	}

	it->settings = p_shapeSettings;

	if (it->shape)
	{
		ApplyExtraShapeGeometry(*it->shape, p_shapeSettings);
		ApplyInertia();
	}
}

bool WpPhysics::Entities::PhysicalObject::HasShape(std::uint32_t p_shapeId) const
{
	return std::any_of(m_extraShapes.begin(), m_extraShapes.end(), [p_shapeId](const ExtraShape& p_shape)
	{
		return p_shape.id == p_shapeId;
	});
}

const WpPhysics::Settings::ShapeSettings* WpPhysics::Entities::PhysicalObject::GetShape(std::uint32_t p_shapeId) const
{
	const auto it = std::find_if(m_extraShapes.begin(), m_extraShapes.end(), [p_shapeId](const ExtraShape& p_shape)
	{
		return p_shape.id == p_shapeId;
	});

	return it == m_extraShapes.end() ? nullptr : &it->settings;
}

std::vector<std::uint32_t> WpPhysics::Entities::PhysicalObject::GetShapeIds() const
{
	std::vector<std::uint32_t> result;
	result.reserve(m_extraShapes.size());

	for (const ExtraShape& extraShape : m_extraShapes)
		result.push_back(extraShape.id);

	return result;
}

std::uint32_t WpPhysics::Entities::PhysicalObject::GetShapeCount() const
{
	return static_cast<std::uint32_t>(m_extraShapes.size()) + (m_shape ? 1 : 0);
}

void WpPhysics::Entities::PhysicalObject::Consider()
{
	if (!m_considered && m_actor)
	{
		m_considered = true;

		/* The transform may have changed since the actor has been created */
		const physx::PxTransform pose = Conversion::ToPxTransform(*m_transform);
		m_actor->setGlobalPose(pose, false);
		m_lastSyncedPosition = Conversion::ToWpVector3(pose.p);
		m_lastSyncedRotation = Conversion::ToWpQuaternion(pose.q);
		m_hasSyncedPose = true;

		ConsiderEvent.Invoke(*m_actor);
	}
}

void WpPhysics::Entities::PhysicalObject::Unconsider()
{
	if (m_considered)
	{
		m_considered = false;

		if (m_actor)
			UnconsiderEvent.Invoke(*m_actor);
	}
}

void WpPhysics::Entities::PhysicalObject::RecreateBody()
{
	CreateBody(DestroyBody());
}

bool WpPhysics::Entities::PhysicalObject::IsBodyInScene() const
{
	return m_body != nullptr && m_considered;
}

void WpPhysics::Entities::PhysicalObject::CreateBody(const Settings::BodySettings& p_bodySettings)
{
	if (!s_physics)
	{
		WPLOG_ERROR("PhysX physics SDK is not initialized, PhysicalObject cannot be created");
		return;
	}

	m_material = s_physics->createMaterial(0.5f, 0.5f, p_bodySettings.restitution);
	m_material->setDynamicFriction(p_bodySettings.friction);
	m_material->setStaticFriction(p_bodySettings.friction);
	m_material->setFrictionCombineMode(physx::PxCombineMode::eAVERAGE);
	m_material->setRestitutionCombineMode(physx::PxCombineMode::eAVERAGE);

	/* The shapes are created from the size of the object, and then scaled using the scale of
	 * the transform. Keeping the current scale here makes sure that recreating a body (mass,
	 * kinematic, ...) does not reset the shape to its unscaled geometry */
	const WpMaths::FVector3 worldScale = m_transform->GetWorldScale();
	m_scale = { std::abs(worldScale.x), std::abs(worldScale.y), std::abs(worldScale.z) };
	m_previousScale = worldScale;

	CreateShape();

	/* A shape may legitimately be missing at this point: mesh colliders are created before
	 * their cooked geometry is known, and receive their shape later (see PhysicalMesh::SetMesh) */
	if (m_shape)
	{
		UpdateShapeGeometry();
		ApplyCollisionFilter();
	}
	else
	{
		WPLOG_WARNING("Creating a PhysicalObject without a shape (Missing or invalid geometry)");
	}

	const physx::PxTransform pose = Conversion::ToPxTransform(*m_transform);

	if (IsStatic())
	{
		physx::PxRigidStatic* rigidStatic = s_physics->createRigidStatic(pose);
		m_actor = rigidStatic;
		m_body = nullptr;
	}
	else
	{
		m_body = s_physics->createRigidDynamic(pose);
		m_actor = m_body;
	}

	if (m_shape)
	{
		m_actor->attachShape(*m_shape);
		m_shape->userData = this;
		m_shape->release(); // The actor now owns the shape
	}

	AttachExtraShapes();

	m_actor->userData = this;

	m_linearFactor = p_bodySettings.linearFactor;
	m_angularFactor = p_bodySettings.angularFactor;

	if (m_body)
	{
		if (m_enabled)
		{
			m_body->setLinearVelocity(Conversion::ToPxVector3(p_bodySettings.linearVelocity));
			m_body->setAngularVelocity(Conversion::ToPxVector3(p_bodySettings.angularVelocity));
		}

		m_body->setRigidBodyFlag(physx::PxRigidBodyFlag::eKINEMATIC, m_kinematic);

		ApplyInertia();

		m_defaultSleepThreshold = m_body->getSleepThreshold();
	}

	if (p_bodySettings.isTrigger)
		SetTrigger(true);

	if (m_body)
		SetCollisionDetectionMode(m_collisionMode);

	m_activationState = EActivationState::ALWAYS_ACTIVE;

	if (m_enabled)
		Consider();

	/* The activation state can only be applied once the body has been added to the scene */
	if (m_body && m_considered)
		SetActivationState(m_activationState);
}

physx::PxRigidActor* WpPhysics::Entities::PhysicalObject::GetActor() const
{
	return m_actor;
}

const physx::PxTolerancesScale& WpPhysics::Entities::PhysicalObject::GetTolerancesScale()
{
	return s_tolerancesScale;
}

void WpPhysics::Entities::PhysicalObject::RegisterJoint(Joint& p_joint)
{
	if (std::find(m_joints.begin(), m_joints.end(), &p_joint) == m_joints.end())
		m_joints.push_back(&p_joint);
}

void WpPhysics::Entities::PhysicalObject::UnregisterJoint(Joint& p_joint)
{
	m_joints.erase(std::remove(m_joints.begin(), m_joints.end(), &p_joint), m_joints.end());
}

WpPhysics::Settings::BodySettings WpPhysics::Entities::PhysicalObject::DestroyBody()
{
	/* The joints referencing this body cannot survive its destruction */
	{
		const std::vector<Joint*> joints = m_joints;

		for (Joint* joint : joints)
			joint->Invalidate();
	}

	BodySettings result
	{
		GetLinearVelocity(),
		GetAngularVelocity(),
		m_linearFactor,
		m_angularFactor,
		GetBounciness(),
		GetFriction(),
		m_trigger,
		m_kinematic
	};

	Unconsider();

	if (m_actor)
	{
		m_actor->release(); // Releases the main shape and the additional shapes as well
		m_actor = nullptr;
	}

	m_body = nullptr;
	m_shape = nullptr;

	/* The shapes are owned by the actor, so the pointers are only kept for re-creation */
	for (ExtraShape& extraShape : m_extraShapes)
		extraShape.shape = nullptr;

	if (m_material)
	{
		m_material->release();
		m_material = nullptr;
	}

	return result;
}

physx::PxRigidDynamic& WpPhysics::Entities::PhysicalObject::GetBody()
{
	return *m_body;
}
