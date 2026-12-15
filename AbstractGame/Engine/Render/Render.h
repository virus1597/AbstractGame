#pragma once
#include <iostream>
#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLFW_INCLUDE_VULKAN
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#include <GLFW/glfw3.h>
#include <vector>
#include "Devices.hpp"
#include "../Structures.hpp"
namespace Render {

	struct Vertex {
		glm::vec3 pos;
		glm::vec3 color;
		glm::vec2 texCoord;

		static VkVertexInputBindingDescription getBindingDescription() {
			VkVertexInputBindingDescription bindingDescription{};
			bindingDescription.binding = 0;
			bindingDescription.stride = sizeof(Vertex);
			bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

			return bindingDescription;
		}

		static std::array<VkVertexInputAttributeDescription, 3> getAttributeDescriptions() {
			std::array<VkVertexInputAttributeDescription, 3> attributeDescriptions{};

			attributeDescriptions[0].binding = 0;
			attributeDescriptions[0].location = 0;
			attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
			attributeDescriptions[0].offset = offsetof(Vertex, pos);

			attributeDescriptions[1].binding = 0;
			attributeDescriptions[1].location = 1;
			attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
			attributeDescriptions[1].offset = offsetof(Vertex, color);

			attributeDescriptions[2].binding = 0;
			attributeDescriptions[2].location = 2;
			attributeDescriptions[2].format = VK_FORMAT_R32G32_SFLOAT;
			attributeDescriptions[2].offset = offsetof(Vertex, texCoord);

			return attributeDescriptions;
		}

	};

	struct AllocatedBuffer {
		VkBuffer Buffer;
		VkDeviceMemory BufferMemory;
	};

	struct UniformBufferObject {
		glm::mat4 view;
		glm::mat4 proj;
		glm::vec2 resolution;
	};

	struct Texture {
		VkImage Image;
		VkImageView ImageView;
		VkSampler Sampler;
		VkDescriptorSet DescriptorSet;
		VkDeviceMemory DeviceMemory;
		bool brokenBool;
	};

	struct Mesh {
		AllocatedBuffer vertexBuffer;
		AllocatedBuffer IndexBuffer;
		uint32_t IndexCount;
	};

	struct Pipeline {
		VkPipeline Handle = VK_NULL_HANDLE;
		VkPipelineLayout PipelineLayout = VK_NULL_HANDLE;
	};

	struct RenderObject {
		Mesh* mesh;
		Texture* texture;
		Pipeline* pipeline;
		glm::mat4 transform;
	};

	struct Camera {
		glm::vec3 position = { 2.0f, 2.0f, 2.0f };
		glm::vec3 target = { 0.0f, 0.0f, 0.0f };
		glm::vec3 up = { 0.0f, 0.0f, 1.0f };
		float fov = 90.0f;
		float nearPlane = 0.1f;
		float farPlane = 100.0f;

		glm::mat4 getViewMatrix() const {
			return glm::lookAt(position, target, up);
		}

		glm::mat4 getProjectionMatrix(float aspectRatio) const {
			glm::mat4 proj = glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
			proj[1][1] *= -1; // Инверсия оси Y для Vulkan
			return proj;
		}
	};

	class RenderInstance {
	private:
		RenderInstance() = default;

	public:
		RenderInstance(const RenderInstance&) = delete;
		RenderInstance& operator=(const RenderInstance&) = delete;
		static RenderInstance& Get();

		Camera MainCamera;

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

		VkDescriptorSetLayout globalSetLayout;  // Set 0: камера (view, proj, resolution)
		VkDescriptorSetLayout textureSetLayout; // Set 1: картинка (sampler2D)

		// Глобальные дескрипторы (только для UniformBufferObject камеры)
		std::vector<VkDescriptorSet> globalDescriptorSets;

		VkCommandPool commandPool;

		VkImage depthImage;
		VkDeviceMemory depthImageMemory;
		VkImageView depthImageView;

		std::vector<AllocatedBuffer> uniformBuffers;
		std::vector<void*> uniformBuffersMapped;
		VkDescriptorPool descriptorPool;
		std::vector<VkDescriptorSet> descriptorSets;


		std::vector<VkCommandBuffer> commandBuffers;
		std::vector<VkShaderModule> Shaders{};

		std::vector<VkSemaphore> imageAvailableSemaphores;
		std::vector<VkSemaphore> renderFinishedSemaphores;
		std::vector<VkFence> inFlightFences;

		uint32_t currentFrame = 0;
		const int MAX_FRAMES_IN_FLIGHT = 2;

		bool framebufferResized = false;

		void RenderInit();



		Mesh createMesh(const std::vector<Vertex>& vertices, const std::vector<uint16_t>& indices);

		Texture createTexture(const std::string& filepath);

		Pipeline createPipeline(const std::vector<uint8_t>& vertCode, const std::vector<uint8_t>& fragCode);

		// Методы очистки ресурсов
		void destroyMesh(Mesh& mesh);
		void destroyTexture(Texture& texture);
		void destroyPipeline(Pipeline& pipeline);


		void createGlobalDescriptorSets();



		void CreateSwapChain(VkSurfaceKHR Surface);

		static void error_callback(int error, const char* description)
		{
			fprintf(stderr, "Error: %s\n", description);
		}

		//render init
		void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
		void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
		void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);

		uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
		void createUniformBuffers();
		void updateUniformBuffer(uint32_t currentImage);
		void createDescriptorPool();


		void createDepthResources();

		VkShaderModule createShaderModule(std::vector<uint8_t> code);

		VkImageView createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT);

		void createImage(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage& image, VkDeviceMemory& imageMemory);
		void transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout);
		void createImageViews();

		void createRenderPass();
		void createDescriptorSetLayouts();

		void createInstance();
		static void framebufferResizeCallback(GLFWwindow* window, int width, int heigh);
		void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex, const std::vector<RenderObject>& objects);
		void createFramebuffers();

		void createCommandPool();
		void createCommandBuffers();
		VkCommandBuffer beginSingleTimeCommands();
		void endSingleTimeCommands(VkCommandBuffer commandBuffer);

		void createSyncObjects();
		void drawFrame(const std::vector<RenderObject>& renderQueue);
		void cleanUpSwapChain();
		void recreateSwapChain();

		void cleanup();
	};
}