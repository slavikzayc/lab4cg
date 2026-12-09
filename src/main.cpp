#include <iostream>
#include "window.hpp"

#include <windows.h>
#include "application.hpp"



int main() {
	HINSTANCE instance = GetModuleHandleW(nullptr);

	Application app;

	try{
		app.run(instance);
	}
	catch(const std::exception& err) {
		std::cerr << err.what() << std::endl;
		MessageBoxA(nullptr, err.what(), "Fatal!", MB_OK | MB_ICONERROR);
	}
	catch (...) {
		std::cerr << "Unexpected error" << std::endl;
	}
	

	

	
}