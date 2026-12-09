#pragma once

#include <Windows.h>
#include <utility>

class Window {
public:
	Window() = default;
	~Window();

	Window(const Window&) = delete;
	Window operator=(const Window&) = delete;

	bool create(HINSTANCE instance, int showCommand);

	HWND getHandle() const { return hwnd_; }

	std::pair<size_t, size_t> getClientSize() const;

private:

	static LRESULT CALLBACK Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

	HWND hwnd_ = nullptr;
};