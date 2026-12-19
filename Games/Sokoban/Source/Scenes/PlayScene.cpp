#include "PlayScene.h"
#include "Audio/SoundManager.h"
#include "Input/Input.h"
#include "Rendering/Renderer2D.h"
#include "Utilities/Math.h"
#include "UI/ImGuiManager.h"
#include <imgui.h>

namespace Sokoban
{
	namespace
	{
		// 그리드 좌표 (gx, gy)를 화면/월드 좌상단 좌표로 변환
		DirectX::XMFLOAT2 GridToScreenPos(
			int gx,
			int gy,
			float tileSize,
			const DirectX::XMFLOAT2& origin) noexcept
		{
			return DirectX::XMFLOAT2{
				origin.x + static_cast<float>(gx) * tileSize,
				origin.y + static_cast<float>(gy) * tileSize
			};
		}

		bool IsGoalPosition(const std::vector<DirectX::XMINT2>& goals, int x, int y) noexcept
		{
			for (const auto& goal : goals)
			{
				if (Dive::Math::XMINT2Equal(goal, { x, y }))
				{
					return true;
				}
			}
			return false;
		}
	}

	bool PlayScene::Initialize()
	{
		// 리소스 로드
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

			m_lifeImage = Dive::TextureManager::Get().LoadTexture(dir / "playerFace_dark.png");

			auto bgm = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/bgm.wav");
			//m_gameContext.audio->PlayBgm(bgm);
			//m_slideSound = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/slide.wav");
		}

		// 스테이지 등록
		{
			//m_player.SetAudio(m_gameContext.audio);

			m_gamePlay.AddStage(LevelOne());
			m_gamePlay.AddStage(LevelTwo());
			m_gamePlay.AddStage(LevelThree());
			m_gamePlay.AddStage(LevelFour());
			m_gamePlay.AddStage(LevelFive());
			m_gamePlay.AddStage(LevelSix());
			m_gamePlay.AddStage(LevelSeven());
			m_gamePlay.AddStage(LevelEight());
			m_gamePlay.AddStage(LevelNine());
			m_gamePlay.AddStage(LevelTen());
			m_gamePlay.AddStage(LevelEleven());
			m_gamePlay.AddStage(LevelTwelve());
			m_gamePlay.AddStage(LevelThirteen());
	
			m_gamePlay.StartStage(0);
		}

		return true;
	}

	void PlayScene::Cleanup()
	{

	}

	void PlayScene::Update(float dt)
	{
		if (IsPauseKeyPressed())
		{
			if (m_dialogType == eDialogType::None)
				m_dialogType = eDialogType::Pause;
			else if (m_dialogType == eDialogType::Pause)
				m_dialogType = eDialogType::None;
		}

		if (m_dialogType != eDialogType::None)
			return;

		m_gamePlay.Update(dt);

		auto tryMoveDir = [&](int dx, int dy, ePlayerAnimDir dir)
			{
				if (m_gamePlay.TryMove(dx, dy) != eMoveResult::Blocked)
					beginPlayerMove(dir);
				else
					setPlayerDir(dir);
			};

		if (IsMoveUpPressed())         tryMoveDir(0, -1, ePlayerAnimDir::Up);
		else if (IsMoveDownPressed())  tryMoveDir(0, 1, ePlayerAnimDir::Down);
		else if (IsMoveLeftPressed())  tryMoveDir(-1, 0, ePlayerAnimDir::Left);
		else if (IsMoveRightPressed()) tryMoveDir(1, 0, ePlayerAnimDir::Right);

		if (IsUndoPressed())
			m_gamePlay.TryUndo();

		updatePlayerFrame(dt);

		if (m_gamePlay.IsStageCleared())
		{
			m_dialogType = m_gamePlay.IsFinalStage() ?
				eDialogType::GameComplete : eDialogType::StageClear;
		}
	}

	void PlayScene::Render()
	{
		auto renderer = m_gameContext.renderer;
		if (renderer == nullptr)
			return;

		const Stage& stage = m_gamePlay.GetCurrentStage();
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

				renderer->DrawQuad(pos, { tileSize, tileSize }, sprite);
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
				renderer->DrawQuad(pos, { tileSize, tileSize }, goalSprite);
			}
		}

		// 3. 플레이어 그리기
		const Dive::TextureHandle playerSprite = m_playerAnims[static_cast<size_t>(m_currentDir)].GetCurrentFrame();
		if (playerSprite != Dive::INVALID_TEXTURE_HANDLE)
		{
			const auto& renderGridPos = stage.playerPos;
			const float playerInvY = static_cast<float>(stage.size.y - 1) - stage.playerPos.y;
			const DirectX::XMFLOAT3 playerPos = GetTileWorldPos(stage.playerPos.x, (int)playerInvY, -0.1f);

			renderer->DrawQuad(playerPos, { tileSize, tileSize },playerSprite);
		}

		// 4. 상자 그리기
		const Dive::TextureHandle crateSprite = m_sprites[static_cast<size_t>(eSpriteType::Crate)];
		if (crateSprite != Dive::INVALID_TEXTURE_HANDLE)
		{
			for (const auto& cratePos : stage.cratePosList)
			{
				const int crateInvY = stage.size.y - 1 - cratePos.y;
				const DirectX::XMFLOAT3 pos = GetTileWorldPos(cratePos.x, crateInvY, -0.1f);
				renderer->DrawQuad(pos, { tileSize, tileSize }, crateSprite);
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
						renderer->DrawQuad(pos, { tileSize, tileSize }, activatedGoalSprite);
						break;
					}
				}
			}
		}
	}

	void PlayScene::RenderUI()
	{
		{
			ImGuiIO& io = ImGui::GetIO();
			auto input = m_gameContext.input;

			io.AddKeyEvent(ImGuiKey_UpArrow, input->KeyDown(DIK_W));
			io.AddKeyEvent(ImGuiKey_DownArrow, input->KeyDown(DIK_S));
			io.AddKeyEvent(ImGuiKey_LeftArrow, input->KeyDown(DIK_A));
			io.AddKeyEvent(ImGuiKey_RightArrow, input->KeyDown(DIK_D));
			io.AddKeyEvent(ImGuiKey_Enter, input->KeyDown(DIK_F));
		}

		ImDrawList* bgDrawList = ImGui::GetBackgroundDrawList();
		ImGuiIO& io = ImGui::GetIO();
		auto srv = m_gameContext.renderer->GetShaderResourceView();
		bgDrawList->AddImage(
			srv,
			ImVec2(0.0f, 0.0f),
			ImVec2(io.DisplaySize.x, io.DisplaySize.y)
		);
		
		const auto snapshot = m_gamePlay.GetInfoSnapshot();
		renderHud(snapshot);
		
		switch (m_dialogType)
		{
		case eDialogType::Pause:
			showPauseDialogBox();
			return;

		case eDialogType::StageClear:
			showClearDialogBox(snapshot);
			return;

		case eDialogType::GameComplete:
			showCompleteDialogBox(snapshot);
			return;

		case eDialogType::None:
			break;

		default:
			assert(false && "Invalid dialog type");
			break;
		}
	}

	bool PlayScene::IsPauseKeyPressed() const
	{
		auto input = m_gameContext.input;
		return input->KeyDown(DIK_ESCAPE);
	}

	bool PlayScene::IsMoveUpPressed() const
	{
		auto input = m_gameContext.input;
		return input->KeyDown(DIK_W);
	}

	bool PlayScene::IsMoveDownPressed() const
	{
		auto input = m_gameContext.input;
		return input->KeyDown(DIK_S);
	}

	bool PlayScene::IsMoveLeftPressed() const
	{
		auto input = m_gameContext.input;
		return input->KeyDown(DIK_A);
	}

	bool PlayScene::IsMoveRightPressed() const
	{
		auto input = m_gameContext.input;
		return input->KeyDown(DIK_D);
	}

	bool PlayScene::IsUndoPressed() const
	{
		auto input = m_gameContext.input;
		return input->KeyDown(DIK_U);
	}

	Dive::TextureHandle PlayScene::GetTexture(eSpriteType id) const
	{
		return m_sprites[static_cast<size_t>(id)];
	}

	PlayScene::eSpriteType PlayScene::TileTypeToSpriteType(uint8_t tileType) const
	{
		switch (tileType)
		{
		case TileType::Wall:	return eSpriteType::Wall;
		case TileType::Floor:	return eSpriteType::Path;
		case TileType::Empty:
		default:				return eSpriteType::None;
		}
	}

	void PlayScene::setPlayerDir(ePlayerAnimDir dir)
	{
		if (m_currentDir == dir)
			return;

		m_playerAnims[static_cast<size_t>(m_currentDir)].Stop();
		m_currentDir = dir;
		m_playerAnims[static_cast<size_t>(m_currentDir)].Reset();
	}

	void PlayScene::beginPlayerMove(ePlayerAnimDir dir)
	{
		setPlayerDir(dir);
		m_playerAnims[static_cast<size_t>(m_currentDir)].Reset();
		m_playerAnims[static_cast<size_t>(m_currentDir)].Play();
	}
	
	void PlayScene::updatePlayerFrame(float dt)
	{
		auto& anim = m_playerAnims[static_cast<size_t>(m_currentDir)];
		anim.Update(dt);
	}

	void PlayScene::renderHud(const InfoSnapshot& snapshot)
	{
		ImGuiWindowFlags hudFlags =
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoInputs |
			ImGuiWindowFlags_NoSavedSettings |
			ImGuiWindowFlags_NoFocusOnAppearing |
			ImGuiWindowFlags_NoNav;

		ImGuiIO& io = ImGui::GetIO();

		ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
		ImGui::SetNextWindowSize(io.DisplaySize);
		if (ImGui::Begin("HUD", nullptr, hudFlags))
		{
			const float screenW = io.DisplaySize.x;
			const float marginX = 24.0f;
			const float marginY = 20.0f;

			// 현재 m_gamePlay의 GetXXX 메서드로 값들을 가져오고 있다.
			// 허나 GamePlay::GetInfoSnapshot()을 사용하는 게 맞는 듯하다.
			// 1. 좌측 상단: Stage / Moves
			{
				ImGui::SetCursorPos(ImVec2(marginX, marginY));

				ImFont* stageFont = (m_gameContext.imgui != nullptr)
					? m_gameContext.imgui->GetFont("bold_36")
					: nullptr;

				if (stageFont != nullptr)
					ImGui::PushFont(stageFont);

				uint32_t level =  snapshot.stageLevel;
				if (static_cast<size_t>(level) < m_gamePlay.GetStageCount())
					ImGui::Text("Stage %u | ", level);
				else
					ImGui::Text("Final Stage | ");

				ImGui::SameLine();
				ImGui::Text("Moves %u", snapshot.moveCount);

				if (stageFont != nullptr)
					ImGui::PopFont();
			}

			// 2. 상단 중앙: Time
			{
				char timerText[32] = {};
				snprintf(timerText, sizeof(timerText), "Time: %d", snapshot.elapsedSeconds);

				ImFont* timerFont = (m_gameContext.imgui != nullptr)
					? m_gameContext.imgui->GetFont("bold_36")
					: nullptr;

				if (timerFont != nullptr)
					ImGui::PushFont(timerFont);

				ImVec2 textSize = ImGui::CalcTextSize(timerText);
				const float centerX = (screenW - textSize.x) * 0.5f;

				ImGui::SetCursorPos(ImVec2(centerX, marginY));
				ImGui::TextUnformatted(timerText);

				if (timerFont != nullptr)
					ImGui::PopFont();
			}

			// 3. 우측 상단: Undo 아이콘
			{
				const float iconSize = 64.0f;
				const float spacing = 8.0f;

				if (snapshot.undoCount > 0)
				{
					const float totalWidth = snapshot.undoCount * iconSize + (snapshot.undoCount - 1) * spacing;
					const float startX = screenW - marginX - totalWidth;

					auto undoSrv = Dive::TextureManager::Get().GetTextureView(m_lifeImage);

					for (uint32_t i = 0; i < snapshot.undoCount; ++i)
					{
						const float x = startX + i * (iconSize + spacing);
						ImGui::SetCursorPos(ImVec2(x, marginY));
						ImGui::Image((ImTextureID)undoSrv, ImVec2(iconSize, iconSize));
					}
				}
			}
		}
		ImGui::End();
	}

	void PlayScene::showPauseDialogBox()
	{
		if (m_dialogType != eDialogType::Pause)
			return;

		const ImGuiViewport* viewport = ImGui::GetMainViewport();

		ImVec2 windowSize = { 240.0f, 200.0f };
		ImGui::SetNextWindowSize(windowSize);
		ImGui::SetNextWindowPos(
			{
				viewport->WorkPos.x + (viewport->WorkSize.x - windowSize.x) * 0.5f,
				viewport->WorkPos.y + (viewport->WorkSize.y - windowSize.y) * 0.5f
			},
			ImGuiCond_Always
		);

		ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoScrollbar;

		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(15.0f, 15.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 9.0f));

		ImGui::PushFont(m_gameContext.imgui->GetFont("bold_18"));

		if (ImGui::Begin("PAUSE", nullptr, flags))
		{
			float buttonWidth = 202.5f;
			float buttonHeight = 39.0f;
			float windowWidth = ImGui::GetWindowSize().x;

			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("Cancel", ImVec2(buttonWidth, buttonHeight)))
			{
				m_dialogType = eDialogType::None;;
			}

			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("Retry", ImVec2(buttonWidth, buttonHeight)))
			{
				m_dialogType = eDialogType::None;;
				m_gamePlay.RestartStage();
			}

			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("Exit", ImVec2(buttonWidth, buttonHeight)))
			{
				m_gameContext.changeScene(eSceneType::Title);
				m_dialogType = eDialogType::None;;
			}
		}
		ImGui::End();

		ImGui::PopFont();

		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor();
	}

	void PlayScene::showClearDialogBox(const InfoSnapshot& snapshot)
	{
		if (m_dialogType != eDialogType::StageClear)
			return;

		const ImGuiViewport* viewport = ImGui::GetMainViewport();

		ImVec2 windowSize = { 240.0f, 155.0f };
		ImGui::SetNextWindowSize(windowSize);
		ImGui::SetNextWindowPos(
			{
				viewport->WorkPos.x + (viewport->WorkSize.x - windowSize.x) * 0.5f,
				viewport->WorkPos.y + (viewport->WorkSize.y - windowSize.y) * 0.5f
			},
			ImGuiCond_Always
		);

		ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoScrollbar;

		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(15.0f, 15.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 9.0f));

		ImGui::PushFont(m_gameContext.imgui->GetFont("default_18"));

		if (ImGui::Begin("Stage Clear", nullptr, flags))
		{
			ImGui::Text("Elapsed Time: %ds", snapshot.elapsedSeconds);
			ImGui::Text("Move Count: %d", snapshot.moveCount);

			ImGui::Spacing();

			float buttonWidth = 202.5f;
			float buttonHeight = 39.0f;
			float windowWidth = ImGui::GetWindowSize().x;

			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("Go Next Level!", ImVec2(buttonWidth, buttonHeight)))
			{
				m_dialogType = eDialogType::None;;
				m_gamePlay.GoNextStage();
				setPlayerDir(ePlayerAnimDir::Down);
			}
		}
		ImGui::End();

		ImGui::PopFont();

		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor();
	}

	void PlayScene::showCompleteDialogBox(const InfoSnapshot& snapshot)
	{
		if (m_dialogType != eDialogType::GameComplete)
			return;

		const ImGuiViewport* viewport = ImGui::GetMainViewport();

		ImVec2 windowSize = { 240.0f, 250.0f };
		ImGui::SetNextWindowSize(windowSize);
		ImGui::SetNextWindowPos(
			{
				viewport->WorkPos.x + (viewport->WorkSize.x - windowSize.x) * 0.5f,
				viewport->WorkPos.y + (viewport->WorkSize.y - windowSize.y) * 0.5f
			},
			ImGuiCond_Always
		);

		ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoScrollbar;

		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(15.0f, 15.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 9.0f));

		ImGui::PushFont(m_gameContext.imgui->GetFont("default_18"));

		if (ImGui::Begin("Congratulation", nullptr, flags))
		{
			ImGui::Text("All Stages Cleared");
			ImGui::Spacing();
			ImGui::Text("Total Elapsed Time: %ds", snapshot.totalElapsedSeconds);
			ImGui::Text("Total Moves: %d", snapshot.totalMoveCount);
			ImGui::Text("Saved Undo Count: %d", snapshot.savedUndoCount);
			ImGui::Text("Retry Count: %d", snapshot.retryCount);

			ImGui::Spacing();

			float buttonWidth = 202.5f;
			float buttonHeight = 39.0f;
			float windowWidth = ImGui::GetWindowSize().x;

			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("OK", ImVec2(buttonWidth, buttonHeight)))
			{
				m_dialogType = eDialogType::None;;
				m_gameContext.changeScene(eSceneType::Title);
			}
		}
		ImGui::End();

		ImGui::PopFont();

		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor();
	}
}