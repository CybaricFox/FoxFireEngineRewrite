/**
*   @file VulkanImage.h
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

#include "VulkanCommandBuffer.h"
#include "VulkanDevice.h"
#include "src/modules/engine/Resources/EngineTextureTypes.h"


class VulkanImage {
private:
    VkImage handle{};
    VkDeviceMemory deviceMemory{};
    VkMemoryRequirements memoryRequirements{};
    VkMemoryPropertyFlags memoryFlags = 0;
    VkImageView view{};
    unsigned int width = 0;
    unsigned int height = 0;

    void createImageView(VkFormat format, VkImageAspectFlags aspectFlags, VulkanDevice &device, TextureType type, const VkAllocationCallbacks *
                         allocator);

public:
    void destroy(VulkanDevice &device, const VkAllocationCallbacks *allocator);

    VkImageView& getImageView() {return view;}
    VkImage& getImage() {return handle;}
    VkDeviceMemory& getMemory() {return deviceMemory;}

    void setImage(VkImage image) {handle = image;}
    void setWidth(const unsigned int newWidth) {width = newWidth;}
    void setHeight(const unsigned int newHeight) {height = newHeight;}


    void transitionImageLayout(VulkanCommandBuffer &commandBuffer, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout, TextureType type, VulkanDevice& device) const;
    void copyFromBuffer(VkBuffer buffer, VulkanCommandBuffer &commandBuffer, TextureType type) const;

    void createImage(
        TextureType imageType, unsigned int newWidth, unsigned int newHeight, VkFormat format,
        VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags memoryPropertyFlags, bool createView,
        VkImageAspectFlags aspect, VulkanDevice &device, const VkAllocationCallbacks *allocator
    );

    void copyToBuffer(TextureType type, VkBuffer to, VulkanCommandBuffer &commandBuffer);
    void copyPixelToBuffer(TextureType type, VkBuffer to, unsigned int x, unsigned int y, VulkanCommandBuffer &commandBuffer);
};
