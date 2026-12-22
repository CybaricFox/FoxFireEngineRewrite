/**
*   @file VulkanRenderpass.h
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
#include <vulkan/vulkan_core.h>

#include "VulkanDevice.h"
#include "src/modules/engine/Library/String.h"
#include "src/modules/engine/Memory/DynamicArray.h"
#include "src/modules/engine/Renderer/IRenderpass.h"


class VulkanRenderpass : public IRenderpass{
private:
    VkRenderPass handle{};
    float depth = 0;
    unsigned int stencil = 0;

    String name{};
    unsigned int id{};
    DynamicArray<VkFramebuffer> framebuffers{};

public:
    void shutdown();

    VkRenderPass& getHandle() { return handle; }
    [[nodiscard]] unsigned int getId() const { return id; }
    VkFramebuffer& getFramebuffer(const unsigned int index) { return framebuffers[index]; }
    [[nodiscard]] String getName() const { return name; }
    [[nodiscard]] float getDepth() const { return depth; }
    [[nodiscard]] unsigned int getStencil() const { return stencil; }

    void setId(const unsigned int newId) {id = newId;}
    void setName(const String &newName) { name = newName; }
    void setDepth(const float newDepth) { depth = newDepth; }
    void setStencil(const unsigned int newStencil) { stencil = newStencil; }

    void setupFramebuffers(unsigned int count);
    void destroyFramebuffers(VulkanDevice &device, VkAllocationCallbacks *allocator);
};
