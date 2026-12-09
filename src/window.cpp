#include "window.hpp"
namespace {
	constexpr wchar_t class_name[] = L"OurWindowClass";
}

Window::~Window() {
	if (hwnd_) DestroyWindow(hwnd_);
}

bool Window::create(HINSTANCE instance, int showCommand) {
	

	WNDCLASSW windowClass{};

	windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	windowClass.hInstance = instance;
	windowClass.lpszClassName = class_name;
	windowClass.lpfnWndProc = Proc;

	if (!RegisterClass(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
		return false;
	}

	hwnd_ = CreateWindowExW(0, class_name, L"Title", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720, nullptr, nullptr, instance, nullptr);

	if (!hwnd_) {
		return false;
	}

	ShowWindow(hwnd_, showCommand);
}


LRESULT CALLBACK Window::Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
	switch (message)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	default:
		break;
	}


	return DefWindowProcW(window, message, wparam, lparam);
}

std::pair<size_t, size_t> Window::getClientSize() const {
	RECT rect{};

	if (!hwnd_ || !GetClientRect(hwnd_, &rect)) {
		return {};
	}
	return {
		rect.right - rect.left,
		rect.bottom - rect.top
	};
}