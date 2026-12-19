#pragma once
#include "Render.hpp"
#include "../Structures.hpp"
#include <vector>
#include <string>
#include <map>
using namespace Struct;
class WindowManager {
	std::map<uint8_t, GLFWwindow*> Windows;
private:
	WindowManager() = default;

public:
	WindowManager(const WindowManager&) = delete;
	WindowManager& operator=(const WindowManager&) = delete;
	static WindowManager& Get() {
		static WindowManager instance;
		return instance;
	}

	GLFWwindow* GetWindow(uint8_t index);

	std::pair<uint8_t, GLFWwindow*> CreateGLFWWindow(int resolution[2], std::string name, GLFWmonitor* monitor, GLFWwindow* Share);
};