/**
*   @file VulkanDevice.h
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
#include "src/modules/engine/Memory/DynamicArray.h"
#include "vulkan/vulkan.h"

struct VulkanSwapChainSupportInfo {
    VkSurfaceCapabilitiesKHR capabilities;
    unsigned int formatCount;
    VkSurfaceFormatKHR* formats;
    unsigned int presentCount;
    VkPresentModeKHR *presentModes;
};

struct VulkanPhysicalDeviceFamilyInfo {
    unsigned int graphicsFamily;
    unsigned int presentFamily;
    unsigned int computeFamily;
    unsigned int transferFamily;
};

struct PhysicalDeviceRequirements {
    bool graphics;
    bool present;
    bool compute;
    bool transfer;
    DynamicArray<const char*> extensionNames{};
    bool samplerAnisotrophy;
    bool discreteGPU;
};

class VulkanDevice {
private:
    VkPhysicalDevice physicalDevice{};
    VkDevice logicalDevice{};
    int graphicsQueueIndex = INVALID_ID_U32 / 2;
    int presentQueueIndex = INVALID_ID_U32 / 2;
    int transferQueueIndex = INVALID_ID_U32 / 2;
    VkQueue graphicsQueue{};
    VkQueue presentQueue{};
    VkQueue transferQueue{};
    VulkanSwapChainSupportInfo swapChainSupportInfo{};
    VkPhysicalDeviceProperties physicalDeviceProperties{};
    VkPhysicalDeviceFeatures physicalDeviceFeatures{};
    VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties{};
    VkFormat depthFormat{};
    VkCommandPool commandPool{};
    bool bSupportsDeviceLocalBit = false;
    unsigned char depthChannelCount = 0;

    bool selectPhysicalDevice(VkInstance& instance, VkSurfaceKHR& surface);

    bool physicalDeviceMeetsRequirements(
        VkPhysicalDevice vulkanPhysicalDevice,
        VkSurfaceKHR surface,
        VkPhysicalDeviceProperties& deviceProperties,
        VkPhysicalDeviceFeatures& deviceFeatures,
        PhysicalDeviceRequirements& requirements,
        VulkanPhysicalDeviceFamilyInfo& physicalDeviceFamilyInfo,
        VulkanSwapChainSupportInfo& swapChainSupport);
public:
    void shutdown(const VkAllocationCallbacks *allocator);

    bool createDevice(VkInstance &instance, VkSurfaceKHR &surface, const VkAllocationCallbacks *allocator);
    void querySwapChainSupport(VkPhysicalDevice vulkanPhysicalDevice, VkSurfaceKHR surface, VulkanSwapChainSupportInfo& vulkanSwapchainSupportInfo);
    [[nodiscard]] bool supportsDeviceLocalBit() const {return bSupportsDeviceLocalBit;}

    VkDevice& getLogicalDevice() {return logicalDevice;}
    VulkanSwapChainSupportInfo& getSwapChainSupportInfo(){return swapChainSupportInfo;}
    int& getGraphicsQueueIndex() {return graphicsQueueIndex;}
    int& getPresentQueueIndex() {return presentQueueIndex;}
    int& getTransferQueueIndex() {return transferQueueIndex;}
    VkCommandPool& getCommandPool() {return commandPool;}
    VkQueue& getGraphicsQueue() {return graphicsQueue;}
    VkQueue& getPresentQueue() {return presentQueue;}
    VkQueue& getTransferQueue() {return transferQueue;}
    VkPhysicalDevice& getPhysicalDevice() {return physicalDevice;}
    VkFormat& getDepthFormat() {return depthFormat;}
    [[nodiscard]] unsigned char getChannelCount() const {return depthChannelCount;}

    VkPhysicalDeviceProperties& getPhysicalDeviceProperties() {return physicalDeviceProperties;}
    VkPhysicalDeviceMemoryProperties& getPhysicalDeviceMemoryProperties() {return physicalDeviceMemoryProperties;}

    void setDepthFormat(VkFormat format) {depthFormat = format;}
    void setChannelCount(const unsigned char i) {depthChannelCount = i;}
};