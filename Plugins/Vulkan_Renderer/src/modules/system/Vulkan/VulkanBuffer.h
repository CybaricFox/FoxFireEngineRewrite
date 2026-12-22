/**
*   @file VulkanBuffer.h
 *  @layer Engine
 *  @module Renderer
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 08-05-2026
 *
 *  @copyright (c) 2026
 */

#pragma once

#include "src/modules/engine/Renderer/RenderBuffer.h"
#include "vulkan/vulkan.h"

enum VulkanBufferState {
    BUFFER_READY,
    BUFFER_RECORDING,
    BUFFER_IN_RENDER_PASS,
    BUFFER_RECORDING_ENDED,
    BUFFER_SUBMITTED,
    BUFFER_NOT_ALLOCATED
};

struct VulkanBuffer : IRenderBuffer {
    VkBuffer handle{};
    VkBufferUsageFlags usageFlags{};
    bool bIsLocked = false;
    VkDeviceMemory deviceMemory{};
    VkMemoryRequirements memoryRequirements{};
    int memoryIndex = 0;
    unsigned int memoryPropertyFlags = 0;
};
