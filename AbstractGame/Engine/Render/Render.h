#pragma once
#include <iostream>
#include <glm/glm.hpp>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vector>
#include "../Structures.hpp"
namespace Render {

	struct Vertex {
		glm::vec2 pos;
		glm::vec3 color;

		static VkVertexInputBindingDescription getBindingDescription() {
			VkVertexInputBindingDescription bindingDescription{
			.binding = 0,
			.stride = sizeof(Vertex),
			.inputRate = VK_VERTEX_INPUT_RATE_VERTEX
			};

			return bindingDescription;
		};

		static std::array<VkVertexInputAttributeDescription, 2> getAttributeDescriptions() {
			std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions = {};

			attributeDescriptions[0].binding = 0;
			attributeDescriptions[0].location = 0;
			attributeDescriptions[0].format = VK_FORMAT_R32G32_SFLOAT;
			attributeDescriptions[0].offset = offsetof(Vertex, pos);

			return attributeDescriptions;
		};

	};

	struct VertexBuffer {
		std::vector<Vertex> vertices;
		VkBuffer vertexBuffer;
		VkDeviceMemory vertexBufferMemory;
	};

	class RenderInstance {
	private:
		RenderInstance() = default;

	public:
		RenderInstance(const RenderInstance&) = delete;
		RenderInstance& operator=(const RenderInstance&) = delete;
		static RenderInstance& Get();

		VkSwapchainKHR swapChain = {};
		VkExtent2D swapChainExtent = {};
		VkFormat SurfaceFormat = {};
		VkInstance instance;
		VkSurfaceKHR surface;
		std::vector<VkImage> swapChainImages{};
		std::vector<VkImageView> swapChainImageViews{};
		std::vector<VkFramebuffer> swapChainFramebuffers;
		VkFormat swapChainImageFormat{};
		VkRenderPass RenderPass = {};
		VkPipeline GraphicPipeline{};
		VkPipelineLayout PipelineLayout{};
		VkCommandPool commandPool;
		VertexBuffer vertexBuffer{};
		std::vector<VkCommandBuffer> commandBuffers;

		std::vector<VkShaderModule> Shaders{};
		std::vector<uint8_t> VertShader{};
		std::vector<uint8_t> FragShader{};

		std::vector<VkSemaphore> imageAvailableSemaphores;
		std::vector<VkSemaphore> renderFinishedSemaphores;
		std::vector<VkFence> inFlightFences;
		uint32_t currentFrame = 0;
		const int MAX_FRAMES_IN_FLIGHT = 2;

		bool framebufferResized = false;

		void RenderInit();
		void CreateSwapChain(VkSurfaceKHR Surface);
		VkShaderModule CreateShaderModule(std::vector<uint8_t> shader);
		void RecordCommandBuffer();
		void GetShaders();

		static void error_callback(int error, const char* description)
		{
			fprintf(stderr, "Error: %s\n", description);
		}

		//render init
		void CreateVertexBuffer(std::vector<Vertex> vertices);
		uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);

		VkShaderModule createShaderModule(std::vector<uint8_t> code);
		void createImageViews();
		void createRenderPass();
		void createGraphicsPipeline();
		void createInstance();
		static void framebufferResizeCallback(GLFWwindow* window, int width, int heigh);
		void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
		void createFramebuffers();
		void createCommandPool();
		void createCommandBuffers();
		void createSyncObjects();
		void drawFrame();
		void cleanUpSwapChain();
		void recreateSwapChain();

		void cleanup();
	};
}