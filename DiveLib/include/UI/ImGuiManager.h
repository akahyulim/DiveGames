#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <imgui.h>

namespace Dive
{
	class Graphics;
	struct WindowEventData;

	class ImGuiManager
	{
	public:
		explicit ImGuiManager(Graphics* graphics);
		~ImGuiManager();

		void Begin() const;
		void End() const;
		
		void HandleWindowMessage(const WindowEventData& data) const;
		
		void SetVisible(bool visible) { m_visible = visible; }
		bool IsVisible() const { return m_visible; }

		ImFont* AddFontFromFile(const std::string& name, const std::string& path, float sizePixels, const ImWchar* glyphRanges = nullptr);
		ImFont* GetFont(const std::string& name) const;

	private:
		bool m_visible = true;
		std::unordered_map<std::string, ImFont*> m_fonts;
	};
}