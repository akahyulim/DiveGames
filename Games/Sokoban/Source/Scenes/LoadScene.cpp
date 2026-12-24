#include "LoadScene.h"
#include "Core/Window.h"
#include "UI/ImGuiManager.h"
#include "Rendering/Renderer2D.h"
#include "Input/Input.h"
#include "Audio/Audio.h"
#include "Audio/Sound.h"
#include "Audio/SoundManager.h"
#include <imgui.h>
#include <filesystem>

namespace Sokoban
{
	LoadScene::LoadScene(const GameContext& context)
		: Scene(context)
	{
	}

	LoadScene::~LoadScene() = default;

	bool LoadScene::Initialize()
	{
		if (!m_gameRenderer.Initialize(m_gameContext.renderer))
			return false;

		// 스프라이트 변경
		{
			const std::filesystem::path dir = "Assets/Textures/kenney_sokoban-pack/";

			m_gameRenderer.LoadStageSprite(eSpriteType::Wall, dir / "Blocks/block_03.png");
			m_gameRenderer.LoadStageSprite(eSpriteType::Path, dir / "Ground/ground_05.png");
			m_gameRenderer.LoadStageSprite(eSpriteType::Goal, dir / "Crates/crate_28.png");
			m_gameRenderer.LoadStageSprite(eSpriteType::ActivatedGoal, dir / "Environment/environment_06.png");
			m_gameRenderer.LoadStageSprite(eSpriteType::Crate, dir / "Crates/crate_23.png");
		}

		// 사운드
		{
			auto bgm = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/bgm.wav");
			m_gameContext.audio->PlayBgm(bgm);

			m_movedSound = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/step.wav");
			m_pushedBoxSound = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/move.wav");
		}

		// 스테이지 등록
		{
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

			// Undo 무제한 모드
			m_gamePlay.SetLimitedMode(false);
		}

		return true;
	}

	void LoadScene::Cleanup()
	{
	}

	void LoadScene::Update(float dt)
	{
		auto* input = m_gameContext.input;
		if (input == nullptr)
			return;

		m_gamePlay.Update(dt);

		auto tryMoveDir = [&](int dx, int dy, ePlayerAnimDir dir) -> eMoveResult
			{
				const eMoveResult result = m_gamePlay.TryMove(dx, dy);
				if (result != eMoveResult::Blocked)
					m_gameRenderer.BeginPlayerMove(dir);
				else
					m_gameRenderer.SetPlayerDir(dir);

				return result;
			};

		eMoveResult moveResult = eMoveResult::Blocked;

		if (input->KeyDown(DIK_W))
			moveResult = tryMoveDir(0, -1, ePlayerAnimDir::Up);
		else if (input->KeyDown(DIK_S))
			moveResult = tryMoveDir(0, 1, ePlayerAnimDir::Down);
		else if (input->KeyDown(DIK_A))
			moveResult = tryMoveDir(-1, 0, ePlayerAnimDir::Left);
		else if (input->KeyDown(DIK_D))
			moveResult = tryMoveDir(1, 0, ePlayerAnimDir::Right);

		switch (moveResult)
		{
		case eMoveResult::Moved:
			m_gameContext.audio->PlaySfx(m_movedSound);
			break;
		case eMoveResult::PushedBox:
			m_gameContext.audio->PlaySfx(m_pushedBoxSound);
			break;
		case eMoveResult::Blocked:
		default:
			break;
		}

		if (input->KeyDown(DIK_R))	m_gamePlay.RestartStage();
		if (input->KeyDown(DIK_U))	m_gamePlay.TryUndo();

		m_gameRenderer.Update(dt);
	}

	void LoadScene::Render()
	{
		const Stage& stage = m_gamePlay.GetCurrentStage();
		if (stage.size.x <= 0 || stage.size.y <= 0 || stage.gridTiles.empty())
			return;

		m_gameRenderer.Render(stage);
	}

	void LoadScene::RenderUI()
	{
		ImDrawList* bgDrawList = ImGui::GetBackgroundDrawList();
		ImGuiIO& io = ImGui::GetIO();

		auto srv = m_gameContext.renderer->GetShaderResourceView();
		bgDrawList->AddImage(
			srv ? srv : nullptr,
			ImVec2(0.0f, 0.0f),
			ImVec2(io.DisplaySize.x, io.DisplaySize.y)
		);

		{
			auto snapshot = m_gamePlay.GetInfoSnapshot();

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

				{
					ImGui::SetCursorPos(ImVec2(marginX, marginY));

					ImFont* stageFont = (m_gameContext.imgui != nullptr)
						? m_gameContext.imgui->GetFont("bold_36")
						: nullptr;

					if (stageFont != nullptr)
						ImGui::PushFont(stageFont);

					
					ImGui::Text("R: Retry, U: Undo");

					if (stageFont != nullptr)
						ImGui::PopFont();
				}
			}
			ImGui::End();
		}

		{
			constexpr float panelWidth = 360.0f;
			const float panelHeight = std::max(120.0f, io.DisplaySize.y);

			ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x, 0.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
			ImGui::SetNextWindowSize(ImVec2(panelWidth, panelHeight), ImGuiCond_Always);

			constexpr ImGuiWindowFlags flags =
				ImGuiWindowFlags_NoResize |
				ImGuiWindowFlags_NoMove;

			if (ImGui::Begin("LoadStage", nullptr, flags))
			{
				ImGui::PushFont(m_gameContext.imgui->GetFont("bold_18"));

				constexpr int kStageCount = 13;
				constexpr int kColumns = 4;
				constexpr float kCellHeight = 44.0f;

				constexpr ImGuiTableFlags tableFlags =
					ImGuiTableFlags_SizingStretchSame |
					ImGuiTableFlags_BordersInnerH |
					ImGuiTableFlags_NoBordersInBodyUntilResize;

				if (ImGui::BeginTable("##StageTable", kColumns, tableFlags))
				{
					const int fullRows = kStageCount / kColumns;

					for (int row = 0; row < fullRows; ++row)
					{
						ImGui::TableNextRow(ImGuiTableRowFlags_None, kCellHeight);
						for (int col = 0; col < kColumns; ++col)
						{
							const int stageIndex = row * kColumns + col;
							ImGui::TableSetColumnIndex(col);

							char label[32];
							std::snprintf(label, sizeof(label), "%d##stage_%d", stageIndex + 1, stageIndex);

							const bool isSelected = (m_selectedStage == stageIndex);
							if (ImGui::Selectable(label, isSelected, ImGuiSelectableFlags_None, ImVec2(0.0f, kCellHeight)))
								m_selectedStage = stageIndex;
						}
					}

					ImGui::TableNextRow(ImGuiTableRowFlags_None, kCellHeight);
					ImGui::TableSetColumnIndex(0);
					{
						const int stageIndex = 12;
						const bool isSelected = (m_selectedStage == stageIndex);
						ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(4.0f, 2.0f));
						if (ImGui::Selectable("13 (Final)##stage_12", isSelected, ImGuiSelectableFlags_SpanAllColumns, ImVec2(0.0f, kCellHeight)))
							m_selectedStage = stageIndex;
						ImGui::PopStyleVar();
					}

					ImGui::EndTable();
				}

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				if (ImGui::Button("Back", ImVec2(100, 30)))
					m_gameContext.changeScene(eSceneType::Title);

				ImGui::SameLine();

				if (ImGui::Button("Play", ImVec2(100, 30)))
				{
					if (m_gamePlay.StartStage(static_cast<size_t>(m_selectedStage)))
					{
						m_gameRenderer.SetPlayerDir(ePlayerAnimDir::Down);
					}
				}

				ImGui::PopFont();
			}

			ImGui::End();
		}
	}
}