#pragma once
#include <DirectXMath.h>

namespace Dive
{
	class Camera2D
	{
	public:
		Camera2D() = default;
		~Camera2D() = default;

		DirectX::XMFLOAT2 GetPosition() const { return m_position; }
		void SetPosition(float x, float y) { m_position = { x, y }; }

		float GetZoom() const { return m_zoom; }
		void SetZoom(float zoom);

		DirectX::XMFLOAT2 GetViewportSize() const { return m_viewportSize; }
		void SetViewportSize(float width, float height) { m_viewportSize = { width, height }; }
		
		DirectX::XMFLOAT4X4 GetViewMatrix() const;
		DirectX::XMFLOAT4X4 GetProjectionMatrix() const;
		DirectX::XMFLOAT4X4 GetViewProjectionMatrix() const;

		DirectX::XMFLOAT2 ScreenToWorld(DirectX::XMFLOAT2 screenPos) const;
		DirectX::XMFLOAT2 WorldToScreen(DirectX::XMFLOAT2 worldPos) const;
		

	private:
	private:
		DirectX::XMFLOAT2 m_position{0.0f, 0.0f};
		float m_zoom = 1.0f;
		DirectX::XMFLOAT2 m_viewportSize{ 1280.0f, 720.0f };
	};
}