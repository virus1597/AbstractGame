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
	glfwSetMouseButtonCallback(EngineInstance.mainWindow.second, mouse_button_callback);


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
	int Cursor = glfwGetInputMode(EngineInstance.mainWindow.second, GLFW_CURSOR);
	if (Cursor == GLFW_CURSOR_DISABLED || (Cursor == GLFW_CURSOR_NORMAL && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)) {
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

	std::vector<Render::Vertex> cubeVertices = {
		// Передняя грань (+Z)
		{ { -0.5f, -0.5f,  0.5f },{ 0.3f, 0.0f, 0.0f, 1.0f },{ 0.0f, 1.0f } },
		{ { 0.5f, -0.5f,  0.5f },{ 0.3f, 0.0f, 0.0f, 1.0f },{ 1.0f, 1.0f } },
		{ { 0.5f,  0.5f,  0.5f },{ 0.3f, 0.0f, 0.0f, 1.0f },{ 1.0f, 0.0f } },
		{ { -0.5f,  0.5f,  0.5f },{ 0.3f, 0.0f, 0.0f, 1.0f },{ 0.0f, 0.0f } },

		// Задняя грань (-Z)
		{ { 0.5f, -0.5f, -0.5f },{ 0.70f, 0.0f, 0.0f, 1.0f },{ 0.0f, 1.0f } },
		{ { -0.5f, -0.5f, -0.5f },{ 0.70f, 0.0f, 0.0f, 1.0f },{ 1.0f, 1.0f } },
		{ { -0.5f,  0.5f, -0.5f },{ 0.70f, 0.0f, 0.0f, 1.0f },{ 1.0f, 0.0f } },
		{ { 0.5f,  0.5f, -0.5f },{ 0.70f, 0.0f, 0.0f, 1.0f },{ 0.0f, 0.0f } },

		// Левая грань (-X)
		{ { -0.5f, -0.5f, -0.5f },{ 0.0f, 0.70f, 0.0f, 1.0f },{ 0.0f, 1.0f } },
		{ { -0.5f, -0.5f,  0.5f },{ 0.0f, 0.70f, 0.0f, 1.0f },{ 1.0f, 1.0f } },
		{ { -0.5f,  0.5f,  0.5f },{ 0.0f, 0.70f, 0.0f, 1.0f },{ 1.0f, 0.0f } },
		{ { -0.5f,  0.5f, -0.5f },{ 0.0f, 0.70f, 0.0f, 1.0f },{ 0.0f, 0.0f } },

		// Правая грань (+X)
		{ { 0.5f, -0.5f,  0.5f },{ 0.0f, 0.30f, 0.0f, 1.0f },{ 0.0f, 1.0f } },
		{ { 0.5f, -0.5f, -0.5f },{ 0.0f, 0.30f, 0.0f, 1.0f },{ 1.0f, 1.0f } },
		{ { 0.5f,  0.5f, -0.5f },{ 0.0f, 0.30f, 0.0f, 1.0f },{ 1.0f, 0.0f } },
		{ { 0.5f,  0.5f,  0.5f },{ 0.0f, 0.30f, 0.0f, 1.0f },{ 0.0f, 0.0f } },

		// Верхняя грань (+Y)
		{ { -0.5f,  0.5f,  0.5f },{ 0.0f, 0.0f, 0.30f, 1.0f },{ 0.0f, 1.0f } },
		{ { 0.5f,  0.5f,  0.5f },{ 0.0f, 0.0f, 0.30f, 1.0f },{ 1.0f, 1.0f } },
		{ { 0.5f,  0.5f, -0.5f },{ 0.0f, 0.0f, 0.30f, 1.0f },{ 1.0f, 0.0f } },
		{ { -0.5f,  0.5f, -0.5f },{ 0.0f, 0.0f, 0.30f, 1.0f },{ 0.0f, 0.0f } },

		// Нижняя грань (-Y)
		{ { -0.5f, -0.5f, -0.5f },{ 0.0f, 0.0f, 0.70f, 1.0f },{ 0.0f, 1.0f } },
		{ { 0.5f, -0.5f, -0.5f },{ 0.0f, 0.0f, 0.70f, 1.0f },{ 1.0f, 1.0f } },
		{ { 0.5f, -0.5f,  0.5f },{ 0.0f, 0.0f, 0.70f, 1.0f },{ 1.0f, 0.0f } },
		{ { -0.5f, -0.5f,  0.5f },{ 0.0f, 0.0f, 0.70f, 1.0f },{ 0.0f, 0.0f } }
	};

	const std::vector<uint16_t> cubeIndices = {
		 0,  1,  2,  2,  3,  0, // Передняя
		 4,  5,  6,  6,  7,  4, // Задняя
		 8,  9, 10, 10, 11,  8, // Левая
		12, 13, 14, 14, 15, 12, // Правая
		16, 17, 18, 18, 19, 16, // Верхняя
		20, 21, 22, 22, 23, 20,

		2,  1,  0,  0,  3,  2, // Передняя
		6,  5,  4,  4,  7,  6, // Задняя
		10,  9, 8, 8, 11,  10, // Левая
		14, 13, 12, 12, 15, 14, // Правая
		18, 17, 16, 16, 19, 18, // Верхняя
		22, 21, 20, 20, 23, 22  // Нижняя
	};

	if (button == GLFW_MOUSE_BUTTON_LEFT) {
		Render::RenderInstance::Get().createMesh(cubeVertices, cubeIndices);
	}
}
