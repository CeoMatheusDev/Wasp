/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpCore/ECS/Components/CTransform.h>

WpCore::ECS::Components::CTransform::CTransform(ECS::Actor& p_owner, WpMaths::FVector3 p_localPosition, WpMaths::FQuaternion p_localRotation, WpMaths::FVector3 p_localScale) :
AComponent(p_owner)
{
	m_transform.GenerateMatricesLocal(p_localPosition, p_localRotation, p_localScale);
}

std::string WpCore::ECS::Components::CTransform::GetName()
{
	return "Transform";
}

std::string WpCore::ECS::Components::CTransform::GetTypeName()
{
	return std::string{ComponentTraits<CTransform>::Name};
}

void WpCore::ECS::Components::CTransform::SetParent(CTransform& p_parent)
{
	m_transform.SetParent(p_parent.GetFTransform());
}

bool WpCore::ECS::Components::CTransform::RemoveParent()
{
	return m_transform.RemoveParent();
}

bool WpCore::ECS::Components::CTransform::HasParent() const
{
	return m_transform.HasParent();
}

void WpCore::ECS::Components::CTransform::SetLocalPosition(WpMaths::FVector3 p_newPosition)
{
	m_transform.SetLocalPosition(p_newPosition);
}

void WpCore::ECS::Components::CTransform::SetLocalRotation(WpMaths::FQuaternion p_newRotation)
{
	m_transform.SetLocalRotation(p_newRotation);
}

void WpCore::ECS::Components::CTransform::SetLocalScale(WpMaths::FVector3 p_newScale)
{
	m_transform.SetLocalScale(p_newScale);
}

void WpCore::ECS::Components::CTransform::SetWorldPosition(WpMaths::FVector3 p_newPosition)
{
	m_transform.SetWorldPosition(p_newPosition);
}

void WpCore::ECS::Components::CTransform::SetWorldRotation(WpMaths::FQuaternion p_newRotation)
{
	m_transform.SetWorldRotation(p_newRotation);
}

void WpCore::ECS::Components::CTransform::SetWorldScale(WpMaths::FVector3 p_newScale)
{
	m_transform.SetWorldScale(p_newScale);
}

void WpCore::ECS::Components::CTransform::TranslateLocal(const WpMaths::FVector3 & p_translation)
{
	m_transform.TranslateLocal(p_translation);
}

void WpCore::ECS::Components::CTransform::RotateLocal(const WpMaths::FQuaternion & p_rotation)
{
	m_transform.RotateLocal(p_rotation);
}

void WpCore::ECS::Components::CTransform::ScaleLocal(const WpMaths::FVector3 & p_scale)
{
	m_transform.ScaleLocal(p_scale);
}

const WpMaths::FVector3 & WpCore::ECS::Components::CTransform::GetLocalPosition() const
{
	return m_transform.GetLocalPosition();
}

const WpMaths::FQuaternion & WpCore::ECS::Components::CTransform::GetLocalRotation() const
{
	return m_transform.GetLocalRotation();
}

const WpMaths::FVector3 & WpCore::ECS::Components::CTransform::GetLocalScale() const
{
	return m_transform.GetLocalScale();
}

const WpMaths::FVector3 & WpCore::ECS::Components::CTransform::GetWorldPosition() const
{
	return m_transform.GetWorldPosition();
}

const WpMaths::FQuaternion & WpCore::ECS::Components::CTransform::GetWorldRotation() const
{
	return m_transform.GetWorldRotation();
}

const WpMaths::FVector3 & WpCore::ECS::Components::CTransform::GetWorldScale() const
{
	return m_transform.GetWorldScale();
}

const WpMaths::FMatrix4 & WpCore::ECS::Components::CTransform::GetLocalMatrix() const
{
	return m_transform.GetLocalMatrix();
}

const WpMaths::FMatrix4 & WpCore::ECS::Components::CTransform::GetWorldMatrix() const
{
	return m_transform.GetWorldMatrix();
}

WpMaths::FTransform & WpCore::ECS::Components::CTransform::GetFTransform()
{
	return m_transform;
}

WpMaths::FVector3 WpCore::ECS::Components::CTransform::GetWorldForward() const
{
	return m_transform.GetWorldForward();
}

WpMaths::FVector3 WpCore::ECS::Components::CTransform::GetWorldUp() const
{
	return m_transform.GetWorldUp();
}

WpMaths::FVector3 WpCore::ECS::Components::CTransform::GetWorldRight() const
{
	return m_transform.GetWorldRight();
}

WpMaths::FVector3 WpCore::ECS::Components::CTransform::GetLocalForward() const
{
	return m_transform.GetLocalForward();
}

WpMaths::FVector3 WpCore::ECS::Components::CTransform::GetLocalUp() const
{
	return m_transform.GetLocalUp();
}

WpMaths::FVector3 WpCore::ECS::Components::CTransform::GetLocalRight() const
{
	return m_transform.GetLocalRight();
}

void WpCore::ECS::Components::CTransform::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	WpCore::Helpers::Serializer::SerializeVec3(p_doc, p_node, "position", GetLocalPosition());
	WpCore::Helpers::Serializer::SerializeQuat(p_doc, p_node, "rotation", GetLocalRotation());
	WpCore::Helpers::Serializer::SerializeVec3(p_doc, p_node, "scale", GetLocalScale());
}

void WpCore::ECS::Components::CTransform::OnDeserialize(tinyxml2::XMLDocument & p_doc, tinyxml2::XMLNode * p_node)
{
	m_transform.GenerateMatricesLocal
	(
		WpCore::Helpers::Serializer::DeserializeVec3(p_doc, p_node, "position"),
		WpCore::Helpers::Serializer::DeserializeQuat(p_doc, p_node, "rotation"),
		WpCore::Helpers::Serializer::DeserializeVec3(p_doc, p_node, "scale")
	);
}

void WpCore::ECS::Components::CTransform::OnInspector(WpUI::Internal::WidgetContainer& p_root)
{
	auto getRotation = [this]
	{ 
		return WpMaths::FQuaternion::EulerAngles(GetLocalRotation());
	};

	auto setRotation = [this](WpMaths::FVector3 result)
	{
		SetLocalRotation(WpMaths::FQuaternion(result));
	};

	WpCore::Helpers::GUIDrawer::DrawVec3(p_root, "Position", std::bind(&CTransform::GetLocalPosition, this), std::bind(&CTransform::SetLocalPosition, this, std::placeholders::_1), 0.05f);
	WpCore::Helpers::GUIDrawer::DrawVec3(p_root, "Rotation", getRotation, setRotation, 0.05f);
	WpCore::Helpers::GUIDrawer::DrawVec3(p_root, "Scale", std::bind(&CTransform::GetLocalScale, this), std::bind(&CTransform::SetLocalScale, this, std::placeholders::_1), 0.05f, 0.0001f);
}
