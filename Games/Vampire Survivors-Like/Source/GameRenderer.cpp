#include "GameRenderer.h"
#include "Rendering/Renderer2D.h"

using namespace DirectX;

namespace Vsl
{
	bool GameRenderer::Initialize(Dive::Renderer2D* renderer)
	{
		if (renderer == nullptr)
			return false;

		m_renderer = renderer;

		// load resources

		return true;
	}

	void GameRenderer::Update(float dt)
	{

	}

	void GameRenderer::Render(const RenderView& view)
	{
		constexpr XMFLOAT2 kViewportSize{ 1280.0f, 720.0f };
		constexpr float kGridCellSize = 64.0f;

		// 1. 월드 고정 무한 그리드 (카메라 뷰포트 기준 정렬)
		renderGrid(view.camPos, kViewportSize, kGridCellSize);

		// 2. 플레이어 (파랑 쿼드)
		const XMFLOAT2 playerViewPos{
			view.playerPos.x - view.camPos.x,
			view.playerPos.y - view.camPos.y
		};
		const float playerSize = view.playerRadius * 2.0f;
		m_renderer->DrawQuad(playerViewPos, { playerSize, playerSize }, Dive::Color::Blue);

		// 3. 적 풀 순회 (빨강 쿼드, 피격 플래시 중이면 흰색/밝은 색)
		if (view.enemies != nullptr && view.enemyCount > 0)
		{
			for (std::size_t i = 0; i < view.enemyCount; ++i)
			{
				const EnemyRenderItem& enemy = view.enemies[i];

				// 화면 밖 컬링(선택): 뷰포트 여유 범위 밖이면 드로우 스킵
				const float viewX = enemy.pos.x - view.camPos.x;
				const float viewY = enemy.pos.y - view.camPos.y;
				const float pad = enemy.radius * 2.0f + 64.0f;
				if (viewX < -kViewportSize.x * 0.5f - pad || viewX > kViewportSize.x * 0.5f + pad ||
					viewY < -kViewportSize.y * 0.5f - pad || viewY > kViewportSize.y * 0.5f + pad)
				{
					continue;
				}

				const float size = enemy.radius * 2.0f;
				const Dive::Color color = enemy.flash ? Dive::Color::White : Dive::Color::Red;
				m_renderer->DrawQuad({ viewX, viewY }, { size, size }, color);
			}
		}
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