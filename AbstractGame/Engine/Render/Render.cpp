#pragma once
#define STB_IMAGE_IMPLEMENTATION
#include <Libs/stb_image.h>
#include <Render.hpp>
#include <chrono>
#include <Engine.hpp>
#include <Window.hpp>
#include <fstream>
#include <Devices.hpp>
#include <filesystem>
#include <Windows.h>

using namespace Render;
using namespace Struct;
using Clock = std::chrono::steady_clock;
using Duration = std::chrono::duration<double>;
using namespace Engine;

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

Engine::CoreEngine& Engineinst = Engine::CoreEngine::Get();
Engine::Logger& Log = Engine::Logger::Get();

RenderInstance& Render::RenderInstance::Get()
{
    static RenderInstance instance;
    return instance;
}

void Render::RenderInstance::RenderInit() {
    if (!glfwInit()) throw std::runtime_error("GLFW INIT ERROR");

    glfwSetErrorCallback((GLFWerrorfun)&Render::RenderInstance::Get().error_callback);

    if (glfwVulkanSupported() != GLFW_TRUE) return;

    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    int res[2] = {1920, 1080};
    Engineinst.mainWindow = WindowManager::Get().CreateGLFWWindow(res, "AbstractGameWindow", glfwGetPrimaryMonitor(), NULL);

    createInstance();

    if (glfwCreateWindowSurface(instance, Engineinst.mainWindow.second, nullptr, &surface) != VK_SUCCESS) {
        throw std::runtime_error("glfwCreateWindowSurface FAILED");
    }

    Device::InitVideoDevices(instance, surface);
    CreateSwapChain(surface);
    createImageViews();
    createRenderPass();

    // Создаем обе схемы дескрипторов (Set 0 и Set 1)
    createDescriptorSetLayouts();

    createCommandPool();
    createDepthResources();
    createFramebuffers();

    // Создаем общие буферы камеры и пул дескрипторов с запасом под текстуры
    createUniformBuffers();
    createDescriptorPool();
    createGlobalDescriptorSets();
    createCommandBuffers();
    createSyncObjects();

    pipelines.insert(std::pair<std::string, Pipeline>("Main", createPipeline({true, false}, readFile((execDir / "Shaders/shader.vert.spv").string()), readFile((execDir / "Shaders/shader.frag.spv").string()), {})));
    pipelines.insert(std::pair<std::string, Pipeline>("Translucent", createPipeline({true, true}, readFile((execDir / "Shaders/shader.vert.spv").string()), readFile((execDir / "Shaders/shader.frag.spv").string()), {})));
    pipelines.insert(std::pair<std::string, Pipeline>("2D", createPipeline({true, false}, readFile((execDir / "Shaders/2D.vert.spv").string()), readFile((execDir / "Shaders/2D.frag.spv").string()), {})));
}

Mesh Render::RenderInstance::createMesh(const std::vector<Vertex>& vertices, const std::vector<uint16_t>& indices)
{
    Mesh mesh{};
    mesh.IndexCount = static_cast<uint32_t>(indices.size());

    // 1. Vertex Buffer
    VkDeviceSize vertexSize = sizeof(vertices[0]) * vertices.size();
    VkBuffer stagingVert;
    VkDeviceMemory stagingVertMem;
    createBuffer(vertexSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingVert, stagingVertMem);

    void* data;
    vkMapMemory(Device::LogicalDevice, stagingVertMem, 0, vertexSize, 0, &data);
    memcpy(data, vertices.data(), static_cast<size_t>(vertexSize));
    vkUnmapMemory(Device::LogicalDevice, stagingVertMem);

    createBuffer(vertexSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, mesh.vertexBuffer.Buffer, mesh.vertexBuffer.BufferMemory);
    copyBuffer(stagingVert, mesh.vertexBuffer.Buffer, vertexSize);

    vkDestroyBuffer(Device::LogicalDevice, stagingVert, nullptr);
    vkFreeMemory(Device::LogicalDevice, stagingVertMem, nullptr);

    // 2. Index Buffer
    VkDeviceSize indexSize = sizeof(indices[0]) * indices.size();
    VkBuffer stagingIdx;
    VkDeviceMemory stagingIdxMem;
    createBuffer(indexSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingIdx, stagingIdxMem);

    vkMapMemory(Device::LogicalDevice, stagingIdxMem, 0, indexSize, 0, &data);
    memcpy(data, indices.data(), static_cast<size_t>(indexSize));
    vkUnmapMemory(Device::LogicalDevice, stagingIdxMem);

    createBuffer(indexSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, mesh.IndexBuffer.Buffer, mesh.IndexBuffer.BufferMemory);
    copyBuffer(stagingIdx, mesh.IndexBuffer.Buffer, indexSize);

    vkDestroyBuffer(Device::LogicalDevice, stagingIdx, nullptr);
    vkFreeMemory(Device::LogicalDevice, stagingIdxMem, nullptr);

    return mesh;
}

Texture Render::RenderInstance::createTexture(const std::string& filepath)
{
    Texture tex{};
    if (!std::filesystem::exists(filepath)) {
        tex.brokenBool = true; return tex; //throw std::runtime_error("File does NOT exist on disk: " + filepath);
    }

    int texWidth, texHeight, texChannels;
    stbi_uc* pixels = stbi_load(filepath.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
    if (!pixels) {
        tex.brokenBool = true;
        return tex;
        std::string reason = stbi_failure_reason() ? stbi_failure_reason() : "unknown";
        //throw std::runtime_error("stbi_load failed for: " + filepath + " | Reason: " + reason);
    }
    VkDeviceSize imageSize = texWidth * texHeight * 4;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory);

    void* data;
    vkMapMemory(Device::LogicalDevice, stagingBufferMemory, 0, imageSize, 0, &data);
    memcpy(data, pixels, static_cast<size_t>(imageSize));
    vkUnmapMemory(Device::LogicalDevice, stagingBufferMemory);
    stbi_image_free(pixels);

    createImage(texWidth, texHeight, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, tex.Image, tex.DeviceMemory);

    transitionImageLayout(tex.Image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    copyBufferToImage(stagingBuffer, tex.Image, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight));
    transitionImageLayout(tex.Image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    vkDestroyBuffer(Device::LogicalDevice, stagingBuffer, nullptr);
    vkFreeMemory(Device::LogicalDevice, stagingBufferMemory, nullptr);

    tex.ImageView = createImageView(tex.Image, VK_FORMAT_R8G8B8A8_SRGB);

    // Используем общий или индивидуальный сэмплер
    VkSamplerCreateInfo samplerInfo{
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_LINEAR,
        .minFilter = VK_FILTER_LINEAR,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .anisotropyEnable = VK_FALSE,
        .maxAnisotropy = 1.0f,
        .borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK
    };
    vkCreateSampler(Device::LogicalDevice, &samplerInfo, nullptr, &tex.Sampler);

    // Выделяем Set 1 персонально для этой текстуры
    VkDescriptorSetAllocateInfo allocInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = descriptorPool,
        .descriptorSetCount = 1,
        .pSetLayouts = &textureSetLayout
    };
    vkAllocateDescriptorSets(Device::LogicalDevice, &allocInfo, &tex.DescriptorSet);

    VkDescriptorImageInfo imageInfo{
        .sampler = tex.Sampler,
        .imageView = tex.ImageView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };

    VkWriteDescriptorSet descriptorWrite{
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = tex.DescriptorSet,
        .dstBinding = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo = &imageInfo
    };
    vkUpdateDescriptorSets(Device::LogicalDevice, 1, &descriptorWrite, 0, nullptr);

    return tex;
}

Pipeline Render::RenderInstance::createPipeline(PipelineSetting Settings,const std::vector<uint8_t>& vertCode, const std::vector<uint8_t>& fragCode, const std::vector<uint8_t> computeShader)
{
    Pipeline returnPipe{};

    uint32_t ShaderStageCount = 2;

    VkShaderModule vertShaderModule = createShaderModule(vertCode);
    VkShaderModule fragShaderModule = createShaderModule(fragCode);
    VkShaderModule ComputeShaderModule{};
    VkPipelineShaderStageCreateInfo vertStage{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_VERTEX_BIT,
        .module = vertShaderModule,
        .pName = "main"
    };

    VkPipelineShaderStageCreateInfo fragStage{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
        .module = fragShaderModule,
        .pName = "main"
    };

    VkPipelineShaderStageCreateInfo shaderStages[] = { vertStage, fragStage, VkPipelineShaderStageCreateInfo()};

    if (!computeShader.empty()) {
        ComputeShaderModule = createShaderModule(fragCode);

        VkPipelineShaderStageCreateInfo ComputeStage{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = vertShaderModule,
            .pName = "main"
        };
        ShaderStageCount += 1;
        shaderStages[2] = ComputeStage;
    }

    auto bindingDescription = Vertex::getBindingDescription();
    auto attributeDescriptions = Vertex::getAttributeDescriptions();

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &bindingDescription,
        .vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
        .pVertexAttributeDescriptions = attributeDescriptions.data()
    };

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .primitiveRestartEnable = VK_FALSE
    };

    VkPipelineViewportStateCreateInfo viewportState{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1
    };

    VkPipelineRasterizationStateCreateInfo rasterizer{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = Settings.Culling == true ? (VkCullModeFlags)VK_CULL_MODE_BACK_BIT : (VkCullModeFlags)VK_CULL_MODE_NONE,
        .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .depthBiasEnable = VK_FALSE,
        .lineWidth = 1.0f
    };

    VkPipelineMultisampleStateCreateInfo multisampling{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable = VK_FALSE
    };

    VkPipelineColorBlendAttachmentState colorBlendAttachment{
        .blendEnable = Settings.Translucent,
        .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
        .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO, 
        .alphaBlendOp = VK_BLEND_OP_ADD,
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
    };

    VkPipelineColorBlendStateCreateInfo colorBlending{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .logicOpEnable = VK_FALSE,
        .attachmentCount = 1,
        .pAttachments = &colorBlendAttachment
    };

    std::vector<VkDynamicState> dynamicStates = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicState{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
        .pDynamicStates = dynamicStates.data()
    };

    // Регистрируем Push Constant для матрицы model (64 байта)
    VkPushConstantRange pushConstantRange{
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .offset = 0,
        .size = sizeof(glm::mat4)
    };

    const VkDescriptorSetLayout layouts[] = { globalSetLayout, textureSetLayout };

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 2,
        .pSetLayouts = layouts,
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &pushConstantRange
    };

    if (vkCreatePipelineLayout(Device::LogicalDevice, &pipelineLayoutInfo, nullptr, &returnPipe.PipelineLayout) != VK_SUCCESS) {
        throw std::runtime_error("failed to create pipeline layout!");
    }

    VkPipelineDepthStencilStateCreateInfo depthStencil{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = VK_TRUE,
        .depthWriteEnable = !Settings.Translucent,
        .depthCompareOp = VK_COMPARE_OP_LESS,
        .depthBoundsTestEnable = VK_FALSE,
        .stencilTestEnable = VK_FALSE
    };

    VkGraphicsPipelineCreateInfo pipelineInfo{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = ShaderStageCount,
        .pStages = shaderStages,
        .pVertexInputState = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState = &multisampling,
        .pDepthStencilState = &depthStencil,
        .pColorBlendState = &colorBlending,
        .pDynamicState = &dynamicState,
        .layout = returnPipe.PipelineLayout,
        .renderPass = RenderPass,
        .subpass = 0
    };

    if (vkCreateGraphicsPipelines(Device::LogicalDevice, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &returnPipe.Handle) != VK_SUCCESS) {
        throw std::runtime_error("failed to create graphics pipeline!");
    }

    vkDestroyShaderModule(Device::LogicalDevice, vertShaderModule, nullptr);
    vkDestroyShaderModule(Device::LogicalDevice, fragShaderModule, nullptr);
    if (!computeShader.empty()) vkDestroyShaderModule(Device::LogicalDevice, ComputeShaderModule, nullptr);

    return returnPipe;
}

void Render::RenderInstance::destroyMesh(Mesh& mesh)
{
    if (mesh.IndexBuffer.Buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(Device::LogicalDevice, mesh.IndexBuffer.Buffer, nullptr);
        vkFreeMemory(Device::LogicalDevice, mesh.IndexBuffer.BufferMemory, nullptr);
        mesh.IndexBuffer.Buffer = VK_NULL_HANDLE;
    }
    if (mesh.vertexBuffer.Buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(Device::LogicalDevice, mesh.vertexBuffer.Buffer, nullptr);
        vkFreeMemory(Device::LogicalDevice, mesh.vertexBuffer.BufferMemory, nullptr);
        mesh.vertexBuffer.Buffer = VK_NULL_HANDLE;
    }
}

void Render::RenderInstance::destroyTexture(Texture& texture)
{
    if (texture.Sampler != VK_NULL_HANDLE) {
        vkDestroySampler(Device::LogicalDevice, texture.Sampler, nullptr);
        texture.Sampler = VK_NULL_HANDLE;
    }
    if (texture.ImageView != VK_NULL_HANDLE) {
        vkDestroyImageView(Device::LogicalDevice, texture.ImageView, nullptr);
        texture.ImageView = VK_NULL_HANDLE;
    }
    if (texture.Image != VK_NULL_HANDLE) {
        vkDestroyImage(Device::LogicalDevice, texture.Image, nullptr);
        vkFreeMemory(Device::LogicalDevice, texture.DeviceMemory, nullptr);
        texture.Image = VK_NULL_HANDLE;
    }
}

void Render::RenderInstance::destroyPipeline(Pipeline& pipeline)
{
    if (pipeline.Handle != VK_NULL_HANDLE) {
        vkDestroyPipeline(Device::LogicalDevice, pipeline.Handle, nullptr);
        pipeline.Handle = VK_NULL_HANDLE;
    }
    if (pipeline.PipelineLayout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(Device::LogicalDevice, pipeline.PipelineLayout, nullptr);
        pipeline.PipelineLayout = VK_NULL_HANDLE;
    }
}

void Render::RenderInstance::createGlobalDescriptorSets()
{
    std::vector<VkDescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, globalSetLayout);
    VkDescriptorSetAllocateInfo allocInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = descriptorPool,
        .descriptorSetCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT),
        .pSetLayouts = layouts.data()
    };

    globalDescriptorSets.resize(MAX_FRAMES_IN_FLIGHT); // <-- Проверьте имя вектора здесь!
    if (vkAllocateDescriptorSets(Device::LogicalDevice, &allocInfo, globalDescriptorSets.data()) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate global descriptor sets!");
    }

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        VkDescriptorBufferInfo bufferInfo{
            .buffer = uniformBuffers[i].Buffer,
            .offset = 0,
            .range = sizeof(UniformBufferObject)
        };

        VkWriteDescriptorSet descriptorWrite{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = globalDescriptorSets[i], // <-- И здесь!
            .dstBinding = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo = &bufferInfo
        };

        vkUpdateDescriptorSets(Device::LogicalDevice, 1, &descriptorWrite, 0, nullptr);
    }
}

void Render::RenderInstance::cleanup()
{
    // 1. Ждем, пока видеокарта закончит все текущие кадры
    vkDeviceWaitIdle(Device::LogicalDevice);

    // 2. Удаляем Swapchain, ImageViews, Framebuffers и Depth-буфер
    cleanUpSwapChain();

    // 3. Удаляем RenderPass (после Framebuffers и Pipelines!)
    vkDestroyRenderPass(Device::LogicalDevice, RenderPass, nullptr);

    // 4. Удаляем Uniform-буферы камеры
    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vkDestroyBuffer(Device::LogicalDevice, uniformBuffers[i].Buffer, nullptr);
        vkFreeMemory(Device::LogicalDevice, uniformBuffers[i].BufferMemory, nullptr);
    }

    // 5. Удаляем пул дескрипторов и обе схемы (Layouts)
    vkDestroyDescriptorPool(Device::LogicalDevice, descriptorPool, nullptr);
    vkDestroyDescriptorSetLayout(Device::LogicalDevice, textureSetLayout, nullptr);
    vkDestroyDescriptorSetLayout(Device::LogicalDevice, globalSetLayout, nullptr);

    // 6. Удаляем семафоры и фенсы синхронизации
    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        vkDestroySemaphore(Device::LogicalDevice, renderFinishedSemaphores[i], nullptr);
        vkDestroySemaphore(Device::LogicalDevice, imageAvailableSemaphores[i], nullptr);
        vkDestroyFence(Device::LogicalDevice, inFlightFences[i], nullptr);
    }

    // 7. Удаляем командный пул (командные буферы удаляются автоматически вместе с ним)
    vkDestroyCommandPool(Device::LogicalDevice, commandPool, nullptr);

    // 8. Уничтожаем логическое устройство, поверхность окна и сам VkInstance
    vkDestroyDevice(Device::LogicalDevice, nullptr);
    vkDestroySurfaceKHR(instance, surface, nullptr);
    vkDestroyInstance(instance, nullptr);

}

void Render::RenderInstance::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory)
{
    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(Device::LogicalDevice, &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
        throw std::runtime_error("failed to create buffer!");
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(Device::LogicalDevice, buffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

    if (vkAllocateMemory(Device::LogicalDevice, &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate buffer memory!");
    }

    vkBindBufferMemory(Device::LogicalDevice, buffer, bufferMemory, 0);
}


void Render::RenderInstance::copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size)
{
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(Device::LogicalDevice, &allocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    VkBufferCopy copyRegion{};
    copyRegion.srcOffset = 0; // Optional
    copyRegion.dstOffset = 0; // Optional
    copyRegion.size = size;
    vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(Device::GraphicQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(Device::GraphicQueue);
    vkFreeCommandBuffers(Device::LogicalDevice, commandPool, 1, &commandBuffer);
}
void Render::RenderInstance::copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) {
    VkCommandBuffer commandBuffer = beginSingleTimeCommands();

    VkBufferImageCopy region{};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;

    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;

    region.imageOffset = { 0, 0, 0 };
    region.imageExtent = {
        width,
        height,
        1
    };
    vkCmdCopyBufferToImage(
        commandBuffer,
        buffer,
        image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &region
    );
    endSingleTimeCommands(commandBuffer);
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

void Render::RenderInstance::createUniformBuffers()
{
    VkDeviceSize bufferSize = sizeof(UniformBufferObject);

    uniformBuffers.resize(MAX_FRAMES_IN_FLIGHT);
    uniformBuffersMapped.resize(MAX_FRAMES_IN_FLIGHT);

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        createBuffer(bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, uniformBuffers[i].Buffer, uniformBuffers[i].BufferMemory);

        vkMapMemory(Device::LogicalDevice, uniformBuffers[i].BufferMemory, 0, bufferSize, 0, &uniformBuffersMapped[i]);
    }
}

void Render::RenderInstance::updateUniformBuffer(uint32_t currentImage)
{
    UniformBufferObject ubo{};
    ubo.proj = MainCamera.getProjectionMatrix(swapChainExtent.width / (float)swapChainExtent.height);
    ubo.view = MainCamera.getViewMatrix();
    ubo.resolution = { swapChainExtent.width, swapChainExtent.height };

    memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}

void Render::RenderInstance::createDescriptorPool()
{
    std::array<VkDescriptorPoolSize, 2> poolSizes{};
    poolSizes[0] = { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT) };
    poolSizes[1] = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16 }; // Запас под 100 текстур

    VkDescriptorPoolCreateInfo poolInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT) + 16,
        .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
        .pPoolSizes = poolSizes.data()
    };

    vkCreateDescriptorPool(Device::LogicalDevice, &poolInfo, nullptr, &descriptorPool);

}

VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) {
    for (VkFormat format : candidates) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(Device::VideoDevices[0], format, &props);
        if (tiling == VK_IMAGE_TILING_LINEAR && (props.linearTilingFeatures & features) == features) {
            return format;
        }
        else if (tiling == VK_IMAGE_TILING_OPTIMAL && (props.optimalTilingFeatures & features) == features) {
            return format;
        }
    }
    throw std::runtime_error("failed to find supported format!");
}

void Render::RenderInstance::createDepthResources()
{

    VkFormat depthFormat = findSupportedFormat(
        { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT },
        VK_IMAGE_TILING_OPTIMAL,
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
    );

    createImage(swapChainExtent.width, swapChainExtent.height, depthFormat, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, depthImage, depthImageMemory);

    depthImageView = createImageView(depthImage, depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);

    transitionImageLayout(depthImage, depthFormat, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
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

void Render::RenderInstance::createImage(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage& image, VkDeviceMemory& imageMemory)
{
    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent.width = width;
    imageInfo.extent.height = height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = format;
    imageInfo.tiling = tiling;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = usage;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.flags = 0;

    if (vkCreateImage(Device::LogicalDevice, &imageInfo, nullptr, &image) != VK_SUCCESS) {
        throw std::runtime_error("failed to create image!");
    }

    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(Device::LogicalDevice, image, &memRequirements);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

    if (vkAllocateMemory(Device::LogicalDevice, &allocInfo, nullptr, &imageMemory) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate image memory!");
    }

    vkBindImageMemory(Device::LogicalDevice, image, imageMemory, 0);
}

VkImageView RenderInstance::createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags) {
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = format;
    viewInfo.subresourceRange.aspectMask = aspectFlags;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    VkImageView imageView;
    if (vkCreateImageView(Device::LogicalDevice, &viewInfo, nullptr, &imageView) != VK_SUCCESS) {
        throw std::runtime_error("failed to create image view!");
    }

    return imageView;
}

void Render::RenderInstance::transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout) {
    VkCommandBuffer commandBuffer = beginSingleTimeCommands();

    VkPipelineStageFlags sourceStage;
    VkPipelineStageFlags destinationStage;

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;
    barrier.srcAccessMask = 0; // TODO
    barrier.dstAccessMask = 0;

    if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

        sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

        sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    }
    else if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

        sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        destinationStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    }
    else {
        throw std::invalid_argument("unsupported layout transition!");
    }

    vkCmdPipelineBarrier(
        commandBuffer,
        sourceStage, destinationStage,
        0,
        0, nullptr,
        0, nullptr,
        1, &barrier
    );
    endSingleTimeCommands(commandBuffer);
}

void RenderInstance::createImageViews() {
    swapChainImageViews.resize(swapChainImages.size());

    for (uint32_t i = 0; i < swapChainImages.size(); i++) {
        swapChainImageViews[i] = createImageView(swapChainImages[i], swapChainImageFormat);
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

    VkAttachmentDescription depthAttachment{};
    depthAttachment.format = findSupportedFormat(
        { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT },
        VK_IMAGE_TILING_OPTIMAL,
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
    );
    depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depthAttachmentRef{};
    depthAttachmentRef.attachment = 1;
    depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colorAttachmentReference{};
    colorAttachmentReference.attachment = 0;
    colorAttachmentReference.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpassDescription{};
    subpassDescription.colorAttachmentCount = 1;
    subpassDescription.pColorAttachments = &colorAttachmentReference;
    subpassDescription.pDepthStencilAttachment = &depthAttachmentRef;
    subpassDescription.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

    VkSubpassDependency subpassDependency{};
    subpassDependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    subpassDependency.dstSubpass = 0;
    subpassDependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    subpassDependency.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    subpassDependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    subpassDependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    std::array<VkAttachmentDescription, 2> attachments = { colorAttachmentDescription, depthAttachment };
    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
    renderPassInfo.pAttachments = attachments.data();
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpassDescription;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &subpassDependency;
    vkCreateRenderPass(Device::LogicalDevice, &renderPassInfo, nullptr, &RenderPass);
}

void Render::RenderInstance::createDescriptorSetLayouts()
{
    // 1. Set 0: Камера (Uniform Buffer)
    VkDescriptorSetLayoutBinding uboBinding{
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT
    };

    VkDescriptorSetLayoutCreateInfo globalLayoutInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings = &uboBinding
    };
    vkCreateDescriptorSetLayout(Device::LogicalDevice, &globalLayoutInfo, nullptr, &globalSetLayout);

    // 2. Set 1: Текстура (Combined Image Sampler)
    VkDescriptorSetLayoutBinding samplerBinding{
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT
    };

    VkDescriptorSetLayoutCreateInfo textureLayoutInfo{
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings = &samplerBinding
    };
    vkCreateDescriptorSetLayout(Device::LogicalDevice, &textureLayoutInfo, nullptr, &textureSetLayout);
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
        vkGetPhysicalDeviceSurfaceFormatsKHR(Device::VideoDevices[0], Surface, &formatCount, swapChainFormats.data());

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
        std::array<VkImageView, 2> attachments = {
    swapChainImageViews[i],
    depthImageView
        };
        VkFramebufferCreateInfo framebufferCreateInfo{};
        framebufferCreateInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferCreateInfo.renderPass = RenderPass;
        framebufferCreateInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
        framebufferCreateInfo.pAttachments = attachments.data();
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

VkCommandBuffer Render::RenderInstance::beginSingleTimeCommands()
{
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(Device::LogicalDevice, &allocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    return commandBuffer;
}

void Render::RenderInstance::endSingleTimeCommands(VkCommandBuffer commandBuffer)
{
    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(Device::GraphicQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(Device::GraphicQueue);

    vkFreeCommandBuffers(Device::LogicalDevice, commandPool, 1, &commandBuffer);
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

    updateUniformBuffer(currentFrame);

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
    vkDestroyImageView(Device::LogicalDevice, depthImageView, nullptr);
    vkDestroyImage(Device::LogicalDevice, depthImage, nullptr);
    vkFreeMemory(Device::LogicalDevice, depthImageMemory, nullptr);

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
    createDepthResources();
    createFramebuffers();
}
void RenderInstance::recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    std::array<VkClearValue, 2> clearValues{};
    clearValues[0].color = { {0.0f, 0.0f, 0.0f, 1.0f} };
    clearValues[1].depthStencil = { 1.0f, 0 };

    VkRenderPassBeginInfo renderPassBeginInfo{
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = RenderPass,
        .framebuffer = swapChainFramebuffers[imageIndex],
        .renderArea = { {0, 0}, swapChainExtent },
        .clearValueCount = static_cast<uint32_t>(clearValues.size()),
        .pClearValues = clearValues.data(),
    };
    vkCmdBeginRenderPass(commandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(swapChainExtent.width),
        .height = static_cast<float>(swapChainExtent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    VkRect2D scissor{
        .offset = { 0, 0 },
        .extent = swapChainExtent,
    };
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
    std::vector<RenderObject> Queue[] = { RenderQueues.opaque, RenderQueues.Translucent, RenderQueues.ui };
    for (auto& q : Queue) {
        for (const auto& obj : q) {
            if (!obj.mesh || !obj.pipeline) continue;



            vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, obj.pipeline->Handle);

            glm::mat4 model = obj.transform.getModelMatrix();
            vkCmdPushConstants(
                commandBuffer,
                obj.pipeline->PipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT,
                0,
                sizeof(glm::mat4),
                &model
            );
            // Привязываем Set 0 (камера)
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, obj.pipeline->PipelineLayout, 0, 1, &globalDescriptorSets[currentFrame], 0, nullptr);

            // Привязываем Set 1 (индивидуальная текстура объекта)
            if (obj.texture) {
                vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, obj.pipeline->PipelineLayout, 1, 1, &obj.texture->DescriptorSet, 0, nullptr);
            }

            VkBuffer vertexBuffers[] = { obj.mesh->vertexBuffer.Buffer };
            VkDeviceSize offsets[] = { 0 };
            vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
            vkCmdBindIndexBuffer(commandBuffer, obj.mesh->IndexBuffer.Buffer, 0, VK_INDEX_TYPE_UINT16);

            vkCmdDrawIndexed(commandBuffer, obj.mesh->IndexCount, 1, 0, 0, 0);
        }
    }
    vkCmdEndRenderPass(commandBuffer);
    vkEndCommandBuffer(commandBuffer);
}