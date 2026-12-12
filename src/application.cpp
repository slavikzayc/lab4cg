#include "application.hpp"
#include <stdexcept>
#include <chrono>


int Application::run(HINSTANCE instance) {
	if (window_.create(instance, SW_SHOWNORMAL)) {
		throw std::runtime_error("could not create window");
	}

	auto [width, height] = window_.getClientSize();

	renderer_.init(window_.getHandle(), width, height);

	auto start = std::chrono::steady_clock::now();

	MSG message;
	while (true){
		while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
			double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start);
			if (message.message == WM_QUIT) {
				return static_cast<int>(message.wParam);
			}
			TranslateMessage(&message);
			DispatchMessage(&message);

			renderer_.render();
		}
	}
	

	if (result == -1) {
		throw std::runtime_error("failed to GetMessage");
	}

	return static_cast<int>(message.wParam);
}