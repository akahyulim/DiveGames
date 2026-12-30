#pragma once
#include <memory>
#include <vector>
#include "Rendering/Camera2D.h"

namespace Dive
{
	struct WindowEventData;

	class Window;
	class Graphics;
	class Renderer2D;
	class Input;
	class Audio;
	class Timer;
	class ImGuiManager;
}

namespace Vsl
{
	class Application;
	class PlayScene;

	struct GameContext
	{
		Application* app = nullptr;

		Dive::Window* window = nullptr;
		Dive::Renderer2D* renderer = nullptr;
		Dive::Input* input = nullptr;
		Dive::Audio* audio = nullptr;
		Dive::ImGuiManager* imGuiMng = nullptr;
	};

	class Application
	{
	public:
		Application();
		~Application();

		bool Setup();
		bool Start();
		void Stop();

		int Run();

		void OnResize(uint32_t width, uint32_t height);
		void OnWindowEvent(const Dive::WindowEventData& data);

	private:
		std::unique_ptr<Dive::Window> m_window;
		std::unique_ptr<Dive::Graphics> m_graphics;
		std::unique_ptr<Dive::Renderer2D> m_renderer;
		std::unique_ptr<Dive::Input> m_input; 
		std::unique_ptr<Dive::Audio> m_audio;
		std::unique_ptr<Dive::Timer> m_timer;
		std::unique_ptr<Dive::ImGuiManager> m_imGuiMng;

		Dive::Camera2D m_camera;

		std::unique_ptr<PlayScene> m_playScene;
	};
}