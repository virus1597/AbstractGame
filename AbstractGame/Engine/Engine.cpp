#pragma once
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>
#include <optional>
#include "Engine.h"
#include <vulkan/vulkan.h>
#include "Render/Render.h"
#include "Render/Window.hpp"

using namespace Engine;
using namespace Struct;


void Engine::CoreEngine::processInput()
{
}

void Engine::CoreEngine::update(float dt)
{


}
void Engine::CoreEngine::render()
{
    

}


void Engine::CoreEngine::StartEngine() {
    Render::RenderInstance::Get().RenderInit();
    

}

void Engine::CoreEngine::StopEngine()
{
    Render::RenderInstance::Get().cleanup();

    glfwDestroyWindow(mainWindow.second);

	glfwTerminate();
}