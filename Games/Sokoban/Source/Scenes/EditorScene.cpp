#include "EditorScene.h"
#include "Core/LogManager.h"
#include "ImGui/ImGuiHelper.h"
#include "Graphics/Graphics.h"
#include "Rendering/Renderer2D.h"
#include "Graphics/Types.h"
#include "Graphics/TextureManager.h"
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>
#include <ImGuizmo.h>

namespace Sokoban
{
	EditorScene::EditorScene(const GameContext& context)
		: Scene(context)
	{
	}

	EditorScene::~EditorScene()
	{
	}

	bool EditorScene::Initialize()
	{
		return true;
	}

	void EditorScene::Cleanup()
	{
	}

	void EditorScene::Update(float deltaTime)
	{
	}

	void EditorScene::Render()
	{
		if (m_gameContext.renderer == nullptr)
			return;

		auto renderer = m_gameContext.renderer;

		renderer->BeginScene(
			DirectX::XMMatrixTranspose(
				m_gameContext.camera->GetViewMatrix() *
				m_gameContext.camera->GetProjectionMatrix()));

		// grid
		{
			constexpr float tileSize = 64.0f;
			constexpr int minX = -10;
			constexpr int maxX = 10;
			constexpr int minY = -7;
			constexpr int maxY = 7;

			const float worldMinX = static_cast<float>(minX) * tileSize;
			const float worldMaxX = static_cast<float>(maxX) * tileSize;
			const float worldMinY = static_cast<float>(minY) * tileSize;
			const float worldMaxY = static_cast<float>(maxY) * tileSize;

			// 세로선
			for (int x = minX; x <= maxX; ++x)
			{
				const float wx = static_cast<float>(x) * tileSize;
				renderer->DrawLine({ wx, worldMinY, 0.0f }, { wx, worldMaxY, 0.0f }, Dive::Color::White);
			}

			// 가로선
			for (int y = minY; y <= maxY; ++y)
			{
				const float wy = static_cast<float>(y) * tileSize;
				renderer->DrawLine({ worldMinX, wy, 0.0f }, { worldMaxX, wy, 0.0f }, Dive::Color::White);
			}
		}
	
		m_gameContext.renderer->EndScene();
	}

	void EditorScene::RenderUI()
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

			auto srv = m_gameContext.renderer->GetShaderResourceView();
			ImGui::Image((ImTextureID)srv, viewportSize);
		}

		ImGui::End();

        //ImGui::SetNextWindowPos({ viewport->WorkSize.x - 300.0f, viewport->WorkPos.y });
        //ImGui::SetNextWindowSize({ 300.0f, viewport->WorkSize.y });

        ImGuiWindowFlags flags = //ImGuiWindowFlags_NoResize |
            //ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_HorizontalScrollbar;

        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.15f, 0.15f, 0.15f, 0.75f));

        if (ImGui::Begin("Editor", nullptr, flags))// ImGuiWindowFlags_NoCollapse))
        {
			// Name
			{
				std::string name = m_name;
				if (ImGui::InputText("##Name", &name))
				{
					m_name = name;
				}
			}

			// size
			if (ImGui::CollapsingHeader("Size", ImGuiTreeNodeFlags_DefaultOpen))
			{
			}

			// 이후 wall, floor, crate, goal, activeate goal, player pos


			if (ImGui::Button("Save", {100, 30}))
			{
				// 파일로 저장
			}

			ImGui::SameLine();

			if (ImGui::Button("Exit", { 100, 30 }))
			{
				m_gameContext.changeScene(eSceneType::Title);
			}
        }

        ImGui::End();
        ImGui::PopStyleColor();
	}

	void EditorScene::SetGridSize(const DirectX::XMUINT2& size)
	{
		if (m_gridSize.x != size.x || m_gridSize.y != size.y)
		{
			m_gridSize = size;
			m_isGridDirty = true;
		}
	}
}