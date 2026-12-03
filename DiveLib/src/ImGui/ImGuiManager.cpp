#include "ImGui/ImGuiManager.h"
#include "Core/Window.h"
#include "Core/LogManager.h"
#include "Graphics/Graphics.h"
#include <imgui_internal.h>
#include <backends/imgui_impl_dx11.h>
#include <backends/imgui_impl_win32.h>
#include <ImGuizmo.h>

IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT32 msg, WPARAM wParam, LPARAM lParam);

namespace Dive
{
	ImGuiManager::ImGuiManager(Graphics* graphics)
	{
		// Setup Dear ImGui context
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO(); (void)io;
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

		ImFontConfig fontConfig{};
		std::string fontPath = "Assets/Fonts/NanumBarunGothic.ttf";
		ImFont* defaultFont = io.Fonts->AddFontFromFileTTF(
			fontPath.c_str(),
			18.0f,
			&fontConfig,
			io.Fonts->GetGlyphRangesKorean()
		);
		
		if (defaultFont)
		{
			io.FontDefault = defaultFont;
			m_fonts["default_18"] = defaultFont;
		}

		ImFont* largeFont = io.Fonts->AddFontFromFileTTF(
			fontPath.c_str(),
			36.0f,
			&fontConfig,
			io.Fonts->GetGlyphRangesKorean()
		);

		if (largeFont)
		{
			m_fonts["default_36"] = largeFont;
		}
		// Setup Dear ImGui style
		ImGui::StyleColorsDark();
		//ImGui::StyleColorsLight();
		//ImGui::StyleColorsClassic();

		// Setup Platform/Renderer backends
		ImGui_ImplWin32_Init(graphics->GetWindow()->GetWindowHandle());
		ImGui_ImplDX11_Init(graphics->GetDevice(), graphics->GetDeviceContext());
		
		// 스타일 수정
		{
			auto& colors = ImGui::GetStyle().Colors;
			colors[ImGuiCol_WindowBg] = ImVec4{ 0.1f, 0.105f, 0.11f, 1.0f };

			// Headers
			colors[ImGuiCol_Header] = ImVec4{ 0.2f, 0.205f, 0.21f, 1.0f };
			colors[ImGuiCol_HeaderHovered] = ImVec4{ 0.3f, 0.305f, 0.31f, 1.0f };
			colors[ImGuiCol_HeaderActive] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };

			// Buttons
			colors[ImGuiCol_Button] = ImVec4{ 0.2f, 0.205f, 0.21f, 1.0f };
			colors[ImGuiCol_ButtonHovered] = ImVec4{ 0.3f, 0.305f, 0.31f, 1.0f };
			colors[ImGuiCol_ButtonActive] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };

			// Frame BG
			colors[ImGuiCol_FrameBg] = ImVec4{ 0.2f, 0.205f, 0.21f, 1.0f };
			colors[ImGuiCol_FrameBgHovered] = ImVec4{ 0.3f, 0.305f, 0.31f, 1.0f };
			colors[ImGuiCol_FrameBgActive] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };

			// Tabs
			colors[ImGuiCol_Tab] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
			colors[ImGuiCol_TabHovered] = ImVec4{ 0.38f, 0.3805f, 0.381f, 1.0f };
			colors[ImGuiCol_TabSelected] = ImVec4{ 0.28f, 0.2805f, 0.281f, 1.0f };
			colors[ImGuiCol_TabDimmed] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
			colors[ImGuiCol_TabDimmedSelected] = ImVec4{ 0.2f, 0.205f, 0.21f, 1.0f };

			// Title
			colors[ImGuiCol_TitleBg] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
			colors[ImGuiCol_TitleBgActive] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
			colors[ImGuiCol_TitleBgCollapsed] = ImVec4{ 0.15f, 0.1505f, 0.151f, 1.0f };
		}
	}
	
	ImGuiManager::~ImGuiManager()
	{
		ImGui_ImplDX11_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
	}

	void ImGuiManager::Begin() const
	{
		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();
		ImGuizmo::BeginFrame();
	}
	
	void ImGuiManager::End() const
	{
		ImGui::Render();
		if (m_visible)
		{
			ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
			
			ImGuiIO& io = ImGui::GetIO();
			if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
			{
				HWND backup_current_window = ::GetActiveWindow();
				ImGui::UpdatePlatformWindows();
				ImGui::RenderPlatformWindowsDefault();
				::SetActiveWindow(backup_current_window);
			}
		}
	}
	
	void ImGuiManager::HandleWindowMessage(const WindowEventData& data) const
	{
		ImGui_ImplWin32_WndProcHandler(static_cast<HWND>(data.handle), data.msg, data.wParam, data.lParam);
	}

	ImFont* ImGuiManager::AddFontFromFile(const std::string& name, const std::string& path, float sizePixels, const ImWchar* glyphRanges)
	{
		if (m_fonts.find(name) != m_fonts.end())
		{
			DV_LOG(UI, warn, "Font '{}' is already registered. Skipping duplicate load.", name);
			return nullptr;
		}

		ImGuiIO& io = ImGui::GetIO();
		ImFontConfig config{};
		ImFont* font = io.Fonts->AddFontFromFileTTF(path.c_str(), sizePixels, &config, glyphRanges);
		if (!font)
		{
			DV_LOG(UI, err, "Failed to load font '{}' from '{}'.", name, path);
			return nullptr;
		}

		ImGui_ImplDX11_InvalidateDeviceObjects();
		ImGui_ImplDX11_CreateDeviceObjects();

		m_fonts[name] = font;
		return font;
	}

	ImFont* ImGuiManager::GetFont(const std::string& name) const
	{
		auto it = m_fonts.find(name);
		if (it == m_fonts.end())
		{
			DV_LOG(UI, warn, "Font '{}' does not exist.", name);
			return nullptr;
		}

		return it->second;
	}
}