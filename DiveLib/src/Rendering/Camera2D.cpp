#include "Rendering/Camera2D.h"
#include <algorithm>

using namespace DirectX;

namespace Dive
{
	void Camera2D::SetZoom(float zoom)
	{
		m_zoom = std::max(0.01f, zoom);
	}

	DirectX::XMFLOAT4X4 Camera2D::GetViewMatrix() const
	{
		const XMMATRIX translate = XMMatrixTranslation(-m_position.x, -m_position.y, 0.0f);
		const XMMATRIX scale = XMMatrixScaling(m_zoom, m_zoom, 1.0f);
		const XMMATRIX view = translate * scale;

		XMFLOAT4X4 result{};
		XMStoreFloat4x4(&result, view);
		return result;
	}

	DirectX::XMFLOAT4X4 Camera2D::GetProjectionMatrix() const
	{
		const float halfW = m_viewportSize.x * 0.5f;
		const float halfH = m_viewportSize.y * 0.5f;

		const XMMATRIX proj = XMMatrixOrthographicOffCenterLH(
			-halfW,
			halfW,
			-halfH,
			halfH,
			-100.0f,
			100.0f
		);

		XMFLOAT4X4 result{};
		XMStoreFloat4x4(&result, proj);
		return result;
	}

	XMFLOAT4X4 Camera2D::GetViewProjectionMatrix() const
	{
		const XMFLOAT4X4 viewMat = GetViewMatrix();
		const XMFLOAT4X4 projMat = GetProjectionMatrix();

		const XMMATRIX view = XMLoadFloat4x4(&viewMat);
		const XMMATRIX proj = XMLoadFloat4x4(&projMat);

		XMFLOAT4X4 result{};
		XMStoreFloat4x4(&result, XMMatrixMultiply(view, proj));
		return result;
	}
	
	DirectX::XMFLOAT2 Camera2D::ScreenToWorld(DirectX::XMFLOAT2 screenPos) const
	{
		const float safeZoom = std::max(0.01f, m_zoom);
		const float halfW = m_viewportSize.x * 0.5f;
		const float halfH = m_viewportSize.y * 0.5f;

		return {
			(screenPos.x - halfW) / safeZoom + m_position.x,
			(screenPos.y - halfH) / safeZoom + m_position.y
		};
	}
	
	DirectX::XMFLOAT2 Camera2D::WorldToScreen(DirectX::XMFLOAT2 worldPos) const
	{
		const float halfW = m_viewportSize.x * 0.5f;
		const float halfH = m_viewportSize.y * 0.5f;

		return {
			(worldPos.x - m_position.x) * m_zoom + halfW,
			(worldPos.y - m_position.y) * m_zoom + halfH
		};
	}
}