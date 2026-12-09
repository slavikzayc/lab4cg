cmake_minimum_required(VERSION 3.20)

project(my_engine LANGUAGES CXX)

add_executable(
	my_engine
	src/main.cpp
	src/window.cpp
	src/window.hpp
	src/application.cpp
	src/application.hpp
	src/renderer.cpp
	src/renderer.hpp
 "src/window.cpp" "src/application.cpp" "src/renderer.cpp")


target_compile_features(my_engine PRIVATE cxx_std_20)

# winapi
target_compile_definitions(my_engine PRIVATE UNICODE _UNICODE NOMIMAX WIN32_LEAN_AND_MEAN)

target_link_libraries(my_engine PRIVATE user32 d3d12 dxgi)

# VS startup project
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT my_engine)