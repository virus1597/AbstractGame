#pragma once
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>
#include <functional>
#include <map>
namespace Input {

	inline glm::vec2 lastCursorPos;
	void InputInit();
	struct KeyState {
		uint32_t Action;
		uint32_t Mods;
	};

	inline std::map<int, std::vector<std::function<void(KeyState keystate)>>> keyEvents;
	inline std::map<int, KeyState> keyStates;

	void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
	void ExecuteKeyButtonCallbacks();
	void cursor_position_callback(GLFWwindow* window, double xpos, double ypos);
	void cursor_enter_callback(GLFWwindow* window, int entered);
	void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
};