#pragma once
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>
#include <optional>
#include "Engine.hpp"
#include <vulkan/vulkan.h>
#include <Window.hpp>
#include <filesystem>
#include <fstream>
#include <Windows.h>
#include <Input/Input.hpp>
using namespace Input;

using namespace Engine;
using namespace Struct;
static std::filesystem::path getExecutableDir() {
    char buffer[MAX_PATH];
    GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    return std::filesystem::path(buffer).parent_path();
}
Render::RenderInstance& RenderSystem = Render::RenderInstance::Get();
const std::filesystem::path execDir = getExecutableDir();

static std::vector<uint8_t> readFile(std::string filename) {


    std::ifstream file(execDir / filename, std::ios::ate | std::ios::binary);


    if (!file.is_open()) {
        throw std::runtime_error("Failed to open shader file: " + filename);
    }

    size_t fileSize = file.tellg();
    std::vector<uint8_t> buffer(fileSize);
    file.seekg(0);
    file.read((char*)buffer.data(), fileSize);
    file.close();
    return buffer;
}


void Engine::CoreEngine::processInput()
{
}

void Engine::CoreEngine::update(float dt)
{
    RenderSystem.RenderQueues.Translucent[0].transform.rotate(dt * 15, glm::vec3(1, 1, 1));
  
}



void Engine::CoreEngine::render(float frametime)
{
    lastFrameTime = frametime;
    Input::ExecuteKeyButtonCallbacks();
    Render::RenderInstance::Get().drawFrame();
}

void Engine::CoreEngine::StartEngine() {
    Render::RenderInstance::Get().RenderInit(); // Только база Vulkan
    Input::InputInit();
    Input::keyEvents[GLFW_KEY_W].push_back([&](KeyState Keystate) { if (Keystate.Action != GLFW_RELEASE) RenderSystem.MainCamera.position += RenderSystem.MainCamera.getFront() * lastFrameTime * MovementSpeed; });
    Input::keyEvents[GLFW_KEY_S].push_back([&](KeyState Keystate) { if (Keystate.Action != GLFW_RELEASE) RenderSystem.MainCamera.position += -RenderSystem.MainCamera.getFront() * lastFrameTime * MovementSpeed; });
    Input::keyEvents[GLFW_KEY_Q].push_back([&](KeyState Keystate) { if (Keystate.Action != GLFW_RELEASE) RenderSystem.MainCamera.rotateFree(0, 0, -1 * lastFrameTime * MovementSpeed); });
    Input::keyEvents[GLFW_KEY_E].push_back([&](KeyState Keystate) { if (Keystate.Action != GLFW_RELEASE) RenderSystem.MainCamera.rotateFree(0, 0, 1 * lastFrameTime * MovementSpeed); });
    Input::keyEvents[GLFW_KEY_A].push_back([&](KeyState Keystate) { if (Keystate.Action != GLFW_RELEASE)  RenderSystem.MainCamera.position += -RenderSystem.MainCamera.getRight() * lastFrameTime * MovementSpeed; });
    Input::keyEvents[GLFW_KEY_D].push_back([&](KeyState Keystate) { if (Keystate.Action != GLFW_RELEASE) RenderSystem.MainCamera.position += RenderSystem.MainCamera.getRight() * lastFrameTime * MovementSpeed; });
    Input::keyEvents[GLFW_KEY_LEFT_CONTROL].push_back([&](KeyState Keystate) { if (Keystate.Action != GLFW_RELEASE) RenderSystem.MainCamera.position += -RenderSystem.MainCamera.getUp() * lastFrameTime * MovementSpeed; });
    Input::keyEvents[GLFW_KEY_SPACE].push_back([&](KeyState Keystate) {if (Keystate.Action != GLFW_RELEASE) RenderSystem.MainCamera.position += RenderSystem.MainCamera.getUp() * lastFrameTime * MovementSpeed; });
    Input::keyEvents[GLFW_KEY_LEFT_SHIFT].push_back([&](KeyState Keystate) { if (Keystate.Action == GLFW_PRESS) MovementSpeed = MovementSpeed == 5 ? 15 : 5; });
    Input::keyEvents[GLFW_KEY_ESCAPE].push_back([&](KeyState Keystate) { if (Keystate.Action == GLFW_PRESS) {
        glfwSetInputMode(mainWindow.second, GLFW_CURSOR, glfwGetInputMode(mainWindow.second, GLFW_CURSOR) == GLFW_CURSOR_NORMAL ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    } });


    std::vector<Render::Vertex> cubeVertices = {
        // Передняя грань (+Z)
        {{-0.5f, -0.5f,  0.5f}, {0.3f, 0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
        {{ 0.5f, -0.5f,  0.5f}, {0.3f, 0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{ 0.5f,  0.5f,  0.5f}, {0.3f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f,  0.5f,  0.5f}, {0.3f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}},

        // Задняя грань (-Z)
        {{ 0.5f, -0.5f, -0.5f}, {0.70f, 0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
        {{-0.5f, -0.5f, -0.5f}, {0.70f, 0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{-0.5f,  0.5f, -0.5f}, {0.70f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}},
        {{ 0.5f,  0.5f, -0.5f}, {0.70f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}},

        // Левая грань (-X)
        {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.70f, 0.0f, 1.0f}, {0.0f, 1.0f}},
        {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.70f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{-0.5f,  0.5f,  0.5f}, {0.0f, 0.70f, 0.0f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f,  0.5f, -0.5f}, {0.0f, 0.70f, 0.0f, 1.0f}, {0.0f, 0.0f}},

        // Правая грань (+X)
        {{ 0.5f, -0.5f,  0.5f}, {0.0f, 0.30f, 0.0f, 1.0f}, {0.0f, 1.0f}},
        {{ 0.5f, -0.5f, -0.5f}, {0.0f, 0.30f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{ 0.5f,  0.5f, -0.5f}, {0.0f, 0.30f, 0.0f, 1.0f}, {1.0f, 0.0f}},
        {{ 0.5f,  0.5f,  0.5f}, {0.0f, 0.30f, 0.0f, 1.0f}, {0.0f, 0.0f}},

        // Верхняя грань (+Y)
        {{-0.5f,  0.5f,  0.5f}, {0.0f, 0.0f, 0.30f, 1.0f}, {0.0f, 1.0f}},
        {{ 0.5f,  0.5f,  0.5f}, {0.0f, 0.0f, 0.30f, 1.0f}, {1.0f, 1.0f}},
        {{ 0.5f,  0.5f, -0.5f}, {0.0f, 0.0f, 0.30f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f,  0.5f, -0.5f}, {0.0f, 0.0f, 0.30f, 1.0f}, {0.0f, 0.0f}},

        // Нижняя грань (-Y)
        {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, 0.70f, 1.0f}, {0.0f, 1.0f}},
        {{ 0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, 0.70f, 1.0f}, {1.0f, 1.0f}},
        {{ 0.5f, -0.5f,  0.5f}, {0.0f, 0.0f, 0.70f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f, 0.70f, 1.0f}, {0.0f, 0.0f}}
    };
    for (auto& vert : cubeVertices) {
        vert.color = glm::vec4(1, 1, 1, 0.8f);
    }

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

    std::vector<Render::Vertex> floorVert = {
        {{0.0f, 1.0f,  0.0f}, {1.0f, 1.0f, 1.0f, 0.50f}, {0.0f, 0.0f}},
        {{1.0f, 0.0f,  0.0f}, {1.0f, 1.0f, 1.0f, 0.50f}, {1.0f, 1.0f}},
        {{0.0f, 0.0f,  0.0f}, {1.0f, 1.0f, 1.0f, 0.50f}, {0.0f, 1.0f}},
        {{1.0f, 1.0f,  0.0f}, {1.0f, 1.0f, 1.0f, 0.50f}, {1.0f, 0.0f}},
    };

    for (auto& vert : floorVert) {
        vert.texCoord *= 8;
    }
    const std::vector<uint16_t> floorIndices = {
        0, 1, 2, 0, 3, 1,
        2, 1, 0, 1, 3, 0
    };
    Pipeline& MainPipe = RenderSystem.pipelines["Main"];
    Pipeline& TranslucentPipe = RenderSystem.pipelines["Translucent"];
    Pipeline& DPipe = RenderSystem.pipelines["2D"];
    auto mesh = RenderSystem.createMesh(cubeVertices, cubeIndices);
    auto mesh2 = RenderSystem.createMesh(floorVert, floorIndices);
    Texture tex = Render::RenderInstance::Get().createTexture((execDir / "Assets/textures/texture.png").string());
    Transform transform;
    transform.scale = glm::vec3(5, 5, 5);
    transform.position = glm::vec3(5, 5, 5);
    RenderSystem.RenderQueues.Translucent.push_back({ &mesh, tex.brokenBool ? nullptr :  nullptr, &TranslucentPipe, transform});

    Transform transform3;
    transform3.position = glm::vec3(2, 2, 2);
    transform3.scale = glm::vec3(2, 2, 2);
    RenderSystem.RenderQueues.Translucent.push_back({ &mesh2, tex.brokenBool ? nullptr : &tex, &DPipe, transform3 });

    Transform transform2;
    transform2.position = glm::vec3(-50, -50, -2);
    transform2.scale = glm::vec3(100, 100, 100);
    RenderSystem.RenderQueues.opaque.push_back({ &mesh2, tex.brokenBool ? nullptr : &tex, &MainPipe, transform2 });


    // Главный цикл движка:
    using Clock = std::chrono::steady_clock;

    // Фиксированный шаг логики/физики: 60 тиков в секунду (~0.01666 сек)
    const double fixedDt = 1.0 / Tick;
    double accumulator = 0.0;

    auto previousTime = Clock::now();

    while (!glfwWindowShouldClose(mainWindow.second)) {
        auto currentTime = Clock::now();
        double frameTime = std::chrono::duration<double>(currentTime - previousTime).count();
        previousTime = currentTime;

        if (frameTime > 0.25) {
            frameTime = 0.25;
        }

        accumulator += frameTime;

        glfwPollEvents();

        // 1. Фиксированный цикл логики и физики (всегда с одинаковым fixedDt)
        while (accumulator >= fixedDt) {
            update(fixedDt);
            
            
            accumulator -= fixedDt;
        }

        float alpha = static_cast<float>(accumulator / fixedDt);

        
       
        
        render(frameTime);
        if (FrameRate > 0.0) {
            const double targetSeconds = 1.0 / static_cast<double>(FrameRate);

            // Считаем прошедшее время сразу в секундах (double)
            double elapsedSeconds = std::chrono::duration<double>(Clock::now() - currentTime).count();

            if (elapsedSeconds < targetSeconds) {
                double remainingSeconds = targetSeconds - elapsedSeconds;

                // 1. Основное время усыпляем поток (оставляем 2 мс запаса)
                if (remainingSeconds > 0.002) {
                    std::this_thread::sleep_for(std::chrono::duration<double>(remainingSeconds - 0.002));
                }

                // 2. Оставшиеся ~2 мс дожидаемся точно в секундах
                while (std::chrono::duration<double>(Clock::now() - currentTime).count() < targetSeconds) {
                    std::this_thread::yield();
                }
            }
        }
    }

    vkDeviceWaitIdle(Device::LogicalDevice);
    RenderSystem.destroyMesh(mesh);
    RenderSystem.destroyTexture(tex);
    RenderSystem.cleanup();
    

}

void Engine::CoreEngine::StopEngine()
{
    Render::RenderInstance::Get().cleanup();

    glfwDestroyWindow(mainWindow.second);

	glfwTerminate();
}