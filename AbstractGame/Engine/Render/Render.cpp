#pragma once
#include "Render.h"
#include <Engine.h>
#include "Window.hpp"
#include "Devices.hpp"
using Clock = std::chrono::steady_clock;
using Duration = std::chrono::duration<double>;
using namespace Engine;

Engine::CoreEngine& Engineinst = Engine::CoreEngine::Get();
Engine::Logger& Log = Engine::Logger::Get();

void Render::RenderInstance::RenderInit() {
    if (!glfwInit()) throw "GLFW INIT ERROR";

    glfwSetErrorCallback((GLFWerrorfun)&Render::RenderInstance::Get().error_callback);

    if (glfwVulkanSupported() != GLFW_TRUE) return;

    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    Engineinst.mainWindow = WindowManager::Get().CreateWindow(Vec2(1920, 1080), "AbstractGameWindow", glfwGetPrimaryMonitor(), NULL);



    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "AbstractName";
    appInfo.applicationVersion = 1;
    appInfo.pEngineName = nullptr;
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_4;

    uint32_t ExtensionCount = 0;
    const char** extensionsRaw = glfwGetRequiredInstanceExtensions(&ExtensionCount);

    std::vector<const char*> extensions(extensionsRaw, extensionsRaw + ExtensionCount);

    VkInstanceCreateInfo InstanceInfo = {};
    InstanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    InstanceInfo.pApplicationInfo = &appInfo;
    InstanceInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    InstanceInfo.ppEnabledExtensionNames = extensions.data();
    VkInstance Instance = {};

    vkCreateInstance(&InstanceInfo, nullptr, &Instance);

    VkSurfaceKHR Surface = {};
    glfwCreateWindowSurface(Instance, Engineinst.mainWindow.second, nullptr, &Surface);


    Device::InitVideoDevices(Instance, Surface);


    VkSwapchainCreateInfoKHR SwapChainInfo{};
    SwapChainInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    SwapChainInfo.surface = Surface;
    SwapChainInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    SwapChainInfo.clipped = VK_TRUE;
    SwapChainInfo.oldSwapchain = VK_NULL_HANDLE;
    SwapChainInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    SwapChainInfo.imageArrayLayers = 1;
    bool equalfamilyidx = Device::GraphicsQueueFamilyIndex != Device::PresentQueueFamilyIndex;
    uint32_t QueueFamilyIndices[] = { Device::GraphicsQueueFamilyIndex, Device::PresentQueueFamilyIndex };
    if (equalfamilyidx) {
        SwapChainInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        SwapChainInfo.queueFamilyIndexCount = 2;
        SwapChainInfo.pQueueFamilyIndices = QueueFamilyIndices;
    }
    else {
        SwapChainInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }
    VkPresentModeKHR presentMode = VkPresentModeKHR::VK_PRESENT_MODE_FIFO_KHR;
    uint32_t PresentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(Device::VideoDevices[0], Surface, &PresentModeCount, nullptr);
    std::vector<VkPresentModeKHR> PresentModes(PresentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(Device::VideoDevices[0], Surface, &PresentModeCount, PresentModes.data());
    for (auto Present : PresentModes) {
        if (Present == VK_PRESENT_MODE_MAILBOX_KHR) {
            presentMode = VK_PRESENT_MODE_MAILBOX_KHR;
            break;
        }
    }
    SwapChainInfo.presentMode = presentMode;
    

    uint32_t FormatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(Device::VideoDevices[0], Surface, &PresentModeCount, nullptr);
    std::vector<VkSurfaceFormatKHR> SurfaceFormats(FormatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(Device::VideoDevices[0], Surface, &PresentModeCount, SurfaceFormats.data());

    VkSwapchainKHR swapChain;
    vkCreateSwapchainKHR(Device::LogicalDevice, &SwapChainInfo, nullptr, &swapChain);

    while (glfwWindowShouldClose(Engineinst.mainWindow.second) == false) {
        glfwPollEvents();
    }

    Engineinst.StopEngine();

}