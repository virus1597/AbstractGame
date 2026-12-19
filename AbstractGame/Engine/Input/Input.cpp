#pragma once
#include <Input/Input.hpp>
#include <Engine.hpp> 
using namespace Input;
Engine::CoreEngine& EngineInstance = Engine::CoreEngine::Get();
Render::RenderInstance& RenderInstance = Render::RenderInstance::Get();

void Input::InputInit()
{
	double cursorpos[2] = {0,0};
	glfwGetCursorPos(EngineInstance.mainWindow.second, &cursorpos[0], &cursorpos[1]);
	lastCursorPos = { cursorpos[0], cursorpos[1] };

	glfwSetKeyCallback(Engine::CoreEngine::Get().mainWindow.second, key_callback);
	glfwSetInputMode(EngineInstance.mainWindow.second, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetCursorPosCallback(EngineInstance.mainWindow.second, cursor_position_callback);


}


void Input::key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (keyEvents.contains(key))  keyStates[key] = KeyState{ (uint32_t)action, (uint32_t)mods };
}

void Input::ExecuteKeyButtonCallbacks()
{
	for (auto it = keyEvents.begin(); it != keyEvents.end(); ) {
		if (it->second.empty()) {
			keyStates.erase(it->first);
			it = keyEvents.erase(it);
			continue;
		}

		auto stateIt = keyStates.find(it->first);
		if (stateIt != keyStates.end() && stateIt->second.Action != GLFW_RELEASE) {
			for (auto& func : it->second) {
				func(stateIt->second);
			}

			// Сбрасываем однократное нажатие (PRESS) в удержание (REPEAT),
			// чтобы проверка Action == GLFW_PRESS сработала только 1 кадр
			if (stateIt->second.Action == GLFW_PRESS) {
				stateIt->second.Action = GLFW_REPEAT;
			}
		}

		++it;
	}
}


void Input::cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
	if (glfwGetInputMode(EngineInstance.mainWindow.second, GLFW_CURSOR) == GLFW_CURSOR_DISABLED) {
		glm::vec2 move = (lastCursorPos - glm::vec2(xpos, ypos)) * EngineInstance.MouseSensitivity;
		Render::RenderInstance::Get().MainCamera.rotateConstrained(move.x, move.y);
	}
	lastCursorPos = glm::vec2(xpos, ypos);
}

void Input::cursor_enter_callback(GLFWwindow* window, int entered)
{
}

void Input::mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
}
