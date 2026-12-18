#include "TitleScene.h"
#include "Core/Window.h"
#include "Core/Common.h"
#include "ImGui/ImGuiManager.h"
#include "Rendering/Renderer2D.h"
#include "Audio/Audio.h"
#include "Audio/Sound.h"
#include "Audio/SoundManager.h"
#include "Input/Input.h"
#include <imgui.h>

namespace Sokoban
{
	TitleScene::TitleScene(const GameContext& context)
        : Scene(context)
	{
	}

	TitleScene::~TitleScene() = default;
	
	bool TitleScene::Initialize()
	{
		auto texPath = "Assets/Textures/kenney_sokoban-pack/Sample.png";
		m_hTitle = Dive::TextureManager::Get().LoadTexture(texPath);
		if (m_hTitle == Dive::INVALID_TEXTURE_HANDLE)
		{
			DV_LOG(Sokoban, err, "Failed to load title wallpaper: {}", texPath);
			return false;
		}

		m_size = Dive::TextureManager::Get().GetSize(m_hTitle);

		auto bgm = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/title.wav");
		m_gameContext.audio->PlayBgm(bgm);
		//m_menuSelectSound = Dive::SoundManager::Get().LoadFromFile("");

		return true;
	}
	
	void TitleScene::Cleanup()
	{
		m_gameContext.audio->StopBgm();
	}
	
	void TitleScene::Update(float deltaTime)
	{
	}
	
	void TitleScene::Render()
	{
		auto renderer = m_gameContext.renderer;
		
		if (renderer == nullptr)
			return;

		renderer->DrawQuad({ 0.0f, 100.0f }, { (float)m_size.x, (float)m_size.y }, m_hTitle);
	}
	
	void TitleScene::RenderUI()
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
			ImGuiWindowFlags_NoBringToFrontOnFocus;

		if (ImGui::Begin("SceneView", nullptr, windowFlags))
		{
			ImVec2 viewportPos = ImGui::GetCursorScreenPos();
			ImVec2 viewportSize = ImGui::GetContentRegionAvail();

			auto srv = m_gameContext.renderer->GetShaderResourceView();
			ImGui::Image((ImTextureID)srv, viewportSize);

			{
				// 버튼 그룹 위치 계산 (SceneView 콘텐츠 영역 기준)
				const float buttonWidth = 202.5f;
				const float buttonHeight = 39.0f;
				const float spacingY = 9.0f;
				const float totalHeight = buttonHeight * 4.0f + spacingY * 3.0f;

				const float startX = (viewportSize.x - buttonWidth) * 0.5f;
				const float startY = (viewportSize.y - totalHeight) * 0.5f + 300.0f;//150.0f;

				ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, spacingY));
				ImGui::PushFont(m_gameContext.imgui->GetFont("bold_36"));

				ImGui::SetCursorPos({ startX, startY });
				if (ImGui::Button("Start", ImVec2(buttonWidth, buttonHeight)))
				{
					m_gameContext.audio->PlaySfx(m_menuSelectSound);
					m_gameContext.changeScene(eSceneType::GamePlay);
				}
	
				ImGui::SetCursorPosX(startX);
				if (ImGui::Button("Load", ImVec2(buttonWidth, buttonHeight)))
				{
					m_gameContext.audio->PlaySfx(m_menuSelectSound);
					m_gameContext.changeScene(eSceneType::Load);
				}
				
				ImGui::SetCursorPosX(startX);
				if (ImGui::Button("Editor", ImVec2(buttonWidth, buttonHeight)))
				{
					m_gameContext.audio->PlaySfx(m_menuSelectSound);
					m_gameContext.changeScene(eSceneType::Editor);
				}
				
				ImGui::SetCursorPosX(startX);
				if (ImGui::Button("Quit", ImVec2(buttonWidth, buttonHeight)))
				{
					m_gameContext.audio->PlaySfx(m_menuSelectSound);
					m_gameContext.window->Close();
				}

				ImGui::PopFont();
				ImGui::PopStyleVar();
			}
		}

		ImGui::End();
	}
}