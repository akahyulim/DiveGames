#include "LoadScene.h"
#include "Core/Window.h"
#include "ImGui/ImGuiManager.h"
#include "Rendering/Renderer2D.h"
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
		// 리소스 로드

		return true;
	}

	void LoadScene::Cleanup()
	{
	}

	void LoadScene::Update(float deltaTime)
	{
	}

	void LoadScene::Render()
	{
	
	}

	void LoadScene::RenderUI()
	{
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

		// 이렇게 하지 말고 PlayScene처럼 drawlist에 그리기
		if (ImGui::Begin("SceneView", nullptr, windowFlags))
		{
			ImVec2 viewportPos = ImGui::GetCursorScreenPos();
			ImVec2 viewportSize = ImGui::GetContentRegionAvail();

			auto srv = Dive::TextureManager::Get().GetTextureViewByName("Sample");
			ImGui::Image((ImTextureID)srv, viewportSize);
		}
		ImGui::End();

		/*
		* ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings
		* 크기 및 위치 고정
		*/
		if (ImGui::Begin("LoadStage"))
		{
			ImGui::PushFont(m_gameContext.imgui->GetFont("bold_18"));

			const char* items[] = { "Level One", "Level Two",  "Level Three",  "Level Four",  "Level Five",  "Level Six",  "Level Seven", 
			"Level Eight", "Level Nine", "Level Ten", "Level Eleven", "Level Twelve", "Level Thirteen"};
			static int item_current = -1;
			ImGui::Combo("##Steage Levels", &item_current, items, IM_COUNTOF(items));

			if (ImGui::Button("Back", ImVec2(100, 30)))
			{
				m_gameContext.changeScene(eSceneType::Title);
			}

			ImGui::SameLine();

			if (ImGui::Button("Play", ImVec2(100, 30)))
			{
				// Load Stage
			}

			ImGui::PopFont();
		}

		ImGui::End();
	}
}