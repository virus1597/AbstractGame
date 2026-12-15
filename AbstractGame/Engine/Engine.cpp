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
#include <filesystem>
#include <fstream>
#include <Windows.h>

using namespace Engine;
using namespace Struct;
static std::filesystem::path getExecutableDir() {
    char buffer[MAX_PATH];
    GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    return std::filesystem::path(buffer).parent_path();
}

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


}
void Engine::CoreEngine::render()
{
    

}


void Engine::CoreEngine::StartEngine() {
    Render::RenderInstance::Get().RenderInit(); // Только база Vulkan
    Render::RenderInstance& RenderSystem = Render::RenderInstance::Get();
    // Загрузка ресурсов сцены:
    auto pipeline = RenderSystem.createPipeline(readFile((execDir / "Shaders/shader.vert.spv").string()), readFile((execDir / "Shaders/shader.frag.spv").string()));

    const std::vector<Render::Vertex> cubeVertices = {
        // Передняя грань (+Z)
        {{-0.5f, -0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
        {{ 0.5f, -0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
        {{ 0.5f,  0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f,  0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}},

        // Задняя грань (-Z)
        {{ 0.5f, -0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
        {{-0.5f, -0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
        {{-0.5f,  0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
        {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}},

        // Левая грань (-X)
        {{-0.5f, -0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
        {{-0.5f, -0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
        {{-0.5f,  0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f,  0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}},

        // Правая грань (+X)
        {{ 0.5f, -0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
        {{ 0.5f, -0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
        {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
        {{ 0.5f,  0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}},

        // Верхняя грань (+Y)
        {{-0.5f,  0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
        {{ 0.5f,  0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
        {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f,  0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}},

        // Нижняя грань (-Y)
        {{-0.5f, -0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
        {{ 0.5f, -0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
        {{ 0.5f, -0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f, -0.5f,  0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f}}
    };

    const std::vector<uint16_t> cubeIndices = {
         0,  1,  2,  2,  3,  0, // Передняя
         4,  5,  6,  6,  7,  4, // Задняя
         8,  9, 10, 10, 11,  8, // Левая
        12, 13, 14, 14, 15, 12, // Правая
        16, 17, 18, 18, 19, 16, // Верхняя
        20, 21, 22, 22, 23, 20  // Нижняя
    };

    auto mesh = RenderSystem.createMesh(cubeVertices, cubeIndices);
    auto tex = Render::RenderInstance::Get().createTexture((execDir / "Assets/textures/texture.png").string());
    if (tex.brokenBool) throw std::runtime_error("fuck");
    std::vector<Render::RenderObject> scene;
    scene.push_back({ &mesh, tex.brokenBool ? nullptr :  &tex, &pipeline, glm::scale(glm::mat4(1.0f), glm::vec3(2, 2, 2)) });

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
            scene[0].transform = glm::rotate(scene[0].transform, (float)fixedDt * glm::radians(15.0f), glm::vec3(0.0f, 0.0f, 1.0f));
            accumulator -= fixedDt;
        }

        float alpha = static_cast<float>(accumulator / fixedDt);

        
       

        Render::RenderInstance::Get().drawFrame(scene);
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