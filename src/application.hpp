#pragma once
#include <Windows.h>

#include "window.hpp"
#include "renderer.hpp"

class Application {
public:
	Application() = default;

	int run(HINSTANCE instance);

private:
	Window window_;
	Renderer renderer_;
};