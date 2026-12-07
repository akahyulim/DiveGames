#include "LoadScene.h"
#include "Core/Window.h"
#include "ImGui/ImGuiManager.h"
#include "Rendering/Renderer2D.h"
#include <imgui.h>

namespace Sokoban
{
	LoadScene::LoadScene(const GameContext& context)
		: Scene(context)
	{
	}

	LoadScene::~LoadScene() = default;

	bool LoadScene::Initialize()
	{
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
		auto renderer = m_gameContext.renderer;
		auto camera = m_gameContext.camera;

		if (renderer == nullptr || camera == nullptr)
			return;

		renderer->BeginScene(
			DirectX::XMMatrixTranspose(
				camera->GetViewMatrix() *
				camera->GetProjectionMatrix())
		);

		{

		}

		renderer->EndScene();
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

		if (ImGui::Begin("SceneView", nullptr, windowFlags))
		{
			ImVec2 viewportPos = ImGui::GetCursorScreenPos();
			ImVec2 viewportSize = ImGui::GetContentRegionAvail();

			// 버튼 그룹 위치 계산 (SceneView 콘텐츠 영역 기준)
			const float buttonWidth = 202.5f;
			const float buttonHeight = 39.0f;
			const float spacingY = 9.0f;
			const float totalHeight = buttonHeight * 4.0f + spacingY * 3.0f;

			const float startX = (viewportSize.x - buttonWidth) * 0.5f;
			const float startY = (viewportSize.y - totalHeight) * 0.5f + 300.0f;//150.0f;

			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, spacingY));
			ImGui::PushFont(m_gameContext.imgui->GetFont("bold_36"));

			if (ImGui::Button("Back"))
			{
				m_gameContext.changeScene(eSceneType::Title);
			}

			ImGui::SameLine();

			if (ImGui::Button("Play"))
			{
			}

			ImGui::PopFont();
			ImGui::PopStyleVar();
		}

		ImGui::End();
	}
}