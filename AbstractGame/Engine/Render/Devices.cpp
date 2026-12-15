#pragma once
#include "Devices.hpp"
#include <set>



void Device::InitVideoDevices(VkInstance Instance, VkSurfaceKHR Surface) {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(Instance, &deviceCount, nullptr);
    Device::VideoDevices = std::vector<VkPhysicalDevice>(deviceCount);
    vkEnumeratePhysicalDevices(Instance, &deviceCount, Device::VideoDevices.data());

    vkGetPhysicalDeviceProperties(Device::VideoDevices[0], &Device::DeviceProperty);


    VkDeviceCreateInfo DeviceCreateInfo = {};
    DeviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;

    const std::vector<const char*> deviceExtension = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

    DeviceCreateInfo.enabledExtensionCount = deviceExtension.size();
    DeviceCreateInfo.ppEnabledExtensionNames = deviceExtension.data();

    VkPhysicalDeviceFeatures supportedFeatures;
    vkGetPhysicalDeviceFeatures(Device::VideoDevices[0], &supportedFeatures);

    VkPhysicalDeviceFeatures Features = { .samplerAnisotropy = supportedFeatures.samplerAnisotropy,
    };
    DeviceCreateInfo.pEnabledFeatures = &Features;

    //потоки видеокарты
    uint32_t queueCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(Device::VideoDevices[0], &queueCount, nullptr);
    std::vector<VkQueueFamilyProperties> QueueProperties(queueCount);
    vkGetPhysicalDeviceQueueFamilyProperties(Device::VideoDevices[0], &queueCount, QueueProperties.data());

    bool foundgraphics = false;

    for (int i = 0; i < QueueProperties.size(); i++) {
        auto& queueprop = QueueProperties[i];

        VkBool32 supported = 0;
        vkGetPhysicalDeviceSurfaceSupportKHR(Device::VideoDevices[0], i, Surface, &supported);


        if (queueprop.queueFlags & VkQueueFlagBits::VK_QUEUE_GRAPHICS_BIT && !foundgraphics) {
            GraphicsQueueFamilyIndex = i;
            foundgraphics = true;
        }

        if (supported) {
            PresentQueueFamilyIndex = i;
            if (foundgraphics) {
                break;
            }
        }
    }
    std::vector<VkDeviceQueueCreateInfo> QueueInfos;
    std::set<uint32_t> uniqueQueueFamilies = { GraphicsQueueFamilyIndex , PresentQueueFamilyIndex };

    float QueuePriority = 1.0f;
    for (const uint32_t queue : uniqueQueueFamilies) {
        VkDeviceQueueCreateInfo QueueInfo = {};
        QueueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        QueueInfo.queueCount = 1;
        QueueInfo.queueFamilyIndex = queue;
        QueueInfo.pQueuePriorities = &QueuePriority;
        QueueInfos.push_back(QueueInfo);
    }

    DeviceCreateInfo.queueCreateInfoCount = QueueInfos.size();
    DeviceCreateInfo.pQueueCreateInfos = QueueInfos.data();

    vkCreateDevice(Device::VideoDevices[0], &DeviceCreateInfo, nullptr, &Device::LogicalDevice);

    vkGetDeviceQueue(Device::LogicalDevice, GraphicsQueueFamilyIndex, 0, &Device::GraphicQueue);
    vkGetDeviceQueue(Device::LogicalDevice, PresentQueueFamilyIndex, 0, &Device::PresentQueue);
}