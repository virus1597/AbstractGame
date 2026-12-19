#pragma once
#include "Window.hpp"
#include "Render.hpp"
using namespace Struct;
GLFWwindow* WindowManager::GetWindow(uint8_t index)
{
	return Windows[index];
}
std::pair<uint8_t, GLFWwindow*> WindowManager::CreateGLFWWindow(int resolution[2], std::string name, GLFWmonitor* monitor, GLFWwindow* Share) {
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	GLFWwindow* window = glfwCreateWindow(resolution[0], resolution[1], name.c_str(), NULL, NULL);
	int index = Windows.size();
	Windows[index] = window;

	glfwSetFramebufferSizeCallback(window, Render::RenderInstance::framebufferResizeCallback);
	
	return {index, window};
}