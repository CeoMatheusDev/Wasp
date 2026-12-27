/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cmath>

#include "WpEditor/Core/GizmoBehaviour.h"
#include "WpEditor/Core/EditorActions.h"
#include "WpEditor/Settings/EditorSettings.h"

float SnapValue(float p_value, float p_step)
{
	return p_value - std::fmod(p_value, p_step);
}

WpMaths::FVector3 SnapValue(WpMaths::FVector3 p_value, float p_step)
{
	WpMaths::FVector3 result;
	result.x = std::round(p_value.x / p_step) * p_step;
	result.y = std::round(p_value.y / p_step) * p_step;
	result.z = std::round(p_value.z / p_step) * p_step;
	return result;
}

bool WpEditor::Core::GizmoBehaviour::IsSnappedBehaviourEnabled() const
{
	using namespace WpWindowing::Inputs;

	const auto& inputManager = EDITOR_CONTEXT(inputManager);
	return inputManager->GetKeyState(EKey::KEY_LEFT_CONTROL) == EKeyState::KEY_DOWN || inputManager->GetKeyState(EKey::KEY_RIGHT_CONTROL) == EKeyState::KEY_DOWN;
}

void WpEditor::Core::GizmoBehaviour::StartPicking(WpCore::ECS::Actor& p_target, const WpMaths::FVector3& p_cameraPosition, EGizmoOperation p_operation, EDirection p_direction)
{
	m_target = &p_target;
	m_firstMouse = true;
	m_firstPick = true;
	m_originalTransform = p_target.transform.GetFTransform();
	m_distanceToActor = WpMaths::FVector3::Distance(p_cameraPosition, m_target->transform.GetWorldPosition());
	m_currentOperation = p_operation;
	m_direction = p_direction;
}

void WpEditor::Core::GizmoBehaviour::StopPicking()
{
	m_target = nullptr;
}

WpMaths::FVector3 WpEditor::Core::GizmoBehaviour::GetFakeDirection() const
{
	auto result = WpMaths::FVector3();

	switch (m_direction)
	{
	case WpEditor::Core::GizmoBehaviour::EDirection::X:
		result = WpMaths::FVector3::Right;
		break;
	case WpEditor::Core::GizmoBehaviour::EDirection::Y:
		result = WpMaths::FVector3::Up;
		break;
	case WpEditor::Core::GizmoBehaviour::EDirection::Z:
		result = WpMaths::FVector3::Forward;
		break;
	}

	return result;
}

WpMaths::FVector3 WpEditor::Core::GizmoBehaviour::GetRealDirection(bool p_relative) const
{
	auto result = WpMaths::FVector3();

	switch (m_direction)
	{
	case WpEditor::Core::GizmoBehaviour::EDirection::X:
		result = p_relative ? m_originalTransform.GetWorldRight() : m_originalTransform.GetLocalRight();
		break;
	case WpEditor::Core::GizmoBehaviour::EDirection::Y:
		result = p_relative ? m_originalTransform.GetWorldUp() : m_originalTransform.GetLocalUp();
		break;
	case WpEditor::Core::GizmoBehaviour::EDirection::Z:
		result = p_relative ? m_originalTransform.GetWorldForward() : m_originalTransform.GetLocalForward();
		break;
	}

	return result;
}

WpMaths::FVector2 WpEditor::Core::GizmoBehaviour::GetScreenDirection(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector2& p_viewSize) const
{
	auto start = m_originalTransform.GetWorldPosition();
	auto end = m_originalTransform.GetWorldPosition() + GetRealDirection(true) * 0.01f;

	auto start2D = WpMaths::FVector2();
	{
		auto clipSpacePos = p_projectionMatrix * (p_viewMatrix * WpMaths::FVector4{ start.x, start.y, start.z, 1.0f });
		auto ndcSpacePos = WpMaths::FVector3{ clipSpacePos.x, clipSpacePos.y, clipSpacePos.z } / clipSpacePos.w;
		auto windowSpacePos = ((WpMaths::FVector2{ ndcSpacePos.x, ndcSpacePos.y } + 1.0f) / 2.0f);
		windowSpacePos.x *= p_viewSize.x;
		windowSpacePos.y *= p_viewSize.y;
		start2D = windowSpacePos;
	}

	auto end2D = WpMaths::FVector2();
	{
		auto clipSpacePos = p_projectionMatrix * (p_viewMatrix * WpMaths::FVector4{ end.x, end.y, end.z, 1.0f });
		auto ndcSpacePos = WpMaths::FVector3{ clipSpacePos.x, clipSpacePos.y, clipSpacePos.z } / clipSpacePos.w;
		auto windowSpacePos = ((WpMaths::FVector2{ ndcSpacePos.x, ndcSpacePos.y } + 1.0f) / 2.0f);
		windowSpacePos.x *= p_viewSize.x;
		windowSpacePos.y *= p_viewSize.y;
		end2D = windowSpacePos;
	}

	auto result = end2D - start2D;

	result.y *= -1; // Screen coordinates are reversed, so we inverse the Y

	return WpMaths::FVector2::Normalize(result);
}

void WpEditor::Core::GizmoBehaviour::ApplyTranslation(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector3& p_cameraPosition, const WpMaths::FVector2& p_viewSize)
{
	auto ray = GetMouseRay(m_currentMouse, p_viewMatrix, p_projectionMatrix, p_viewSize);

	const WpMaths::FVector3 planeTangent = WpMaths::FVector3::Cross(GetRealDirection(true), m_target->transform.GetWorldPosition() - p_cameraPosition);
	const WpMaths::FVector3 planeNormal = WpMaths::FVector3::Cross(GetRealDirection(true), planeTangent);

	WpMaths::FVector3 direction = GetRealDirection(true);

	WpMaths::FVector3 planePoint = m_originalTransform.GetWorldPosition();

	const float denom = WpMaths::FVector3::Dot(ray, planeNormal);

	if (std::abs(denom) <= 0.001f)
		return;

	const float t = WpMaths::FVector3::Dot(planePoint - p_cameraPosition, planeNormal) / denom;

	if (t <= 0.001f)
		return;

	WpMaths::FVector3 point = p_cameraPosition + ray * t;

	if (m_firstPick)
	{
		m_initialOffset = m_originalTransform.GetWorldPosition() - point;
		m_firstPick = false;
	}

	auto translationVector = point - planePoint + m_initialOffset;

	if (IsSnappedBehaviourEnabled())
	{
		translationVector = SnapValue(translationVector, WpEditor::Settings::EditorSettings::TranslationSnapUnit);
	}

	WpMaths::FVector3 projectedPoint = planePoint + direction * WpMaths::FVector3::Dot(translationVector, direction);

	m_target->transform.SetWorldPosition(projectedPoint);
}

void WpEditor::Core::GizmoBehaviour::ApplyRotation(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector2& p_viewSize) const
{
	auto unitsPerPixel = 0.2f;
	auto originRotation = m_originalTransform.GetWorldRotation();

	auto screenDirection = GetScreenDirection(p_viewMatrix, p_projectionMatrix, p_viewSize);
	screenDirection = WpMaths::FVector2(-screenDirection.y, screenDirection.x);

	auto totalDisplacement = m_currentMouse - m_originMouse;
	auto rotationCoefficient = WpMaths::FVector2::Dot(totalDisplacement, screenDirection) * unitsPerPixel;

	if (IsSnappedBehaviourEnabled())
	{
		rotationCoefficient = SnapValue(rotationCoefficient, WpEditor::Settings::EditorSettings::RotationSnapUnit);
	}

	auto rotationToApply = WpMaths::FQuaternion(WpMaths::FVector3(GetFakeDirection() * rotationCoefficient));
	m_target->transform.SetWorldRotation(originRotation * rotationToApply);
}

void WpEditor::Core::GizmoBehaviour::ApplyScale(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector3& p_cameraPosition, const WpMaths::FVector2& p_viewSize)
{
	if (!m_target)
		return;

	const auto ray = GetMouseRay(m_currentMouse, p_viewMatrix, p_projectionMatrix, p_viewSize);

	const WpMaths::FVector3 gizmoAxisDirection = GetRealDirection(true);

	WpMaths::FVector3 vectorToCamera = m_target->transform.GetWorldPosition() - p_cameraPosition;
	if (WpMaths::FVector3::Dot(vectorToCamera, vectorToCamera) < 0.0001f)
	{
		vectorToCamera = m_originalTransform.GetWorldUp(); 
		if (std::abs(WpMaths::FVector3::Dot(gizmoAxisDirection, vectorToCamera)) > 0.99f)
		{
			vectorToCamera = m_originalTransform.GetWorldRight();
		}
	}

	const WpMaths::FVector3 planeTangent = WpMaths::FVector3::Cross(gizmoAxisDirection, vectorToCamera);
	
	WpMaths::FVector3 tempPlaneNormal = WpMaths::FVector3::Cross(gizmoAxisDirection, planeTangent);
	if (WpMaths::FVector3::Dot(tempPlaneNormal, tempPlaneNormal) < 0.0001f)
	{
		WpMaths::FVector3 nonCollinearVector = WpMaths::FVector3::Up;
		if (std::abs(WpMaths::FVector3::Dot(gizmoAxisDirection, nonCollinearVector)) > 0.99f)
		{
			nonCollinearVector = WpMaths::FVector3::Right;
		}
		tempPlaneNormal = WpMaths::FVector3::Cross(gizmoAxisDirection, nonCollinearVector);
	}
	const WpMaths::FVector3 planeNormal = WpMaths::FVector3::Normalize(tempPlaneNormal);


	const WpMaths::FVector3 planePoint = m_originalTransform.GetWorldPosition();

	const float denom = WpMaths::FVector3::Dot(ray, planeNormal);

	if (std::abs(denom) <= 0.001f)
		return;

	const float t = WpMaths::FVector3::Dot(planePoint - p_cameraPosition, planeNormal) / denom;

	if (t <= 0.001f)
		return;

	const WpMaths::FVector3 pointOnPlane = p_cameraPosition + ray * t * 2.0f;
	
	WpMaths::FVector3 displacementOnPlane;
	if (m_firstPick)
	{
		m_initialOffset = m_originalTransform.GetWorldPosition() - pointOnPlane;
		m_firstPick = false;
		displacementOnPlane = WpMaths::FVector3::Zero;
	}
	else
	{
		displacementOnPlane = pointOnPlane - m_originalTransform.GetWorldPosition() + m_initialOffset;
	}

	float scaleDeltaCoefficient = WpMaths::FVector3::Dot(displacementOnPlane, gizmoAxisDirection);

	if (IsSnappedBehaviourEnabled())
	{
		scaleDeltaCoefficient = SnapValue(scaleDeltaCoefficient, WpEditor::Settings::EditorSettings::ScalingSnapUnit);
	}

	const auto originScale = m_originalTransform.GetWorldScale();

	auto newScale = originScale + GetFakeDirection() * scaleDeltaCoefficient;

	/* Prevent scale from being negative*/
	newScale.x = std::max(newScale.x, 0.0001f);
	newScale.y = std::max(newScale.y, 0.0001f);
	newScale.z = std::max(newScale.z, 0.0001f);

	m_target->transform.SetWorldScale(newScale);
}

void WpEditor::Core::GizmoBehaviour::ApplyOperation(const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector3& p_cameraPosition, const WpMaths::FVector2& p_viewSize)
{
	switch (m_currentOperation)
	{
	case EGizmoOperation::TRANSLATE:
		ApplyTranslation(p_viewMatrix, p_projectionMatrix, p_cameraPosition, p_viewSize);
		break;

	case EGizmoOperation::ROTATE:
		ApplyRotation(p_viewMatrix, p_projectionMatrix, p_viewSize);
		break;

	case EGizmoOperation::SCALE:
		ApplyScale(p_viewMatrix, p_projectionMatrix, p_cameraPosition, p_viewSize);
		break;
	}
}

void WpEditor::Core::GizmoBehaviour::SetCurrentMouse(const WpMaths::FVector2& p_mousePosition)
{
	if (m_firstMouse)
	{
		m_currentMouse = m_originMouse = p_mousePosition;
		m_firstMouse = false;
	}
	else
	{
		m_currentMouse = p_mousePosition;
	}
}

bool WpEditor::Core::GizmoBehaviour::IsPicking() const
{
	return m_target;
}

WpEditor::Core::GizmoBehaviour::EDirection WpEditor::Core::GizmoBehaviour::GetDirection() const
{
	return m_direction;
}

WpMaths::FVector3 WpEditor::Core::GizmoBehaviour::GetMouseRay(const WpMaths::FVector2& p_mousePos, const WpMaths::FMatrix4& p_viewMatrix, const WpMaths::FMatrix4& p_projectionMatrix, const WpMaths::FVector2& p_viewSize)
{
	float x = 2.0f * (p_mousePos.x / p_viewSize.x) - 1.0f;
	float y = 1.0f - 2.0f * (p_mousePos.y / p_viewSize.y);

	WpMaths::FMatrix4 inverseView = WpMaths::FMatrix4::Inverse(p_viewMatrix);
	WpMaths::FMatrix4 inverseProjection = WpMaths::FMatrix4::Inverse(p_projectionMatrix);

	WpMaths::FMatrix4 inverseViewProjection = inverseView * inverseProjection;

	WpMaths::FVector4 nearestPoint  = inverseViewProjection * WpMaths::FVector4(x, y, -1.0f, 1.0f);
	WpMaths::FVector4 farthestPoint = inverseViewProjection * WpMaths::FVector4(x, y, 1.0f, 1.0f);

	return WpMaths::FVector3(farthestPoint.x, farthestPoint.y, farthestPoint.z) * nearestPoint.w - WpMaths::FVector3(nearestPoint.x, nearestPoint.y, nearestPoint.z) * farthestPoint.w; ;
}
