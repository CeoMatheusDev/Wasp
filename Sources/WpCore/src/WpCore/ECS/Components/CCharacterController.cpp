/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cmath>

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CCharacterController.h>
#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/Helpers/Serializer.h>

#include <WpPhysics/Entities/CharacterController.h>
#include <WpPhysics/Settings/CharacterControllerSettings.h>
#include <WpPhysics/Settings/CollisionMatrix.h>

#include <WpUI/Widgets/Selection/ComboBox.h>

using namespace WpCore::Helpers;

WpCore::ECS::Components::CCharacterController::CCharacterController(ECS::Actor& p_owner) : AComponent(p_owner)
{
	WpPhysics::Settings::CharacterControllerSettings settings;
	BuildSettings(settings);

	m_controller = std::make_unique<WpPhysics::Entities::CharacterController>(settings);

	/* The controller is enabled with the component (See OnEnable) */
	m_controller->SetEnabled(false);
	m_lastPosition = p_owner.transform.GetWorldPosition();
}

WpCore::ECS::Components::CCharacterController::~CCharacterController() = default;

std::string WpCore::ECS::Components::CCharacterController::GetName()
{
	return "Character Controller";
}

std::string WpCore::ECS::Components::CCharacterController::GetTypeName()
{
	return std::string{ ComponentTraits<CCharacterController>::Name };
}

void WpCore::ECS::Components::CCharacterController::SetMovement(const WpMaths::FVector3& p_direction)
{
	m_movement = p_direction;

	/* Only the direction matters, the speed of the component scales the movement */
	const float length = std::sqrt(m_movement.x * m_movement.x + m_movement.z * m_movement.z);

	if (length > 1.0f)
		m_movement /= length;
}

WpMaths::FVector3 WpCore::ECS::Components::CCharacterController::GetMovement() const
{
	return m_movement;
}

void WpCore::ECS::Components::CCharacterController::Move(const WpMaths::FVector3& p_displacement, float p_deltaTime)
{
	if (m_controller)
	{
		m_controller->Move(p_displacement, p_deltaTime);
		SyncTransformFromController();
	}
}

void WpCore::ECS::Components::CCharacterController::Jump()
{
	if (m_controller)
		m_controller->Jump();
}

void WpCore::ECS::Components::CCharacterController::Teleport(const WpMaths::FVector3& p_position)
{
	if (m_controller)
	{
		m_controller->SetPosition(p_position);
		m_lastPosition = p_position;
		SyncTransformFromController();
	}
}

WpMaths::FVector3 WpCore::ECS::Components::CCharacterController::GetPosition() const
{
	return m_controller ? m_controller->GetPosition() : owner.transform.GetWorldPosition();
}

bool WpCore::ECS::Components::CCharacterController::IsGrounded() const
{
	return m_controller && m_controller->IsGrounded();
}

float WpCore::ECS::Components::CCharacterController::GetRadius() const
{
	return m_radius;
}

float WpCore::ECS::Components::CCharacterController::GetHeight() const
{
	return m_height;
}

float WpCore::ECS::Components::CCharacterController::GetSlopeLimit() const
{
	return m_slopeLimit;
}

float WpCore::ECS::Components::CCharacterController::GetStepOffset() const
{
	return m_stepOffset;
}

float WpCore::ECS::Components::CCharacterController::GetGravity() const
{
	return m_gravity;
}

float WpCore::ECS::Components::CCharacterController::GetJumpHeight() const
{
	return m_jumpHeight;
}

float WpCore::ECS::Components::CCharacterController::GetSpeed() const
{
	return m_speed;
}

std::uint32_t WpCore::ECS::Components::CCharacterController::GetLayer() const
{
	return m_layer;
}

void WpCore::ECS::Components::CCharacterController::SetRadius(float p_radius)
{
	m_radius = std::max(p_radius, 0.01f);

	if (m_controller)
		m_controller->SetRadius(m_radius);
}

void WpCore::ECS::Components::CCharacterController::SetHeight(float p_height)
{
	m_height = std::max(p_height, 0.01f);

	if (m_controller)
		m_controller->SetHeight(m_height);
}

void WpCore::ECS::Components::CCharacterController::SetSlopeLimit(float p_slopeLimit)
{
	m_slopeLimit = std::clamp(p_slopeLimit, 0.0f, 89.0f);

	if (m_controller)
		m_controller->SetSlopeLimit(m_slopeLimit);
}

void WpCore::ECS::Components::CCharacterController::SetStepOffset(float p_stepOffset)
{
	m_stepOffset = p_stepOffset;

	if (m_controller)
		m_controller->SetStepOffset(m_stepOffset);
}

void WpCore::ECS::Components::CCharacterController::SetGravity(float p_gravity)
{
	m_gravity = p_gravity;

	if (m_controller)
		m_controller->SetGravity(m_gravity);
}

void WpCore::ECS::Components::CCharacterController::SetJumpHeight(float p_jumpHeight)
{
	m_jumpHeight = std::max(p_jumpHeight, 0.0f);

	if (m_controller)
		m_controller->SetJumpHeight(m_jumpHeight);
}

void WpCore::ECS::Components::CCharacterController::SetSpeed(float p_speed)
{
	m_speed = std::max(p_speed, 0.0f);

	if (m_controller)
		m_controller->SetSpeed(m_speed);
}

void WpCore::ECS::Components::CCharacterController::SetLayer(std::uint32_t p_layer)
{
	m_layer = std::min<std::uint32_t>(p_layer, WpPhysics::Settings::CollisionMatrix::kMaxLayers - 1);

	if (m_controller)
		m_controller->SetLayer(m_layer);
}

void WpCore::ECS::Components::CCharacterController::OnFixedUpdate(float p_deltaTime)
{
	if (!m_controller)
		return;

	/* The actor transform may have been moved (Editor, script, parenting): teleport the controller */
	SyncControllerFromTransform();

	const WpMaths::FVector3 displacement
	{
		m_movement.x * m_speed * p_deltaTime,
		0.0f,
		m_movement.z * m_speed * p_deltaTime
	};

	m_controller->Move(displacement, p_deltaTime);
	SyncTransformFromController();
}

void WpCore::ECS::Components::CCharacterController::OnEnable()
{
	if (m_controller)
	{
		m_controller->SetPosition(owner.transform.GetWorldPosition());
		m_controller->SetEnabled(true);
		m_lastPosition = owner.transform.GetWorldPosition();
	}
}

void WpCore::ECS::Components::CCharacterController::OnDisable()
{
	if (m_controller)
		m_controller->SetEnabled(false);
}

void WpCore::ECS::Components::CCharacterController::BuildSettings(WpPhysics::Settings::CharacterControllerSettings& p_settings) const
{
	p_settings.radius = m_radius;
	p_settings.height = m_height;
	p_settings.slopeLimit = m_slopeLimit;
	p_settings.stepOffset = m_stepOffset;
	p_settings.gravity = m_gravity;
	p_settings.jumpHeight = m_jumpHeight;
	p_settings.speed = m_speed;
	p_settings.layer = m_layer;
}

void WpCore::ECS::Components::CCharacterController::SyncTransformFromController()
{
	if (!m_controller)
		return;

	const WpMaths::FVector3 position = m_controller->GetPosition();
	owner.transform.SetWorldPosition(position);
	m_lastPosition = position;
}

void WpCore::ECS::Components::CCharacterController::SyncControllerFromTransform()
{
	const WpMaths::FVector3 position = owner.transform.GetWorldPosition();

	/* Only teleport the controller when the transform has been moved by someone else */
	if (WpMaths::FVector3::Distance(position, m_lastPosition) > 0.001f)
	{
		m_controller->SetPosition(position);
		m_lastPosition = position;
	}
}

void WpCore::ECS::Components::CCharacterController::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Serializer::SerializeFloat(p_doc, p_node, "radius", m_radius);
	Serializer::SerializeFloat(p_doc, p_node, "height", m_height);
	Serializer::SerializeFloat(p_doc, p_node, "slope_limit", m_slopeLimit);
	Serializer::SerializeFloat(p_doc, p_node, "step_offset", m_stepOffset);
	Serializer::SerializeFloat(p_doc, p_node, "gravity", m_gravity);
	Serializer::SerializeFloat(p_doc, p_node, "jump_height", m_jumpHeight);
	Serializer::SerializeFloat(p_doc, p_node, "speed", m_speed);
	Serializer::SerializeUint32(p_doc, p_node, "layer", m_layer);
}

void WpCore::ECS::Components::CCharacterController::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	float radius = m_radius;
	float height = m_height;
	float slopeLimit = m_slopeLimit;
	float stepOffset = m_stepOffset;
	float gravity = m_gravity;
	float jumpHeight = m_jumpHeight;
	float speed = m_speed;
	std::uint32_t layer = m_layer;

	Serializer::DeserializeFloat(p_doc, p_node, "radius", radius);
	Serializer::DeserializeFloat(p_doc, p_node, "height", height);
	Serializer::DeserializeFloat(p_doc, p_node, "slope_limit", slopeLimit);
	Serializer::DeserializeFloat(p_doc, p_node, "step_offset", stepOffset);
	Serializer::DeserializeFloat(p_doc, p_node, "gravity", gravity);
	Serializer::DeserializeFloat(p_doc, p_node, "jump_height", jumpHeight);
	Serializer::DeserializeFloat(p_doc, p_node, "speed", speed);
	Serializer::DeserializeUint32(p_doc, p_node, "layer", layer);

	SetRadius(radius);
	SetHeight(height);
	SetSlopeLimit(slopeLimit);
	SetStepOffset(stepOffset);
	SetGravity(gravity);
	SetJumpHeight(jumpHeight);
	SetSpeed(speed);
	SetLayer(layer);
}

void WpCore::ECS::Components::CCharacterController::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	GUIDrawer::CreateTitle(p_root, "Shape");

	GUIDrawer::DrawScalar<float>(p_root, "Radius", std::bind(&CCharacterController::GetRadius, this), std::bind(&CCharacterController::SetRadius, this, std::placeholders::_1), 0.05f, 0.01f, 1000.f);
	GUIDrawer::DrawScalar<float>(p_root, "Height", std::bind(&CCharacterController::GetHeight, this), std::bind(&CCharacterController::SetHeight, this, std::placeholders::_1), 0.05f, 0.01f, 1000.f);
	GUIDrawer::DrawScalar<float>(p_root, "Slope Limit", std::bind(&CCharacterController::GetSlopeLimit, this), std::bind(&CCharacterController::SetSlopeLimit, this, std::placeholders::_1), 1.f, 0.f, 89.f);
	GUIDrawer::DrawScalar<float>(p_root, "Step Offset", std::bind(&CCharacterController::GetStepOffset, this), std::bind(&CCharacterController::SetStepOffset, this, std::placeholders::_1), 0.05f, 0.f, 1000.f);

	GUIDrawer::CreateTitle(p_root, "Movement");

	GUIDrawer::DrawScalar<float>(p_root, "Speed", std::bind(&CCharacterController::GetSpeed, this), std::bind(&CCharacterController::SetSpeed, this, std::placeholders::_1), 0.1f, 0.f, 1000.f);
	GUIDrawer::DrawScalar<float>(p_root, "Gravity", std::bind(&CCharacterController::GetGravity, this), std::bind(&CCharacterController::SetGravity, this, std::placeholders::_1), 0.1f, -1000.f, 1000.f);
	GUIDrawer::DrawScalar<float>(p_root, "Jump Height", std::bind(&CCharacterController::GetJumpHeight, this), std::bind(&CCharacterController::SetJumpHeight, this, std::placeholders::_1), 0.05f, 0.f, 1000.f);

	GUIDrawer::CreateTitle(p_root, "Collision Layer");

	auto& layerComboBox = p_root.CreateWidget<WpUI::Widgets::Selection::ComboBox>(static_cast<int>(m_layer));

	for (std::uint32_t layer = 0; layer < WpPhysics::Settings::CollisionMatrix::kMaxLayers; ++layer)
		layerComboBox.choices.emplace(static_cast<int>(layer), "Layer " + std::to_string(layer));

	layerComboBox.ValueChangedEvent += [this](int p_choice)
	{
		SetLayer(static_cast<std::uint32_t>(p_choice));
	};

	GUIDrawer::DrawReadOnlyString(p_root, "State", [this]()
	{
		if (!m_controller || !m_controller->IsEnabled())
			return std::string{ "Disabled" };

		return std::string{ IsGrounded() ? "Grounded" : "In the air" };
	});
}
