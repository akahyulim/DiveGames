#include "Application.h"
#include "../Scene/PlayScene.h"

#include "Core/Window.h"
#include "Core/LogManager.h"
#include "Graphics/Graphics.h"
#include "Graphics/TextureManager.h"
#include "Rendering/Renderer2D.h"
#include "Input/Input.h"
#include "Audio/Audio.h"
#include "UI/ImGuiManager.h"
#include "Utilities/Timer.h"

namespace Vsl
{
	namespace
	{
		constexpr uint32_t DEFAULT_WIDTH = 1280;
		constexpr uint32_t DEFAULT_HEIGHT = 720;

		void ShowFatalMessageBox([[maybe_unused]] HWND hWnd, [[maybe_unused]] const wchar_t* message)
		{
#if !defined(_DEBUG)
			::MessageBox(hWnd, message, L"Fatal Error", MB_ICONERROR | MB_OK);
#endif
		}
	}

	Application::Application()
	{
		CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	}

	Application::~Application()
	{
		CoUninitialize();
	}

	bool Application::Setup()
	{
		Dive::LogManager::SetFilename("Vampire Survivors-Like.log");
		DV_LOG(Application, info, "Vampire Survivors-Like 셋업 시작");

		m_window = std::make_unique<Dive::Window>(DEFAULT_WIDTH, DEFAULT_HEIGHT, L"Vampire Survivors-Like");
		if (!m_window || !m_window->GetWindowHandle())
			return false;

		m_graphics = std::make_unique<Dive::Graphics>(m_window.get());
		if (!m_graphics || !m_graphics->IsValid())
			return false;

		Dive::TextureManager::Get().Initialize(m_graphics.get());

		m_imGuiMng = std::make_unique<Dive::ImGuiManager>(m_graphics.get());
		m_imGuiMng->AddFontFromFile("bold_18", "Assets/Fonts/NanumBarunGothicBold.ttf", 18);
		m_imGuiMng->AddFontFromFile("bold_36", "Assets/Fonts/NanumBarunGothicBold.ttf", 36);

		m_renderer = std::make_unique<Dive::Renderer2D>(m_graphics.get());
		m_input = std::make_unique<Dive::Input>(m_window->GetWindowHandle());

		m_audio = std::make_unique<Dive::Audio>();
		if (!m_audio->Initialize())
			return false;

		m_timer = std::make_unique<Dive::Timer>();

		if (!m_imGuiMng || !m_renderer || !m_input || !m_timer)
			return false;

		m_window->GetResizedEvent().AddMember(&Dive::Graphics::ResizeBackbuffer, *m_graphics);
		m_window->GetResizedEvent().AddMember(&Dive::Renderer2D::OnResize, *m_renderer);
		m_window->GetResizedEvent().AddMember(&Application::OnResize, *this);
		m_window->GetWindowEvent().Add([&](const Dive::WindowEventData& data) { OnWindowEvent(data); });

		DV_LOG(Application, info, "Vampire Survivors-Like 셋업 성공");

		return true;
	}

	bool Application::Start()
	{
		m_camera.SetViewportSize(static_cast<float>(DEFAULT_WIDTH), static_cast<float>(DEFAULT_HEIGHT));
		
		GameContext context;
		context.app = this;
		context.window = m_window.get();
		context.renderer = m_renderer.get();
		context.input = m_input.get();
		context.audio = m_audio.get();
		context.imGuiMng = m_imGuiMng.get();
		
		m_playScene = std::make_unique<PlayScene>(context);
		if (!m_playScene->Initialize())
			return false;

		return true;
	}

	void Application::Stop()
	{
		DV_LOG(Application, info, "서브 시스템 셧다운 시작...");

		if (m_playScene)
		{
			m_playScene.reset();
		}

		if (m_imGuiMng)
		{
			m_imGuiMng.reset();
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

		DV_LOG(Application, info, "서브 시스템 셧다운 성공");

		Dive::LogManager::Shutdown();
	}

	int Application::Run()
	{
		if (!Setup())
		{
			DV_LOG(Application, err, "초기화 중 오류 발생");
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

			auto dt = m_timer->GetDeltaTime();
	
			if (m_playScene)
				m_playScene->Update(dt);

			{
				m_renderer->BeginScene(m_camera);

				if (m_playScene)
					m_playScene->Render();

				m_renderer->EndScene();
			}

			if (m_imGuiMng->IsVisible())
			{
				m_imGuiMng->Begin();
				{
					if (m_playScene)
						m_playScene->RenderUI();
				}
				m_imGuiMng->End();
			}

			m_graphics->SwapBuffers();
		}

		Stop();

		return 0;
	}

	void Application::OnResize(uint32_t width, uint32_t height)
	{
		if (width == 0 || height == 0)
			return;

		const float w = static_cast<float>(width);
		const float h = static_cast<float>(height);

		m_camera.SetViewportSize(w, h);
		if (m_playScene)
			m_playScene->OnResize(w, h);
	}

	void Application::OnWindowEvent(const Dive::WindowEventData& data)
	{
		m_imGuiMng->HandleWindowMessage(data);
	}
}