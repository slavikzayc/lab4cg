#include "application.hpp"
#include <stdexcept>


int Application::run(HINSTANCE instance) {
	if (window_.create(instance, SW_SHOWNORMAL)) {
		throw std::runtime_error("could not create window");
	}

	auto [width, height] = window_.getClientSize();

	renderer_.init(window_.getHandle(), width, height);

	MSG message;
	BOOL result;

	while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
		TranslateMessage(&message);
		DispatchMessage(&message);

		renderer_.render();
	}

	if (result == -1) {
		throw std::runtime_error("failed to GetMessage");
	}

	return static_cast<int>(message.wParam);
}