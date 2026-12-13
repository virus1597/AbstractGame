#include "Render.h"
#pragma once
#include <Engine.h>
#include "Window.hpp"
#include <fstream>
#include "Devices.hpp"
#include <filesystem>
#include <Windows.h>
using namespace Render;
using Clock = std::chrono::steady_clock;
using Duration = std::chrono::duration<double>;
using namespace Engine;

static std::filesystem::path getExecutableDir() {
    char buffer[MAX_PATH];
    GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    return std::filesystem::path(buffer).parent_path();
}

const std::filesystem::path execDir = getExecutableDir();

Engine::CoreEngine& Engineinst = Engine::CoreEngine::Get();
Engine::Logger& Log = Engine::Logger::Get();

RenderInstance& Render::RenderInstance::Get()
{
    static RenderInstance instance;
    return instance;
}

void Render::RenderInstance::RenderInit() {
    if (!glfwInit()) throw "GLFW INIT ERROR";

    glfwSetErrorCallback((GLFWerrorfun)&Render::RenderInstance::Get().error_callback);

    if (glfwVulkanSupported() != GLFW_TRUE) return;

    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    Engineinst.mainWindow = WindowManager::Get().CreateGLFWWindow(Vec2(1920, 1080), "AbstractGameWindow", glfwGetPrimaryMonitor(), NULL);


    createInstance();

    VkResult result = glfwCreateWindowSurface(instance, Engineinst.mainWindow.second, nullptr, &surface);
    if (result != VK_SUCCESS) throw "glfwCreateWindowSurface FAILED";


    Device::InitVideoDevices(instance, surface);

    CreateSwapChain(surface);

    createImageViews();

    createRenderPass();

    createGraphicsPipeline();

    createFramebuffers();

    createCommandPool();
    std::vector<Vertex> vertices = { { {0.0, -0.75}, {1.0, 0.0, 0.0} }, { {0.75, 0.75}, {0.0, 1.0, 0.0} }, { {-0.75, 0.75}, {0.0, 0.0, 1.0} } };
    CreateVertexBuffer(vertices);

    createCommandBuffers();

    createSyncObjects();




    while (glfwWindowShouldClose(Engineinst.mainWindow.second) == false) {
        glfwPollEvents();
        drawFrame();

    }
    vkDeviceWaitIdle(Device::LogicalDevice);
    Engineinst.StopEngine();

}

void Render::RenderInstance::cleanup()
{
    cleanUpSwapChain();

    vkDestroyBuffer(Device::LogicalDevice, vertexBuffer.vertexBuffer, nullptr);
    vkFreeMemory(Device::LogicalDevice, vertexBuffer.vertexBufferMemory, nullptr);
}

void Render::RenderInstance::CreateVertexBuffer(std::vector<Vertex> vertices)
{
    vertexBuffer.vertices = vertices;
    VkBufferCreateInfo bufferInfo{
    };
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = sizeof(vertices[0]) * vertices.size();
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(Device::LogicalDevice, &bufferInfo, nullptr, &vertexBuffer.vertexBuffer) != VK_SUCCESS) {
        throw std::runtime_error("failed to create vertex buffer!");
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(Device::LogicalDevice, vertexBuffer.vertexBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);



    if (vkAllocateMemory(Device::LogicalDevice, &allocInfo, nullptr, &vertexBuffer.vertexBufferMemory) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate vertex buffer memory!");
    }

    vkBindBufferMemory(Device::LogicalDevice, vertexBuffer.vertexBuffer, vertexBuffer.vertexBufferMemory, 0);

    void* data;
    vkMapMemory(Device::LogicalDevice, vertexBuffer.vertexBufferMemory, 0, bufferInfo.size, 0, &data);
         memcpy(data, vertices.data(), (size_t)bufferInfo.size);
    vkUnmapMemory(Device::LogicalDevice, vertexBuffer.vertexBufferMemory);
}

uint32_t Render::RenderInstance::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties)
{
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(Device::VideoDevices[0], &memProperties);

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
            return i;
        }
    }
    throw std::runtime_error("failed to find suitable memory type!");
}

VkShaderModule RenderInstance::createShaderModule(std::vector<uint8_t> code) {
    VkShaderModuleCreateInfo shaderModuleCreateInfo{};
    shaderModuleCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    shaderModuleCreateInfo.codeSize = code.size();
    shaderModuleCreateInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule shaderModule;
    vkCreateShaderModule(Device::LogicalDevice, &shaderModuleCreateInfo, nullptr, &shaderModule);

    return shaderModule;
}

void RenderInstance::createImageViews() {
    swapChainImageViews.resize(swapChainImages.size());

    for (size_t i = 0; i < swapChainImages.size(); i++)
    {
        VkImageViewCreateInfo imageViewCreateInfo{};
        imageViewCreateInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        imageViewCreateInfo.image = swapChainImages[i];
        imageViewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        imageViewCreateInfo.format = swapChainImageFormat;
        imageViewCreateInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        imageViewCreateInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        imageViewCreateInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        imageViewCreateInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        imageViewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        imageViewCreateInfo.subresourceRange.baseMipLevel = 0;
        imageViewCreateInfo.subresourceRange.levelCount = 1;
        imageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
        imageViewCreateInfo.subresourceRange.layerCount = 1;
        vkCreateImageView(Device::LogicalDevice, &imageViewCreateInfo, nullptr, &swapChainImageViews[i]);
    }
}

void RenderInstance::createRenderPass() {
    VkAttachmentDescription colorAttachmentDescription{};
    colorAttachmentDescription.format = swapChainImageFormat;
    colorAttachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachmentDescription.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachmentDescription.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference colorAttachmentReference{};
    colorAttachmentReference.attachment = 0;
    colorAttachmentReference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpassDescription{};
    subpassDescription.colorAttachmentCount = 1;
    subpassDescription.pColorAttachments = &colorAttachmentReference;
    subpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

    VkSubpassDependency subpassDependency{};
    subpassDependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    subpassDependency.dstSubpass = 0;
    subpassDependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    subpassDependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    subpassDependency.srcAccessMask = 0;
    subpassDependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo renderPassCreateInfo{};
    renderPassCreateInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassCreateInfo.attachmentCount = 1;
    renderPassCreateInfo.pAttachments = &colorAttachmentDescription;
    renderPassCreateInfo.subpassCount = 1;
    renderPassCreateInfo.pSubpasses = &subpassDescription;
    renderPassCreateInfo.dependencyCount = 1;
    renderPassCreateInfo.pDependencies = &subpassDependency;

    vkCreateRenderPass(Device::LogicalDevice, &renderPassCreateInfo, nullptr, &RenderPass);
}

void RenderInstance::createGraphicsPipeline() {


    GetShaders();
    VkShaderModule vertShaderModule = createShaderModule(VertShader);
    VkShaderModule fragShaderModule = createShaderModule(FragShader);

    VkPipelineShaderStageCreateInfo vertPipelineShaderStageCreateInfo{};
    vertPipelineShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertPipelineShaderStageCreateInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertPipelineShaderStageCreateInfo.module = vertShaderModule;
    vertPipelineShaderStageCreateInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragPipelineShaderStageCreateInfo{};
    fragPipelineShaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragPipelineShaderStageCreateInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragPipelineShaderStageCreateInfo.module = fragShaderModule;
    fragPipelineShaderStageCreateInfo.pName = "main";

    VkPipelineShaderStageCreateInfo shaderStages[] = { vertPipelineShaderStageCreateInfo, fragPipelineShaderStageCreateInfo };

    VkPipelineVertexInputStateCreateInfo pipelineVertexInputStateCreateInfo{};
    pipelineVertexInputStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    auto bindingDescription = Vertex::getBindingDescription();
    auto attributeDescriptions = Vertex::getAttributeDescriptions();

    pipelineVertexInputStateCreateInfo.vertexBindingDescriptionCount = 1;
    pipelineVertexInputStateCreateInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size());
    pipelineVertexInputStateCreateInfo.pVertexBindingDescriptions = &bindingDescription;
    pipelineVertexInputStateCreateInfo.pVertexAttributeDescriptions = attributeDescriptions.data();

    VkPipelineInputAssemblyStateCreateInfo pipelineInputAssemblyStateCreateInfo{};
    pipelineInputAssemblyStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    pipelineInputAssemblyStateCreateInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    pipelineInputAssemblyStateCreateInfo.primitiveRestartEnable = VK_FALSE;

    VkPipelineViewportStateCreateInfo pipelineViewportStateCreateInfo{};
    pipelineViewportStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    pipelineViewportStateCreateInfo.viewportCount = 1;
    pipelineViewportStateCreateInfo.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo pipelineRasterizationStateCreateInfo{};
    pipelineRasterizationStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    pipelineRasterizationStateCreateInfo.depthClampEnable = VK_FALSE;
    pipelineRasterizationStateCreateInfo.rasterizerDiscardEnable = VK_FALSE;
    pipelineRasterizationStateCreateInfo.depthBiasEnable = VK_FALSE;
    pipelineRasterizationStateCreateInfo.polygonMode = VK_POLYGON_MODE_FILL;
    pipelineRasterizationStateCreateInfo.lineWidth = 1.0f;
    pipelineRasterizationStateCreateInfo.cullMode = VK_CULL_MODE_BACK_BIT;
    pipelineRasterizationStateCreateInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;

    VkPipelineMultisampleStateCreateInfo pipelineMultisampleStateCreateInfo{};
    pipelineMultisampleStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    pipelineMultisampleStateCreateInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    pipelineMultisampleStateCreateInfo.sampleShadingEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState pipelineColorBlendAttachmentState{};
    pipelineColorBlendAttachmentState.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    pipelineColorBlendAttachmentState.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo pipelineColorBlendStateCreateInfo{};
    pipelineColorBlendStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    pipelineColorBlendStateCreateInfo.logicOpEnable = VK_FALSE;
    pipelineColorBlendStateCreateInfo.attachmentCount = 1;
    pipelineColorBlendStateCreateInfo.pAttachments = &pipelineColorBlendAttachmentState;

    std::vector<VkDynamicState> dynamicStates = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
    };

    VkPipelineDynamicStateCreateInfo pipelineDynamicStateCreateInfo{};
    pipelineDynamicStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    pipelineDynamicStateCreateInfo.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
    pipelineDynamicStateCreateInfo.pDynamicStates = dynamicStates.data();

    VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo{};
    pipelineLayoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutCreateInfo.setLayoutCount = 0;
    pipelineLayoutCreateInfo.pushConstantRangeCount = 0;

    vkCreatePipelineLayout(Device::LogicalDevice, &pipelineLayoutCreateInfo, nullptr, &PipelineLayout);

    VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo{};
    graphicsPipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    graphicsPipelineCreateInfo.stageCount = 2;
    graphicsPipelineCreateInfo.pStages = shaderStages;
    graphicsPipelineCreateInfo.pVertexInputState = &pipelineVertexInputStateCreateInfo;
    graphicsPipelineCreateInfo.pInputAssemblyState = &pipelineInputAssemblyStateCreateInfo;
    graphicsPipelineCreateInfo.pViewportState = &pipelineViewportStateCreateInfo;
    graphicsPipelineCreateInfo.pRasterizationState = &pipelineRasterizationStateCreateInfo;
    graphicsPipelineCreateInfo.pMultisampleState = &pipelineMultisampleStateCreateInfo;
    graphicsPipelineCreateInfo.pColorBlendState = &pipelineColorBlendStateCreateInfo;
    graphicsPipelineCreateInfo.pDynamicState = &pipelineDynamicStateCreateInfo;
    graphicsPipelineCreateInfo.layout = PipelineLayout;
    graphicsPipelineCreateInfo.renderPass = RenderPass;
    graphicsPipelineCreateInfo.subpass = 0;
    graphicsPipelineCreateInfo.basePipelineHandle = VK_NULL_HANDLE;
    graphicsPipelineCreateInfo.basePipelineIndex = -1;

    vkCreateGraphicsPipelines(Device::LogicalDevice, VK_NULL_HANDLE, 1, &graphicsPipelineCreateInfo, nullptr, &GraphicPipeline);

    vkDestroyShaderModule(Device::LogicalDevice, vertShaderModule, nullptr);
    vkDestroyShaderModule(Device::LogicalDevice, fragShaderModule, nullptr);
}

void Render::RenderInstance::CreateSwapChain(VkSurfaceKHR Surface)
{

        
        uint32_t presentModeCount;
        vkGetPhysicalDeviceSurfacePresentModesKHR(Device::VideoDevices[0], Surface, &presentModeCount, nullptr);
        std::vector<VkPresentModeKHR> presentModes(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(Device::VideoDevices[0], Surface, &presentModeCount, presentModes.data());

        VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
        for (VkPresentModeKHR avalibleMode : presentModes)
        {
            if (avalibleMode == VK_PRESENT_MODE_MAILBOX_KHR) {
                presentMode = avalibleMode;
                break;
            }
        }

        uint32_t formatCount;
        vkGetPhysicalDeviceSurfaceFormatsKHR(Device::VideoDevices[0], Surface, &formatCount, nullptr);
        std::vector<VkSurfaceFormatKHR> swapChainFormats(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(Device::VideoDevices[0], Surface, &presentModeCount, swapChainFormats.data());

        VkSurfaceFormatKHR surfaceFormat = swapChainFormats.data()[0];
        for (VkSurfaceFormatKHR avalibleFormat : swapChainFormats)
        {
            if (avalibleFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR && avalibleFormat.format == VK_FORMAT_B8G8R8A8_SRGB) {
                surfaceFormat = avalibleFormat;
                break;
            }
        }

        VkSurfaceCapabilitiesKHR capabilities;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(Device::VideoDevices[0], Surface, &capabilities);
        VkExtent2D extent = capabilities.currentExtent;
        uint32_t imageCount = capabilities.minImageCount + 1;


        VkSwapchainCreateInfoKHR swapChainCreateInfo{};
        swapChainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        swapChainCreateInfo.surface = Surface;
        swapChainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        swapChainCreateInfo.clipped = VK_TRUE;
        swapChainCreateInfo.oldSwapchain = VK_NULL_HANDLE;
        swapChainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        swapChainCreateInfo.imageArrayLayers = 1;

        uint32_t queueFamiliyIndices[] = { Device::GraphicsQueueFamilyIndex, Device::PresentQueueFamilyIndex };
        if (Device::GraphicsQueueFamilyIndex != Device::PresentQueueFamilyIndex) {

            swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            swapChainCreateInfo.queueFamilyIndexCount = 2;
            swapChainCreateInfo.pQueueFamilyIndices = queueFamiliyIndices;
        }
        else {
            swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }

        swapChainCreateInfo.presentMode = presentMode;
        swapChainCreateInfo.imageExtent = extent;
        swapChainCreateInfo.minImageCount = imageCount;
        swapChainCreateInfo.preTransform = capabilities.currentTransform;
        swapChainCreateInfo.imageFormat = surfaceFormat.format;
        swapChainCreateInfo.imageColorSpace = surfaceFormat.colorSpace;

        vkCreateSwapchainKHR(Device::LogicalDevice, &swapChainCreateInfo, nullptr, &swapChain);

        uint32_t swapChainImageCount;
        vkGetSwapchainImagesKHR(Device::LogicalDevice, swapChain, &swapChainImageCount, nullptr);
        swapChainImages.resize(swapChainImageCount);
        vkGetSwapchainImagesKHR(Device::LogicalDevice, swapChain, &swapChainImageCount, swapChainImages.data());

        swapChainImageFormat = surfaceFormat.format;
        swapChainExtent = extent;
}

VkShaderModule Render::RenderInstance::CreateShaderModule(std::vector<uint8_t> shader)
{
    VkShaderModuleCreateInfo ShaderModuleInfo{
    .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
    .codeSize = shader.size(),
    .pCode = (uint32_t*)shader.data(),
    };

    VkShaderModule Shader{};
    if (vkCreateShaderModule(Device::LogicalDevice, &ShaderModuleInfo, nullptr, &Shader) == VkResult::VK_SUCCESS) return Shader;
    else throw "failed";
}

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

void Render::RenderInstance::GetShaders()
{
    VertShader = readFile("Shaders/shader.vert.spv");
    FragShader = readFile("Shaders/shader.frag.spv");
}

void RenderInstance::createInstance() {
    uint32_t glfwExtensionCout = 0;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCout);

    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "AbstractGame";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = nullptr;
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_4;

    VkInstanceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = glfwExtensionCout;
    createInfo.ppEnabledExtensionNames = glfwExtensions;

    vkCreateInstance(&createInfo, nullptr, &instance);

}

void Render::RenderInstance::createFramebuffers() {
    swapChainFramebuffers.resize(swapChainImageViews.size());
    for (size_t i = 0; i < swapChainImageViews.size(); i++)
    {
        VkImageView attachments[] = { swapChainImageViews[i] };
        VkFramebufferCreateInfo framebufferCreateInfo{};
        framebufferCreateInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferCreateInfo.renderPass = RenderPass;
        framebufferCreateInfo.attachmentCount = 1;
        framebufferCreateInfo.pAttachments = attachments;
        framebufferCreateInfo.width = swapChainExtent.width;
        framebufferCreateInfo.height = swapChainExtent.height;
        framebufferCreateInfo.layers = 1;


        vkCreateFramebuffer(Device::LogicalDevice, &framebufferCreateInfo, nullptr, &swapChainFramebuffers[i]);
    }
}

void Render::RenderInstance::createCommandPool() {
    VkCommandPoolCreateInfo commandPoolCreateInfo{};
    commandPoolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    commandPoolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    commandPoolCreateInfo.queueFamilyIndex = Device::GraphicsQueueFamilyIndex;
    vkCreateCommandPool(Device::LogicalDevice, &commandPoolCreateInfo, nullptr, &commandPool);
}

void Render::RenderInstance::createCommandBuffers() {


    commandBuffers.resize(MAX_FRAMES_IN_FLIGHT);

    VkCommandBufferAllocateInfo commandBufferAllocateInfo{};
    commandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    commandBufferAllocateInfo.commandBufferCount = (uint32_t)commandBuffers.size();
    commandBufferAllocateInfo.commandPool = commandPool;
    commandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

    vkAllocateCommandBuffers(Device::LogicalDevice, &commandBufferAllocateInfo, commandBuffers.data());
}

void Render::RenderInstance::createSyncObjects() {

    imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    renderFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

    VkSemaphoreCreateInfo semaphoreCreateInfo{};
    semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceCreateInfo{};
    fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        vkCreateSemaphore(Device::LogicalDevice, &semaphoreCreateInfo, nullptr, &imageAvailableSemaphores[i]);
        vkCreateSemaphore(Device::LogicalDevice, &semaphoreCreateInfo, nullptr, &renderFinishedSemaphores[i]);
        vkCreateFence(Device::LogicalDevice, &fenceCreateInfo, nullptr, &inFlightFences[i]);
    }
}

void Render::RenderInstance::drawFrame() {
    vkWaitForFences(Device::LogicalDevice, 1, &inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);


    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(Device::LogicalDevice, swapChain, UINT64_MAX, imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapChain();
        return;
    }
    vkResetFences(Device::LogicalDevice, 1, &inFlightFences[currentFrame]);

    vkResetCommandBuffer(commandBuffers[currentFrame], 0);
    recordCommandBuffer(commandBuffers[currentFrame], imageIndex);


    VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    VkSemaphore waitSemaphores[] = { imageAvailableSemaphores[currentFrame] };
    VkSemaphore signalSemaphores[] = { renderFinishedSemaphores[currentFrame] };
    VkSwapchainKHR swapChains[] = { swapChain };

    VkSubmitInfo submitInfo{
    .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
    .waitSemaphoreCount = 1,
    .pWaitSemaphores = waitSemaphores,
    .pWaitDstStageMask = waitStages,
    .commandBufferCount = 1,
    .pCommandBuffers = &commandBuffers[currentFrame],
    .signalSemaphoreCount = 1,
    .pSignalSemaphores = signalSemaphores,
    };
    vkQueueSubmit(Device::GraphicQueue, 1, &submitInfo, inFlightFences[currentFrame]);


    VkPresentInfoKHR presentInfoKHR{
    .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
    .pWaitSemaphores = signalSemaphores,
    .swapchainCount = 1,
    .pSwapchains = swapChains,
    .pImageIndices = &imageIndex,
    };
    result = vkQueuePresentKHR(Device::PresentQueue, &presentInfoKHR);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || framebufferResized) {
        framebufferResized = false;
        recreateSwapChain();
    }

    currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void RenderInstance::framebufferResizeCallback(GLFWwindow* window, int width, int heigh) {
    RenderInstance::Get().framebufferResized = true;
}


void Render::RenderInstance::cleanUpSwapChain() {
    for (VkFramebuffer framebuffer : swapChainFramebuffers)
    {
        vkDestroyFramebuffer(Device::LogicalDevice, framebuffer, nullptr);
    }

    for (VkImageView imageViews : swapChainImageViews)
    {
        vkDestroyImageView(Device::LogicalDevice, imageViews, nullptr);
    }
    vkDestroySwapchainKHR(Device::LogicalDevice, swapChain, nullptr);
}

void Render::RenderInstance::recreateSwapChain() {
    int width = 0, height = 0;
    glfwGetFramebufferSize(Engineinst.mainWindow.second, &width, &height);

    while (width == 0 || height == 0)
    {
        glfwGetFramebufferSize(Engineinst.mainWindow.second, &width, &height);
        glfwWaitEvents();
    }

    vkDeviceWaitIdle(Device::LogicalDevice);

    cleanUpSwapChain();

    CreateSwapChain(surface);
    createImageViews();
    createFramebuffers();
}
void RenderInstance::recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    VkClearValue clearValue = { { 0.0f, 0.0f, 0.0f, 1.0f } };

    VkRenderPassBeginInfo renderPassBeginInfo{
    .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
    .renderPass = RenderPass,
    .framebuffer = swapChainFramebuffers[imageIndex],
    .renderArea = { {0,0}, swapChainExtent },
    .clearValueCount = 1,
    .pClearValues = &clearValue,
    };

    VkViewport viewport{
   .x = 0.0f,
   .y = 0.0f,
   .width = (float)swapChainExtent.width,
   .height = (float)swapChainExtent.height,
   .minDepth = 0.0f,
   .maxDepth = 1.0f,
    };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = { 0,0 };
    scissor.extent = swapChainExtent;
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    vkCmdBeginRenderPass(commandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, GraphicPipeline);

    VkBuffer vertexBuffers[] = { vertexBuffer.vertexBuffer };
    VkDeviceSize offsets[] = { 0 };
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);

    vkCmdDraw(commandBuffer, static_cast<uint32_t>(vertexBuffer.vertices.size()), 1, 0, 0);
    vkCmdEndRenderPass(commandBuffer);
    vkEndCommandBuffer(commandBuffer);
}