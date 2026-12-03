#include "Core/Window.h"
#include "Core/LogManager.h"
#include "Utilities/StringUtils.h"
#include <assert.h>

namespace Dive
{
	LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		Window* window = nullptr;

		if (msg == WM_NCCREATE)
		{
			auto* createStruct = reinterpret_cast<CREATESTRUCT*>(lParam);
			window = reinterpret_cast<Window*>(createStruct->lpCreateParams);
			window->m_hWnd = hWnd;

			::SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
		}
		else
		{
			window = reinterpret_cast<Window*>(::GetWindowLongPtr(hWnd, GWLP_USERDATA));
		}

		if (window)
		{
			return window->HandleMessage(hWnd, msg, wParam, lParam);
		}

		return ::DefWindowProc(hWnd, msg, wParam, lParam);
	}

	Window::Window(int width, int height, const wchar_t* title)
	{
		DV_LOG(Window, info, "Initializing Win32 Window (Width: {}, Height: {})...", width, height);

		HINSTANCE hInstance = ::GetModuleHandle(nullptr);

		LPCWSTR className = L"WindowClass";

		WNDCLASSEX wc{};
		wc.style = 0;
		wc.hInstance = hInstance;
		wc.lpfnWndProc = WndProc;
		wc.cbClsExtra = 0;
		wc.cbWndExtra = 0;
		wc.hIcon = LoadIcon(nullptr, IDI_WINLOGO);
		wc.hIconSm = wc.hIcon;
		wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)::GetStockObject(GRAY_BRUSH);
		wc.lpszMenuName = nullptr;
		wc.lpszClassName = className;
		wc.cbSize = sizeof(WNDCLASSEX);

		if (!::RegisterClassEx(&wc))
		{
			DV_LOG(Window, err, "Failed to register window class.");
			return;
		}

		RECT rt = { 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
		::AdjustWindowRect(&rt, WS_OVERLAPPEDWINDOW, FALSE);

		m_hWnd = ::CreateWindowEx(
			0,
			className,
			title,
			WS_OVERLAPPEDWINDOW,
			CW_USEDEFAULT, CW_USEDEFAULT,
			rt.right - rt.left,
			rt.bottom - rt.top,
			nullptr, nullptr, hInstance,
			this
		);

		if (!m_hWnd)
		{
			DV_LOG(Window, err, "Failed to create window handle.");
			return;
		}

		::SetWindowLongPtr(m_hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

		::ShowWindow(m_hWnd, SW_SHOWNORMAL);
		::UpdateWindow(m_hWnd);
		::SetFocus(m_hWnd);

		DV_LOG(Window, info, "Win32 Window initialized successfully. (HWND: {})", static_cast<void*>(m_hWnd));
	}

	Window::~Window()
	{
		if (m_hWnd)
		{
			DV_LOG(Window, info, "Destroying Win32 Window (HWND: {})...", static_cast<void*>(m_hWnd));
			::DestroyWindow(m_hWnd);
			m_hWnd = nullptr;
			DV_LOG(Window, info, "Win32 Window destroyed successfully.");
		}
	}

	LRESULT Window::HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		WindowEventData data{};
		data.handle = hWnd;
		data.msg = static_cast<uint32_t>(msg);
		data.wParam = static_cast<uint64_t>(wParam);
		data.lParam = static_cast<uint64_t>(lParam);
		data.width = static_cast<float>(GetWidth());
		data.height = static_cast<float>(GetHeight());

		LRESULT result = 0;

		switch (msg)
		{
		case WM_CLOSE:
		case WM_DESTROY:
			m_shouldClose = true;
			::PostQuitMessage(0);
			result = 0;
			break;

		case WM_SIZE:
			if (wParam != SIZE_MINIMIZED)
			{
				const uint32_t newWidth = static_cast<uint32_t>(LOWORD(lParam));
				const uint32_t newHeight = static_cast<uint32_t>(HIWORD(lParam));

				if (newWidth > 0 && newHeight > 0)
				{
					data.width = static_cast<float>(newWidth);
					data.height = static_cast<float>(newHeight);
				}
			}
			result = ::DefWindowProc(hWnd, msg, wParam, lParam);
			break;

		case WM_EXITSIZEMOVE:
			data.width = static_cast<float>(GetWidth());
			data.height = static_cast<float>(GetHeight());
			result = ::DefWindowProc(hWnd, msg, wParam, lParam);
			break;

		default:
			result = ::DefWindowProc(hWnd, msg, wParam, lParam);
			break;
		}

		broadcastEvents(data);

		return result;
	}

	void Window::PollEvents()
	{
		MSG msg{};
		while (::PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT)
				m_shouldClose = true;

			::TranslateMessage(&msg);
			::DispatchMessageW(&msg);
		}
	}

	void Window::SetMessageCallback(LONG_PTR callBack) const
	{
		if (!::SetWindowLongPtr(m_hWnd, GWLP_WNDPROC, callBack))
		{
			DV_LOG(Window, err, "Failed to set window message callback (WndProc).");
			return;
		}
		DV_LOG(Window, info, "Window message callback successfully updated.");
	}

	bool Window::Resize(uint32_t width, uint32_t height) const
	{
		assert(m_hWnd);
		if (!m_hWnd || width == 0 || height == 0)
		{
			DV_LOG(Window, warn, "Invalid window resize arguments: {}x{}.", width, height);
			return false;
		}

		DV_LOG(Window, info, "Resizing window client area to {}x{}...", width, height);

		const DWORD style = static_cast<DWORD>(::GetWindowLongPtrW(m_hWnd, GWL_STYLE));
		const DWORD exStyle = static_cast<DWORD>(::GetWindowLongPtrW(m_hWnd, GWL_EXSTYLE));
		const BOOL hasMenu = (::GetMenu(m_hWnd) != nullptr) ? TRUE : FALSE;

		RECT rt{ 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
		::AdjustWindowRectEx(&rt, style, hasMenu, exStyle);

		const int outerWidth = rt.right - rt.left;
		const int outerHeight = rt.bottom - rt.top;

		const int screenWidth = ::GetSystemMetrics(SM_CXSCREEN);
		const int screenHeight = ::GetSystemMetrics(SM_CYSCREEN);
		const int posX = (screenWidth - outerWidth) / 2;
		const int posY = (screenHeight - outerHeight) / 2;

		if (!::SetWindowPos(m_hWnd, nullptr, posX, posY, outerWidth, outerHeight, SWP_NOZORDER | SWP_DRAWFRAME))
		{
			DV_LOG(Window, err, "Failed to resize window position/size.");
			return false;
		}

		return true;
	}

	uint32_t Window::GetWidth() const
	{
		assert(m_hWnd != 0);

		RECT rt{};
		::GetClientRect(m_hWnd, &rt);

		return static_cast<uint32_t>(rt.right - rt.left);
	}

	uint32_t Window::GetHeight() const
	{
		assert(m_hWnd != 0);

		RECT rt{};
		::GetClientRect(m_hWnd, &rt);

		return static_cast<uint32_t>(rt.bottom - rt.top);
	}

	bool Window::IsActive() const
	{
		return ::GetForegroundWindow() == m_hWnd;
	}

	void Window::Show() const
	{
		assert(m_hWnd != 0);
		::ShowWindow(m_hWnd, SW_SHOW);
		::SetForegroundWindow(m_hWnd);
		::SetFocus(m_hWnd);
	}

	void Window::Hide() const
	{
		assert(m_hWnd != 0);
		::ShowWindow(m_hWnd, SW_HIDE);
	}

	void Window::Close() const
	{
		assert(m_hWnd != 0);
		::PostQuitMessage(0);
	}

	bool Window::IsWindowed() const
	{
		assert(m_hWnd != 0);

		if ((GetWindowLong(m_hWnd, GWL_STYLE) & WS_POPUP))
			return false;

		RECT rt{};
		::GetClientRect(m_hWnd, &rt);

		return (::GetSystemMetrics(SM_CXSCREEN) != static_cast<int>(rt.right - rt.left)) ||
			(::GetSystemMetrics(SM_CYSCREEN) != static_cast<int>(rt.bottom - rt.top));
	}

	void Window::FullScreen() const
	{
		assert(m_hWnd != 0);

		if (IsWindowed())
		{
			DV_LOG(Window, info, "Switching window to FullScreen mode.");
			::SetWindowLong(m_hWnd, GWL_STYLE, WS_POPUP);
			::SetWindowPos(m_hWnd, HWND_TOP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
				SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
		}
	}

	void Window::Minimize() const
	{
		assert(m_hWnd != 0);
		if (!::IsIconic(m_hWnd))
		{
			DV_LOG(Window, info, "Minimizing window.");
			::ShowWindow(m_hWnd, SW_MINIMIZE);
		}
	}

	void Window::Maximize() const
	{
		assert(m_hWnd != 0);
		if (!::IsZoomed(m_hWnd))
		{
			DV_LOG(Window, info, "Maximizing window.");
			::ShowWindow(m_hWnd, SW_MAXIMIZE);
		}
	}

	void Window::SetWindowed(bool windowed) const
	{
		assert(m_hWnd != 0);

		LONG currentStyle = GetWindowLong(m_hWnd, GWL_STYLE);

		if (windowed)
		{
			LONG newStyle = WS_POPUP;
			if (currentStyle != newStyle)
			{
				::SetWindowLong(m_hWnd, GWL_STYLE, newStyle);
				::SetWindowPos(m_hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
			}
		}
		else
		{
			LONG newStyle = WS_OVERLAPPEDWINDOW;
			if (currentStyle != newStyle)
			{
				::SetWindowLong(m_hWnd, GWL_STYLE, newStyle);
				::SetWindowPos(m_hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
			}
		}
	}

	void Window::Restore() const
	{
		assert(m_hWnd != 0);
		if (::IsZoomed(m_hWnd))
			::ShowWindow(m_hWnd, SW_RESTORE);
	}

	bool Window::IsMaximize() const
	{
		assert(m_hWnd != 0);
		return ::IsZoomed(m_hWnd);
	}

	void Window::SetTitle(const std::string& title) const
	{
		auto newTitle = StringUtils::ToWString(title);
		::SetWindowText(m_hWnd, newTitle.c_str());
	}

	void Window::broadcastEvents(const WindowEventData& data)
	{
		m_windowEvent.Broadcast(data);

		const uint32_t width = static_cast<uint32_t>(data.width);
		const uint32_t height = static_cast<uint32_t>(data.height);

		switch (data.msg)
		{
			// 리사이즈 드래그 시작
		case WM_ENTERSIZEMOVE:
			m_isResizing = true;
			break;
		case WM_EXITSIZEMOVE:
			// 리사이즈 드래그 종료
			m_isResizing = false;
			if (width > 0 && height > 0)
			{
				m_resizedEvent.Broadcast(width, height);
			}
			break;
		case WM_SIZE:
			if (!m_isResizing)
			{
				m_resizedEvent.Broadcast(width, height);
			}
			break;
		}
	}
}