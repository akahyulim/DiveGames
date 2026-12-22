#pragma once
#include <memory>
#include <vector>
#include <functional>
#include "Rendering/Camera2D.h"

namespace Dive
{
	struct WindowEventData;
	class Window;
	class Graphics;
	class Renderer2D;
	class Input;
	class Audio;
	class ImGuiManager;
	class Timer;
}

namespace Sokoban
{
	class Sokoban;

	enum class eSceneType
	{
		None,
		Title,
		Play,
		Load,
		Editor,
	};

	struct GameContext
	{
		Sokoban* game = nullptr;

		Dive::Window* window = nullptr;
		Dive::Renderer2D* renderer = nullptr;
		Dive::Input* input = nullptr;
		Dive::Audio* audio = nullptr;
		Dive::ImGuiManager* imgui = nullptr;

		std::function<void(eSceneType)> changeScene;
	};

	class Scene;

	class Sokoban
	{
	public:
		Sokoban();
		~Sokoban();

		bool Setup();
		bool Start();
		void Stop();

		int Run();

		void ChangeScene(eSceneType type);
		void ProcessSceneChange(float dt);
		
		void OnResize(uint32_t width, uint32_t height);
		void OnWindowEvent(const Dive::WindowEventData& data);

	private:
		std::unique_ptr<Dive::Window> m_window;
		std::unique_ptr<Dive::Graphics> m_graphics;
		std::unique_ptr<Dive::ImGuiManager> m_imgui;
		std::unique_ptr<Dive::Renderer2D> m_renderer;
		std::unique_ptr<Dive::Input> m_input;
		std::unique_ptr<Dive::Audio> m_audio;
		std::unique_ptr<Dive::Timer> m_timer;

		std::unique_ptr<Scene> m_currentScene;
		
		eSceneType m_nextSceneType = eSceneType::None;
		bool m_isSceneChangeRequested = false;

		Dive::Camera2D m_camera2D;
	};
}