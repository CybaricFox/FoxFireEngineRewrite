//
// Created by cmorg on 7/2/2026.
//

#include "VulkanBackend.h"

#include <cassert>

#include "VulkanBackendShader.h"
#include "VulkanImage.h"
#include "VulkanRenderpass.h"
#include "VulkanUtils.h"
#include "src/modules/engine/Renderer/TextureSystem.h"

constexpr unsigned int GLOBAL_DESCRIPTOR_SET_INDEX = 0;
constexpr unsigned int  INSTANCE_DESCRIPTOR_SET_INDEX = 1;

bool VulkanBackend::hasFlag(const VulkanBuffer &buffer, VkMemoryPropertyFlagBits flag) {
    return (buffer.memoryPropertyFlags & flag) == flag;
}

VkBool32 VulkanBackend::debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                                      VkDebugUtilsMessageTypeFlagsEXT messageTypes, const VkDebugUtilsMessengerCallbackDataEXT *callbackData,
                                      void *userData) {

    switch (messageSeverity) {
        default:
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
            Logger::logError(callbackData->pMessage);
            break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
            Logger::logWarn(callbackData->pMessage);
            break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
            Logger::logInfo(callbackData->pMessage);
            break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT:
            Logger::logDebug(callbackData->pMessage);
            break;
    }
    return VK_FALSE;
}

bool VulkanBackend::recreateSwapchain() {
    if (vulkanSwapchain.isRecreatingSwapchain()) {
        Logger::logDebug("Recreate swapchain was called while already recreating.");
        return false;
    }
    if (vulkanContext.frameBufferWidth == 0 || vulkanContext.frameBufferHeight == 0) {
        Logger::logDebug("Window is too small to recreate swapchain.");
        return false;
    }

    vulkanSwapchain.enableRecreateSwapchain();

    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());

    vulkanContext.clearImagesInFlight();

    for (unsigned int i = 0; i < vulkanSwapchain.getImageCount(); i++) {
        if (vulkanContext.isCommandBufferValid(i) && vulkanContext.commandBuffers[i].getHandle()) {
            vulkanContext.commandBuffers[i].freeCommandBuffer(vulkanDevice);
        }
    }

    vulkanSwapchain.destroySwapchain(vulkanDevice, vulkanContext.allocator);

    vulkanDevice.querySwapChainSupport(vulkanDevice.getPhysicalDevice(), vulkanContext.surface, vulkanDevice.getSwapChainSupportInfo());
    vulkanSwapchain.detectDepthFormat(vulkanDevice);

    vulkanSwapchain.createSwapchain(vulkanContext.frameBufferWidth, vulkanContext.frameBufferHeight, vulkanDevice, vulkanContext.surface, vulkanContext.currentFrame, vulkanContext.allocator);

    vulkanSwapchain.finishResize();

    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->callRenderTargetRefresh();

    for (unsigned int i = 0; i < vulkanSwapchain.getImageCount(); i++) {
        vulkanContext.commandBuffers[i].allocateCommandBuffer(true, vulkanDevice);
    }

    vulkanSwapchain.finishRecreateSwapchain();

    return true;
}

bool VulkanBackend::swapchainAcquireNextImageIndex(const unsigned long timeout, VkSemaphore semaphore, VkFence fence, unsigned int& outImageIndex) {
    const VkResult result = vkAcquireNextImageKHR(vulkanDevice.getLogicalDevice(), vulkanSwapchain.getSwapchain(), timeout, semaphore, fence, &outImageIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapchain();
        return false;
    }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        Logger::logFatal("Failed to acquire swapchain image!");
        return false;
    }

    return true;
}

void VulkanBackend::presentSwapchain() {
    VkPresentInfoKHR presentInfo{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &vulkanContext.getCurrentQueueCompleteSemaphore();
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &vulkanSwapchain.getSwapchain();
    presentInfo.pImageIndices = &vulkanContext.imageIndex;
    presentInfo.pResults = nullptr;

    VkResult result = vkQueuePresentKHR(vulkanDevice.getPresentQueue(), &presentInfo);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        recreateSwapchain();
    } else if (result != VK_SUCCESS) {
        Logger::logFatal("Failed to present swapchain image!");
    }

    //loop the current frame
    vulkanContext.currentFrame = (vulkanContext.currentFrame + 1) % vulkanSwapchain.getMaxFramesInFlight();
}

void VulkanBackend::allocateCommandBuffers() {
    vulkanContext.createCommandBuffers();

    for (unsigned int i = 0; i < vulkanSwapchain.getImageCount(); i++) {
        VulkanCommandBuffer& commandBuffer = vulkanContext.commandBuffers[i];
        if (commandBuffer.getHandle()) {
            commandBuffer.freeCommandBuffer(vulkanDevice);
        }
        commandBuffer.allocateCommandBuffer(true, vulkanDevice);
    }

    Logger::logInfo("Vulkan command buffers created and allocated.");
}

bool VulkanBackend::beginRenderpass(Renderpass &renderpass, RenderTarget &target) {
    VulkanCommandBuffer& commandBuffer = vulkanContext.getCurrentCommandBuffer();
    const auto vulkanRenderpass = reinterpret_cast<VulkanRenderpass *>(renderpass.getData());
    if (!vulkanRenderpass) {
        Logger::logFatal("Failed to cast Vulkan Renderpass in Renderpass: " + toString(renderpass.getId()));
        return false;
    }

    VkRenderPassBeginInfo beginInfo{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    beginInfo.renderPass = vulkanRenderpass->getHandle();
    beginInfo.framebuffer = static_cast<VkFramebuffer>(target.framebuffer);
    beginInfo.renderArea.offset.x = static_cast<int>(renderpass.getRenderArea().x);
    beginInfo.renderArea.offset.y = static_cast<int>(renderpass.getRenderArea().y);
    beginInfo.renderArea.extent.width = static_cast<int>(renderpass.getRenderArea().z);
    beginInfo.renderArea.extent.height = static_cast<int>(renderpass.getRenderArea().w);

    beginInfo.clearValueCount = 0;
    beginInfo.pClearValues = nullptr;

    VkClearValue clearValues[2]{};

    if (renderpass.hasFlag(RENDERPASS_CLEAR_COLOR)) {
        FF_Memory::ff_copy(clearValues[beginInfo.clearValueCount].color.float32, renderpass.getClearColor().elements, sizeof(float) * 4);
    }
    beginInfo.clearValueCount++; //Always increment regardless of result
    if (renderpass.hasFlag(RENDERPASS_CLEAR_DEPTH)) {
        FF_Memory::ff_copy(clearValues[beginInfo.clearValueCount].color.float32, renderpass.getClearColor().elements, sizeof(float) * 4);
        clearValues[beginInfo.clearValueCount].depthStencil.depth = vulkanRenderpass->getDepth();

        const bool doClearStencil = renderpass.hasFlag(RENDERPASS_CLEAR_STENCIL);
        clearValues[beginInfo.clearValueCount].depthStencil.stencil = doClearStencil ? vulkanRenderpass->getStencil() : 0;
        beginInfo.clearValueCount++;
    } else {
        for (unsigned int i = 0; i < target.attachmentCount; i++) {
            if (target.attachments[i].type == RENDER_TARGET_ATTACHMENT_TYPE_DEPTH) {
                beginInfo.clearValueCount++;
            }
        }
    }

    beginInfo.pClearValues = beginInfo.clearValueCount > 0 ? clearValues : nullptr;

    vkCmdBeginRenderPass(commandBuffer.getHandle(), &beginInfo, VK_SUBPASS_CONTENTS_INLINE);
    commandBuffer.setState(BUFFER_IN_RENDER_PASS);

    return true;
}

bool VulkanBackend::endRenderpass(Renderpass &renderpass) {
    VulkanCommandBuffer& commandBuffer = vulkanContext.getCurrentCommandBuffer();

    vkCmdEndRenderPass(commandBuffer.getHandle());
    commandBuffer.setState(BUFFER_RECORDING);

    return true;
}

bool VulkanBackend::createShader(Shader &shader, ShaderConfig& config, Renderpass &renderpass, const unsigned char stageCount, DynamicArray<String> &stageFileNames, DynamicArray<ShaderStage> &stages) {
    shader.setBackendShader(FF_Memory::ff_allocate<VulkanBackendShader>(RENDER));

    VkShaderStageFlags vkStages[VULKAN_SHADER_MAX_STAGES]{};

    for (unsigned char i = 0; i < stageCount; i++) {
        switch (stages[i]) {
            case SHADER_STAGE_FRAGMENT: {
                vkStages[i] = VK_SHADER_STAGE_FRAGMENT_BIT;
                break;
            }
            case SHADER_STAGE_VERTEX: {
                vkStages[i] = VK_SHADER_STAGE_VERTEX_BIT;
                break;
            }
            case SHADER_STAGE_GEOMETRY: {
                Logger::logWarn("SHADER_STAGE_GEOMETRY is not supported at this time.");
                vkStages[i] = VK_SHADER_STAGE_GEOMETRY_BIT;
                break;
            }
            case SHADER_STAGE_COMPUTE: {
                Logger::logWarn("SHADER_STAGE_COMPUTE is not supported at this time.");
                vkStages[i] = VK_SHADER_STAGE_COMPUTE_BIT;
                break;
            }
        }
    }

    constexpr unsigned int maxDescriptorAllocationCount = 1024;

    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();
    const auto pass = reinterpret_cast<VulkanRenderpass *>(renderpass.getData());

    //Uniform counts
    for (unsigned int i = 0; i < config.uniforms.getLength(); i++) {
        const ShaderScope scope = config.uniforms[i].scope;
        if (config.uniforms[i].type == SHADER_UNIFORM_TYPE_SAMPLER) {
            backendShader->incrementSamplerCount(scope);
        } else {
            backendShader->incrementUniformCount(scope);
        }
    }

    backendShader->setRenderpass(*pass);
    backendShader->setMaxDescriptorCount(maxDescriptorAllocationCount);

    if (!backendShader->setStages(stageCount, stages, stageFileNames)) return false;

    backendShader->initializeDescriptorSets(vulkanSwapchain.getImageCount());

    backendShader->setPoolSizes();

    if (backendShader->getGlobalUniformCount() > 0 || backendShader->getGlobalSamplerCount() > 0) {
        VulkanDescriptorSetConfig& setConfig = backendShader->getDescriptorSetConfig(backendShader->getConfig().descriptorSetCount);

        if (backendShader->getGlobalUniformCount() > 0) {
            const unsigned char bindingIndex = setConfig.bindingCount;
            setConfig.bindings[bindingIndex].binding = bindingIndex;
            setConfig.bindings[bindingIndex].descriptorCount = 1;
            setConfig.bindings[bindingIndex].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            setConfig.bindings[bindingIndex].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
            setConfig.bindingCount++;
        }

        if (backendShader->getGlobalSamplerCount() > 0) {
            const unsigned char bindingIndex = setConfig.bindingCount;
            setConfig.bindings[bindingIndex].binding = bindingIndex;
            setConfig.bindings[bindingIndex].descriptorCount = backendShader->getGlobalSamplerCount();
            setConfig.bindings[bindingIndex].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            setConfig.bindings[bindingIndex].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
            setConfig.samplerBindingIndex = bindingIndex;
            setConfig.bindingCount++;
        }

        backendShader->getConfig().descriptorSetCount++;
    }

    if (backendShader->getInstanceUniformCount() > 0 || backendShader->getInstanceSamplerCount() > 0) {
        VulkanDescriptorSetConfig& setConfig = backendShader->getDescriptorSetConfig(backendShader->getConfig().descriptorSetCount);

        if (backendShader->getInstanceUniformCount() > 0) {
            const unsigned char bindingIndex = setConfig.bindingCount;
            setConfig.bindings[bindingIndex].binding = bindingIndex;
            setConfig.bindings[bindingIndex].descriptorCount = 1;
            setConfig.bindings[bindingIndex].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            setConfig.bindings[bindingIndex].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
            setConfig.bindingCount++;
        }

        if (backendShader->getInstanceSamplerCount() > 0) {
            const unsigned char bindingIndex = setConfig.bindingCount;
            setConfig.bindings[bindingIndex].binding = bindingIndex;
            setConfig.bindings[bindingIndex].descriptorCount = backendShader->getInstanceSamplerCount();
            setConfig.bindings[bindingIndex].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            setConfig.bindings[bindingIndex].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
            setConfig.samplerBindingIndex = bindingIndex;
            setConfig.bindingCount++;
        }

        backendShader->getConfig().descriptorSetCount++;
    }

    //Invalidate Instance States here if it ever becomes a problem.

    backendShader->getConfig().cullMode = config.cullMode;

    return true;
}

bool VulkanBackend::initializeShader(Shader &shader) {
    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();

    for (unsigned int i = 0; i < backendShader->getStageCount(); i++) {
        if (!createModule(backendShader->getConfig().stages[i], backendShader->getStage(i))) {
            Logger::logError("Failed to create " + backendShader->getConfig().stages[i].fileName + " for shader " + shader.getName());
            return false;
        }
    }

    static VkFormat* types = nullptr;
    static VkFormat t[11];
    if (!types) {
        t[SHADER_ATTRIBUTE_TYPE_FLOAT32] = VK_FORMAT_R32_SFLOAT;
        t[SHADER_ATTRIBUTE_TYPE_FLOAT32_2] = VK_FORMAT_R32G32_SFLOAT;
        t[SHADER_ATTRIBUTE_TYPE_FLOAT32_3] = VK_FORMAT_R32G32B32_SFLOAT;
        t[SHADER_ATTRIBUTE_TYPE_FLOAT32_4] = VK_FORMAT_R32G32B32A32_SFLOAT;
        t[SHADER_ATTRIBUTE_TYPE_INT8] = VK_FORMAT_R8_SINT;
        t[SHADER_ATTRIBUTE_TYPE_UINT8] = VK_FORMAT_R8_UINT;
        t[SHADER_ATTRIBUTE_TYPE_INT16] = VK_FORMAT_R16_SINT;
        t[SHADER_ATTRIBUTE_TYPE_UINT16] = VK_FORMAT_R16_UINT;
        t[SHADER_ATTRIBUTE_TYPE_INT32] = VK_FORMAT_R32_SINT;
        t[SHADER_ATTRIBUTE_TYPE_UINT32] = VK_FORMAT_R32_UINT;
        types = t;
    }

    //Process attributes
    const unsigned int attributeCount = shader.getAttributes().getLength();
    unsigned int offset = 0;
    for (unsigned int i = 0; i < attributeCount; i++) {
        backendShader->setAttribute(i, types[shader.getAttribute(i).type], offset);
        offset += shader.getAttribute(i).size;
    }

    //Create descriptor pool
    if (!backendShader->createDescriptorPool(vulkanDevice, vulkanContext.allocator)) return false;

    //Create descriptor set layouts
    for (unsigned int i = 0; i < backendShader->getConfig().descriptorSetCount; i++) {
        if (!backendShader->createDescriptorSetLayout(i, vulkanDevice, vulkanContext.allocator)) return false;
    }

    //Viewport
    VkViewport viewport{};
    viewport.x = 0;
    viewport.y = static_cast<float>(vulkanContext.frameBufferHeight);
    viewport.width = static_cast<float>(vulkanContext.frameBufferWidth);
    viewport.height = static_cast<float>(vulkanContext.frameBufferHeight);
    viewport.minDepth = 0;
    viewport.maxDepth = 1;

    //Scissor
    VkRect2D scissor{};
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent.width = vulkanContext.frameBufferWidth;
    scissor.extent.height = vulkanContext.frameBufferHeight;

    VkPipelineShaderStageCreateInfo shaderStageCreateInfo[VULKAN_SHADER_MAX_STAGES]{};
    for (unsigned int i = 0; i < backendShader->getStageCount(); i++) {
        shaderStageCreateInfo[i] = backendShader->getStage(i).shaderStageCreateInfo;
    }

    VulkanPipelineConfig pipelineConfig{};
    pipelineConfig.renderpass = &backendShader->getRenderpass();
    pipelineConfig.stride = shader.getAttributeStride();
    pipelineConfig.attributeCount = shader.getAttributeCount();
    pipelineConfig.attributes = backendShader->getConfig().attributes;
    pipelineConfig.descriptorSetLayoutCount = backendShader->getConfig().descriptorSetCount;
    pipelineConfig.descriptorSetLayouts = &backendShader->getDescriptorSetLayout(0);
    pipelineConfig.stageCount = backendShader->getConfig().stageCount;
    pipelineConfig.shaderStages = shaderStageCreateInfo;
    pipelineConfig.viewport = viewport;
    pipelineConfig.scissor = scissor;
    pipelineConfig.cullMode = backendShader->getConfig().cullMode;
    pipelineConfig.bIsWireframe = false;
    pipelineConfig.shaderFlags = shader.getFlags();
    pipelineConfig.pushConstantRangeCount = shader.getPushConstantRangeCount();
    pipelineConfig.pushConstantRanges = shader.getPushConstantRanges();

    const bool result = backendShader->createPipeline(pipelineConfig, vulkanDevice,vulkanContext.allocator);

    if (!result) {
        Logger::logError("Failed to load pipeline for shader.");
        return false;
    }

    shader.setRequiredAlignment(vulkanDevice.getPhysicalDeviceProperties().limits.minUniformBufferOffsetAlignment);
    shader.setGlobalStride();
    shader.setInstanceStride();

    const unsigned long totalBufferSize = shader.getGlobalStride() + (shader.getInstanceStride() * MAX_MATERIAL_COUNT);
    backendShader->getUniformBuffer().initialize(RENDERBUFFER_TYPE_UNIFORM, totalBufferSize, true);
    if (!createBuffer(backendShader->getUniformBuffer())) {
        Logger::logError("Failed to create uniform buffer for shader: " + shader.getName());
        return false;
    }
    bindBuffer(backendShader->getUniformBuffer(), 0);

    if (!backendShader->getUniformBuffer().allocateBuffer(shader.getGlobalStride(), shader.getGlobalOffset())) {
        Logger::logError("Failed to allocate uniform buffer space for shader: " + shader.getName());
        return false;
    }

    backendShader->setUniformBufferBlock(mapBufferMemory(backendShader->getUniformBuffer(), 0, VK_WHOLE_SIZE));
    backendShader->finalizeDescriptorSets(vulkanSwapchain.getImageCount(), GLOBAL_DESCRIPTOR_SET_INDEX, vulkanDevice);

    return true;
}

void VulkanBackend::destroyShader(Shader &shader) {
    if (!shader.getBackendShader()) return;

    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();

    //Destroy the uniform buffer.
    unmapBufferMemory(backendShader->getUniformBuffer(), 0, VK_WHOLE_SIZE);
    destroyBuffer(backendShader->getUniformBuffer());

    backendShader->shutdown(vulkanDevice, vulkanContext.allocator);

    FF_Memory::ff_free<VulkanBackendShader>(shader.getBackendShader(), RENDER);
    shader.setBackendShader(nullptr);
}

bool VulkanBackend::useShader(Shader &shader) {
    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();
    backendShader->getPipeline().bindPipeline(vulkanContext.getCurrentCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS);
    return true;
}

bool VulkanBackend::bindShaderGlobals(Shader &shader) {
    shader.setBoundOffset(shader.getGlobalOffset());
    return true;
}

void VulkanBackend::bindShaderInstance(Shader &shader, unsigned instanceId) {
    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();

    shader.setBoundInstanceId(instanceId);
    const VulkanShaderInstanceState& state = backendShader->getInstanceState(instanceId);
    shader.setBoundOffset(state.offset);
}

bool VulkanBackend::setUniform(Shader &shader, ShaderUniform &uniform, void *value) {
    const auto backendShader = shader.getBackendShader<VulkanBackendShader>();

    if (uniform.type == SHADER_UNIFORM_TYPE_SAMPLER) {
        if (uniform.scope == SHADER_SCOPE_GLOBAL) {
            shader.setTextureMap(uniform.location, static_cast<TextureMap*>(value));
        } else {
            if (backendShader->getInstanceState(shader.getBoundInstanceId()).instanceTextureMaps.getLength() == 0) {
                Logger::logFatal("Backend Shader instance texture maps is empty!");
                return false;
            }
            backendShader->getInstanceState(shader.getBoundInstanceId()).instanceTextureMaps[uniform.location] = static_cast<TextureMap*>(value);
        }
    } else {
        if (uniform.scope == SHADER_SCOPE_LOCAL) {
            VkCommandBuffer& commandBuffer = vulkanContext.getCurrentCommandBuffer().getHandle();
            vkCmdPushConstants(commandBuffer, backendShader->getPipeline().getPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, uniform.offset, uniform.size, value);
        } else {
            auto* address = static_cast<unsigned char*>(backendShader->getUniformBufferMemoryBlock());
            address += shader.getBoundOffset() + uniform.offset;
            FF_Memory::ff_copy(address, value, uniform.size);
        }
    }

    return true;
}

bool VulkanBackend::applyShaderGlobals(Shader &shader) {
    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();
    VkCommandBuffer& commandBuffer = vulkanContext.getCurrentCommandBuffer().getHandle();
    VkDescriptorSet& globalDescriptor = backendShader->getDescriptorSet(vulkanContext.imageIndex);

    VkDescriptorBufferInfo bufferInfo{};
    bufferInfo.buffer = reinterpret_cast<VulkanBuffer *>(backendShader->getUniformBuffer().getInternalBuffer())->handle;
    bufferInfo.offset = shader.getGlobalOffset();
    bufferInfo.range = shader.getGlobalStride();

    VkWriteDescriptorSet descriptorWrite = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    descriptorWrite.dstSet = globalDescriptor;
    descriptorWrite.dstBinding = 0;
    descriptorWrite.dstArrayElement = 0;
    descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    descriptorWrite.descriptorCount = 1;
    descriptorWrite.pBufferInfo = &bufferInfo;

    VkWriteDescriptorSet descriptorWrites[2]{};
    descriptorWrites[0] = descriptorWrite;

    unsigned int globalSetBindingCount = backendShader->getConfig().descriptorSets[GLOBAL_DESCRIPTOR_SET_INDEX].bindingCount;
    if (globalSetBindingCount > 1) {
        globalSetBindingCount = 1;
        Logger::logError("Global image samplers are not supported at this time.");
    }

    vkUpdateDescriptorSets(vulkanDevice.getLogicalDevice(), globalSetBindingCount, descriptorWrites, 0, nullptr);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, backendShader->getPipeline().getPipelineLayout(), 0, 1, &globalDescriptor, 0, nullptr);
    return true;
}

bool VulkanBackend::applyShaderInstance(Shader &shader, const bool update) {
    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();

    if (backendShader->getInstanceUniformCount() == 0 && backendShader->getInstanceSamplerCount() == 0) {
        Logger::logError("Cannot apply shader because the shader does not support instances.");
        return false;
    }
    
    VkCommandBuffer& commandBuffer = vulkanContext.getCurrentCommandBuffer().getHandle();

    VulkanShaderInstanceState& state = backendShader->getInstanceState(shader.getBoundInstanceId());
    VkDescriptorSet& instanceDescriptor = state.descriptorSetState.descriptorSets[vulkanContext.imageIndex];

    if (update) {
        VkWriteDescriptorSet descriptorWrites[2]{};
        unsigned int descriptorCount = 0;
        unsigned int descriptorIndex = 0;

        VkDescriptorBufferInfo bufferInfo{};
        VkWriteDescriptorSet instanceDescriptorWrite = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};

        if (backendShader->getInstanceUniformCount() > 0) {
            unsigned char& instanceGeneration = state.descriptorSetState.descriptorStates[descriptorIndex].generations[vulkanContext.imageIndex];

            if (instanceGeneration == INVALID_ID_U8) {
                bufferInfo.buffer = reinterpret_cast<VulkanBuffer *>(backendShader->getUniformBuffer().getInternalBuffer())->handle;
                bufferInfo.offset = state.offset;
                bufferInfo.range = shader.getInstanceStride();

                instanceDescriptorWrite.dstSet = instanceDescriptor;
                instanceDescriptorWrite.dstBinding = descriptorIndex;
                instanceDescriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
                instanceDescriptorWrite.descriptorCount = 1;
                instanceDescriptorWrite.pBufferInfo = &bufferInfo;

                descriptorWrites[descriptorCount] = instanceDescriptorWrite;
                descriptorCount++;

                instanceGeneration = 1;
            }

            descriptorIndex++;
        }

        VkDescriptorImageInfo imageInfos[VULKAN_SHADER_MAX_GLOBAL_TEXTURES]{};
        VkWriteDescriptorSet samplerDescriptor{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        if (backendShader->getInstanceSamplerCount() > 0) {
            const unsigned char samplerBindingIndex = backendShader->getConfig().descriptorSets[INSTANCE_DESCRIPTOR_SET_INDEX].samplerBindingIndex;
            const unsigned int totalSamplerCount = backendShader->getConfig().descriptorSets[INSTANCE_DESCRIPTOR_SET_INDEX].bindings[samplerBindingIndex].descriptorCount;
            unsigned int updateSamplerCount = 0;
            for (unsigned int i = 0; i < totalSamplerCount; i++) {
                const TextureMap* map = backendShader->getInstanceState(shader.getBoundInstanceId()).instanceTextureMaps[i];
                if (map == nullptr) {
                    Logger::logError("Texture map is null. Memory corruption is highly likely.");
                    return false;
                }
                Texture* texture = map->texture;
                if (texture == nullptr) {
                    Logger::logFatal("Cannot apply shader instance because texture is null!");
                    return false;
                }

                //This is true when a model is loaded but the texture is still loading.
                if (texture->generation == INVALID_ID_U32) {
                    switch (map->use) {
                        case TEXTURE_USE_MAP_DIFFUSE: {
                            texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultDiffuseTexture();
                            break;
                        }
                        case TEXTURE_USE_MAP_SPECULAR: {
                            texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultSpecularTexture();
                            break;
                        }
                        case TEXTURE_USE_MAP_NORMAL: {
                            texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultNormalTexture();
                            break;
                        }
                        default: {
                            Logger::logWarn("Undefined texture use case: " + toString(map->use));
                            texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultDiffuseTexture();
                            break;
                        }
                    }
                }

                VulkanImage& image = *static_cast<VulkanImage *>(texture->data);
                imageInfos[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                imageInfos[i].imageView = image.getImageView();
                imageInfos[i].sampler = static_cast<VkSampler>(map->data);

                updateSamplerCount++;
            }

            samplerDescriptor.dstSet = instanceDescriptor;
            samplerDescriptor.dstBinding = descriptorIndex;
            samplerDescriptor.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            samplerDescriptor.descriptorCount = updateSamplerCount;
            samplerDescriptor.pImageInfo = imageInfos;
            descriptorWrites[descriptorCount] = samplerDescriptor;
            descriptorCount++;
        }

        if (descriptorCount > 0) {
            vkUpdateDescriptorSets(vulkanDevice.getLogicalDevice(), descriptorCount, descriptorWrites, 0,nullptr);
        }
    }

    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, backendShader->getPipeline().getPipelineLayout(), 1, 1, &instanceDescriptor, 0, nullptr);
    return true;
}

Texture * VulkanBackend::getWindowAttachment(const unsigned char index) {
    if (index >= vulkanSwapchain.getImageCount()) {
        Logger::logFatal("Cannot obtain color attachment index that is out of range. Got " + toString(index) + " but the size is " + toString(vulkanSwapchain.getImageCount()));
        return nullptr;
    }

    return &vulkanSwapchain.getTexture(index);
}

Texture * VulkanBackend::getDepthAttachment(const unsigned char index) {
    if (index >= vulkanSwapchain.getImageCount()) {
        Logger::logFatal("Cannot obtain depth attachment index that is out of range. Got " + toString(index) + " but the size is " + toString(vulkanSwapchain.getImageCount()));
        return nullptr;
    }

    return &vulkanSwapchain.getDepthTexture(index);
}

unsigned char VulkanBackend::getWindowAttachmentIndex() {
    return static_cast<unsigned char>(vulkanContext.imageIndex);
}

void VulkanBackend::createRenderTarget(const unsigned char attachmentCount, RenderTargetAttachment *attachments, Renderpass &renderpass, const unsigned width, const unsigned height, RenderTarget &outTarget) {
    VkImageView attachmentViews[32]{};
    for (unsigned int i = 0; i < attachmentCount; i++) {
        attachmentViews[i] = static_cast<VulkanImage *>(attachments[i].texture->data)->getImageView();
        outTarget.attachments[i] = attachments[i];
    }

    VkFramebufferCreateInfo framebufferCreateInfo{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    framebufferCreateInfo.renderPass = reinterpret_cast<VulkanRenderpass *>(renderpass.getData())->getHandle();
    framebufferCreateInfo.attachmentCount = attachmentCount;
    framebufferCreateInfo.pAttachments = attachmentViews;
    framebufferCreateInfo.width = width;
    framebufferCreateInfo.height = height;
    framebufferCreateInfo.layers = 1;

    VulkanUtils::vulkanCheck(vkCreateFramebuffer(vulkanDevice.getLogicalDevice(), &framebufferCreateInfo, vulkanContext.allocator, reinterpret_cast<VkFramebuffer *>(&outTarget.framebuffer)));
}

void VulkanBackend::destroyRenderTarget(RenderTarget &target, const bool freeMemory) {
    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());

    if (target.framebuffer) {
        vkDestroyFramebuffer(vulkanDevice.getLogicalDevice(), static_cast<VkFramebuffer>(target.framebuffer), vulkanContext.allocator);
        target.framebuffer = nullptr;
    }

    if (freeMemory) {
        FF_Memory::ff_free_recursive<RenderTargetAttachment>(target.attachments, ARRAY, target.attachmentCount);
        target.attachments = nullptr;
        target.attachmentCount = 0;
    }
}

bool VulkanBackend::createRenderpass(RenderpassConfig &config, Renderpass &outRenderpass) {
    auto pass = FF_Memory::ff_allocate<VulkanRenderpass>(RENDER);
    pass->setupFramebuffers(vulkanSwapchain.getImageCount());
    outRenderpass.setData(pass);

    pass->setDepth(config.depth);
    pass->setStencil(config.stencil);

    //Subpass
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

    //Attachments
    DynamicArray<VkAttachmentDescription> attachmentDescriptions{config.targetConfig.attachments.getLength()};
    DynamicArray<VkAttachmentDescription> colorAttachmentDescriptions{config.targetConfig.attachments.getLength()};
    DynamicArray<VkAttachmentDescription> depthAttachmentDescriptions{config.targetConfig.attachments.getLength()};

    for (unsigned int i = 0; i < config.targetConfig.attachments.getLength(); i++) {
        RenderTargetAttachmentConfig& attachmentConfig = config.targetConfig.attachments[i];
        VkAttachmentDescription attachmentDescription{};
        switch (attachmentConfig.type) {
            case RENDER_TARGET_ATTACHMENT_TYPE_COLOR: {
                bool doClearColor = outRenderpass.hasFlag(RENDERPASS_CLEAR_COLOR);

                //Source
                if (attachmentConfig.source == RENDER_TARGET_ATTACHMENT_SOURCE_DEFAULT) {
                    attachmentDescription.format = vulkanSwapchain.getImageFormat().format;
                } else {
                    attachmentDescription.format = VK_FORMAT_R8G8B8A8_UNORM;
                }

                attachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;

                //Load ops
                if (attachmentConfig.loadOperation == RENDER_TARGET_ATTACHMENT_LOAD_OP_DONT_CARE) {
                    attachmentDescription.loadOp = doClearColor ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                } else {
                    if (attachmentConfig.loadOperation == RENDER_TARGET_ATTACHMENT_LOAD_OP_LOAD) {
                        if (doClearColor) {
                            Logger::logWarn("Color attachment load op set to load but also set to clear. This is not allowed.");
                            attachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
                        } else {
                            attachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
                        }
                    } else {
                        Logger::logFatal("Invalid combination of load operations and clear flags for color attachments.");
                        return false;
                    }
                }

                //Store ops
                if (attachmentConfig.storeOperation == RENDER_TARGET_ATTACHMENT_STORE_OP_DONT_CARE) {
                    attachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                } else if (attachmentConfig.storeOperation == RENDER_TARGET_ATTACHMENT_STORE_OP_STORE) {
                    attachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                } else {
                    Logger::logFatal("Invalid store operation set for color attachment.");
                    return false;
                }

                //Stencils are not used by color attachments
                attachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                attachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;

                //Layouts
                attachmentDescription.initialLayout = attachmentConfig.loadOperation == RENDER_TARGET_ATTACHMENT_LOAD_OP_LOAD ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
                attachmentDescription.finalLayout = attachmentConfig.bPresentAfter ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                attachmentDescription.flags = 0;

                colorAttachmentDescriptions.push(attachmentDescription);
                break;
            }
            case RENDER_TARGET_ATTACHMENT_TYPE_DEPTH: {
                bool doClearColor = outRenderpass.hasFlag(RENDERPASS_CLEAR_DEPTH);

                //Source
                if (attachmentConfig.source == RENDER_TARGET_ATTACHMENT_SOURCE_DEFAULT) {
                    attachmentDescription.format = vulkanDevice.getDepthFormat();
                } else {
                    attachmentDescription.format = vulkanDevice.getDepthFormat();
                }

                attachmentDescription.samples = VK_SAMPLE_COUNT_1_BIT;

                //Load ops
                if (attachmentConfig.loadOperation == RENDER_TARGET_ATTACHMENT_LOAD_OP_DONT_CARE) {
                    attachmentDescription.loadOp = doClearColor ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                } else {
                    if (attachmentConfig.loadOperation == RENDER_TARGET_ATTACHMENT_LOAD_OP_LOAD) {
                        if (doClearColor) {
                            Logger::logWarn("depth attachment load op set to load but also set to clear. This is not allowed.");
                            attachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
                        } else {
                            attachmentDescription.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
                        }
                    } else {
                        Logger::logFatal("Invalid combination of load operations and clear flags for depth attachments.");
                        return false;
                    }
                }

                //Store ops
                if (attachmentConfig.storeOperation == RENDER_TARGET_ATTACHMENT_STORE_OP_DONT_CARE) {
                    attachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                } else if (attachmentConfig.storeOperation == RENDER_TARGET_ATTACHMENT_STORE_OP_STORE) {
                    attachmentDescription.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                } else {
                    Logger::logFatal("Invalid store operation set for depth attachment.");
                    return false;
                }

                //Stencils
                attachmentDescription.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                attachmentDescription.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;

                //Layouts
                attachmentDescription.initialLayout = attachmentConfig.loadOperation == RENDER_TARGET_ATTACHMENT_LOAD_OP_LOAD ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
                attachmentDescription.finalLayout = attachmentConfig.bPresentAfter ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
                attachmentDescription.flags = 0;

                depthAttachmentDescriptions.push(attachmentDescription);
                break;
            }
            default: {
                break;
            }
        }

        attachmentDescriptions.push(attachmentDescription);
    }

    unsigned int attachmentsAdded = 0;

    //Color attachments
    VkAttachmentReference* colorAttachmentReferences = nullptr;
    unsigned int colorAttachmentCount = colorAttachmentDescriptions.getLength();
    if (colorAttachmentCount > 0) {
        colorAttachmentReferences = FF_Memory::ff_allocate_recursive<VkAttachmentReference>(ARRAY, colorAttachmentCount);
        for (unsigned int i = 0; i < colorAttachmentCount; i++) {
            colorAttachmentReferences[i].attachment = attachmentsAdded;
            colorAttachmentReferences[i].layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            attachmentsAdded++;
        }

        subpass.colorAttachmentCount = colorAttachmentCount;
        subpass.pColorAttachments = colorAttachmentReferences;
    } else {
        subpass.colorAttachmentCount = 0;
        subpass.pColorAttachments = nullptr;
    }

    //Depth Attachments
    VkAttachmentReference* depthAttachmentReferences = nullptr;
    unsigned int depthAttachmentCount = depthAttachmentDescriptions.getLength();
    if (depthAttachmentCount > 0) {
        assert(depthAttachmentCount == 1 && "Depth attachment count cannot be greater than 1.");
        depthAttachmentReferences = FF_Memory::ff_allocate_recursive<VkAttachmentReference>(ARRAY, depthAttachmentCount);
        for (unsigned int i = 0; i < depthAttachmentCount; i++) {
            depthAttachmentReferences[i].attachment = attachmentsAdded;
            depthAttachmentReferences[i].layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            attachmentsAdded++;
        }

        subpass.pDepthStencilAttachment = depthAttachmentReferences;
    } else {
        subpass.pDepthStencilAttachment = nullptr;
    }

    //Input from a shader
    subpass.inputAttachmentCount = 0;
    subpass.pInputAttachments = nullptr;

    //Multisampling
    subpass.pResolveAttachments = nullptr;

    //Attachements not used in this subpass but are needed for the next subpass
    subpass.preserveAttachmentCount = 0;
    subpass.pResolveAttachments = nullptr;

    //Dependencies for render pass
    VkSubpassDependency dependency;
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependency.dependencyFlags = 0;

    //Create render pass
    VkRenderPassCreateInfo renderPassCreateInfo{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    renderPassCreateInfo.attachmentCount = attachmentsAdded;
    renderPassCreateInfo.pAttachments = attachmentDescriptions.getData();
    renderPassCreateInfo.subpassCount = 1;
    renderPassCreateInfo.pSubpasses = &subpass;
    renderPassCreateInfo.dependencyCount = 1;
    renderPassCreateInfo.pDependencies = &dependency;
    renderPassCreateInfo.pNext = nullptr;
    renderPassCreateInfo.flags = 0;

    VulkanUtils::vulkanCheck(vkCreateRenderPass(vulkanDevice.getLogicalDevice(), &renderPassCreateInfo, vulkanContext.allocator, &pass->getHandle()));

    //Cleanup
    FF_Memory::ff_free_recursive<VkAttachmentReference>(colorAttachmentReferences, ARRAY, colorAttachmentCount);
    FF_Memory::ff_free_recursive<VkAttachmentReference>(depthAttachmentReferences, ARRAY, depthAttachmentCount);

    colorAttachmentDescriptions.shutdown();
    depthAttachmentDescriptions.shutdown();
    attachmentDescriptions.shutdown();

    return true;
}

void VulkanBackend::destroyRenderpass(Renderpass &renderpass) {
    if (!renderpass.getData()) return;

    VulkanRenderpass& pass = *reinterpret_cast<VulkanRenderpass *>(renderpass.getData());

    if (pass.getHandle() != VK_NULL_HANDLE) {
        pass.destroyFramebuffers(vulkanDevice, vulkanContext.allocator);
        vkDestroyRenderPass(vulkanDevice.getLogicalDevice(), pass.getHandle(), vulkanContext.allocator);
        pass.shutdown();

        FF_Memory::ff_free<VulkanRenderpass>(&pass, RENDER);
        renderpass.setData(nullptr);
    }
}

bool VulkanBackend::createBuffer(RenderBuffer &buffer) {
    VulkanBuffer internalBuffer{};

    switch (buffer.getType()) {
        case RENDERBUFFER_TYPE_VERTEX: {
            internalBuffer.usageFlags = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
            internalBuffer.memoryPropertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
            break;
        }
        case RENDERBUFFER_TYPE_INDEX: {
            internalBuffer.usageFlags = VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
            internalBuffer.memoryPropertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
            break;
        }
        case RENDERBUFFER_TYPE_UNIFORM: {
            const unsigned int deviceLocalBits = vulkanDevice.supportsDeviceLocalBit() ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT : 0;
            internalBuffer.usageFlags = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
            internalBuffer.memoryPropertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | deviceLocalBits;
            break;
        }
        case RENDERBUFFER_TYPE_STAGING: {
            internalBuffer.usageFlags = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
            internalBuffer.memoryPropertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
            break;
        }
        case RENDERBUFFER_TYPE_READ: {
            internalBuffer.usageFlags = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            internalBuffer.memoryPropertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
            break;
        }
        case RENDERBUFFER_TYPE_STORAGE: {
            Logger::logError("Storage buffers are not currently supported.");
            return false;
        }
        default: {
            Logger::logError("Unknown buffer type: " + toString(buffer.getType()));
            return false;
        }
    }

    VkBufferCreateInfo bufferCreateInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferCreateInfo.size = buffer.getTotalSize();
    bufferCreateInfo.usage = internalBuffer.usageFlags;
    bufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VulkanUtils::vulkanCheck(vkCreateBuffer(vulkanDevice.getLogicalDevice(), &bufferCreateInfo, vulkanContext.allocator, &internalBuffer.handle));
    vkGetBufferMemoryRequirements(vulkanDevice.getLogicalDevice(), internalBuffer.handle, &internalBuffer.memoryRequirements);
    internalBuffer.memoryIndex = VulkanUtils::findMemoryIndex(static_cast<int>(internalBuffer.memoryRequirements.memoryTypeBits), internalBuffer.memoryPropertyFlags, vulkanDevice.getPhysicalDevice());

    if (internalBuffer.memoryIndex == -1) {
        Logger::logError("Failed to create vulkan buffer because the required memory index was not found.");
        return false;
    }

    VkMemoryAllocateInfo memoryAllocateInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    memoryAllocateInfo.allocationSize = internalBuffer.memoryRequirements.size;
    memoryAllocateInfo.memoryTypeIndex = static_cast<unsigned int>(internalBuffer.memoryIndex);

    VkResult result = vkAllocateMemory(vulkanDevice.getLogicalDevice(), &memoryAllocateInfo, vulkanContext.allocator, &internalBuffer.deviceMemory);
    const bool isDeviceMemory = (internalBuffer.memoryPropertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

    FF_Memory::reportAllocation(internalBuffer.memoryRequirements.size, isDeviceMemory ? GPU : RENDER_BACKEND_MANUAL);

    if (result != VK_SUCCESS) {
        Logger::logError("Failed to allocate vulkan buffer memory: " + toString(result));
        return false;
    }

    buffer.setInternalBuffer(FF_Memory::ff_allocate<VulkanBuffer>(RENDER_BACKEND_MANUAL));
    *reinterpret_cast<VulkanBuffer *>(buffer.getInternalBuffer()) = internalBuffer;

    return true;
}

void VulkanBackend::destroyBuffer(RenderBuffer &buffer) {
    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());

    const auto internalBuffer = reinterpret_cast<VulkanBuffer *>(buffer.getInternalBuffer());
    if (!internalBuffer) return;

    if (internalBuffer->deviceMemory) {
        vkFreeMemory(vulkanDevice.getLogicalDevice(), internalBuffer->deviceMemory, vulkanContext.allocator);
        internalBuffer->deviceMemory = nullptr;
    }
    if (internalBuffer->handle) {
        vkDestroyBuffer(vulkanDevice.getLogicalDevice(), internalBuffer->handle, vulkanContext.allocator);
        internalBuffer->handle = nullptr;
    }

    const bool isDeviceMemory = (internalBuffer->memoryPropertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

    FF_Memory::removeReport(internalBuffer->memoryRequirements.size, isDeviceMemory ? GPU : RENDER_BACKEND_MANUAL);
    FF_Memory::ff_clear(&internalBuffer->memoryRequirements, sizeof(VkMemoryRequirements));
    internalBuffer->usageFlags = 0;
    internalBuffer->bIsLocked = false;

    FF_Memory::ff_free<VulkanBuffer>(buffer.getInternalBuffer(),  RENDER_BACKEND_MANUAL);
}

bool VulkanBackend::bindBuffer(RenderBuffer &buffer, const ULong offset) {
    if (!buffer.getInternalBuffer()) {
        Logger::logError("Cannot bind vulkan buffer. Vulkan buffer is null.");
        return false;
    }

    const VulkanBuffer& internalBuffer = *reinterpret_cast<VulkanBuffer*>(buffer.getInternalBuffer());
    VulkanUtils::vulkanCheck(vkBindBufferMemory(vulkanDevice.getLogicalDevice(), internalBuffer.handle, internalBuffer.deviceMemory, offset));

    return true;
}

bool VulkanBackend::unbindBuffer(RenderBuffer &buffer) {
    if (!buffer.getInternalBuffer()) {
        Logger::logError("Cannot unbind vulkan buffer. Vulkan buffer is null.");
        return false;
    }

    return true;
}

void * VulkanBackend::mapBufferMemory(RenderBuffer &buffer, const ULong offset, const ULong size) {
    if (!buffer.getInternalBuffer()) {
        Logger::logError("Cannot map vulkan buffer memory. Vulkan buffer is null.");
        return nullptr;
    }

    const VulkanBuffer& internalBuffer = *reinterpret_cast<VulkanBuffer*>(buffer.getInternalBuffer());
    void* data = nullptr;
    VulkanUtils::vulkanCheck(vkMapMemory(vulkanDevice.getLogicalDevice(), internalBuffer.deviceMemory, offset, size, 0, &data));
    return data;
}

void VulkanBackend::unmapBufferMemory(RenderBuffer &buffer, ULong offset, ULong size) {
    if (!buffer.getInternalBuffer()) {
        Logger::logError("Cannot unmap vulkan buffer memory. Vulkan buffer is null.");
        return;
    }

    const VulkanBuffer& internalBuffer = *reinterpret_cast<VulkanBuffer*>(buffer.getInternalBuffer());
    vkUnmapMemory(vulkanDevice.getLogicalDevice(), internalBuffer.deviceMemory);
}

bool VulkanBackend::flushBuffer(RenderBuffer &buffer, const ULong offset, const ULong size) {
    if (!buffer.getInternalBuffer()) {
        Logger::logError("Cannot flush vulkan buffer memory. Vulkan buffer is null.");
        return false;
    }

    const VulkanBuffer& internalBuffer = *reinterpret_cast<VulkanBuffer*>(buffer.getInternalBuffer());

    if (!hasFlag(internalBuffer, VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
        VkMappedMemoryRange mappedMemoryRange{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};
        mappedMemoryRange.memory = internalBuffer.deviceMemory;
        mappedMemoryRange.offset = offset;
        mappedMemoryRange.size = size;
        VulkanUtils::vulkanCheck(vkFlushMappedMemoryRanges(vulkanDevice.getLogicalDevice(), 1, &mappedMemoryRange));
    }

    return true;
}

bool VulkanBackend::readBuffer(RenderBuffer &buffer, const ULong offset, const ULong size, void *& outMemory) {
    if (!buffer.getInternalBuffer() || outMemory == nullptr) {
        Logger::logError("Cannot read vulkan buffer memory. Vulkan buffer is null or outMemory is null.");
        return false;
    }

    const VulkanBuffer& internalBuffer = *reinterpret_cast<VulkanBuffer*>(buffer.getInternalBuffer());

    if (hasFlag(internalBuffer, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) && !hasFlag(internalBuffer, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
        RenderBuffer read{};

        read.initialize(RENDERBUFFER_TYPE_READ, size, false);
        if(!createBuffer(read)) {
            Logger::logError("Cannot read vulkan buffer. Failed to create read buffer.");
            return false;
        }
        bindBuffer(read, 0);

        const VulkanBuffer& internalRead = *reinterpret_cast<VulkanBuffer*>(read.getInternalBuffer());

        copyBufferRange(buffer, offset, read, 0, size);

        void* mappedData = nullptr;
        VulkanUtils::vulkanCheck(vkMapMemory(vulkanDevice.getLogicalDevice(), internalRead.deviceMemory, 0, size, 0, &mappedData));
        FF_Memory::ff_copy(outMemory, mappedData, size);
        vkUnmapMemory(vulkanDevice.getLogicalDevice(), internalRead.deviceMemory);

        unbindBuffer(read);
        read.shutdown();
        destroyBuffer(read);
    } else {
        void* data = nullptr;

        VulkanUtils::vulkanCheck(vkMapMemory(vulkanDevice.getLogicalDevice(), internalBuffer.deviceMemory, offset, size, 0, &data));
        FF_Memory::ff_copy(outMemory, data, size);
        vkUnmapMemory(vulkanDevice.getLogicalDevice(), internalBuffer.deviceMemory);
    }

    return true;
}

bool VulkanBackend::resizeBuffer(RenderBuffer &buffer, const ULong newSize) {
    if (!buffer.getInternalBuffer()) return false;

    auto& internalBuffer = *reinterpret_cast<VulkanBuffer *>(buffer.getInternalBuffer());

    VkBufferCreateInfo bufferCreateInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferCreateInfo.size = newSize;
    bufferCreateInfo.usage = internalBuffer.usageFlags;
    bufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkBuffer newBuffer{};
    VulkanUtils::vulkanCheck(vkCreateBuffer(vulkanDevice.getLogicalDevice(), &bufferCreateInfo, vulkanContext.allocator, &newBuffer));

    VkMemoryRequirements memoryRequirements{};
    vkGetBufferMemoryRequirements(vulkanDevice.getLogicalDevice(), newBuffer, &memoryRequirements);

    VkMemoryAllocateInfo memoryAllocateInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    memoryAllocateInfo.allocationSize = memoryRequirements.size;
    memoryAllocateInfo.memoryTypeIndex = static_cast<unsigned int>(internalBuffer.memoryIndex);

    VkDeviceMemory newDeviceMemory{};
    VkResult result = vkAllocateMemory(vulkanDevice.getLogicalDevice(), &memoryAllocateInfo, vulkanContext.allocator, &newDeviceMemory);
    if (result != VK_SUCCESS) {
        Logger::logError("Failed to allocatme memory in order to resize vulkan buffer.");
        return false;
    }

    VulkanUtils::vulkanCheck(vkBindBufferMemory(vulkanDevice.getLogicalDevice(), newBuffer, newDeviceMemory, 0));
    copyBufferRange(internalBuffer.handle, 0, newBuffer, 0, buffer.getTotalSize());

    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());

    if (internalBuffer.deviceMemory) {
        vkFreeMemory(vulkanDevice.getLogicalDevice(), internalBuffer.deviceMemory, vulkanContext.allocator);
        internalBuffer.deviceMemory = nullptr;
    }
    if (internalBuffer.handle) {
        vkDestroyBuffer(vulkanDevice.getLogicalDevice(), internalBuffer.handle, vulkanContext.allocator);
        internalBuffer.handle = nullptr;
    }

    const bool isDeviceMemory = (internalBuffer.memoryPropertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    FF_Memory::removeReport(internalBuffer.memoryRequirements.size, isDeviceMemory ? GPU : RENDER_BACKEND_MANUAL);
    internalBuffer.memoryRequirements = memoryRequirements;
    FF_Memory::reportAllocation(internalBuffer.memoryRequirements.size, isDeviceMemory ? GPU : RENDER_BACKEND_MANUAL);

    internalBuffer.deviceMemory = newDeviceMemory;
    internalBuffer.handle = newBuffer;

    return true;
}

bool VulkanBackend::loadBufferRange(RenderBuffer &buffer, const ULong offset, const ULong size, const void *data) {
    if (!buffer.getInternalBuffer() || !data) {
        Logger::logError("Vulkan cannot load buffer range. internal data or data is null!");
        return false;
    }

    const auto& internalBuffer = *reinterpret_cast<VulkanBuffer *>(buffer.getInternalBuffer());
    if (hasFlag(internalBuffer, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) && !hasFlag(internalBuffer, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
        RenderBuffer staging{};
        staging.initialize(RENDERBUFFER_TYPE_STAGING, size, false);
        if (!createBuffer(staging)) {
            Logger::logError("Failed to load buffer range. Failed to create staging buffer.");
            return false;
        }
        bindBuffer(staging, 0);
        loadBufferRange(staging, 0, size, data);
        copyBufferRange(staging, 0, buffer, offset, size);
        unbindBuffer(staging);
        staging.shutdown();
        destroyBuffer(staging);
    } else {
        void* dataPtr = nullptr;
        VulkanUtils::vulkanCheck(vkMapMemory(vulkanDevice.getLogicalDevice(), internalBuffer.deviceMemory, offset, size, 0, &dataPtr));
        FF_Memory::ff_copy(dataPtr, data, size);
        vkUnmapMemory(vulkanDevice.getLogicalDevice(), internalBuffer.deviceMemory);
    }

    return true;
}

bool VulkanBackend::copyBufferRange(RenderBuffer &source, const ULong sourceOffset, RenderBuffer &destination, const ULong destOffset, const ULong size) {
    if (!source.getInternalBuffer() || !destination.getInternalBuffer()) {
        Logger::logError("Cannot copy buffer range because source or destination buffers are null.");
        return false;
    }

    return copyBufferRange(reinterpret_cast<VulkanBuffer *>(source.getInternalBuffer())->handle, sourceOffset, reinterpret_cast<VulkanBuffer *>(destination.getInternalBuffer())->handle, destOffset, size);
}

bool VulkanBackend::drawBuffer(RenderBuffer &buffer, const ULong offset, const unsigned elementCount, const bool bindOnly) {
    VulkanCommandBuffer& commandBuffer = vulkanContext.getCurrentCommandBuffer();

    if (buffer.getType() == RENDERBUFFER_TYPE_VERTEX) {
        VkDeviceSize offsets[1] = {offset};
        vkCmdBindVertexBuffers(commandBuffer.getHandle(), 0, 1, &reinterpret_cast<VulkanBuffer *>(buffer.getInternalBuffer())->handle, offsets);
        if (!bindOnly) {
            vkCmdDraw(commandBuffer.getHandle(), elementCount, 1, 0, 0);
        }
        return true;
    }
    if (buffer.getType() == RENDERBUFFER_TYPE_INDEX) {
        vkCmdBindIndexBuffer(commandBuffer.getHandle(), reinterpret_cast<VulkanBuffer *>(buffer.getInternalBuffer())->handle, offset, VK_INDEX_TYPE_UINT32);
        if (!bindOnly) {
            vkCmdDrawIndexed(commandBuffer.getHandle(), elementCount, 1, 0, 0, 0);
        }
        return true;
    }

    Logger::logError("Cannot draw buffer of type " + toString(buffer.getType()));
    return false;
}

unsigned char VulkanBackend::getWindowAttachmentCount() {
    return static_cast<unsigned char>(vulkanSwapchain.getImageCount());
}

void VulkanBackend::setViewport(const Vector4f rectangle) {
    VkViewport viewport{};
    viewport.x = rectangle.x;
    viewport.y = rectangle.y;
    viewport.width = rectangle.z;
    viewport.height = rectangle.w;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VulkanCommandBuffer& commandBuffer = vulkanContext.getCurrentCommandBuffer();
    vkCmdSetViewport(commandBuffer.getHandle(), 0, 1, &viewport);
}

void VulkanBackend::resetViewport() {
    setViewport(vulkanContext.viewportRect);
}

void VulkanBackend::setScissor(const Vector4f rectangle) {
    VkRect2D scissor{};
    scissor.offset.x = static_cast<int>(rectangle.x);
    scissor.offset.y = static_cast<int>(rectangle.y);
    scissor.extent.width = static_cast<int>(rectangle.z);
    scissor.extent.height = static_cast<int>(rectangle.w);

    VulkanCommandBuffer& commandBuffer = vulkanContext.getCurrentCommandBuffer();
    vkCmdSetScissor(commandBuffer.getHandle(), 0, 1, &scissor);
}

void VulkanBackend::resetScissor() {
    setScissor(vulkanContext.scissorRect);
}

void VulkanBackend::readTextureData(Texture &texture, const unsigned offset, const unsigned size, void **outMemory) {
    VulkanImage& image = *static_cast<VulkanImage *>(texture.data);

    VkFormat imageFormat = convertChannelCountToFormat(texture.channelCount, VK_FORMAT_R8G8B8A8_UNORM);

    RenderBuffer staging{};
    staging.initialize(RENDERBUFFER_TYPE_READ, size, false);
    bindBuffer(staging, 0);

    VkQueue queue = vulkanDevice.getGraphicsQueue();
    VulkanCommandBuffer commandBuffer = VulkanCommandBuffer::allocateAndBeginSingleUseCommandBuffer(vulkanDevice);

    image.transitionImageLayout(commandBuffer, imageFormat, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, texture.type, vulkanDevice);
    image.copyToBuffer(texture.type, reinterpret_cast<VulkanBuffer *>(staging.getInternalBuffer())->handle, commandBuffer);
    image.transitionImageLayout(commandBuffer, imageFormat, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, texture.type, vulkanDevice);
    commandBuffer.endSingleUseCommandBuffer(queue, vulkanDevice);

    if (!readBuffer(staging, offset, size, *outMemory)) {
        Logger::logError("Failed to read Vulkan buffer.");
    }

    unbindBuffer(staging);
    destroyBuffer(staging);
}

void VulkanBackend::readPixel(Texture &texture, const unsigned int x, const unsigned int y, unsigned char **outData) {
    VulkanImage& image = *static_cast<VulkanImage *>(texture.data);

    VkFormat imageFormat = convertChannelCountToFormat(texture.channelCount, VK_FORMAT_R8G8B8A8_UNORM);

    RenderBuffer staging{};
    staging.initialize(RENDERBUFFER_TYPE_READ, sizeof(unsigned char) * 4, false);
    createBuffer(staging);
    bindBuffer(staging, 0);

    VkQueue queue = vulkanDevice.getGraphicsQueue();
    VulkanCommandBuffer commandBuffer = VulkanCommandBuffer::allocateAndBeginSingleUseCommandBuffer(vulkanDevice);

    image.transitionImageLayout(commandBuffer, imageFormat, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, texture.type, vulkanDevice);
    image.copyPixelToBuffer(texture.type, reinterpret_cast<VulkanBuffer *>(staging.getInternalBuffer())->handle, x, y,commandBuffer);
    image.transitionImageLayout(commandBuffer, imageFormat, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, texture.type, vulkanDevice);
    commandBuffer.endSingleUseCommandBuffer(queue, vulkanDevice);

    if (!readBuffer(staging, 0, sizeof(unsigned char) * 4, reinterpret_cast<void *&>(*outData))) {
        Logger::logError("Failed to read Vulkan buffer.");
    }

    unbindBuffer(staging);
    destroyBuffer(staging);
}

bool VulkanBackend::hasFlag(const RendererConfigFlags flag) const {
    return (vulkanSwapchain.getFlags() & flag) != 0;
}

void VulkanBackend::setFlag(const RendererConfigFlags flag, const bool value) {
    vulkanSwapchain.setFlag(flag, value);
    recreateSwapchain();
}

void VulkanBackend::resize(const unsigned short width, const unsigned short height) {
    vulkanContext.frameBufferWidth = width;
    vulkanContext.frameBufferHeight = height;
    vulkanSwapchain.resize();

    Logger::logInfo("Vulkan backend resized to  " + toString(width) + "x" + toString(height));
}

VulkanBackend::~VulkanBackend() {
    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());

    //Destroy buffers
    vulkanContext.vertexBuffer.shutdown();
    destroyBuffer(vulkanContext.vertexBuffer);
    vulkanContext.indexBuffer.shutdown();
    destroyBuffer(vulkanContext.indexBuffer);

    Logger::logDebug("Destroying sync objects");
    //Destroy sync objects
    vulkanContext.destroySyncObjects();

    Logger::logDebug("Destroying command buffers.");
    //Destroy command buffers
    for (unsigned int i = 0; i < vulkanSwapchain.getImageCount(); i++) {
        VulkanCommandBuffer& commandBuffer = vulkanContext.commandBuffers[i];
        if (commandBuffer.getHandle()) {
            commandBuffer.freeCommandBuffer(vulkanDevice);
            commandBuffer.destroyHandle();
        }
    }
    vulkanContext.destroyCommandBuffers();

    //Destroy swap chain
    Logger::logDebug("Destroying Swapchain.");
    vulkanSwapchain.destroySwapchain(vulkanDevice, vulkanContext.allocator);
    vulkanDevice.shutdown(vulkanContext.allocator);
    vulkanContext.destroyContext();
}

bool VulkanBackend::initialize(Platform &platform, const RendererBackendConfig& config, unsigned char& outRenderTargetCount) {
    vulkanContext.swapchain = &vulkanSwapchain;
    vulkanContext.device = &vulkanDevice;
    
    vulkanContext.geometries.initialize(MAX_GEOMETRY_COUNT);

    #if VULKAN_USE_CUSTOM_ALLOCATOR == 1
    auto callbacks = FF_Memory::ff_allocate<VkAllocationCallbacks>( RENDER);
    if (!createVulkanAllocator(callbacks)) {
        Logger::logFatal("Failed to create custom Vulkan allocator.");
        FF_Memory::ff_free<VkAllocationCallbacks>(callbacks,RENDER);
    } else {
        vulkanContext.allocator = callbacks;
    }
    #else
    vulkanContext.setAllocator(nullptr);
    #endif

    vulkanContext.frameBufferWidth = 800;
    vulkanContext.frameBufferHeight = 600;

    VkApplicationInfo appInfo = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
    appInfo.apiVersion = VK_API_VERSION_1_2;
    appInfo.pApplicationName = config.appName.getAsCharString();
    appInfo.applicationVersion = VK_MAKE_VERSION(majorVersion, minorVersion, patchVersion);
    appInfo.pEngineName = "FoxFire Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 0, 1);

    VkInstanceCreateInfo createInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    createInfo.pApplicationInfo = &appInfo;

    //Get required extensions
    DynamicArray<const char*> requiredExtensions{1};
    requiredExtensions.push(VK_KHR_SURFACE_EXTENSION_NAME);
    platform.getRequiredExtensions(requiredExtensions);
#if ENABLE_DEBUG_LOGGING == true
    requiredExtensions.push(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    Logger::logDebug("Required Extensions: ");
    for (const String& extension : requiredExtensions) {
        Logger::logDebug(extension);
    }
#endif

    DynamicArray<const char*> validationLayers{1};
    unsigned int layerCount = 0;

#if ENABLE_DEBUG_LOGGING == true
    Logger::logDebug("Debug mode enable. Starting validation layers.");

    validationLayers.push("VK_LAYER_KHRONOS_validation");
    //validationLayers.push("VK_LAYER_LUNARG_api_dump"); //Every vulkan call will be appended to the log
    layerCount = validationLayers.getLength();
    unsigned int availableLayerCount = 0;
    VulkanUtils::vulkanCheck(vkEnumerateInstanceLayerProperties(&availableLayerCount, nullptr));
    DynamicArray<VkLayerProperties> availableLayers{availableLayerCount};
    for (unsigned int i = 0; i < availableLayerCount; i++) {
        availableLayers.emplace();
    }
    VulkanUtils::vulkanCheck(vkEnumerateInstanceLayerProperties(&availableLayerCount, availableLayers.getData()));

    for (const char* requiredLayer : validationLayers) {
        bool found = false;
        for (const VkLayerProperties properties : availableLayers) {
            if (strcmp(requiredLayer, properties.layerName) == 0) {
                found = true;
                Logger::logInfo("Found validation layer: " + String(requiredLayer));
                break;
            }
        }

        if (!found) {
            Logger::logFatal("Validation layer " + String(requiredLayer) + " could not be found.");
            return false;
        }
    }

    availableLayers.shutdown();

    Logger::logDebug("All required validation layers were found!");

#endif

    createInfo.enabledExtensionCount = requiredExtensions.getLength();
    createInfo.ppEnabledExtensionNames = requiredExtensions.getData();
    createInfo.enabledLayerCount = layerCount;
    createInfo.ppEnabledLayerNames = validationLayers.getData();

    //Check that the required extensions exist
    unsigned int availableExtensionCount = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &availableExtensionCount, nullptr);
    DynamicArray<VkExtensionProperties> availableExtensions{availableExtensionCount};
    for (unsigned int i = 0; i < availableExtensionCount; i++) {
        availableExtensions.emplace();
    }
    vkEnumerateInstanceExtensionProperties(nullptr, &availableExtensionCount, availableExtensions.getData());

    for (const char* extension : requiredExtensions) {
        bool found = false;
        for (VkExtensionProperties properties : availableExtensions) {
            if (strcmp(extension, properties.extensionName) == 0) {
                found = true;
                Logger::logInfo("Required extension Found: " + String(extension));
                break;
            }
        }

        if (!found) {
            Logger::logFatal("Required extension " + String(extension) + " could not be found.");
            return false;
        }
    }

    availableExtensions.shutdown();

    VkResult result = vkCreateInstance(&createInfo, vulkanContext.allocator, &vulkanContext.instance);
    if (!VulkanUtils::vulkanCheck(result)) {
        Logger::logFatal("Failed to create Vulkan instance: " + VulkanUtils::getResultAsString(result, true));
        return false;
    }

    Logger::logInfo("Vulkan Instance Created Successfully.");

    validationLayers.shutdown();

    //Setup multithreading
    vulkanContext.bIsMultithreaded = false;

#if ENABLE_DEBUG_LOGGING == true
    Logger::logDebug("Creating Vulkan debugger.");
    constexpr unsigned int logSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    debugCreateInfo.messageSeverity = logSeverity;
    debugCreateInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    debugCreateInfo.pfnUserCallback = debugCallback;

    const auto function = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(vulkanContext.instance, "vkCreateDebugUtilsMessengerEXT"));
    assert(function);
    VulkanUtils::vulkanCheck(function(vulkanContext.instance, &debugCreateInfo, nullptr, &vulkanContext.debugMessenger));
    Logger::logDebug("Vulkan debugger created successfully.");
#endif

    //Create surface
    Logger::logInfo("Creating Vulkan surface.");
    if (!VulkanUtils::createSurface(vulkanContext)) {
        Logger::logFatal("Failed to create surface for Vulkan.");
        return false;
    }
    Logger::logInfo("Created Vulkan surface successfully.");

    //Create device
    if (!vulkanDevice.createDevice(vulkanContext.instance, vulkanContext.surface, vulkanContext.allocator)) {
        Logger::logFatal("Failed to create Vulkan device.");
        return false;
    }

    vulkanSwapchain.createSwapchain(vulkanContext.frameBufferWidth, vulkanContext.frameBufferHeight, vulkanDevice, vulkanContext.surface, vulkanContext.currentFrame, vulkanContext.allocator, config.flags);

    outRenderTargetCount = vulkanSwapchain.getImageCount();

    Logger::logInfo("Creating and allocating command buffers");
    allocateCommandBuffers();

    //Sync objects
    Logger::logInfo("Creating fences");
    vulkanContext.createSyncObjects();

    for (unsigned char i = 0; i < vulkanSwapchain.getMaxFramesInFlight(); i++) {
        VkSemaphoreCreateInfo semCreateInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        vkCreateSemaphore(vulkanDevice.getLogicalDevice(), &semCreateInfo, vulkanContext.allocator, &vulkanContext.imageAvailableSemaphores[i]);

        VkFenceCreateInfo fenceCreateInfo{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VulkanUtils::vulkanCheck(vkCreateFence(vulkanDevice.getLogicalDevice(), &fenceCreateInfo, vulkanContext.allocator, &vulkanContext.inFlightFences[i]));
    }
    for (unsigned int i = 0; i < vulkanSwapchain.getImageCount(); i++) {
        VkSemaphoreCreateInfo semCreateInfo{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        vkCreateSemaphore(vulkanDevice.getLogicalDevice(), &semCreateInfo, vulkanContext.allocator, &vulkanContext.queueCompleteSemaphores[i]);
    }

    //Set initial state to 0. This is allocated in createSyncObject().
    vulkanContext.clearImagesInFlight();

    //Create buffers
    constexpr ULong vertexBufferSize = sizeof(Vertex3d) * 1024 * 1024;
    vulkanContext.vertexBuffer.initialize(RENDERBUFFER_TYPE_VERTEX, vertexBufferSize, true);
    if (!createBuffer(vulkanContext.vertexBuffer)) {
        Logger::logError("Vulkan failed to create vertex buffer.");
        return false;
    }
    bindBuffer(vulkanContext.vertexBuffer, 0);

    constexpr ULong indexBufferSize = sizeof(unsigned int) * 1024 * 1024;
    vulkanContext.indexBuffer.initialize(RENDERBUFFER_TYPE_INDEX, indexBufferSize, true);
    if (!createBuffer(vulkanContext.indexBuffer)) {
        Logger::logError("Vulkan failed to create index buffer.");
        return false;
    }
    bindBuffer(vulkanContext.indexBuffer, 0);


    Logger::logInfo("Vulkan renderer initialized");
    return true;
}

void VulkanBackend::setVersion(const int majorV, const int minorV, const int patchV) {
    majorVersion = majorV;
    minorVersion = minorV;
    patchVersion = patchV;
}

bool VulkanBackend::beginFrame(const float deltaTime) {
    vulkanContext.deltaTime = deltaTime;

    if (vulkanSwapchain.isRecreatingSwapchain()) {
        VkResult result = vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());
        if (!VulkanUtils::vulkanCheck(result)) {
            Logger::logError("Vulkan begin frame failed. vkDeviceWaitIdle #1 failed: " + VulkanUtils::getResultAsString(result, true));
            return false;
        }
        Logger::logInfo("Recreating swapchain.");
        return false;
    }

    if (vulkanSwapchain.needsResize()) {
        VkResult result = vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());
        if (!VulkanUtils::vulkanCheck(result)) {
            Logger::logError("Vulkan begin frame failed. vkDeviceWaitIdle #2 failed: " + VulkanUtils::getResultAsString(result, true));
            return false;
        }

        if (!recreateSwapchain()) {
            return false;
        }

        Logger::logInfo("Swapchain resized. Waiting for next frame.");
        return false;
    }

    VkResult result = vkWaitForFences(vulkanDevice.getLogicalDevice(), 1, &vulkanContext.getCurrentInFlightFence(), true, UINT64_MAX);
    if (!VulkanUtils::vulkanCheck(result)) {
        Logger::logError("In Flight Fence failed to wait! Error: " + VulkanUtils::getResultAsString(result, true));
    }

    if (!swapchainAcquireNextImageIndex(UINT32_MAX, vulkanContext.getCurrentImageAvailable(), nullptr, vulkanContext.imageIndex)) {
        return false;
    }

    vulkanContext.getCurrentCommandBuffer().resetCommandBuffer();
    vulkanContext.getCurrentCommandBuffer().beginCommandBuffer(false, false, false);

    vulkanContext.viewportRect = {0, static_cast<float>(vulkanContext.frameBufferHeight), static_cast<float>(vulkanContext.frameBufferWidth), -static_cast<float>(vulkanContext.frameBufferHeight)};
    setViewport(vulkanContext.viewportRect);

    vulkanContext.scissorRect = {0, 0, static_cast<float>(vulkanContext.frameBufferWidth), static_cast<float>(vulkanContext.frameBufferHeight)};
    setScissor(vulkanContext.scissorRect);

    return true;
}

bool VulkanBackend::endFrame(const float deltaTime) {
    vulkanContext.getCurrentCommandBuffer().endCommandBuffer();

    //make sure the previous fence cannot grab this new frame
    if (vulkanContext.getCurrentImageInFlight() != nullptr) {
        VkResult result = vkWaitForFences(vulkanDevice.getLogicalDevice(), 1, vulkanContext.getCurrentImageInFlight(), true, UINT64_MAX);
        if (!VulkanUtils::vulkanCheck(result)) {
            Logger::logFatal("Image in flight failed to wait: " + VulkanUtils::getResultAsString(result, true));
            return false;
        }
    }

    vulkanContext.updateCurrentImageInFlight();
    VulkanUtils::vulkanCheck(vkResetFences(vulkanDevice.getLogicalDevice(), 1, &vulkanContext.getCurrentInFlightFence()));

    VkSubmitInfo submitInfo{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &vulkanContext.getCurrentCommandBuffer().getHandle();
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &vulkanContext.getCurrentQueueCompleteSemaphore();
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &vulkanContext.getCurrentImageAvailable();
    constexpr VkPipelineStageFlags flags[1]{VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    submitInfo.pWaitDstStageMask = flags;

    VkResult result = vkQueueSubmit(vulkanDevice.getGraphicsQueue(), 1, &submitInfo, vulkanContext.getCurrentInFlightFence());

    if (!VulkanUtils::vulkanCheck(result)) {
        Logger::logError("vkQueueSubmit failed with result: " + VulkanUtils::getResultAsString(result, true));
        return false;
    }

    vulkanContext.getCurrentCommandBuffer().updateSubmittedCommandBuffer();
    presentSwapchain();

    return true;
}

void VulkanBackend::drawGeometry(const GeometryRenderData &data) {
    //Geometry must be valid
    if (!data.geometry || data.geometry->internalId == INVALID_ID_U32) {
        return;
    }

    const GeometryData& bufferData = vulkanContext.getGeometry(data.geometry->internalId);
    const bool hasIndexData = bufferData.indexCount > 0;

    if (!drawBuffer(vulkanContext.vertexBuffer, bufferData.vertexBufferOffset, bufferData.vertexCount, hasIndexData)) {
        Logger::logError("Vulkan failed to draw geometry from the vertex buffer.");
        return;
    }

    if (hasIndexData) {
        if (!drawBuffer(vulkanContext.indexBuffer, bufferData.indexBufferOffset, bufferData.indexCount, false)) {
            Logger::logError("Vulkan failed to draw geometry from the index buffer.");
        }
    }
}

void VulkanBackend::createTexture(const unsigned char *pixels, Texture &texture) {
    texture.generation = INVALID_ID_U32;

    texture.data = FF_Memory::ff_allocate<VulkanImage>( TEXTURE);
    VulkanImage& data = *static_cast<VulkanImage *>(texture.data);

    const unsigned int imageSize = texture.width * texture.height * texture.channelCount * (texture.type == TEXTURE_CUBE ? 6 : 1);
    VkFormat imageFormat = VK_FORMAT_R8G8B8A8_UNORM;

    data.createImage(texture.type, texture.width, texture.height, imageFormat, VK_IMAGE_TILING_OPTIMAL,
                     VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                     VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, true, VK_IMAGE_ASPECT_COLOR_BIT, vulkanDevice, vulkanContext.allocator);

    writeTextureData(texture, 0, imageSize, pixels);

    texture.generation++;
}

void VulkanBackend::destroyTexture(Texture &texture) {
    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());

    if (texture.data) {
        VulkanImage& data = *static_cast<VulkanImage *>(texture.data);

        data.destroy(vulkanDevice, vulkanContext.allocator);

        FF_Memory::ff_free<VulkanImage>(texture.data, TEXTURE);
    }
}

bool VulkanBackend::createGeometry(Geometry &geometry, const unsigned int vertexSize, const unsigned int vertexCount, Vertex* vertices, const unsigned int indexSize, const unsigned int indexCount, void *indices) {
    if (vertexCount == 0) {
        Logger::logError("No Vertex data was supplied for geometry creation! Vertex Count: " + toString(vertexCount));
        return false;
    }

    const bool isReupload = geometry.internalId != INVALID_ID_U32;
    GeometryData oldData{};
    GeometryData* data = nullptr;

    if (isReupload) {
        data = &vulkanContext.getGeometry(geometry.internalId);
        oldData.indexBufferOffset = data->indexBufferOffset;
        oldData.indexCount = data->indexCount;
        oldData.indexElementSize = data->indexElementSize;
        oldData.vertexBufferOffset = data->vertexBufferOffset;
        oldData.vertexCount = data->vertexCount;
        oldData.vertexElementSize = data->vertexElementSize;
    } else {
        const unsigned int index = vulkanContext.geometries.assign();
        geometry.internalId = index;
        vulkanContext.getGeometry(index).id = index;
        data = &vulkanContext.getGeometry(index);
    }

    if (!data) {
        Logger::logFatal("Vulkan failed to create geometry!");
        return false;
    }

    //upload vertexes
    data->vertexCount = vertexCount;
    data->vertexElementSize = vertexSize;
    const unsigned int vertexTotalSize = data->vertexElementSize * vertexCount;
    if (!vulkanContext.vertexBuffer.allocateBuffer(vertexTotalSize, data->vertexBufferOffset)) {
        Logger::logError("Failed to allocate space for geometry vertex data from the vertex buffer!");
        return false;
    }
    if (!loadBufferRange(vulkanContext.vertexBuffer, data->vertexBufferOffset, vertexTotalSize, vertices)) {
        Logger::logError("Failed to upload geometry vertex data to the vertex buffer!");
        return false;
    }

    //Upload indexes if they exist
    if (indexCount > 0 && indices) {
        data->indexCount = indexCount;
        data->indexElementSize = indexSize;
        const unsigned int indexTotalSize = data->indexElementSize * indexCount;
        if (!vulkanContext.indexBuffer.allocateBuffer(indexTotalSize, data->indexBufferOffset)) {
            Logger::logError("Failed to allocate space for geometry index data from the index buffer!");
            return false;
        }
        if (!loadBufferRange(vulkanContext.indexBuffer, data->indexBufferOffset, indexTotalSize, indices)) {
            Logger::logError("Failed to upload geometry index data to the index buffer!");
            return false;
        }
    }

    if (data->generation == INVALID_ID_U32) {
        data->generation = 0;
    } else {
        data->generation++;
    }

    //Free old data
    if (isReupload) {
        if (!vulkanContext.vertexBuffer.freeBuffer(oldData.vertexElementSize * oldData.vertexCount, oldData.vertexBufferOffset)) {
            Logger::logError("Failed to free space from geometry vertex data!");
            return false;
        }
        if (oldData.indexCount > 0) {
            if (!vulkanContext.indexBuffer.freeBuffer(oldData.indexElementSize * oldData.indexCount, oldData.indexBufferOffset)) {
                Logger::logError("Failed to free space from geometry vertex data!");
                return false;
            }
        }
    }

    return true;
}

void VulkanBackend::destroyGeometry(Geometry &geometry) {
    if (geometry.internalId == INVALID_ID_U32) return;

    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());

    GeometryData& data = vulkanContext.getGeometry(geometry.internalId);

    if (!vulkanContext.vertexBuffer.freeBuffer(data.vertexElementSize * data.vertexCount, data.vertexBufferOffset)) {
        Logger::logError("Failed to free space from geometry vertex data!");
    }
    if (data.indexCount > 0) {
        if (!vulkanContext.indexBuffer.freeBuffer(data.indexElementSize * data.indexCount, data.indexBufferOffset)) {
            Logger::logError("Failed to free space from geometry vertex data!");
        }
    }

    //Reset data
    data = GeometryData{};
}

bool VulkanBackend::createModule(const VulkanShaderStageConfig &config, VulkanShaderStage &stage) {
    Resource binaryResource{};

    if (!SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->load(config.fileName, RESOURCE_TYPE_BINARY, binaryResource)) {
        Logger::logError("Failed to read shader file " + config.fileName);
        return false;
    }

    stage.createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    stage.createInfo.codeSize = binaryResource.dataSize;
    stage.createInfo.pCode = static_cast<unsigned int *>(binaryResource.data);

    VulkanUtils::vulkanCheck(vkCreateShaderModule(vulkanDevice.getLogicalDevice(), &stage.createInfo, vulkanContext.allocator, &stage.handle));

    SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->unload(binaryResource);

    stage.shaderStageCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stage.shaderStageCreateInfo.stage = config.stage;
    stage.shaderStageCreateInfo.module = stage.handle;
    stage.shaderStageCreateInfo.pName = "main";

    return true;
}

bool VulkanBackend::acquireTextureMapResources(TextureMap &textureMap) {
    VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};

    //Configurable
    info.minFilter = convertTextureFilterToVulkan("min", textureMap.filterMin);
    info.magFilter = convertTextureFilterToVulkan("mag", textureMap.filterMag);

    info.addressModeU = convertTextureRepeatToVulkan("U", textureMap.repeatU);
    info.addressModeV = convertTextureRepeatToVulkan("V", textureMap.repeatV);
    info.addressModeW = convertTextureRepeatToVulkan("W", textureMap.repeatW);

    //Not configurable
    info.anisotropyEnable = VK_TRUE;
    info.maxAnisotropy = 16;
    info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    info.unnormalizedCoordinates = VK_FALSE;
    info.compareEnable = VK_FALSE;
    info.compareOp = VK_COMPARE_OP_ALWAYS;
    info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    info.mipLodBias = 0.0f;
    info.minLod = 0.0f;
    info.maxLod = 0.0f;

    VkResult result = vkCreateSampler(vulkanDevice.getLogicalDevice(), &info, vulkanContext.allocator, reinterpret_cast<VkSampler *>(&textureMap.data));
    if (!VulkanUtils::vulkanCheck(result)) {
        Logger::logError("An error occured while creating VkSampler: " + VulkanUtils::getResultAsString(result, true));
        return false;
    }

    return true;
}

void VulkanBackend::releaseTextureMapResources(TextureMap &textureMap) {
    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());
    vkDestroySampler(vulkanDevice.getLogicalDevice(), static_cast<VkSampler>(textureMap.data), vulkanContext.allocator);
    textureMap.data = nullptr;
}

void VulkanBackend::createWritableTexture(Texture &texture) {
    texture.data = FF_Memory::ff_allocate<VulkanImage>(TEXTURE);
    VulkanImage& image = *static_cast<VulkanImage *>(texture.data);

    VkFormat imageFormat{};
    VkImageUsageFlags usage{};
    VkImageAspectFlagBits aspect{};

    if (texture.flags & TEXTURE_BIT_DEPTH) {
        usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
        imageFormat = vulkanDevice.getDepthFormat();
    } else {
        usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        aspect = VK_IMAGE_ASPECT_COLOR_BIT;
        imageFormat = convertChannelCountToFormat(texture.channelCount, VK_FORMAT_R8G8B8A8_UNORM);
    }

    image.createImage(texture.type, texture.width, texture.height, imageFormat, VK_IMAGE_TILING_OPTIMAL, usage, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, true, aspect, vulkanDevice, vulkanContext.allocator);

    texture.generation++;
}

void VulkanBackend::resizeTexture(Texture &texture, unsigned int width, unsigned int height) {
    if (!texture.data) return;

    VulkanImage& image = *static_cast<VulkanImage *>(texture.data);
    image.destroy(vulkanDevice, vulkanContext.allocator);

    VkFormat imageFormat = convertChannelCountToFormat(texture.channelCount, VK_FORMAT_R8G8B8A8_UNORM);

    image.createImage(texture.type, width, height, imageFormat, VK_IMAGE_TILING_OPTIMAL,
                      VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, true, VK_IMAGE_ASPECT_COLOR_BIT, vulkanDevice, vulkanContext.allocator);

    texture.generation++;
}

void VulkanBackend::writeTextureData(Texture &texture, unsigned int offset, unsigned int size, const unsigned char *pixels) {
    const VulkanImage& image = *static_cast<VulkanImage *>(texture.data);
    VkFormat imageFormat = convertChannelCountToFormat(texture.channelCount, VK_FORMAT_R8G8B8A8_UNORM);

    RenderBuffer stagingBuffer{};
    stagingBuffer.initialize(RENDERBUFFER_TYPE_STAGING, size, false);
    if (!createBuffer(stagingBuffer)) {
        Logger::logError("Failed to create staging buffer for writing texture data.");
        return;
    }
    bindBuffer(stagingBuffer, 0);
    loadBufferRange(stagingBuffer, 0, size, pixels);

    VulkanCommandBuffer tempBuffer = VulkanCommandBuffer::allocateAndBeginSingleUseCommandBuffer(vulkanDevice);
    VkQueue queue = vulkanDevice.getGraphicsQueue();

    image.transitionImageLayout(tempBuffer, imageFormat, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, texture.type, vulkanDevice);
    image.copyFromBuffer(reinterpret_cast<VulkanBuffer *>(stagingBuffer.getInternalBuffer())->handle, tempBuffer, texture.type);
    image.transitionImageLayout(tempBuffer, imageFormat, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, texture.type, vulkanDevice);

    tempBuffer.endSingleUseCommandBuffer(queue, vulkanDevice);
    unbindBuffer(stagingBuffer);
    stagingBuffer.shutdown();
    destroyBuffer(stagingBuffer);

    texture.generation++;
}

VkSamplerAddressMode VulkanBackend::convertTextureRepeatToVulkan(const String &axis, const TextureRepeat repeat) {
    switch (repeat) {
        case TEXTURE_REPEAT: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
        case TEXTURE_MIRRORED_REPEAT: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
        case TEXTURE_CLAMP_TO_EDGE: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        case TEXTURE_CLAMP_TO_BORDER: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        default: {
            Logger::logWarn("Axis " + axis + " cannot be converted to repeat: " + toString(repeat));
            return VK_SAMPLER_ADDRESS_MODE_REPEAT;
        }
    }
}

VkFilter VulkanBackend::convertTextureFilterToVulkan(const String &op, const TextureFilter filter) {
    switch (filter) {
        case TEXTURE_FILTER_NEAREST: return VK_FILTER_NEAREST;
        case TEXTURE_FILTER_BILINEAR: return VK_FILTER_LINEAR;
        default: {
            Logger::logWarn(op + " cannot convert filter to: " + toString(filter));
            return VK_FILTER_LINEAR;
        }
    }
}

VkFormat VulkanBackend::convertChannelCountToFormat(const unsigned char channelCount, VkFormat defaultFormat) {
    switch (channelCount) {
        case 1: return VK_FORMAT_R8_UNORM;
        case 2: return VK_FORMAT_R8G8_UNORM;
        case 3: return VK_FORMAT_R8G8B8_UNORM;
        case 4: return VK_FORMAT_R8G8B8A8_UNORM;
        default: return defaultFormat;
    }
}

bool VulkanBackend::copyBufferRange(VkBuffer source, const ULong sourceOffset, VkBuffer dest, const ULong destOffset, const ULong size) {
    VkQueue queue = vulkanDevice.getGraphicsQueue();
    vkQueueWaitIdle(queue);

    VulkanCommandBuffer tempCommandBuffer = VulkanCommandBuffer::allocateAndBeginSingleUseCommandBuffer(vulkanDevice);

    VkBufferCopy copyRegion{};
    copyRegion.srcOffset = sourceOffset;
    copyRegion.dstOffset = destOffset;
    copyRegion.size = size;
    vkCmdCopyBuffer(tempCommandBuffer.getHandle(), source, dest, 1, &copyRegion);

    tempCommandBuffer.endSingleUseCommandBuffer(queue, vulkanDevice);

    return true;
}

bool VulkanBackend::acquireInstanceResources(const Shader &shader, unsigned int &outInstanceId, TextureMap** maps) {
    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();
    outInstanceId = INVALID_ID_U32;

    for (unsigned int i = 0; i < 1024; i++) {
        if (backendShader->getInstanceState(i).id == INVALID_ID_U32) {
            backendShader->getInstanceState(i).id = i;
            outInstanceId = i;
            break;
        }
    }

    if (outInstanceId == INVALID_ID_U32) {
        Logger::logError("Failed to acquire instance id!");
        return false;
    }

    VulkanShaderInstanceState& instanceState = backendShader->getInstanceState(outInstanceId);
    const unsigned char samplerBindingIndex = backendShader->getConfig().descriptorSets[INSTANCE_DESCRIPTOR_SET_INDEX].samplerBindingIndex;
    const unsigned int instanceTextureCount = backendShader->getConfig().descriptorSets[INSTANCE_DESCRIPTOR_SET_INDEX].bindings[samplerBindingIndex].descriptorCount;

    instanceState.descriptorSetState.descriptorSets.initialize(vulkanSwapchain.getImageCount());

    if (shader.getInstanceTextureCount() > 0) {
        instanceState.instanceTextureMaps.initialize(shader.getInstanceTextureCount());

        for (unsigned int i = 0; i < instanceTextureCount; i++) {
            TextureMap*& map = *instanceState.instanceTextureMaps.emplace();
            map = maps[i];
            if (!maps[i]->texture) {
                instanceState.instanceTextureMaps[i]->texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultDiffuseTexture();
            }
        }
    }

    const ULong size = shader.getInstanceStride();
    if (size > 0) {
        if (!backendShader->getUniformBuffer().allocateBuffer(size, instanceState.offset)) {
            Logger::logError("Failed to acquire space for instance resources!");
            return false;
        }
    }

    VulkanShaderDescriptorSetState& descriptorSetState = instanceState.descriptorSetState;

    const unsigned int bindingCount = backendShader->getConfig().descriptorSets[INSTANCE_DESCRIPTOR_SET_INDEX].bindingCount;
    const unsigned int imageCount = vulkanSwapchain.getImageCount();
    for (unsigned int i = 0; i < bindingCount; i++) {
        descriptorSetState.descriptorStates[i].generations.initialize(imageCount);
        descriptorSetState.descriptorStates[i].ids.initialize(imageCount);

        for (unsigned int j = 0; j < imageCount; j++) {
            descriptorSetState.descriptorStates[i].generations.push(INVALID_ID_U8);
            descriptorSetState.descriptorStates[i].ids.push(INVALID_ID_U8);
        }
    }

    DynamicArray<VkDescriptorSetLayout> layouts{imageCount};
    for (unsigned int i = 0; i < imageCount; i++) {
        layouts.push(backendShader->getDescriptorSetLayout(INSTANCE_DESCRIPTOR_SET_INDEX));
    }

    VkDescriptorSetAllocateInfo allocateInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    allocateInfo.descriptorPool = backendShader->getDescriptorPool();
    allocateInfo.descriptorSetCount = imageCount;
    allocateInfo.pSetLayouts = layouts.getData();
    VkResult result = vkAllocateDescriptorSets(vulkanDevice.getLogicalDevice(), &allocateInfo, instanceState.descriptorSetState.descriptorSets.getData());
    if (result != VK_SUCCESS) {
        Logger::logError("Failed to allocate instance descriptor set in shader. " + VulkanUtils::getResultAsString(result, true));
        return false;
    }

    return true;
}

bool VulkanBackend::releaseInstanceResources(const Shader &shader, const unsigned int instanceId) {
    auto* backendShader = shader.getBackendShader<VulkanBackendShader>();
    VulkanShaderInstanceState& instanceState = backendShader->getInstanceState(instanceId);

    vkDeviceWaitIdle(vulkanDevice.getLogicalDevice());

    VkResult result = vkFreeDescriptorSets(vulkanDevice.getLogicalDevice(), backendShader->getDescriptorPool(), vulkanSwapchain.getImageCount(), instanceState.descriptorSetState.descriptorSets.getData());
    if (result != VK_SUCCESS) {
        Logger::logError("Error freeing instance from shader descriptor sets!");
    }

    for (VulkanDescriptorState& descriptorState : instanceState.descriptorSetState.descriptorStates) {
        descriptorState.generations.shutdown();
        descriptorState.ids.shutdown();
    }
    for (TextureMap*& textureMap : instanceState.instanceTextureMaps) {
        textureMap = nullptr;
    }

    instanceState.instanceTextureMaps.shutdown();
    instanceState.descriptorSetState.descriptorSets.shutdown();

    const bool freeResult = backendShader->getUniformBuffer().freeBuffer(shader.getInstanceStride(), instanceState.offset);
    instanceState.offset = INVALID_ID_U32;
    instanceState.id = INVALID_ID_U32;

    return freeResult;
}
