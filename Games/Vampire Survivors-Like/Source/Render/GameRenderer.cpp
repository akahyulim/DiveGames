#include "GameRenderer.h"
#include "Rendering/Renderer2D.h"
#include "../Game/EnemyDefs.h"

using namespace DirectX;

namespace Vsl
{
	namespace
	{
		constexpr float kGridCellSize = 64.0f;

		DirectX::XMFLOAT4 GetMeleeTintByLevel(int level, float lifeRatio)
		{
			// 레벨별 기본 톤(필요 시 프로젝트 Color/XMFLOAT4 규칙에 맞게 교체)
			DirectX::XMFLOAT4 base{ 0.85f, 0.95f, 1.0f, 1.0f };
			switch (level)
			{
			case 1:  base = { 0.80f, 0.90f, 1.00f, 1.0f }; break; // 연청/화이트
			case 2:  base = { 0.55f, 0.95f, 1.00f, 1.0f }; break; // 시안
			case 3:  base = { 0.50f, 1.00f, 0.75f, 1.0f }; break; // 민트/에메랄드
			case 4:  base = { 1.00f, 0.80f, 0.35f, 1.0f }; break; // 골드/오렌지
			default: base = { 1.00f, 0.42f, 0.55f, 1.0f }; break; // Lv.5 크림슨/마젠타
			}

			const float alpha = std::clamp(lifeRatio, 0.0f, 1.0f);
			return { base.x, base.y, base.z, base.w * alpha };
		}
	}

	bool GameRenderer::Initialize(Dive::Renderer2D* renderer)
	{
		if (renderer == nullptr)
			return false;

		m_renderer = renderer;
		m_currentDir = ePlayerAnimDir::Down;

		LoadDefaultResources();

		return true;
	}

	void GameRenderer::Update(float dt)
	{
		auto& anim = m_playerAnims[static_cast<size_t>(m_currentDir)];
		anim.Update(dt);
	}

	void GameRenderer::Render(const RenderView& view)
	{
		renderGrid(view.camPos, m_viewport, kGridCellSize);

		// 플레이어
		const Dive::TextureHandle playerSprite = m_playerAnims[static_cast<size_t>(m_currentDir)].GetCurrentFrame();
		if (playerSprite != Dive::INVALID_TEXTURE_HANDLE)
		{
			const XMFLOAT2 playerViewPos{
				view.playerPos.x - view.camPos.x,
				view.playerPos.y - view.camPos.y
			};
			const float playerSize = kGridCellSize;// view.playerRadius * 2.0f;

			Dive::Color tint = Dive::Color::White;
			if (view.playerFlash)
			{
				tint = Dive::Color::Red;
			}
			else if (view.playerInvuln)
			{
				const bool pulse = (static_cast<int>(view.elapsedTime * 12.0f) % 2 == 0);
				tint = pulse ? Dive::Color::White : Dive::Color::DarkGray; // 프로젝트 Color에 맞게 조정
			}

			m_renderer->DrawQuad(playerViewPos, { playerSize, playerSize }, playerSprite, { 1.0f, 1.0f }, tint);
		}

		// 적 풀 순회 - 빨강 쿼드
		if (view.enemies != nullptr && view.enemyCount > 0)
		{
			for (std::size_t i = 0; i < view.enemyCount; ++i)
			{
				const EnemyRenderItem& enemy = view.enemies[i];

				const auto& def = GetEnemyData(enemy.type);

				// 화면 밖 컬링
				const float viewX = enemy.pos.x - view.camPos.x;
				const float viewY = enemy.pos.y - view.camPos.y;
				const float pad = def.radius * 2.0f + 64.0f;
				if (viewX < -m_viewport.x * 0.5f - pad || viewX > m_viewport.x * 0.5f + pad ||
					viewY < -m_viewport.y * 0.5f - pad || viewY > m_viewport.y * 0.5f + pad)
				{
					continue;
				}

				const float size = def.radius * 2.0f;
				const Dive::Color color = enemy.flash ? Dive::Color::White : def.color;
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
		
		// 근접 공격
		if (view.meleeSwings != nullptr && view.meleeSwingCount > 0)
		{
			for (std::size_t i = 0; i < view.meleeSwingCount; ++i)
			{
				const Vsl::MeleeSwingRenderItem& swing = view.meleeSwings[i];

				const DirectX::XMFLOAT2 screenPos{
					swing.pos.x - view.camPos.x,
					swing.pos.y - view.camPos.y
				};

				// 남은 수명에 맞춰 살짝 얇아지며 사라지는 잔상 연출
				const float shrink = 0.65f + 0.35f * std::clamp(swing.lifeRatio, 0.0f, 1.0f);
				DirectX::XMFLOAT2 size{
					swing.halfExtents.x * 2.0f,
					swing.halfExtents.y * 2.0f
				};

				if (swing.dir == Vsl::eMeleeDir::Left || swing.dir == Vsl::eMeleeDir::Right)
					size.y *= shrink;
				else
					size.x *= shrink;

				const DirectX::XMFLOAT4 tint = GetMeleeTintByLevel(swing.level, swing.lifeRatio);

				// 프로젝트 Renderer2D API에 맞춰 교체:
				// 예) DrawQuadEx / DrawTintedQuad(screenPos, size, tint)
				m_renderer->DrawQuad(screenPos, size, tint);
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

		{
			constexpr float kMarginBottom = 20.0f;
			constexpr float kWidthRatio = 0.65f; // 화면 가로폭의 65%
			constexpr float kMinWidth = 240.0f;
			constexpr float kMaxWidth = 900.0f;

			const float barWidth = std::clamp(m_viewport.x * kWidthRatio, kMinWidth, kMaxWidth);
			const DirectX::XMFLOAT2 barSize{ barWidth, 18.0f };

			// Y-up 좌표계 기준 하단 중앙 바의 top-left
			const DirectX::XMFLOAT2 barTopLeft{
				-barSize.x * 0.5f,
				-m_viewport.y * 0.5f + kMarginBottom + barSize.y
			};

			drawHpBarQuad(barTopLeft, barSize, view.playerHpRatio);
		}
	}

	void GameRenderer::LoadDefaultResources()
	{
		const std::filesystem::path dir = "Assets/Textures/";

		auto loadDirAnim = [&](ePlayerAnimDir dirEnum, const wchar_t* a, const wchar_t* b, const wchar_t* c)
			{
				auto& texMgr = Dive::TextureManager::Get();
				std::vector<Dive::TextureHandle> frames{
					texMgr.LoadTexture(dir / a),
					texMgr.LoadTexture(dir / b),
					texMgr.LoadTexture(dir / c)
				};
				m_playerAnims[static_cast<size_t>(dirEnum)].SetFrames(std::move(frames), 0.08f);
			};

		loadDirAnim(ePlayerAnimDir::Down, L"Player/player_05.png", L"Player/player_06.png", L"Player/player_07.png");
		loadDirAnim(ePlayerAnimDir::Up, L"Player/player_08.png", L"Player/player_09.png", L"Player/player_10.png");
		loadDirAnim(ePlayerAnimDir::Right, L"Player/player_17.png", L"Player/player_18.png", L"Player/player_19.png");
		loadDirAnim(ePlayerAnimDir::Left, L"Player/player_20.png", L"Player/player_21.png", L"Player/player_22.png");
	}

	void GameRenderer::LoadPlayerAnim(ePlayerAnimDir dir, std::initializer_list<std::filesystem::path> framePaths, float frameDuration, bool loop)
	{
		auto& texMgr = Dive::TextureManager::Get();
		std::vector<Dive::TextureHandle> frames;
		frames.reserve(framePaths.size());

		for (const auto& path : framePaths)
			frames.push_back(texMgr.LoadTexture(path));

		m_playerAnims[static_cast<size_t>(dir)].SetFrames(std::move(frames), frameDuration, loop);
	}

	void GameRenderer::SetPlayerDir(ePlayerAnimDir dir)
	{
		if (m_currentDir == dir)
			return;

		m_playerAnims[static_cast<size_t>(m_currentDir)].Stop();
		m_currentDir = dir;
		m_playerAnims[static_cast<size_t>(m_currentDir)].Reset();
	}

	void GameRenderer::BeginPlayerMove(ePlayerAnimDir dir)
	{
		SetPlayerDir(dir);
		m_playerAnims[static_cast<size_t>(m_currentDir)].Play();
	}

	void GameRenderer::StopPlayerMove()
	{
		auto& anim = m_playerAnims[static_cast<size_t>(m_currentDir)];
		anim.Stop();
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

	void GameRenderer::drawHpBarQuad(DirectX::XMFLOAT2 topLeft, DirectX::XMFLOAT2 fullSize, float ratio)
	{
		// 1. 배경 쿼드 (중심 좌표 변환)
		const DirectX::XMFLOAT2 bgCenter{
			topLeft.x + fullSize.x * 0.5f,
			topLeft.y + fullSize.y * 0.5f
		};
		m_renderer->DrawQuad(bgCenter, fullSize, Dive::Color::DarkGray);

		// 2. HP 채움 쿼드 (좌측 기준 유지)
		if (ratio > 0.0f)
		{
			const float fillWidth = fullSize.x * ratio;
			const DirectX::XMFLOAT2 fillCenter{
				topLeft.x + fillWidth * 0.5f,
				topLeft.y + fullSize.y * 0.5f
			};
			const Dive::Color hpColor =
				(ratio > 0.5f) ? Dive::Color::Green :
				(ratio > 0.25f) ? Dive::Color::Yellow :
				Dive::Color::Red;

			m_renderer->DrawQuad(fillCenter, { fillWidth, fullSize.y }, hpColor);
		}
	}
}