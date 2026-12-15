#include "PlayScene.h"
#include "../Graphics/Camera.h"
#include "Core/Window.h"
#include "Graphics/ShaderProgram.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/RenderTexture.h"
#include "ImGui/ImGuiManager.h"
#include "Input/Input.h"
#include "Core/LogManager.h"
#include "Rendering/Renderer2D.h"
#include "Audio/Audio.h"
#include "Audio/Sound.h"
#include "Audio/SoundManager.h"
#include <imgui.h>

namespace Sokoban
{
	namespace {
		constexpr uint8_t DEFAULT_UNDO_COUNT = 3;
	}

	// undo count는 매 스테이지마다 초기화
	// stage clear에서 사용한 undo count 출력
	// all clear stage에선 사용한 total undo count 출력
	PlayScene::PlayScene(const GameContext& context)
		: Scene(context)
	{
	}

	PlayScene::~PlayScene()
	{
	}

	bool PlayScene::Initialize()
	{
		// 리소스 로드
		{
			const std::filesystem::path dir = "Assets/Textures/kenney_sokoban-pack/";
			
			m_player.SetFrameHandle(ePlayerDir::Down, 0, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_05.png"));
			m_player.SetFrameHandle(ePlayerDir::Down, 1, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_06.png"));
			m_player.SetFrameHandle(ePlayerDir::Down, 2, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_07.png"));

			m_player.SetFrameHandle(ePlayerDir::Up, 0, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_08.png"));
			m_player.SetFrameHandle(ePlayerDir::Up, 1, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_09.png"));
			m_player.SetFrameHandle(ePlayerDir::Up, 2, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_10.png"));

			m_player.SetFrameHandle(ePlayerDir::Left, 0, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_20.png"));
			m_player.SetFrameHandle(ePlayerDir::Left, 1, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_21.png"));
			m_player.SetFrameHandle(ePlayerDir::Left, 2, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_22.png"));

			m_player.SetFrameHandle(ePlayerDir::Right, 0, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_17.png"));
			m_player.SetFrameHandle(ePlayerDir::Right, 1, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_18.png"));
			m_player.SetFrameHandle(ePlayerDir::Right, 2, Dive::TextureManager::Get().LoadTexture(dir / "Player/player_19.png"));

			m_lifeImage = Dive::TextureManager::Get().LoadTexture(dir / "playerFace_dark.png");

			auto bgm = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/bgm.wav");
			m_gameContext.audio->PlayBgm(bgm);
			m_slideSound = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/slide.wav");
		}

		// 스테이지 등록
		{
			m_player.SetAudio(m_gameContext.audio);

			m_stages.push_back(LevelOne());
			m_stages.push_back(LevelTwo());
			m_stages.push_back(LevelThree());
			m_stages.push_back(LevelFour());
			m_stages.push_back(LevelFive());
			m_stages.push_back(LevelSix());
			m_stages.push_back(LevelSeven());
			m_stages.push_back(LevelEight());
			m_stages.push_back(LevelNine());
			m_stages.push_back(LevelTen());
			m_stages.push_back(LevelEleven());
			m_stages.push_back(LevelTwelve());
			m_stages.push_back(LevelThirteen());

			LoadStage(12);
		}

		m_undoCount = DEFAULT_UNDO_COUNT;

		return true;
	}

	void PlayScene::Cleanup()
	{
		m_stages.clear();
		m_gameContext.audio->StopBgm();
	}

	void PlayScene::Update(float deltaTime)
	{
		if (m_dialogType != eDialogType::None)
			return;

		m_elapsedTime += deltaTime;

		m_player.Update(deltaTime);
		
		// 게임 결과 판정
		if (checkGameClear())
		{
			if (!m_stages.empty() &&
				m_stageLevel >= 0 &&
				static_cast<size_t>(m_stageLevel) + 1 >= m_stages.size())
			{
				m_dialogType = eDialogType::GameComplete;
			}
			else
			{
				m_dialogType = eDialogType::StageClear;
			}
		}

		// 입력처리
		{
			auto input = m_gameContext.input;

			if (input->KeyDown(DIK_ESCAPE))
			{
				if (m_dialogType == eDialogType::None)
				{
					m_dialogType = eDialogType::Pause;
				}
			}

			if (input->KeyDown(DIK_U))
			{
				undo();
				return;
			}

			// 게임 진행 판정
			{
				int dx = 0;
				int dy = 0;

				if (input->KeyDown(DIK_LEFT) || input->KeyDown(DIK_A))
				{
					dx = -1;
				}
				else if (input->KeyDown(DIK_RIGHT) || input->KeyDown(DIK_D))
				{
					dx = 1;
				}
				else if (input->KeyDown(DIK_UP) || input->KeyDown(DIK_W))
				{
					dy = -1;
				}
				else if (input->KeyDown(DIK_DOWN) || input->KeyDown(DIK_S))
				{
					dy = 1;
				}

				if (dx != 0 || dy != 0)
				{
					int nextX = m_currentStage.playerPos.x + dx;
					int nextY = m_currentStage.playerPos.y + dy;

					checkAndMovePlayer(nextX, nextY, dx, dy);
				}
			}
		}
	}

	void PlayScene::Render()
	{
		auto renderer = m_gameContext.renderer;
		if (renderer == nullptr)
			return;

		constexpr float tileSize = 56.0f;//64.0f;

		const float halfWidth = static_cast<float>(m_currentStage.size.x) * 0.5f;
		const float halfHeight = static_cast<float>(m_currentStage.size.y) * 0.5f;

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

		// 벽, 통로 그리기
		for (int y = 0; y < m_currentStage.size.y; ++y)
		{
			for (int x = 0; x < m_currentStage.size.x; ++x)
			{
				const uint8_t type = m_currentStage.gridTiles[y * m_currentStage.size.x + x];
				const Dive::TextureHandle sprite = GetTexture(TileTypeToSpriteType(type));
				if (sprite == Dive::INVALID_TEXTURE_HANDLE)
					continue;

				const int invertedY = m_currentStage.size.y - 1 - y;
				const DirectX::XMFLOAT3 pos = GetTileWorldPos(x, invertedY, 0.0f);

				renderer->DrawQuad(pos, {tileSize, tileSize}, sprite);
			}
		}

		// 목표지점 그리기
		if (m_sprites[static_cast<size_t>(eSpriteType::Goal)] != Dive::INVALID_TEXTURE_HANDLE)
		{
			for (const auto& goalPos : m_currentStage.goalPosList)
			{
				const int crateInvY = m_currentStage.size.y - 1 - goalPos.y;
				const DirectX::XMFLOAT3 pos = GetTileWorldPos(goalPos.x, crateInvY, -0.1f);
				renderer->DrawQuad(pos, { tileSize, tileSize }, m_sprites[static_cast<size_t>(eSpriteType::Goal)]);
			}
		}

		// 플레이어 그리기
		const Dive::TextureHandle playerSprite = m_player.GetCurrentHandle();
		if (playerSprite != Dive::INVALID_TEXTURE_HANDLE)
		{
			const DirectX::XMFLOAT2 renderGridPos = m_player.GetRenderGridPos();
			const float playerInvY = static_cast<float>(m_currentStage.size.y - 1) - m_currentStage.playerPos.y;
			const DirectX::XMFLOAT3 playerPos = GetTileWorldPos(m_currentStage.playerPos.x, (int)playerInvY, -0.1f);

			renderer->DrawQuad(playerPos, { tileSize, tileSize }, playerSprite);
		}

		// 상자 그리기
		if (m_sprites[static_cast<size_t>(eSpriteType::Crate)] != Dive::INVALID_TEXTURE_HANDLE)
		{
			for (const auto& cratePos : m_currentStage.cratePosList)
			{
				const int crateInvY = m_currentStage.size.y - 1 - cratePos.y;
				const DirectX::XMFLOAT3 pos = GetTileWorldPos(cratePos.x, crateInvY, -0.1f);
				renderer->DrawQuad(pos, { tileSize, tileSize }, m_sprites[static_cast<size_t>(eSpriteType::Crate)]);
			}
		}

		// 목표지점 활성화 그리기
		if (m_sprites[static_cast<size_t>(eSpriteType::ActivatedGoal)] != Dive::INVALID_TEXTURE_HANDLE)
		{
			for (const auto& goalPos : m_currentStage.goalPosList)
			{
				for (const auto& cratePos : m_currentStage.cratePosList)
				{
					if (goalPos.x == cratePos.x && goalPos.y == cratePos.y)
					{
						const int crateInvY = m_currentStage.size.y - 1 - goalPos.y;
						const DirectX::XMFLOAT3 pos = GetTileWorldPos(goalPos.x, crateInvY, -0.1f);
						renderer->DrawQuad(pos, { tileSize, tileSize }, m_sprites[static_cast<size_t>(eSpriteType::ActivatedGoal)]);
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

		const ImGuiViewport* viewport = ImGui::GetMainViewport();

		static ImVec2 lastWorkSize = ImVec2(0, 0);
		static ImVec2 lastWorkPos = ImVec2(0, 0);

		if (lastWorkSize.x != viewport->WorkSize.x || lastWorkSize.y != viewport->WorkSize.y ||
			lastWorkPos.x != viewport->WorkPos.x || lastWorkPos.y != viewport->WorkPos.y)
		{
			ImGui::SetNextWindowPos(viewport->WorkPos);
			ImGui::SetNextWindowSize(viewport->WorkSize);

			lastWorkSize = viewport->WorkSize;
			lastWorkPos = viewport->WorkPos;
		}

		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar |
			ImGuiWindowFlags_NoScrollWithMouse |
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoBringToFrontOnFocus |
			ImGuiWindowFlags_NoNavFocus;

		if (ImGui::Begin("SceneView", nullptr, windowFlags))
		{
			ImVec2 viewportPos = ImGui::GetCursorScreenPos();
			ImVec2 viewportSize = ImGui::GetContentRegionAvail();

			auto srv = m_gameContext.renderer->GetShaderResourceView();
			ImGui::Image((ImTextureID)srv, viewportSize);

			// 좌측 상단 스테이지 래벨
			{
				const float marginX = 24.0f;
				const float marginY = 20.0f;
				ImGui::SetCursorPos(ImVec2(marginX, marginY));

				ImFont* stageFont = (m_gameContext.imgui != nullptr)
					? m_gameContext.imgui->GetFont("bold_36")
					: nullptr;

				if (stageFont != nullptr)
				{
					ImGui::PushFont(stageFont);
				}

				uint32_t level = m_stageLevel + 1;
				if (static_cast<size_t>(level) < m_stages.size())
				{
					ImGui::Text("Stage %u | ", level);
				}
				else
				{
					ImGui::Text("Final Stage | ");
				}

				ImGui::SameLine();

				ImGui::Text("Moves %u", m_moveCount);

				if (stageFont != nullptr)
				{
					ImGui::PopFont();
				}
			}

			// 상단 중앙 경과 시간
			{
				const int elapsedSeconds = (m_elapsedTime > 0.0f)
					? static_cast<int>(m_elapsedTime)
					: 0;

				char timerText[32] = {};
				snprintf(timerText, sizeof(timerText), "Time: %d", elapsedSeconds);

				ImFont* timerFont = (m_gameContext.imgui != nullptr)
					? m_gameContext.imgui->GetFont("bold_36")
					: nullptr;

				if (timerFont != nullptr)
				{
					ImGui::PushFont(timerFont);
				}

				ImVec2 textSize = ImGui::CalcTextSize(timerText);
				const float centerX = (viewportSize.x - textSize.x) * 0.5f;
				const float marginTop = 20.0f;

				ImGui::SetCursorPos(ImVec2(centerX, marginTop));
				ImGui::TextUnformatted(timerText);

				if (timerFont != nullptr)
				{
					ImGui::PopFont();
				}
			}

			// 우측 상단 언두 카운트
			{
				const float iconSize = 64.0f;
				const float spacing = 8.0f;
				const float marginRight = 24.0f;
				const float marginTop = 20.0f;
				const float rowGap = 8.0f;

				if (m_undoCount > 0)
				{
					const float totalWidth = m_undoCount * iconSize + (m_undoCount - 1) * spacing;
					const float startX = viewportSize.x - marginRight - totalWidth;

					auto undoSrv = Dive::TextureManager::Get().GetTextureView(m_lifeImage);

					for (int i = 0; i < m_undoCount; ++i)
					{
						float x = startX + i * (iconSize + spacing);
						ImGui::SetCursorPos(ImVec2(x, marginTop));

						if (i > 0)
						{
							ImGui::SameLine(0.0f, 0.0f);
							ImGui::SetCursorPosX(x);
						}

						ImGui::Image((ImTextureID)undoSrv, ImVec2(iconSize, iconSize));
					}
				}
			}
			/*
			// 우측 하단 무브 카운트
			{
				char moveText[32] = {};
				snprintf(moveText, sizeof(moveText), "Moves: %d", m_moveCount);

				ImFont* moveFont = (m_gameContext.imgui != nullptr)
					? m_gameContext.imgui->GetFont("default_36")
					: nullptr;

				if (moveFont != nullptr)
				{
					ImGui::PushFont(moveFont);
				}

				ImVec2 textSize = ImGui::CalcTextSize(moveText);
				const float marginRight = 24.0f;
				const float marginBottom = 20.0f;

				const float moveX = viewportSize.x - marginRight - textSize.x;
				const float moveY = viewportSize.y - marginBottom - textSize.y;

				ImGui::SetCursorPos(ImVec2(moveX, moveY));
				ImGui::TextUnformatted(moveText);

				if (moveFont != nullptr)
				{
					ImGui::PopFont();
				}
			}
			*/
		}

		ImGui::End();

		switch (m_dialogType)
		{
		case eDialogType::Pause:
			showPauseDialogBox();
			return;

		case eDialogType::StageClear:
			showClearDialogBox();
			return;

		case eDialogType::GameComplete:
			showCompleteDialogBox();
			return;

		case eDialogType::None:
			break;

		default:
			assert(false && "Invalid dialog type");
			break;
		}
	}

	void PlayScene::LoadStage(int level)
	{
		if (level >= m_stages.size())
		{
			return;
		}

		m_elapsedTime = 0.0f;
		m_undoCount = 3;

		m_stageLevel = level;
		m_currentStage = m_stages[level];

		m_sprites[static_cast<size_t>(eSpriteType::Wall)] = m_currentStage.wall;
		m_sprites[static_cast<size_t>(eSpriteType::Path)] = m_currentStage.path;
		m_sprites[static_cast<size_t>(eSpriteType::Goal)] = m_currentStage.goal;
		m_sprites[static_cast<size_t>(eSpriteType::ActivatedGoal)] = m_currentStage.activatedGoal;
		m_sprites[static_cast<size_t>(eSpriteType::Crate)] = m_currentStage.crate;
		m_sprites[static_cast<size_t>(eSpriteType::None)] = Dive::INVALID_TEXTURE_HANDLE;

		std::stack<StateRecord>().swap(m_recordStack);

		StateRecord record;
		record.playerPos = m_currentStage.playerPos;
		record.cratePositions = m_currentStage.cratePosList;
		record.moveCount = m_moveCount = 0;
		m_recordStack.push(record);

		m_player.SetDirection(ePlayerDir::Down);
		m_player.SnapToGrid(m_currentStage.playerPos);
	}

	int PlayScene::FindCrateAt(int x, int y)
	{
		for (int i = 0; i < m_currentStage.cratePosList.size(); ++i)
		{
			if (m_currentStage.cratePosList[i].x == x && m_currentStage.cratePosList[i].y == y)
			{
				return static_cast<int>(i);
			}
		}

		return -1;
	}

	eSpriteType PlayScene::TileTypeToSpriteType(uint8_t tileType) const
	{
		switch (tileType)
		{
		case TileType::Wall:	return eSpriteType::Wall;
		case TileType::Floor:	return eSpriteType::Path;
		case TileType::Empty:
		default:				return eSpriteType::None;
		}
	}

	Dive::TextureHandle PlayScene::GetTexture(eSpriteType id) const
	{
		return m_sprites[static_cast<size_t>(id)];
	}

	void PlayScene::checkAndMovePlayer(int nextX, int nextY, int dx, int dy)
	{
		// 맵 밖으로 이동 불가
		if (nextX < 0 || nextX >= m_currentStage.size.x || nextY < 0 || nextY >= m_currentStage.size.y)
		{
			return;
		}

		uint8_t nextTileType = m_currentStage.gridTiles[nextY * m_currentStage.size.x + nextX];

		// 벽 이동 불가
		if (nextTileType == TileType::Empty || nextTileType == TileType::Wall)
		{
			return;
		}

		int crateIndex = FindCrateAt(nextX, nextY);
		if (crateIndex != -1)
		{
			int nextCrateX = nextX + dx;
			int nextCrateY = nextY + dy;

			// 상자의 다음칸이 맵 밖이면 이동 불가
			if (nextCrateX < 0 || nextCrateX >= m_currentStage.size.x ||
				nextCrateY < 0 || nextCrateY >= m_currentStage.size.y)
			{
				return;
			}

			// 상자의 다음칸이 벽이거나 다른 상자면 이동 불가  
			uint8_t crateDestinationType = m_currentStage.gridTiles[nextCrateY * m_currentStage.size.x + nextCrateX];
			if (crateDestinationType == TileType::Empty || crateDestinationType == TileType::Wall || FindCrateAt(nextCrateX, nextCrateY) != -1)
			{
				return;
			}

			m_currentStage.cratePosList[crateIndex].x = nextCrateX;
			m_currentStage.cratePosList[crateIndex].y = nextCrateY;

			m_gameContext.audio->PlaySfx(m_slideSound);
		}

		const DirectX::XMINT2 prevPos = m_currentStage.playerPos;

		m_currentStage.playerPos.x = nextX;
		m_currentStage.playerPos.y = nextY;
		m_moveCount++;

		// 이동 결과 저장
		StateRecord record;
		record.playerPos = m_currentStage.playerPos;
		record.cratePositions = m_currentStage.cratePosList;
		record.moveCount = m_moveCount;
		m_recordStack.push(record);

		ePlayerDir dir = m_player.GetDirection();
		if (dx < 0)      dir = ePlayerDir::Left;
		else if (dx > 0) dir = ePlayerDir::Right;
		else if (dy < 0) dir = ePlayerDir::Up;
		else if (dy > 0) dir = ePlayerDir::Down;

		m_player.StartMove(prevPos, m_currentStage.playerPos, dir);
	}
	
	bool PlayScene::checkGameClear()
	{
		if (m_currentStage.goalPosList.empty() ||
			m_currentStage.cratePosList.size() < m_currentStage.goalPosList.size())
		{
			return false;
		}

		for (const auto& goalPos : m_currentStage.goalPosList)
		{
			bool hasCrate = false;
			for (const auto& cratePos : m_currentStage.cratePosList)
			{
				if (cratePos.x == goalPos.x && cratePos.y == goalPos.y)
				{
					hasCrate = true;
					break;
				}
			}

			if (!hasCrate)
				return false;
		}

		m_totalElapsedTime += m_elapsedTime;
		m_totalMoves += m_moveCount;

		return true;
	}

	void PlayScene::undo()
	{
		if (m_recordStack.size() <= 1 || m_undoCount <= 0)
			return;

		--m_undoCount;

		m_recordStack.pop();

		const StateRecord& previousRecord = m_recordStack.top();

		m_currentStage.playerPos = previousRecord.playerPos;
		m_currentStage.cratePosList = previousRecord.cratePositions;
		m_moveCount = previousRecord.moveCount;

		m_player.SnapToGrid(m_currentStage.playerPos);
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
				m_dialogType = eDialogType::None;
			}
			
			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("Retry", ImVec2(buttonWidth, buttonHeight)))
			{
				m_dialogType = eDialogType::None;
				m_retryCount++;
				LoadStage(m_stageLevel);
			}

			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("Exit", ImVec2(buttonWidth, buttonHeight)))
			{
				m_gameContext.changeScene(eSceneType::Title);
				m_dialogType = eDialogType::None;
			}
		}
		ImGui::End();

		ImGui::PopFont();

		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor();
	}

	void PlayScene::showClearDialogBox()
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
			ImGui::Text("Elapsed Time: %ds", static_cast<int>(m_elapsedTime));
			ImGui::Text("Move Count: %d", m_moveCount);

			ImGui::Spacing();

			float buttonWidth = 202.5f;
			float buttonHeight = 39.0f;
			float windowWidth = ImGui::GetWindowSize().x;

			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("Go Next Level!", ImVec2(buttonWidth, buttonHeight)))
			{
				m_dialogType = eDialogType::None;
				LoadStage(++m_stageLevel);
			}
		}
		ImGui::End();

		ImGui::PopFont();

		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor();
	}

	void PlayScene::showCompleteDialogBox()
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
			ImGui::Text("Total Elapsed Time: %ds", static_cast<int>(m_totalElapsedTime));
			ImGui::Text("Total Moves: %d", m_totalMoves);
			ImGui::Text("Life Count: %d", m_undoCount);
			ImGui::Text("Retry Count: %d", m_retryCount);

			ImGui::Spacing();

			float buttonWidth = 202.5f;
			float buttonHeight = 39.0f;
			float windowWidth = ImGui::GetWindowSize().x;

			ImGui::SetCursorPosX((windowWidth - buttonWidth) * 0.5f);
			if (ImGui::Button("OK", ImVec2(buttonWidth, buttonHeight)))
			{
				m_dialogType = eDialogType::None;
				m_gameContext.changeScene(eSceneType::Title);
			}
		}
		ImGui::End();

		ImGui::PopFont();

		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor();
	}
}