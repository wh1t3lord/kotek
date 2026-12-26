#include "../include/kotek_window_splash.h"

#if defined(KOTEK_USE_PLATFORM_LINUX)
	#include <cstdio>
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

#ifdef KOTEK_USE_PLATFORM_WINDOWS
	#include <CommCtrl.h>
	#include <Uxtheme.h>

	#pragma comment(lib, "comctl32.lib")
	#pragma comment(lib, "UxTheme.lib")

struct ktkPrivateImpl
{
	HWND m_p_hwnd = NULL;
	HWND m_p_progressbar = NULL;

	bool m_is_shutdown = false;
	bool m_is_show = false;
	bool m_is_failed_to_initialize = false;
};

LRESULT CALLBACK NativeWindowCallbackImplementation(
	HWND p_hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg)
	{
	case WM_CREATE:
	{
		break;
	}
	case WM_PAINT:
	{
		ktkWindowSplash* p_window = reinterpret_cast<ktkWindowSplash*>(
			GetWindowLongPtr(p_hwnd, GWLP_USERDATA));

		if (!p_window)
			break;

		int r = p_window->Get_TextColor()[0];
		int g = p_window->Get_TextColor()[1];
		int b = p_window->Get_TextColor()[2];

		RECT window_size;
		GetClientRect(p_hwnd, &window_size);

		int width = window_size.right;
		int height = window_size.bottom - (GetSystemMetrics(SM_CYVSCROLL) * 2);

		PAINTSTRUCT ps;
		HDC p_hdc = BeginPaint(p_hwnd, &ps);

		SetTextColor(p_hdc, RGB(r, g, b));
		SetBkMode(p_hdc, TRANSPARENT);
		TextOutA(p_hdc, 0, height, p_window->Get_Label(),
			strlen(p_window->Get_Label()));

		EndPaint(p_hwnd, &ps);
		ReleaseDC(p_hwnd, p_hdc);

		break;
	}
	case WM_ERASEBKGND:
	{
		HDC hdc = (HDC)(wparam);
		RECT rc;
		GetClientRect(p_hwnd, &rc);
		HBRUSH brush = CreateSolidBrush(RGB(0, 0, 0));
		FillRect(hdc, &rc, brush);
		DeleteObject(brush);

		break;
	}
	}

	return DefWindowProcA(p_hwnd, msg, wparam, lparam);
}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
struct ktkPrivateImpl
{
	GLFWwindow* m_p_window = nullptr;
	bool m_is_shutdown = false;
	bool m_is_show = false;
	bool m_is_failed_to_initialize = false;
};
#else
	#error provide implementation
#endif

ktkWindowSplash::ktkWindowSplash() :
	m_is_show{}, m_width{}, m_height{}, m_max_progress{}, m_current_progress{},
	m_p_private_impl{}, m_text_width{}, m_text_height{}, m_p_label{}
{
	this->m_p_current_color_text[0] = 255;
	this->m_p_current_color_text[1] = 255;
	this->m_p_current_color_text[2] = 255;
	this->m_p_private_impl = new ktkPrivateImpl();
}

ktkWindowSplash::~ktkWindowSplash()
{
	if (this->m_p_private_impl)
	{
		ktkPrivateImpl* p_impl =
			static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
#if defined(KOTEK_USE_PLATFORM_LINUX)
		if (p_impl && p_impl->m_p_window)
			glfwDestroyWindow(p_impl->m_p_window);
#endif
		delete p_impl;
		this->m_p_private_impl = nullptr;
	}
}

int ktkWindowSplash::Get_Width(void) const noexcept
{
	return this->m_width;
}

int ktkWindowSplash::Get_Height(void) const noexcept
{
	return this->m_height;
}

void ktkWindowSplash::Show(void) noexcept
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	if (this->m_p_private_impl)
	{
		ktkPrivateImpl* p_impl =
			static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

		if (p_impl)
		{
			ShowWindow(p_impl->m_p_hwnd, SW_NORMAL);
		}
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	if (p_impl && p_impl->m_p_window)
	{
		glfwShowWindow(p_impl->m_p_window);
		p_impl->m_is_show = true;
	}
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Hide(void) noexcept
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	if (this->m_p_private_impl)
	{
		ktkPrivateImpl* p_impl =
			static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

		if (p_impl)
		{
			ShowWindow(p_impl->m_p_hwnd, SW_HIDE);
			p_impl->m_is_show = false;
			p_impl->m_is_shutdown = true;
		}
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	if (p_impl)
	{
		if (p_impl->m_p_window)
			glfwHideWindow(p_impl->m_p_window);
		p_impl->m_is_show = false;
		p_impl->m_is_shutdown = true;
	}
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Create(int width, int height,
	unsigned char* p_raw_image_data, float* p_max_progress) noexcept
{
	this->m_width = width;
	this->m_height = height;

	if (this->m_width == -1 || this->m_height == -1)
	{
		this->Get_DisplaySize(&this->m_width, &this->m_height);
		this->m_width /= 2;
		this->m_height /= 2;
	}

	if (p_max_progress)
	{
		this->m_max_progress = *p_max_progress;
	}

	if (this->m_width > 0 && this->m_height > 0)
	{
		this->Create_Window(this->m_width, this->m_height);
	}
}

void ktkWindowSplash::Set_Text(
	const char* p_string, int* p_color_rgb_array) noexcept
{
	if (this->m_current_progress >= this->m_max_progress)
		return;

	if (p_string)
	{
		memset(this->m_p_label, 0, sizeof(this->m_p_label));

		const auto length = strlen(p_string);
		kun_kotek kun_ktk memory::memcpy(this->m_p_label, p_string,
			length < (sizeof(this->m_p_label) - 1)
				? length : (sizeof(this->m_p_label) - 1));
	}

	if (p_color_rgb_array)
	{
		kun_kotek kun_ktk memory::memcpy(
			this->m_p_current_color_text, p_color_rgb_array, sizeof(int) * 3);
	}

#ifdef KOTEK_USE_PLATFORM_WINDOWS
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

	if (p_impl)
	{
		RECT client_size;
		GetClientRect(p_impl->m_p_hwnd, &client_size);

		client_size.bottom -= GetSystemMetrics(SM_CYVSCROLL);

		InvalidateRect(p_impl->m_p_hwnd, &client_size, TRUE);
		UpdateWindow(p_impl->m_p_hwnd);
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	if (p_impl && p_impl->m_p_window)
		glfwSetWindowTitle(p_impl->m_p_window, this->m_p_label);
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Set_Progress(float progress) noexcept
{
	this->m_current_progress =
		progress < 0.0f ? this->m_max_progress : progress;

#ifdef KOTEK_USE_PLATFORM_WINDOWS
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

	if (p_impl)
	{
		SendMessage(
			p_impl->m_p_progressbar, PBM_SETPOS, (UINT)this->m_max_progress, 0);
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	if (p_impl && p_impl->m_p_window)
	{
		char title[160] = {};
		std::snprintf(title, sizeof(title), "%s [%.0f/%.0f]", this->m_p_label,
			this->m_current_progress, this->m_max_progress);
		glfwSetWindowTitle(p_impl->m_p_window, title);
	}
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Set_Progress(void) noexcept
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

	if (p_impl)
	{
		if (this->m_current_progress < this->m_max_progress)
		{
			SendMessage(p_impl->m_p_progressbar, PBM_STEPIT, 0, 0);
			this->m_current_progress += 1.0f;

			char buffer[16]{};
			sprintf_s(buffer, "%f\n", this->m_current_progress);
			OutputDebugStringA(buffer);
		}
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	if (this->m_current_progress < this->m_max_progress)
	{
		this->m_current_progress += 1.0f;
		this->Set_Progress(this->m_current_progress);
	}
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Update() noexcept
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS

	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

	if (p_impl)
	{
		if (p_impl->m_is_shutdown)
		{
			return;
		}
	}

	MSG msg;

	// Main-thread splash creation performs one non-blocking poll. Progress and
	// text updates use UpdateWindow/SendMessage directly, so an infinite message
	// loop here would deadlock engine initialization.
	if (PeekMessage(&msg, NULL, NULL, NULL, PM_REMOVE))
	{
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}

	if (p_impl && !p_impl->m_is_show && IsWindowVisible(p_impl->m_p_hwnd))
	{
		p_impl->m_is_show = true;
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	if (p_impl && p_impl->m_p_window)
	{
		glfwPollEvents();
		if (glfwWindowShouldClose(p_impl->m_p_window))
		{
			p_impl->m_is_show = false;
			p_impl->m_is_shutdown = true;
		}
	}
#else
	#error provide implementation
#endif
}

bool ktkWindowSplash::Is_Initialized(void) const noexcept
{
	if (this->m_p_private_impl)
	{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
		ktkPrivateImpl* p_impl =
			static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

		if (p_impl)
		{
			return (p_impl->m_p_hwnd && p_impl->m_p_progressbar) ||
				(p_impl->m_is_failed_to_initialize);
		}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
		ktkPrivateImpl* p_impl =
			static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
		return p_impl &&
			(p_impl->m_p_window || p_impl->m_is_failed_to_initialize);
#else
	#error provide implementation
#endif
	}

	return true;
}

const int* ktkWindowSplash::Get_TextColor(void) const noexcept
{
	return this->m_p_current_color_text;
}

float ktkWindowSplash::Get_TextOffsetWidth(void) const noexcept
{
	return this->m_text_width;
}

float ktkWindowSplash::Get_TextOffsetHeight(void) const noexcept
{
	return this->m_text_height;
}

const char* ktkWindowSplash::Get_Label(void) const noexcept
{
	return this->m_p_label;
}

bool ktkWindowSplash::Is_Show() const noexcept
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

	if (p_impl)
	{
		return p_impl->m_is_show || p_impl->m_is_failed_to_initialize;
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	return p_impl &&
		(p_impl->m_is_show || p_impl->m_is_failed_to_initialize);
#else
	#error provide implementation
#endif

	return true;
}

void* ktkWindowSplash::Get_Impl() const noexcept
{
	return this->m_p_private_impl;
}

void ktkWindowSplash::Create_Window(int width, int height)
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	this->Create_Windows(width, height);
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	this->Create_Linux();
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Create_Windows(int width, int height)
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	double windows_version = -1.0;
	OSVERSIONINFOEXW osInfo;
	{
		typedef void(WINAPI * RtlGetVersion_FUNC)(OSVERSIONINFOEXW*);

		RtlGetVersion_FUNC RtlGetVersion;
		HMODULE p_dll = GetModuleHandleA("ntdll");

		*(FARPROC*)&RtlGetVersion = GetProcAddress(p_dll, "RtlGetVersion");

		if (NULL != RtlGetVersion)
		{
			osInfo.dwOSVersionInfoSize = sizeof(osInfo);
			RtlGetVersion(&osInfo);
			windows_version = (double)osInfo.dwMajorVersion;
		}
	}

	if (windows_version < 0.0)
	{
		this->Failed();
		return;
	}

	HMODULE p_user32 = GetModuleHandleA("user32");

	// Resolve DPI APIs dynamically: their imports are unavailable on older
	// systems, including Windows XP, even when the runtime branch is not taken.
	// Windows 10 1703 or Greater
	if (osInfo.dwMajorVersion >= 10 && osInfo.dwBuildNumber >= 15063)
	{
		typedef BOOL(WINAPI * SetProcessDpiAwarenessContext_FUNC)(HANDLE);
		SetProcessDpiAwarenessContext_FUNC p_set_dpi_awareness_context = NULL;
		if (p_user32)
			*(FARPROC*)&p_set_dpi_awareness_context =
				GetProcAddress(p_user32, "SetProcessDpiAwarenessContext");
		if (p_set_dpi_awareness_context)
			p_set_dpi_awareness_context(reinterpret_cast<HANDLE>(-4));
	}
	// Windows 8.1 or Greater
	else if (osInfo.dwMajorVersion >= 6 && osInfo.dwBuildNumber >= 9600 &&
		osInfo.dwBuildNumber <= 14393)
	{
		typedef HRESULT(WINAPI * SetProcessDpiAwareness_FUNC)(int);
		HMODULE p_shcore = LoadLibraryA("shcore.dll");
		SetProcessDpiAwareness_FUNC p_set_dpi_awareness = NULL;
		if (p_shcore)
			*(FARPROC*)&p_set_dpi_awareness =
				GetProcAddress(p_shcore, "SetProcessDpiAwareness");
		if (p_set_dpi_awareness)
			p_set_dpi_awareness(2); // PROCESS_PER_MONITOR_DPI_AWARE
		if (p_shcore)
			FreeLibrary(p_shcore);
	}
	// Windows Vista or Greater
	else if (osInfo.dwMajorVersion >= 6 && osInfo.dwBuildNumber >= 6000 &&
		osInfo.dwBuildNumber <= 9200)
	{
		typedef BOOL(WINAPI * SetProcessDPIAware_FUNC)(void);
		SetProcessDPIAware_FUNC p_set_dpi_aware = NULL;
		if (p_user32)
			*(FARPROC*)&p_set_dpi_aware =
				GetProcAddress(p_user32, "SetProcessDPIAware");
		if (p_set_dpi_aware)
			p_set_dpi_aware();
	}

	const char p_class_name[] = "Splash window";

	WNDCLASSA wc = {};

	wc.lpfnWndProc = NativeWindowCallbackImplementation;
	wc.hInstance = GetModuleHandleA(NULL);
	wc.lpszClassName = p_class_name;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);

	RegisterClassA(&wc);

	int x, y;
	this->Center_Window(width, height, x, y);

	RECT size_window = {x, y, width, height};
	AdjustWindowRectEx(&size_window, WS_POPUP | WS_VISIBLE, FALSE,
		WS_EX_TOPMOST | WS_EX_TOOLWINDOW);

	HWND p_hwnd = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
		p_class_name, NULL, WS_POPUP | WS_VISIBLE, x, y, width, height, NULL,
		NULL, GetModuleHandleA(NULL), NULL);
	if (!p_hwnd)
	{
		this->Failed();
		return;
	}

	SetWindowLongPtrA(p_hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

	KOTEK_ASSERT(p_hwnd, "failed to create splash window!");
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	if (p_hwnd && p_impl)
	{
		p_impl->m_p_hwnd = p_hwnd;

		if (this->m_max_progress > 0.0f)
		{
			InitCommonControls();

			RECT window_size;
			GetClientRect(p_hwnd, &window_size);

			int width = window_size.right;
			int height = window_size.bottom;

			int progress_bar_default_size_y = GetSystemMetrics(SM_CYVSCROLL);

			HWND p_hwnd_progress_bar = CreateWindowEx(0, PROGRESS_CLASS,
				(LPTSTR)NULL, WS_CHILD | WS_VISIBLE, window_size.left,
				window_size.bottom - progress_bar_default_size_y,
				window_size.right, progress_bar_default_size_y, p_hwnd, NULL,
				GetModuleHandleA(NULL), NULL);

			if (!p_hwnd_progress_bar)
			{
				this->Failed();
				return;
			}

			SetWindowTheme(p_hwnd_progress_bar, TEXT(""), TEXT(""));
			SendMessage(
				p_hwnd_progress_bar, PBM_SETBARCOLOR, 0, RGB(225, 15, 15));
			SendMessage(p_hwnd_progress_bar, PBM_SETBKCOLOR, 0, RGB(0, 0, 0));
			SendMessage(p_hwnd_progress_bar, PBM_SETSTEP, 1, 0);
			long style = GetWindowLong(p_hwnd_progress_bar, GWL_EXSTYLE);
			style &= ~WS_EX_STATICEDGE;
			SetWindowLong(p_hwnd_progress_bar, GWL_EXSTYLE, style);
			UpdateWindow(p_hwnd_progress_bar);

			SendMessage(p_hwnd_progress_bar, PBM_SETRANGE, 0,
				MAKELONG(0, int(this->m_max_progress)));

			p_impl->m_p_progressbar = p_hwnd_progress_bar;
		}
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	// The platform-independent entry point calls Create_Linux instead.
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Create_Linux()
{
#if defined(KOTEK_USE_PLATFORM_LINUX)
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	if (!p_impl || p_impl->m_p_window)
		return;

	if (!glfwInit())
	{
		this->Failed();
		return;
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
	glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);

	int x = 0;
	int y = 0;
	this->Center_Window(this->m_width, this->m_height, x, y);
	const char* p_title = this->m_p_label[0] ? this->m_p_label : "Kotek Engine";
	p_impl->m_p_window = glfwCreateWindow(
		this->m_width, this->m_height, p_title, nullptr, nullptr);
	if (!p_impl->m_p_window)
	{
		this->Failed();
		return;
	}

	glfwSetWindowPos(p_impl->m_p_window, x, y);
	glfwShowWindow(p_impl->m_p_window);
	p_impl->m_is_show = true;
	this->Set_Progress(this->m_current_progress);
#endif
}

void ktkWindowSplash::Create_MacOS() {}

void ktkWindowSplash::Create_Android() {}

void ktkWindowSplash::Center_Window(int width, int height, int& x, int& y)
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	if (this->m_p_private_impl)
	{
		ktkPrivateImpl* p_impl =
			static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

		if (p_impl)
		{
			int display_width{-1};
			int display_height{-1};

			this->Get_DisplaySize(&display_width, &display_height);

			//	SetWindowPos(p_impl->m_p_hwnd, HWND_TOPMOST,
			//		display_width / 2 - width / 2,
			//		display_height / 2 - height / 2, width, height,
			// SWP_HIDEWINDOW);
			x = display_width / 2 - width / 2;
			y = display_height / 2 - height / 2;
		}
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	int display_width = -1;
	int display_height = -1;
	this->Get_DisplaySize(&display_width, &display_height);
	if (display_width > 0 && display_height > 0)
	{
		x = display_width / 2 - width / 2;
		y = display_height / 2 - height / 2;
	}
	else
	{
		x = 0;
		y = 0;
	}
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Get_DisplaySize(int* p_width, int* p_height)
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	if (p_width && p_height)
	{
		DEVMODEA info;
		BOOL status = EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &info);

		if (!status)
		{
			*p_width = -1;
			*p_height = -1;
			return;
		}

		*p_width = info.dmPelsWidth;
		*p_height = info.dmPelsHeight;
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	if (!p_width || !p_height)
		return;
	if (!glfwInit())
	{
		*p_width = -1;
		*p_height = -1;
		return;
	}
	GLFWmonitor* p_monitor = glfwGetPrimaryMonitor();
	const GLFWvidmode* p_mode = p_monitor
		? glfwGetVideoMode(p_monitor) : nullptr;
	if (!p_mode)
	{
		*p_width = -1;
		*p_height = -1;
		return;
	}
	*p_width = p_mode->width;
	*p_height = p_mode->height;
#else
	#error provide implementation
#endif
}

void ktkWindowSplash::Failed()
{
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);

	if (p_impl)
	{
		p_impl->m_is_failed_to_initialize = true;
	}
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	ktkPrivateImpl* p_impl =
		static_cast<ktkPrivateImpl*>(this->m_p_private_impl);
	if (p_impl)
		p_impl->m_is_failed_to_initialize = true;
#else
	#error provide implementation
#endif
}

KOTEK_END_NAMESPACE_CORE KOTEK_END_NAMESPACE_KOTEK
