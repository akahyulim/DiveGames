#include "GameRenderer.h"
#include "Input/Input.h"
#include "Rendering/Renderer2D.h"
#include "Utilities/Math.h"
#include <vector>

namespace Sokoban
{
	bool GameRenderer::Initialize(Dive::Renderer2D* renderer2D)
	{
		if (renderer2D == nullptr)
			return false;

		m_renderer2D = renderer2D;
		m_currentDir = ePlayerAnimDir::Down;

		LoadDefaultResources();
		return true;
	}

	void GameRenderer::Update(float dt)
	{
		auto& anim = m_playerAnims[static_cast<size_t>(m_currentDir)];
		anim.Update(dt);
	}

	void GameRenderer::Render(const Stage& stage)
	{
		if (stage.size.x <= 0 || stage.size.y <= 0 || stage.gridTiles.empty())
			return;

		constexpr float tileSize = 64.0f;

		const float halfWidth = static_cast<float>(stage.size.x) * 0.5f;
		const float halfHeight = static_cast<float>(stage.size.y) * 0.5f;

		// 스테이지 전체가 (0, 0) 중심에 오도록 2D(XY) 평면 좌표 계산
		auto GetTileWorldPos = [halfWidth, halfHeight, tileSize](int x, int invertedY, float zOffset)
			{
				const float worldX = (static_cast<float>(x) - halfWidth + 0.5f) * tileSize;
				const float worldY = (static_cast<float>(invertedY) - halfHeight + 0.5f) * tileSize;
				return DirectX::XMFLOAT3{ worldX, worldY, zOffset };
			};

		// 보간된 실수 격자(gridX, invertedGridY) 기준 월드 좌표 계산
		auto GetInterpolatedWorldPos = [halfWidth, halfHeight, tileSize](float gridX, float invertedGridY, float zOffset)
			{
				const float worldX = (gridX - halfWidth + 0.5f) * tileSize;
				const float worldY = (invertedGridY - halfHeight + 0.5f) * tileSize;
				return DirectX::XMFLOAT3{ worldX, worldY, zOffset };
			};

		// 1. 벽, 통로 그리기
		for (int y = 0; y < stage.size.y; ++y)
		{
			for (int x = 0; x < stage.size.x; ++x)
			{
				const size_t idx = static_cast<size_t>(y * stage.size.x + x);
				const uint8_t type = stage.gridTiles[idx];
				const Dive::TextureHandle sprite = GetTexture(TileTypeToSpriteType(type));
				if (sprite == Dive::INVALID_TEXTURE_HANDLE)
					continue;

				const int invertedY = stage.size.y - 1 - y;
				const DirectX::XMFLOAT3 pos = GetTileWorldPos(x, invertedY, 0.0f);

				m_renderer2D->DrawQuad(pos, { tileSize, tileSize }, sprite);
			}
		}

		// 2. 목표지점 그리기
		const Dive::TextureHandle goalSprite = m_sprites[static_cast<size_t>(eSpriteType::Goal)];
		if (goalSprite != Dive::INVALID_TEXTURE_HANDLE)
		{
			for (const auto& goalPos : stage.goalPosList)
			{
				const int goalInvY = stage.size.y - 1 - goalPos.y;
				const DirectX::XMFLOAT3 pos = GetTileWorldPos(goalPos.x, goalInvY, -0.1f);
				m_renderer2D->DrawQuad(pos, { tileSize, tileSize }, goalSprite);
			}
		}

		// 3. 플레이어 그리기
		const Dive::TextureHandle playerSprite = m_playerAnims[static_cast<size_t>(m_currentDir)].GetCurrentFrame();
		if (playerSprite != Dive::INVALID_TEXTURE_HANDLE)
		{
			const auto& renderGridPos = stage.playerPos;
			const float playerInvY = static_cast<float>(stage.size.y - 1) - stage.playerPos.y;
			const DirectX::XMFLOAT3 playerPos = GetTileWorldPos(stage.playerPos.x, (int)playerInvY, -0.1f);

			m_renderer2D->DrawQuad(playerPos, { tileSize, tileSize }, playerSprite);
		}

		// 4. 상자 그리기
		const Dive::TextureHandle crateSprite = m_sprites[static_cast<size_t>(eSpriteType::Crate)];
		if (crateSprite != Dive::INVALID_TEXTURE_HANDLE)
		{
			for (const auto& cratePos : stage.cratePosList)
			{
				const int crateInvY = stage.size.y - 1 - cratePos.y;
				const DirectX::XMFLOAT3 pos = GetTileWorldPos(cratePos.x, crateInvY, -0.1f);
				m_renderer2D->DrawQuad(pos, { tileSize, tileSize }, crateSprite);
			}
		}

		// 5. 목표지점 활성화 그리기
		const Dive::TextureHandle activatedGoalSprite = m_sprites[static_cast<size_t>(eSpriteType::ActivatedGoal)];
		if (activatedGoalSprite != Dive::INVALID_TEXTURE_HANDLE)
		{
			for (const auto& goalPos : stage.goalPosList)
			{
				for (const auto& cratePos : stage.cratePosList)
				{
					if (Dive::Math::XMINT2Equal(goalPos, cratePos))
					{
						const int goalInvY = stage.size.y - 1 - goalPos.y;
						const DirectX::XMFLOAT3 pos = GetTileWorldPos(goalPos.x, goalInvY, -0.1f);
						m_renderer2D->DrawQuad(pos, { tileSize, tileSize }, activatedGoalSprite);
						break;
					}
				}
			}
		}
	}

	void GameRenderer::LoadDefaultResources()
	{
		const std::filesystem::path dir = "Assets/Textures/kenney_sokoban-pack/";

		m_sprites[static_cast<size_t>(eSpriteType::Wall)] = Dive::TextureManager::Get().LoadTexture(dir / "Blocks/block_01.png");
		m_sprites[static_cast<size_t>(eSpriteType::Path)] = Dive::TextureManager::Get().LoadTexture(dir / "Ground/ground_06.png");
		m_sprites[static_cast<size_t>(eSpriteType::Goal)] = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_27.png");
		m_sprites[static_cast<size_t>(eSpriteType::ActivatedGoal)] = Dive::TextureManager::Get().LoadTexture(dir / "Environment/environment_06.png");
		m_sprites[static_cast<size_t>(eSpriteType::Crate)] = Dive::TextureManager::Get().LoadTexture(dir / "Crates/crate_02.png");
		m_sprites[static_cast<size_t>(eSpriteType::None)] = Dive::INVALID_TEXTURE_HANDLE;

		auto loadDirAnim = [&](ePlayerAnimDir dirEnum, const wchar_t* a, const wchar_t* b, const wchar_t* c)
			{
				auto& texMgr = Dive::TextureManager::Get();
				std::vector<Dive::TextureHandle> frames{
					texMgr.LoadTexture(dir / a),
					texMgr.LoadTexture(dir / b),
					texMgr.LoadTexture(dir / c)
				};
				m_playerAnims[static_cast<size_t>(dirEnum)].SetFrames(std::move(frames), 0.08f, false);
			};

		loadDirAnim(ePlayerAnimDir::Down, L"Player/player_05.png", L"Player/player_06.png", L"Player/player_07.png");
		loadDirAnim(ePlayerAnimDir::Up, L"Player/player_08.png", L"Player/player_09.png", L"Player/player_10.png");
		loadDirAnim(ePlayerAnimDir::Right, L"Player/player_17.png", L"Player/player_18.png", L"Player/player_19.png");
		loadDirAnim(ePlayerAnimDir::Left, L"Player/player_20.png", L"Player/player_21.png", L"Player/player_22.png");
	}

	void GameRenderer::LoadStageSprite(eSpriteType type, const std::filesystem::path& filepath)
	{
		m_sprites[static_cast<size_t>(type)] = Dive::TextureManager::Get().LoadTexture(filepath);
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
		m_playerAnims[static_cast<size_t>(m_currentDir)].Reset();
		m_playerAnims[static_cast<size_t>(m_currentDir)].Play();
	}

	Dive::TextureHandle GameRenderer::GetTexture(eSpriteType id) const
	{
		return m_sprites[static_cast<size_t>(id)];
	}
	
	eSpriteType GameRenderer::TileTypeToSpriteType(uint8_t tileType) const
	{
		switch (tileType)
		{
		case TileType::Wall:	return eSpriteType::Wall;
		case TileType::Floor:	return eSpriteType::Path;
		case TileType::Empty:
		default:				return eSpriteType::None;
		}
	}
}