/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <cmath>

#include "WpRendering/Entities/Camera.h"
#include "WpMaths/FMatrix4.h"

WpRendering::Entities::Camera::Camera(WpTools::Utils::OptRef<WpMaths::FTransform> p_transform) :
	Entity{ p_transform },
	m_projectionMode(Settings::EProjectionMode::PERSPECTIVE),
	m_fov(60.0f),
	m_size(5.0f),
	m_near(0.1f),
	m_far(1000.f),
	m_clearColor(0.f, 0.f, 0.f),
	m_clearColorBuffer(true),
	m_clearDepthBuffer(true),
	m_clearStencilBuffer(true),
	m_frustumGeometryCulling(true),
	m_frustumLightCulling(true),
	m_frustum{}
{
}

void WpRendering::Entities::Camera::CacheMatrices(uint16_t p_windowWidth, uint16_t p_windowHeight)
{
	CacheProjectionMatrix(p_windowWidth, p_windowHeight);
	CacheViewMatrix();
	CacheFrustum(m_viewMatrix, m_projectionMatrix);
}

void WpRendering::Entities::Camera::CacheProjectionMatrix(uint16_t p_windowWidth, uint16_t p_windowHeight)
{
	m_projectionMatrix = CalculateProjectionMatrix(p_windowWidth, p_windowHeight);

	// Convert the OpenGL-style projection to the Vulkan clip space:
	// - NDC Y axis points down (flip the Y row)
	// - NDC Z range is [0, 1] instead of [-1, 1] (z' = z * 0.5 + w * 0.5)
	auto& projection = m_projectionMatrix;
	for (uint32_t column = 0; column < 4; ++column)
		projection(1, column) *= -1.0f;
	for (uint32_t column = 0; column < 4; ++column)
		projection(2, column) = projection(2, column) * 0.5f + projection(3, column) * 0.5f;
}

void WpRendering::Entities::Camera::CacheViewMatrix()
{
	m_viewMatrix = CalculateViewMatrix();
}

void WpRendering::Entities::Camera::CacheFrustum(const WpMaths::FMatrix4& p_view, const WpMaths::FMatrix4& p_projection)
{
	m_frustum.CalculateFrustum(p_projection * p_view);
}

const WpMaths::FVector3& WpRendering::Entities::Camera::GetPosition() const
{
	return transform->GetWorldPosition();
}

const WpMaths::FQuaternion& WpRendering::Entities::Camera::GetRotation() const
{
	return transform->GetWorldRotation();
}

float WpRendering::Entities::Camera::GetFov() const
{
	return m_fov;
}

float WpRendering::Entities::Camera::GetSize() const
{
    return m_size;
}

float WpRendering::Entities::Camera::GetNear() const
{
	return m_near;
}

float WpRendering::Entities::Camera::GetFar() const
{
	return m_far;
}

const WpMaths::FVector3 & WpRendering::Entities::Camera::GetClearColor() const
{
	return m_clearColor;
}

bool WpRendering::Entities::Camera::GetClearColorBuffer() const
{
	return m_clearColorBuffer;
}

bool WpRendering::Entities::Camera::GetClearDepthBuffer() const
{
	return m_clearDepthBuffer;
}

bool WpRendering::Entities::Camera::GetClearStencilBuffer() const
{
	return m_clearStencilBuffer;
}

const WpMaths::FMatrix4& WpRendering::Entities::Camera::GetProjectionMatrix() const
{
	return m_projectionMatrix;
}

const WpMaths::FMatrix4& WpRendering::Entities::Camera::GetViewMatrix() const
{
	return m_viewMatrix;
}

const WpRendering::Data::Frustum& WpRendering::Entities::Camera::GetFrustum() const
{
	return m_frustum;
}

WpTools::Utils::OptRef<const WpRendering::Data::Frustum> WpRendering::Entities::Camera::GetGeometryFrustum() const
{
	if (m_frustumGeometryCulling)
	{
		return m_frustum;
	}

	return std::nullopt;
}

WpTools::Utils::OptRef<const WpRendering::Data::Frustum> WpRendering::Entities::Camera::GetLightFrustum() const
{
	if (m_frustumLightCulling)
	{
		return m_frustum;
	}

	return std::nullopt;
}

bool WpRendering::Entities::Camera::HasFrustumGeometryCulling() const
{
	return m_frustumGeometryCulling;
}

bool WpRendering::Entities::Camera::HasFrustumLightCulling() const
{
	return m_frustumLightCulling;
}

WpRendering::Settings::EProjectionMode WpRendering::Entities::Camera::GetProjectionMode() const
{
    return m_projectionMode;
}

void WpRendering::Entities::Camera::SetPosition(const WpMaths::FVector3& p_position)
{
	transform->SetWorldPosition(p_position);
}

void WpRendering::Entities::Camera::SetRotation(const WpMaths::FQuaternion& p_rotation)
{
	transform->SetWorldRotation(p_rotation);
}

void WpRendering::Entities::Camera::SetFov(float p_value)
{
	m_fov = p_value;
}

void WpRendering::Entities::Camera::SetSize(float p_value)
{
    m_size = p_value;
}

void WpRendering::Entities::Camera::SetNear(float p_value)
{
	m_near = p_value;
}

void WpRendering::Entities::Camera::SetFar(float p_value)
{
	m_far = p_value;
}

void WpRendering::Entities::Camera::SetClearColor(const WpMaths::FVector3 & p_clearColor)
{
	m_clearColor = p_clearColor;
}

void WpRendering::Entities::Camera::SetClearColorBuffer(bool p_value)
{
	m_clearColorBuffer = p_value;
}

void WpRendering::Entities::Camera::SetClearDepthBuffer(bool p_value)
{
	m_clearDepthBuffer = p_value;
}

void WpRendering::Entities::Camera::SetClearStencilBuffer(bool p_value)
{
	m_clearStencilBuffer = p_value;
}

void WpRendering::Entities::Camera::SetFrustumGeometryCulling(bool p_enable)
{
	m_frustumGeometryCulling = p_enable;
}

void WpRendering::Entities::Camera::SetFrustumLightCulling(bool p_enable)
{
	m_frustumLightCulling = p_enable;
}

void WpRendering::Entities::Camera::SetProjectionMode(WpRendering::Settings::EProjectionMode p_projectionMode)
{
    m_projectionMode = p_projectionMode;
}

WpMaths::FMatrix4 WpRendering::Entities::Camera::CalculateProjectionMatrix(uint16_t p_windowWidth, uint16_t p_windowHeight) const
{
    using namespace WpMaths;
    using namespace WpRendering::Settings;

    const auto ratio = p_windowWidth / static_cast<float>(p_windowHeight);

    switch (m_projectionMode)
    {
    case EProjectionMode::ORTHOGRAPHIC:
        return FMatrix4::CreateOrthographic(m_size, ratio, m_near, m_far);

    case EProjectionMode::PERSPECTIVE: 
        return FMatrix4::CreatePerspective(m_fov, ratio, m_near, m_far);

    default:
        return FMatrix4::Identity;
    }
}

WpMaths::FMatrix4 WpRendering::Entities::Camera::CalculateViewMatrix() const
{
	const WpMaths::FVector3& position = transform->GetWorldPosition();
	const WpMaths::FQuaternion& rotation = transform->GetWorldRotation();
	const WpMaths::FVector3& up = transform->GetWorldUp();
	const WpMaths::FVector3& forward = transform->GetWorldForward();

	return WpMaths::FMatrix4::CreateView(
		position.x, position.y, position.z,
		position.x + forward.x, position.y + forward.y, position.z + forward.z,
		up.x, up.y, up.z
	);
}
