#include "TitleScene.h"
#include "Core/Window.h"
#include "Core/Common.h"
#include "UI/ImGuiManager.h"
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
		m_hTitleImage = Dive::TextureManager::Get().LoadTexture(texPath);
		if (m_hTitleImage == Dive::INVALID_TEXTURE_HANDLE)
			return false;
		m_titleImageSize = Dive::TextureManager::Get().GetSize(m_hTitleImage);

		auto bgm = Dive::SoundManager::Get().LoadFromFile("Assets/Sounds/title.wav");
		m_gameContext.audio->PlayBgm(bgm);

		return true;
	}
	
	void TitleScene::Cleanup()
	{
		m_gameContext.audio->StopBgm();
	}
	
	void TitleScene::Update(float dt)
	{
	}
	
	void TitleScene::Render()
	{
		auto renderer = m_gameContext.renderer;
		if (renderer == nullptr)
			return;

		renderer->DrawQuad(
			{ 0.0f, 100.0f },
			{ (float)m_titleImageSize.x, (float)m_titleImageSize.y },
			m_hTitleImage
		);
	}
	
	void TitleScene::RenderUI()
	{
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		if (viewport == nullptr || viewport->WorkSize.x <= 0.0f || viewport->WorkSize.y <= 0.0f)
			return;

		ImGui::SetNextWindowPos(viewport->WorkPos);
		ImGui::SetNextWindowSize(viewport->WorkSize);

		constexpr ImGuiWindowFlags windowFlags =
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoSavedSettings |
			ImGuiWindowFlags_NoScrollWithMouse;

		if (ImGui::Begin("SceneView", nullptr, windowFlags))
		{
			const ImVec2 viewportSize = ImGui::GetContentRegionAvail();

			constexpr float buttonWidth = 202.5f;
			constexpr float buttonHeight = 39.0f;
			constexpr float spacingY = 9.0f;
			constexpr int buttonCount = 3;
			constexpr float totalHeight = buttonHeight * buttonCount + spacingY * (buttonCount - 1);

			const float startX = (viewportSize.x - buttonWidth) * 0.5f;
			const float startY = (viewportSize.y - totalHeight) * 0.5f + 300.0f;

			ImFont* titleFont = (m_gameContext.imgui != nullptr)
				? m_gameContext.imgui->GetFont("bold_36")
				: nullptr;

			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, spacingY));
			if (titleFont != nullptr)
				ImGui::PushFont(titleFont);

			ImGui::SetCursorPos({ startX, startY });
			if (ImGui::Button("Start", ImVec2(buttonWidth, buttonHeight)))
			{
				m_gameContext.changeScene(eSceneType::Play);
			}

			ImGui::SetCursorPosX(startX);
			if (ImGui::Button("Load", ImVec2(buttonWidth, buttonHeight)))
			{
				m_gameContext.changeScene(eSceneType::Load);
			}

			ImGui::SetCursorPosX(startX);
			if (ImGui::Button("Quit", ImVec2(buttonWidth, buttonHeight)))
			{
				if (m_gameContext.window) 
					m_gameContext.window->Close();
			}

			if (titleFont != nullptr)
				ImGui::PopFont();
			ImGui::PopStyleVar();
		}

		ImGui::End();
	}
}