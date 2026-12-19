#pragma once
#include "Render.hpp"
#include <vector>

namespace Device {

	inline std::vector<VkPhysicalDevice> VideoDevices;
	inline VkPhysicalDeviceProperties DeviceProperty;
	inline VkDevice LogicalDevice = {};
	inline uint32_t GraphicsQueueFamilyIndex = 0;
	inline uint32_t PresentQueueFamilyIndex = 0;

	inline VkQueue GraphicQueue{};
	inline VkQueue PresentQueue{};
	void InitVideoDevices(VkInstance Instance, VkSurfaceKHR Surface);
}