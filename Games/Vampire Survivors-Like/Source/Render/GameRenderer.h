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
	enum class ePlayerAnimDir : size_t
	{
		Down = 0,
		Up,
		Left,
		Right,
		Count
	};

	class GameRenderer
	{
	public:
		GameRenderer() = default;
		~GameRenderer() = default;

		bool Initialize(Dive::Renderer2D* renderer);

		void Update(float dt);
		void Render(const RenderView& view);

		void LoadDefaultResources();
		void LoadPlayerAnim(ePlayerAnimDir dir, std::initializer_list<std::filesystem::path> framePaths, float frameDuration = 0.08f, bool loop = false);

		void SetPlayerDir(ePlayerAnimDir dir);
		void BeginPlayerMove(ePlayerAnimDir dir);
		void StopPlayerMove();

		void OnResize(float width, float height);

	private:
		void renderGrid(DirectX::XMFLOAT2 camPos, DirectX::XMFLOAT2 viewSize, float cellSize);
		void drawHpBarQuad(DirectX::XMFLOAT2 topLeft, DirectX::XMFLOAT2 fullSize, float ratio);

	private:
		Dive::Renderer2D* m_renderer = nullptr;

		DirectX::XMFLOAT2 m_viewport{ 1280, 720 };

		std::array<Dive::SpriteAnimation, static_cast<size_t>(ePlayerAnimDir::Count)> m_playerAnims{};
		ePlayerAnimDir m_currentDir = ePlayerAnimDir::Down;
	};
}