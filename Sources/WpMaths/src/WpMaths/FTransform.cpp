/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include "WpMaths/FTransform.h"

WpMaths::FTransform::FTransform(FVector3 p_localPosition, FQuaternion p_localRotation, FVector3 p_localScale) :
	m_notificationHandlerID(-1),
	m_parent(nullptr)
{
	GenerateMatricesLocal(p_localPosition, p_localRotation, p_localScale);
}

WpMaths::FTransform::~FTransform()
{
	m_notifier.NotifyChildren(Internal::TransformNotifier::ENotification::TRANSFORM_DESTROYED);
}

WpMaths::FTransform::FTransform(const FTransform& p_other) :
	FTransform(p_other.m_worldPosition, p_other.m_worldRotation, p_other.m_worldScale)
{
}

WpMaths::FTransform& WpMaths::FTransform::operator=(const FTransform& p_other)
{
	GenerateMatricesWorld(
		p_other.m_worldPosition,
		p_other.m_worldRotation,
		p_other.m_worldScale
	);

	return *this;
}

void WpMaths::FTransform::NotificationHandler(Internal::TransformNotifier::ENotification p_notification)
{
	switch (p_notification)
	{
	case Internal::TransformNotifier::ENotification::TRANSFORM_CHANGED:
		UpdateWorldMatrix();
		break;

	case Internal::TransformNotifier::ENotification::TRANSFORM_DESTROYED:
		/* 
		* RemoveParent() is not called here because it is unsafe to remove a notification handler
		* while the parent is iterating on his notification handlers (Segfault otherwise)
		*/
		GenerateMatricesLocal(m_worldPosition, m_worldRotation, m_worldScale);
		m_parent = nullptr;
		UpdateWorldMatrix();
		break;
	}
}

void WpMaths::FTransform::SetParent(FTransform& p_parent)
{
	m_parent = &p_parent;

	m_notificationHandlerID = m_parent->m_notifier.AddNotificationHandler(std::bind(&FTransform::NotificationHandler, this, std::placeholders::_1));

	UpdateWorldMatrix();
}

bool WpMaths::FTransform::RemoveParent()
{
	if (m_parent != nullptr)
	{
		m_parent->m_notifier.RemoveNotificationHandler(m_notificationHandlerID);
		m_parent = nullptr;
		UpdateWorldMatrix();

		return true;
	}

	return false;
}

bool WpMaths::FTransform::HasParent() const
{
	return m_parent != nullptr;
}

void WpMaths::FTransform::GenerateMatricesLocal(FVector3 p_position, FQuaternion p_rotation, FVector3 p_scale)
{
	m_localMatrix = FMatrix4::Translation(p_position) * FQuaternion::ToMatrix4(FQuaternion::Normalize(p_rotation)) * FMatrix4::Scaling(p_scale);
	m_localPosition = p_position;
	m_localRotation = p_rotation;
	m_localScale = p_scale;

	UpdateWorldMatrix();
}

void WpMaths::FTransform::GenerateMatricesWorld(FVector3 p_position, FQuaternion p_rotation, FVector3 p_scale)
{
	m_worldMatrix = FMatrix4::Translation(p_position) * FQuaternion::ToMatrix4(FQuaternion::Normalize(p_rotation)) * FMatrix4::Scaling(p_scale);
	m_worldPosition = p_position;
	m_worldRotation = p_rotation;
	m_worldScale = p_scale;

	UpdateLocalMatrix();
}

void WpMaths::FTransform::UpdateWorldMatrix()
{
	m_worldMatrix = HasParent() ? m_parent->m_worldMatrix * m_localMatrix : m_localMatrix;
	PreDecomposeWorldMatrix();

	m_notifier.NotifyChildren(Internal::TransformNotifier::ENotification::TRANSFORM_CHANGED);
}

void WpMaths::FTransform::UpdateLocalMatrix()
{
	m_localMatrix = HasParent() ? FMatrix4::Inverse(m_parent->m_worldMatrix) * m_worldMatrix : m_worldMatrix;
	PreDecomposeLocalMatrix();

	m_notifier.NotifyChildren(Internal::TransformNotifier::ENotification::TRANSFORM_CHANGED);
}

void WpMaths::FTransform::SetLocalPosition(FVector3 p_newPosition)
{
	GenerateMatricesLocal(p_newPosition, m_localRotation, m_localScale);
}

void WpMaths::FTransform::SetLocalRotation(FQuaternion p_newRotation)
{
	GenerateMatricesLocal(m_localPosition, p_newRotation, m_localScale);
}

void WpMaths::FTransform::SetLocalScale(FVector3 p_newScale)
{
	GenerateMatricesLocal(m_localPosition, m_localRotation, p_newScale);
}

void WpMaths::FTransform::SetWorldPosition(FVector3 p_newPosition)
{
	GenerateMatricesWorld(p_newPosition, m_worldRotation, m_worldScale);
}

void WpMaths::FTransform::SetWorldRotation(FQuaternion p_newRotation)
{
	GenerateMatricesWorld(m_worldPosition, p_newRotation, m_worldScale);
}

void WpMaths::FTransform::SetWorldScale(FVector3 p_newScale)
{
	GenerateMatricesWorld(m_worldPosition, m_worldRotation, p_newScale);
}

void WpMaths::FTransform::TranslateLocal(const FVector3& p_translation)
{
	SetLocalPosition(m_localPosition + p_translation);
}

void WpMaths::FTransform::RotateLocal(const FQuaternion& p_rotation)
{
	SetLocalRotation(m_localRotation * p_rotation);
}

void WpMaths::FTransform::ScaleLocal(const FVector3& p_scale)
{
	SetLocalScale(FVector3
	(
		m_localScale.x * p_scale.x,
		m_localScale.y * p_scale.y,
		m_localScale.z * p_scale.z
	));
}

const WpMaths::FVector3& WpMaths::FTransform::GetLocalPosition() const
{
	return m_localPosition;
}

const WpMaths::FQuaternion& WpMaths::FTransform::GetLocalRotation() const
{
	return m_localRotation;
}

const WpMaths::FVector3& WpMaths::FTransform::GetLocalScale() const
{
	return m_localScale;
}

const WpMaths::FVector3& WpMaths::FTransform::GetWorldPosition() const
{
	return m_worldPosition;
}

const WpMaths::FQuaternion& WpMaths::FTransform::GetWorldRotation() const
{
	return m_worldRotation;
}

const WpMaths::FVector3& WpMaths::FTransform::GetWorldScale() const
{
	return m_worldScale;
}

const WpMaths::FMatrix4& WpMaths::FTransform::GetLocalMatrix() const
{
	return m_localMatrix;
}

const WpMaths::FMatrix4& WpMaths::FTransform::GetWorldMatrix() const
{
	return m_worldMatrix;
}

WpMaths::FVector3 WpMaths::FTransform::GetWorldForward() const
{
	return m_worldRotation * FVector3::Forward;
}

WpMaths::FVector3 WpMaths::FTransform::GetWorldUp() const
{
	return m_worldRotation * FVector3::Up;
}

WpMaths::FVector3 WpMaths::FTransform::GetWorldRight() const
{
	return m_worldRotation * FVector3::Right;
}

WpMaths::FVector3 WpMaths::FTransform::GetLocalForward() const
{
	return m_localRotation * FVector3::Forward;
}

WpMaths::FVector3 WpMaths::FTransform::GetLocalUp() const
{
	return m_localRotation * FVector3::Up;
}

WpMaths::FVector3 WpMaths::FTransform::GetLocalRight() const
{
	return m_localRotation * FVector3::Right;
}

void WpMaths::FTransform::PreDecomposeWorldMatrix()
{
	m_worldPosition.x = m_worldMatrix(0, 3);
	m_worldPosition.y = m_worldMatrix(1, 3);
	m_worldPosition.z = m_worldMatrix(2, 3);

	FVector3 columns[3] = 
	{
		{ m_worldMatrix(0, 0), m_worldMatrix(1, 0), m_worldMatrix(2, 0)},
		{ m_worldMatrix(0, 1), m_worldMatrix(1, 1), m_worldMatrix(2, 1)},
		{ m_worldMatrix(0, 2), m_worldMatrix(1, 2), m_worldMatrix(2, 2)},
	};

	m_worldScale.x = FVector3::Length(columns[0]);
	m_worldScale.y = FVector3::Length(columns[1]);
	m_worldScale.z = FVector3::Length(columns[2]);

	if (m_worldScale.x)
	{
		columns[0] /= m_worldScale.x;
	}
	if (m_worldScale.y)
	{
		columns[1] /= m_worldScale.y;
	}
	if (m_worldScale.z)
	{
		columns[2] /= m_worldScale.z;
	}

	FMatrix3 rotationMatrix
	(
		columns[0].x, columns[1].x, columns[2].x,
		columns[0].y, columns[1].y, columns[2].y,
		columns[0].z, columns[1].z, columns[2].z
	);

	m_worldRotation = FQuaternion(rotationMatrix);
}

void WpMaths::FTransform::PreDecomposeLocalMatrix()
{
	m_localPosition.x = m_localMatrix(0, 3);
	m_localPosition.y = m_localMatrix(1, 3);
	m_localPosition.z = m_localMatrix(2, 3);

	FVector3 columns[3] =
	{
		{ m_localMatrix(0, 0), m_localMatrix(1, 0), m_localMatrix(2, 0)},
		{ m_localMatrix(0, 1), m_localMatrix(1, 1), m_localMatrix(2, 1)},
		{ m_localMatrix(0, 2), m_localMatrix(1, 2), m_localMatrix(2, 2)},
	};

	m_localScale.x = FVector3::Length(columns[0]);
	m_localScale.y = FVector3::Length(columns[1]);
	m_localScale.z = FVector3::Length(columns[2]);

	if (m_localScale.x)
	{
		columns[0] /= m_localScale.x;
	}
	if (m_localScale.y)
	{
		columns[1] /= m_localScale.y;
	}
	if (m_localScale.z)
	{
		columns[2] /= m_localScale.z;
	}

	FMatrix3 rotationMatrix
	(
		columns[0].x, columns[1].x, columns[2].x,
		columns[0].y, columns[1].y, columns[2].y,
		columns[0].z, columns[1].z, columns[2].z
	);

	m_localRotation = FQuaternion(rotationMatrix);
}