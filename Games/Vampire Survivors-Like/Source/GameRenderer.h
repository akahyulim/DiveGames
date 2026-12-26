#pragma once
#include <array>
#include <filesystem>
#include <initializer_list>
#include <DirectXMath.h>
#include "Graphics/TextureManager.h"
#include "Graphics/SpriteAnimation.h"
#include "RenderView.h"

namespace Dive
{
	class Renderer2D;
}

namespace Vsl
{
	class GameRenderer
	{
	public:
		GameRenderer() = default;
		~GameRenderer() = default;

		bool Initialize(Dive::Renderer2D* renderer);

		void Update(float dt);
		void Render(const RenderView& view);

	private:
		void renderGrid(DirectX::XMFLOAT2 camPos, DirectX::XMFLOAT2 viewSize, float cellSize);

	private:
		Dive::Renderer2D* m_renderer = nullptr;

		// sprites
	};
}