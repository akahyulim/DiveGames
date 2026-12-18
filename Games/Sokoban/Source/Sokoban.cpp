#include "Sokoban.h"
#include "Core/LogManager.h"
#include "Core/Window.h"
#include "Graphics/Graphics.h"
#include "Graphics/RenderTexture.h"
#include "Graphics/TextureManager.h"
#include "Rendering/Renderer2D.h"
#include "ImGui/ImGuiManager.h"
#include "Input/Input.h"
#include "Audio/Audio.h"
#include "Audio/Sound.h"
#include "Utilities/Timer.h"
#include "Scenes/TitleScene.h"
//#include "Scenes/PlayScene.h"
#include "Scenes/GamePlayScene.h"
#include "Scenes/LoadScene.h"
#include "Scenes/EditorScene.h"

namespace Sokoban
{
	namespace
	{
		constexpr uint32_t DEFAULT_WIDTH = 1600;
		constexpr uint32_t DEFAULT_HEIGHT = 900;

		void ShowFatalMessageBox([[maybe_unused]]HWND hWnd, [[maybe_unused]] const wchar_t* message)
		{
#if !defined(_DEBUG)
			::MessageBox(hWnd, message, L"Fatal Error", MB_ICONERROR | MB_OK);
#endif
		}
	}

	Sokoban::Sokoban()
	{
		CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	}

	Sokoban::~Sokoban()
	{
		CoUninitialize();
	}

	bool Sokoban::Setup()
	{
		Dive::LogManager::SetFilename("sokoban.log");
		DV_LOG(Sokoban, info, "Sokoban Application Setup Started");

		m_window = std::make_unique<Dive::Window>(DEFAULT_WIDTH, DEFAULT_HEIGHT, L"SOKOBAN");
		m_window->Borderless();
		if (!m_window || !m_window->GetWindowHandle())
		{
			DV_LOG(Sokoban, err, "Failed to initialize Window.");
			return false;
		}

		m_graphics = std::make_unique<Dive::Graphics>(m_window.get());
		if (!m_graphics || !m_graphics->IsValid())
		{
			DV_LOG(Sokoban, err, "Failed to initialize Graphics.");
			return false;
		}

		Dive::TextureManager::Get().Initialize(m_graphics.get());

		m_imgui = std::make_unique<Dive::ImGuiManager>(m_graphics.get());
		m_imgui->AddFontFromFile("bold_18", "Assets/Fonts/NanumBarunGothicBold.ttf", 18);
		m_imgui->AddFontFromFile("bold_36", "Assets/Fonts/NanumBarunGothicBold.ttf", 36);

		m_renderer = std::make_unique<Dive::Renderer2D>(m_graphics.get());
		m_input = std::make_unique<Dive::Input>(m_window->GetWindowHandle());
		
		m_audio = std::make_unique<Dive::Audio>();
		if (!m_audio->Initialize())
		{
			DV_LOG(Sokoban, err, "Failed to initialize Audio.");
			return false;
		}

		m_timer = std::make_unique<Dive::Timer>();

		if (!m_imgui || !m_renderer || !m_input || !m_timer)
		{
			DV_LOG(Sokoban, err, "Failed to initialize subsystems.");
			return false;
		}

		m_window->GetResizedEvent().AddMember(&Dive::Graphics::ResizeBackbuffer, *m_graphics);
		m_window->GetResizedEvent().AddMember(&Dive::Renderer2D::OnResize, *m_renderer);
		m_window->GetWindowEvent().Add([&](const Dive::WindowEventData& data) { OnWindowEvent(data); });

		DV_LOG(Sokoban, info, "Sokoban Application Setup Completed");

		return true;
	}

	bool Sokoban::Start()
	{
		m_camera.SetOrthographic((float)DEFAULT_WIDTH, (float)DEFAULT_HEIGHT, 0.1f, 100.0f);
		m_camera.LookAt({ 0.0f, 0.0f, -10.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f });

		GameContext context;
		context.game = this;
		context.camera = &m_camera;
		context.window = m_window.get();
		context.renderer = m_renderer.get();
		context.input = m_input.get();
		context.audio = m_audio.get();
		context.imgui = m_imgui.get();
		context.changeScene = [this](eSceneType next) { this->ChangeScene(next); };

		m_currentScene = std::make_unique<TitleScene>(context);
		if (!m_currentScene->Initialize())
			return false;

		return true;
	}

	void Sokoban::Stop()
	{
		DV_LOG(Sokoban, info, "Shutting down DiveLib Subsystems...");

		if (m_currentScene)
		{
			m_currentScene->Cleanup();
			m_currentScene.reset();
		}

		if (m_imgui)
		{
			m_imgui.reset();
		}

		if (m_audio)
		{
			m_audio.reset();
		}

		if (m_input)
		{
			m_input.reset();
		}

		if (m_renderer)
		{
			m_renderer.reset();
		}

		if (m_graphics)
		{
			m_graphics.reset();
		}

		if (m_window)
		{
			m_window.reset();
		}

		DV_LOG(Sokoban, info, "All DiveLib Subsystems Shut Down Successfully.");

		Dive::LogManager::Shutdown();
	}

	int Sokoban::Run()
	{
		if (!Setup())
		{
			DV_LOG(Sokoban, err, "Aborting Run() due to setup failure.");
			HWND hWnd = (m_window && m_window->GetWindowHandle()) ? m_window->GetWindowHandle() : nullptr;
			ShowFatalMessageBox(hWnd, L"초기화 중 치명적인 오류가 발생하였습니다.");

			Stop();
			return -1;
		}

		if (!Start())
		{
			Stop();
			return -1;
		}

		while (!m_window->ShouldClose())
		{
			m_window->PollEvents();
			m_timer->Tick();
			m_input->Update();

			auto deltaTime = m_timer->GetDeltaTime();

			ProcessSceneChange(deltaTime);

			if (m_currentScene) m_currentScene->Update(deltaTime);

			{
				m_camera.SetOrthographic(
					(float)m_graphics->GetWidth(),
					(float)m_graphics->GetHeight(),
					0.1f, 
					100.0f
				);
				
				m_renderer->BeginScene(
					DirectX::XMMatrixTranspose(
						m_camera.GetViewMatrix() *
						m_camera.GetProjectionMatrix())
				);

				if (m_currentScene) m_currentScene->Render();

				m_renderer->EndScene();
			}

			m_graphics->ClearBackbuffer();
			m_graphics->SetBackbuffer();

			if (m_imgui->IsVisible())
			{
				m_imgui->Begin();
				{
					if (m_currentScene) m_currentScene->RenderUI();
				}
				m_imgui->End();
			}

			m_graphics->SwapBuffers();
		}

		Stop();

		return 0;
	}

	void Sokoban::ChangeScene(eSceneType type)
	{
		m_nextSceneType = type;
		m_isSceneChangeRequested = true;
	}

	void Sokoban::ProcessSceneChange(float deltaTime)
	{
		if (!m_isSceneChangeRequested)
			return;

		m_currentScene->Cleanup();
		m_currentScene.reset();

		GameContext context;
		context.game = this;
		context.camera = &m_camera;
		context.window = m_window.get();
		context.renderer = m_renderer.get();
		context.input = m_input.get();
		context.audio = m_audio.get();
		context.imgui = m_imgui.get();
		context.changeScene = [this](eSceneType next) { this->ChangeScene(next); };

		switch (m_nextSceneType)
		{
		case eSceneType::Title:
			m_currentScene = std::make_unique<TitleScene>(context);
			break;
		case eSceneType::GamePlay:
			m_currentScene = std::make_unique<GamePlayScene>(context);
			break;
		case eSceneType::Load:
			m_currentScene = std::make_unique<LoadScene>(context);
			break;
		case eSceneType::Editor:
			m_currentScene = std::make_unique<EditorScene>(context);
			break;
		default:
			DV_LOG(Sokoban, err, "Invalid scene type: {}", static_cast<int>(m_nextSceneType));
			m_nextSceneType = eSceneType::None;
			m_isSceneChangeRequested = false;
			return;
		}

		if (!m_currentScene->Initialize())
		{
			DV_LOG(Sokoban, err, "Failed to initialize scene.");
			m_nextSceneType = eSceneType::None;
			m_isSceneChangeRequested = false;
			return;
		}

		m_nextSceneType = eSceneType::None;
		m_isSceneChangeRequested = false;
	}

	void Sokoban::OnWindowEvent(const Dive::WindowEventData& data)
	{
		m_imgui->HandleWindowMessage(data);
	}
}