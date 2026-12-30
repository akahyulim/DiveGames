#include "GameRenderer.h"
#include "Rendering/Renderer2D.h"

using namespace DirectX;

namespace Vsl
{
	namespace
	{
		constexpr float kGridCellSize = 64.0f;
	}

	bool GameRenderer::Initialize(Dive::Renderer2D* renderer)
	{
		if (renderer == nullptr)
			return false;

		m_renderer = renderer;

		// load resources

		return true;
	}

	void GameRenderer::Render(const RenderView& view)
	{
		renderGrid(view.camPos, m_viewport, kGridCellSize);

		// 플레이어 - 파랑 쿼드
		const XMFLOAT2 playerViewPos{
			view.playerPos.x - view.camPos.x,
			view.playerPos.y - view.camPos.y
		};
		const float playerSize = view.playerRadius * 2.0f;
		m_renderer->DrawQuad(playerViewPos, { playerSize, playerSize }, Dive::Color::Blue);

		// 적 풀 순회 - 빨강 쿼드
		if (view.enemies != nullptr && view.enemyCount > 0)
		{
			for (std::size_t i = 0; i < view.enemyCount; ++i)
			{
				const EnemyRenderItem& enemy = view.enemies[i];

				// 화면 밖 컬링
				const float viewX = enemy.pos.x - view.camPos.x;
				const float viewY = enemy.pos.y - view.camPos.y;
				const float pad = enemy.radius * 2.0f + 64.0f;
				if (viewX < -m_viewport.x * 0.5f - pad || viewX > m_viewport.x * 0.5f + pad ||
					viewY < -m_viewport.y * 0.5f - pad || viewY > m_viewport.y * 0.5f + pad)
				{
					continue;
				}

				const float size = enemy.radius * 2.0f;
				const Dive::Color color = enemy.flash ? Dive::Color::White : Dive::Color::Red;
				m_renderer->DrawQuad({ viewX, viewY }, { size, size }, color);
			}
		}

		// 투사체 - 노랑 쿼드
		if (view.projectiles != nullptr && view.projectileCount > 0)
		{
			for (std::size_t i = 0; i < view.projectileCount; ++i)
			{
				const ProjectileRenderItem& proj = view.projectiles[i];
				const DirectX::XMFLOAT2 projViewPos{
					proj.pos.x - view.camPos.x,
					proj.pos.y - view.camPos.y
				};
				const float size = proj.radius * 2.0f;
				m_renderer->DrawQuad(projViewPos, { size, size }, Dive::Color::Yellow);
			}
		}

		// 경험치 - 초록 쿼드
		if (view.expGems != nullptr && view.expGemCount > 0)
		{
			for (std::size_t i = 0; i < view.expGemCount; ++i)
			{
				const ExpGemRenderItem& gem = view.expGems[i];
				const DirectX::XMFLOAT2 gemViewPos{
					gem.pos.x - view.camPos.x,
					gem.pos.y - view.camPos.y
				};
				const float size = gem.radius * 2.0f;
				m_renderer->DrawQuad(gemViewPos, { size, size }, Dive::Color::Green);
			}
		}
	}

	void GameRenderer::OnResize(float width, float height)
	{
		if (width > 0 && height > 0)
			m_viewport = { width, height };
	}

	void GameRenderer::renderGrid(XMFLOAT2 camPos, XMFLOAT2 viewSize, float cellSize)
	{
		const float halfW = viewSize.x * 0.5f;
		const float halfH = viewSize.y * 0.5f;

		const float left = camPos.x - halfW;
		const float right = camPos.x + halfW;
		const float top = camPos.y - halfH;
		const float bottom = camPos.y + halfH;

		const int startX = static_cast<int>(std::floor(left / cellSize));
		const int endX = static_cast<int>(std::floor(right / cellSize));
		const int startY = static_cast<int>(std::floor(top / cellSize));
		const int endY = static_cast<int>(std::floor(bottom / cellSize));

		const float lineThickness = 1.0f;
		const Dive::Color gridColor{ 0.18f, 0.20f, 0.24f, 1.0f };
		const float spanW = viewSize.x + cellSize * 2.0f;
		const float spanH = viewSize.y + cellSize * 2.0f;

		for (int gx = startX; gx <= endX; ++gx)
		{
			const float worldX = gx * cellSize;
			const float viewX = worldX - camPos.x;
			m_renderer->DrawQuad({ viewX, 0.0f }, { lineThickness, spanH }, gridColor);
		}

		for (int gy = startY; gy <= endY; ++gy)
		{
			const float worldY = gy * cellSize;
			const float viewY = worldY - camPos.y;
			m_renderer->DrawQuad({ 0.0f, viewY }, { spanW, lineThickness }, gridColor);
		}
	}
}