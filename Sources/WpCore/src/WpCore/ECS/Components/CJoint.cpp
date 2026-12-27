/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>
#include <cstdint>
#include <format>
#include <memory>

#include <WpCore/ECS/Actor.h>
#include <WpCore/ECS/Components/CJoint.h>
#include <WpCore/ECS/Components/CPhysicalObject.h>
#include <WpCore/Global/ServiceLocator.h>
#include <WpCore/Helpers/GUIDrawer.h>
#include <WpCore/Helpers/GUIHelpers.h>
#include <WpCore/Helpers/Serializer.h>
#include <WpCore/SceneSystem/Scene.h>
#include <WpCore/SceneSystem/SceneManager.h>

#include <WpPhysics/Entities/Joint.h>
#include <WpPhysics/Entities/PhysicalObject.h>

#include <WpUI/Widgets/InputFields/ActorField.h>
#include <WpUI/Widgets/Selection/ComboBox.h>

using namespace WpCore::Helpers;

namespace
{
	WpCore::SceneSystem::Scene* GetCurrentScene()
	{
		return WPSERVICE(WpCore::SceneSystem::SceneManager).GetCurrentScene();
	}

	const char* const kJointTypeNames[] = { "Fixed", "Distance", "Revolute", "Prismatic", "Spherical" };

	std::string GetActorDisplayName(std::uint64_t p_guid)
	{
		if (p_guid == 0)
			return "None";

		auto* scene = GetCurrentScene();
		auto* actor = scene ? scene->FindActorByGUID(p_guid) : nullptr;

		return actor ? actor->GetName() : "(Missing)";
	}
}

WpCore::ECS::Components::CJoint::CJoint(ECS::Actor& p_owner) : AComponent(p_owner)
{
}

WpCore::ECS::Components::CJoint::~CJoint() = default;

std::string WpCore::ECS::Components::CJoint::GetName()
{
	return "Joint";
}

std::string WpCore::ECS::Components::CJoint::GetTypeName()
{
	return std::string{ ComponentTraits<CJoint>::Name };
}

WpPhysics::Settings::EJointType WpCore::ECS::Components::CJoint::GetType() const
{
	return m_type;
}

void WpCore::ECS::Components::CJoint::SetType(WpPhysics::Settings::EJointType p_type)
{
	if (m_type != p_type)
	{
		m_type = p_type;
		RebuildJoint();
	}
}

std::uint64_t WpCore::ECS::Components::CJoint::GetConnectedActorGUID() const
{
	return m_connectedActorGUID;
}

void WpCore::ECS::Components::CJoint::SetConnectedActorGUID(std::uint64_t p_guid)
{
	if (m_connectedActorGUID != p_guid)
	{
		m_connectedActorGUID = p_guid;
		RebuildJoint();
	}
}

WpCore::ECS::Actor* WpCore::ECS::Components::CJoint::GetConnectedActor() const
{
	if (m_connectedActorGUID == 0)
		return nullptr;

	auto* scene = GetCurrentScene();

	return scene ? scene->FindActorByGUID(m_connectedActorGUID) : nullptr;
}

bool WpCore::ECS::Components::CJoint::IsConnected() const
{
	return GetOwnerPhysicalObject() != nullptr && GetConnectedPhysicalObject() != nullptr;
}

WpMaths::FVector3 WpCore::ECS::Components::CJoint::GetLocalAnchor() const
{
	return m_localAnchor;
}

WpMaths::FVector3 WpCore::ECS::Components::CJoint::GetConnectedLocalAnchor() const
{
	return m_connectedLocalAnchor;
}

WpMaths::FVector3 WpCore::ECS::Components::CJoint::GetAxis() const
{
	return m_axis;
}

void WpCore::ECS::Components::CJoint::SetLocalAnchor(const WpMaths::FVector3& p_anchor)
{
	m_localAnchor = p_anchor;
	RebuildJoint();
}

void WpCore::ECS::Components::CJoint::SetConnectedLocalAnchor(const WpMaths::FVector3& p_anchor)
{
	m_connectedLocalAnchor = p_anchor;
	RebuildJoint();
}

void WpCore::ECS::Components::CJoint::SetAxis(const WpMaths::FVector3& p_axis)
{
	m_axis = p_axis;
	RebuildJoint();
}

float WpCore::ECS::Components::CJoint::GetMinLimit() const
{
	return m_minLimit;
}

float WpCore::ECS::Components::CJoint::GetMaxLimit() const
{
	return m_maxLimit;
}

bool WpCore::ECS::Components::CJoint::IsLimitEnabled() const
{
	return m_limitEnabled;
}

bool WpCore::ECS::Components::CJoint::AreCollisionsEnabled() const
{
	return m_collisionsEnabled;
}

void WpCore::ECS::Components::CJoint::SetMinLimit(float p_limit)
{
	m_minLimit = p_limit;
	m_maxLimit = std::max(m_maxLimit, m_minLimit);
	RebuildJoint();
}

void WpCore::ECS::Components::CJoint::SetMaxLimit(float p_limit)
{
	m_maxLimit = std::max(p_limit, m_minLimit);
	RebuildJoint();
}

void WpCore::ECS::Components::CJoint::SetLimitEnabled(bool p_enabled)
{
	if (m_limitEnabled != p_enabled)
	{
		m_limitEnabled = p_enabled;
		RebuildJoint();
	}
}

void WpCore::ECS::Components::CJoint::SetCollisionsEnabled(bool p_enabled)
{
	if (m_collisionsEnabled != p_enabled)
	{
		m_collisionsEnabled = p_enabled;

		if (m_joint)
			m_joint->SetCollisionsEnabled(p_enabled);
	}
}

WpMaths::FVector3 WpCore::ECS::Components::CJoint::GetWorldAnchor() const
{
	return owner.transform.GetWorldPosition() + owner.transform.GetWorldRotation() * m_localAnchor;
}

WpMaths::FVector3 WpCore::ECS::Components::CJoint::GetConnectedWorldAnchor() const
{
	if (auto* connectedActor = GetConnectedActor())
		return connectedActor->transform.GetWorldPosition() + connectedActor->transform.GetWorldRotation() * m_connectedLocalAnchor;

	return GetWorldAnchor();
}

void WpCore::ECS::Components::CJoint::OnFixedUpdate(float)
{
	UpdateJoint();
}

WpPhysics::Settings::JointSettings WpCore::ECS::Components::CJoint::BuildSettings() const
{
	WpPhysics::Settings::JointSettings settings;
	settings.type = m_type;
	settings.localAnchor = m_localAnchor;
	settings.connectedLocalAnchor = m_connectedLocalAnchor;
	settings.axis = m_axis;
	settings.minLimit = m_minLimit;
	settings.maxLimit = m_maxLimit;
	settings.limitEnabled = m_limitEnabled;
	settings.collisionsEnabled = m_collisionsEnabled;

	return settings;
}

WpPhysics::Entities::PhysicalObject* WpCore::ECS::Components::CJoint::GetOwnerPhysicalObject() const
{
	if (auto* physicalObject = owner.GetComponent<CPhysicalObject>())
		return &physicalObject->GetPhysicsObject();

	return nullptr;
}

WpPhysics::Entities::PhysicalObject* WpCore::ECS::Components::CJoint::GetConnectedPhysicalObject() const
{
	if (auto* connectedActor = GetConnectedActor())
	{
		if (connectedActor == &owner)
			return nullptr;

		if (auto* physicalObject = connectedActor->GetComponent<CPhysicalObject>())
			return &physicalObject->GetPhysicsObject();
	}

	return nullptr;
}

void WpCore::ECS::Components::CJoint::UpdateJoint()
{
	auto* ownerPhysicalObject = GetOwnerPhysicalObject();
	auto* connectedPhysicalObject = GetConnectedPhysicalObject();

	if (!ownerPhysicalObject || !connectedPhysicalObject)
	{
		m_joint.reset();
		m_jointObjects[0] = nullptr;
		m_jointObjects[1] = nullptr;
		return;
	}

	/* The physical objects may have been recreated (Component removed, actor reloaded, ...) */
	if (m_jointObjects[0] != ownerPhysicalObject || m_jointObjects[1] != connectedPhysicalObject)
		m_joint.reset();

	if (!m_joint)
	{
		m_joint = std::make_unique<WpPhysics::Entities::Joint>(*ownerPhysicalObject, *connectedPhysicalObject, BuildSettings());
		m_jointObjects[0] = ownerPhysicalObject;
		m_jointObjects[1] = connectedPhysicalObject;
	}
	else
	{
		/* Recreates the PhysX joint if one of the two bodies has been recreated */
		m_joint->Update();
	}
}

void WpCore::ECS::Components::CJoint::RebuildJoint()
{
	m_joint.reset();
	m_jointObjects[0] = nullptr;
	m_jointObjects[1] = nullptr;
}

void WpCore::ECS::Components::CJoint::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Serializer::SerializeInt(p_doc, p_node, "type", static_cast<int>(m_type));
	Serializer::SerializeUInt64(p_doc, p_node, "connected_actor", m_connectedActorGUID);
	Serializer::SerializeVec3(p_doc, p_node, "local_anchor", m_localAnchor);
	Serializer::SerializeVec3(p_doc, p_node, "connected_local_anchor", m_connectedLocalAnchor);
	Serializer::SerializeVec3(p_doc, p_node, "axis", m_axis);
	Serializer::SerializeFloat(p_doc, p_node, "min_limit", m_minLimit);
	Serializer::SerializeFloat(p_doc, p_node, "max_limit", m_maxLimit);
	Serializer::SerializeBoolean(p_doc, p_node, "limit_enabled", m_limitEnabled);
	Serializer::SerializeBoolean(p_doc, p_node, "collisions_enabled", m_collisionsEnabled);
}

void WpCore::ECS::Components::CJoint::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	int type = static_cast<int>(m_type);
	std::uint64_t connectedActor = 0;
	WpMaths::FVector3 localAnchor = m_localAnchor;
	WpMaths::FVector3 connectedLocalAnchor = m_connectedLocalAnchor;
	WpMaths::FVector3 axis = m_axis;
	float minLimit = m_minLimit;
	float maxLimit = m_maxLimit;
	bool limitEnabled = m_limitEnabled;
	bool collisionsEnabled = m_collisionsEnabled;

	Serializer::DeserializeInt(p_doc, p_node, "type", type);
	Serializer::DeserializeUInt64(p_doc, p_node, "connected_actor", connectedActor);
	Serializer::DeserializeVec3(p_doc, p_node, "local_anchor", localAnchor);
	Serializer::DeserializeVec3(p_doc, p_node, "connected_local_anchor", connectedLocalAnchor);
	Serializer::DeserializeVec3(p_doc, p_node, "axis", axis);
	Serializer::DeserializeFloat(p_doc, p_node, "min_limit", minLimit);
	Serializer::DeserializeFloat(p_doc, p_node, "max_limit", maxLimit);
	Serializer::DeserializeBoolean(p_doc, p_node, "limit_enabled", limitEnabled);
	Serializer::DeserializeBoolean(p_doc, p_node, "collisions_enabled", collisionsEnabled);

	m_type = static_cast<WpPhysics::Settings::EJointType>(std::clamp(type, 0, static_cast<int>(WpPhysics::Settings::EJointType::SPHERICAL)));
	m_connectedActorGUID = connectedActor;
	m_localAnchor = localAnchor;
	m_connectedLocalAnchor = connectedLocalAnchor;
	m_axis = axis;
	m_minLimit = minLimit;
	m_maxLimit = std::max(maxLimit, minLimit);
	m_limitEnabled = limitEnabled;
	m_collisionsEnabled = collisionsEnabled;

	RebuildJoint();
}

void WpCore::ECS::Components::CJoint::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	GUIDrawer::CreateTitle(p_root, "Joint");

	auto& typeComboBox = p_root.CreateWidget<WpUI::Widgets::Selection::ComboBox>(static_cast<int>(m_type));

	for (int type = 0; type <= static_cast<int>(WpPhysics::Settings::EJointType::SPHERICAL); ++type)
		typeComboBox.choices.emplace(type, kJointTypeNames[type]);

	typeComboBox.ValueChangedEvent += [this](int p_choice)
	{
		SetType(static_cast<WpPhysics::Settings::EJointType>(p_choice));
	};

	DrawActorSelection(p_root);

	GUIDrawer::DrawVec3(p_root, "Local Anchor", std::bind(&CJoint::GetLocalAnchor, this), std::bind(&CJoint::SetLocalAnchor, this, std::placeholders::_1), 0.05f);
	GUIDrawer::DrawVec3(p_root, "Connected Anchor", std::bind(&CJoint::GetConnectedLocalAnchor, this), std::bind(&CJoint::SetConnectedLocalAnchor, this, std::placeholders::_1), 0.05f);
	GUIDrawer::DrawVec3(p_root, "Axis", std::bind(&CJoint::GetAxis, this), std::bind(&CJoint::SetAxis, this, std::placeholders::_1), 0.05f, -1.f, 1.f);

	GUIDrawer::CreateTitle(p_root, "Limits");

	GUIDrawer::DrawBoolean(p_root, "Limit Enabled", std::bind(&CJoint::IsLimitEnabled, this), std::bind(&CJoint::SetLimitEnabled, this, std::placeholders::_1));
	GUIDrawer::DrawScalar<float>(p_root, "Min Limit", std::bind(&CJoint::GetMinLimit, this), std::bind(&CJoint::SetMinLimit, this, std::placeholders::_1), 0.05f, -1000.f, 1000.f);
	GUIDrawer::DrawScalar<float>(p_root, "Max Limit", std::bind(&CJoint::GetMaxLimit, this), std::bind(&CJoint::SetMaxLimit, this, std::placeholders::_1), 0.05f, -1000.f, 1000.f);
	GUIDrawer::DrawBoolean(p_root, "Collisions", std::bind(&CJoint::AreCollisionsEnabled, this), std::bind(&CJoint::SetCollisionsEnabled, this, std::placeholders::_1));

	GUIDrawer::DrawReadOnlyString(p_root, "State", [this]()
	{
		if (!IsConnected())
			return std::string{ "No physical object" };

		return std::string{ m_joint && m_joint->IsValid() ? "Created" : "Waiting for both bodies" };
	});
}

void WpCore::ECS::Components::CJoint::DrawActorSelection(WpUI::Internal::WidgetContainer& p_root)
{
	auto& actorField = p_root.CreateWidget<WpUI::Widgets::InputFields::ActorField>(m_connectedActorGUID);

	actorField.displayFormatter = [](std::uint64_t p_guid)
	{
		return GetActorDisplayName(p_guid);
	};

	actorField.tooltipFormatter = [](std::uint64_t p_guid) -> std::string
	{
		return p_guid != 0 ? std::format("GUID: {:016X}", p_guid) : "";
	};

	auto widgetPtr = std::shared_ptr<WpUI::Widgets::InputFields::ActorField>(&actorField, [](void*) {});

	actorField.DoubleClickedEvent += [widgetPtr]()
	{
		WpCore::Helpers::GUIHelpers::SelectActor(widgetPtr->content);
	};

	actorField.ClickedEvent += [this, widgetPtr]()
	{
		auto* scene = GetCurrentScene();

		if (!scene)
			return;

		const std::uint64_t ownerGUID = owner.GetGUID();

		WpCore::Helpers::GUIHelpers::PickerItemList items;
		items.Add({ "__none__", "None", "Clear the connected actor", 0u,
			[this, widgetPtr]()
			{
				if (widgetPtr)
				{
					widgetPtr->content = 0;
					SetConnectedActorGUID(0);
				}
			}
		});

		for (auto& actor : scene->GetActors())
		{
			const std::uint64_t guid = actor->GetGUID();

			if (guid == ownerGUID)
				continue;

			items.Add({
				std::to_string(guid),
				actor->GetName(),
				"GUID: " + std::format("{:016X}", guid),
				WpCore::Helpers::GUIHelpers::GetActorIconID(),
				[this, widgetPtr, guid]()
				{
					if (widgetPtr)
					{
						widgetPtr->content = guid;
						SetConnectedActorGUID(guid);
					}
				}
			});
		}

		WpCore::Helpers::GUIHelpers::OpenPicker(std::move(items), "Select Joint Target");
	};
}
