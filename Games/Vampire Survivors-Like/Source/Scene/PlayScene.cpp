#include "PlayScene.h"

#include "Core/Window.h"
#include "Input/Input.h"
#include "UI/ImGuiManager.h"

#include <imgui.h>

namespace Vsl
{
	PlayScene::PlayScene(const GameContext& context)
		: m_gameContext(context)
	{
	}
	
	bool PlayScene::Initialize()
	{
		if (!m_renderer.Initialize(m_gameContext.renderer))
			return false;

		return true;
	}

	void PlayScene::Update(float dt)
	{
		auto input = m_gameContext.input;
		if (input == nullptr)
			return;

		if (input->KeyDown(DIK_ESCAPE))
		{
			if (m_dialogType == eDialogType::None)
				m_dialogType = eDialogType::Pause;
			else if (m_dialogType == eDialogType::Pause)
				m_dialogType = eDialogType::None;
		}

		if (m_dialogType != eDialogType::None)
			return;

		DirectX::XMFLOAT2 move{ 0.0f, 0.0f };
		if (input->KeyPress(DIK_W)) move.y += 1.0f;
		if (input->KeyPress(DIK_S)) move.y -= 1.0f;
		if (input->KeyPress(DIK_D)) move.x += 1.0f;
		if (input->KeyPress(DIK_A)) move.x -= 1.0f;

		const bool isMoving = (move.x != 0.0f || move.y != 0.0f);
		if (isMoving)
		{
			if (std::fabs(move.y) >= std::fabs(move.x))
				m_renderer.BeginPlayerMove(move.y > 0.0f ? ePlayerAnimDir::Up : ePlayerAnimDir::Down);
			else
				m_renderer.BeginPlayerMove(move.x > 0.0f ? ePlayerAnimDir::Right : ePlayerAnimDir::Left);
		}
		else
		{
			m_renderer.StopPlayerMove();
		}

		m_play.SetMoveInput(move);
		m_play.Update(dt);
		m_renderer.Update(dt);
	}

	void PlayScene::Render()
	{
		auto view = m_play.GetRenderView();
		m_renderer.Render(view);
	}

	void PlayScene::RenderUI()
	{
		auto view = m_play.GetRenderView();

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

			// 1. 좌측 상단: Level
			{
				ImGui::SetCursorPos(ImVec2(marginX, marginY));

				ImFont* stageFont = (m_gameContext.imGuiMng != nullptr)
					? m_gameContext.imGuiMng->GetFont("bold_36")
					: nullptr;

				if (stageFont != nullptr)
					ImGui::PushFont(stageFont);

				uint32_t level = view.playerLevel;
				ImGui::Text("Level: %d", level);
				
				if (stageFont != nullptr)
					ImGui::PopFont();
			}

			// 2. 상단 중앙: Time
			{
				char timerText[32] = {};
				snprintf(timerText, sizeof(timerText), "Time: %d", view.elapsedTime);

				ImFont* timerFont = (m_gameContext.imGuiMng != nullptr)
					? m_gameContext.imGuiMng->GetFont("bold_36")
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
		}
		ImGui::End();

		switch (m_dialogType)
		{
		case eDialogType::Pause:
			showPauseDialogBox();
			return;

		case eDialogType::StageClear:
			//showClearDialogBox(snapshot);
			return;

		case eDialogType::GameComplete:
			//showCompleteDialogBox(snapshot);
			return;

		case eDialogType::None:
			break;

		default:
			assert(false && "잘못된 대화상자 타입");
			break;
		}
	}

	void PlayScene::OnResize(float width, float height)
	{
		m_play.OnResize(width, height);
		m_renderer.OnResize(width, height);
	}

	void PlayScene::showPauseDialogBox()
	{
		if (m_dialogType != eDialogType::Pause)
			return;

		const ImGuiViewport* viewport = ImGui::GetMainViewport();

		ImVec2 windowSize = { 240.0f, 150.0f };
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

		ImGui::PushFont(m_gameContext.imGuiMng->GetFont("bold_18"));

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
			if (ImGui::Button("Exit", ImVec2(buttonWidth, buttonHeight)))
			{
				if (m_gameContext.window)
					m_gameContext.window->Close();
			}
		}
		ImGui::End();

		ImGui::PopFont();

		ImGui::PopStyleVar(2);
		ImGui::PopStyleColor();
	}
}