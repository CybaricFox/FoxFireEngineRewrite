//
// Created by cmorg on 7/11/2026.
//

#include "VulkanDevice.h"

#include <cstring>
#include <iomanip>
#include <sstream>

#include "VulkanUtils.h"
#include "src/modules/engine/Library/Logger.h"

bool VulkanDevice::createDevice(VkInstance& instance, VkSurfaceKHR& surface, const VkAllocationCallbacks* allocator) {
    if (!selectPhysicalDevice(instance, surface)) {
        return false;
    }

    Logger::logInfo("Creating logical device.");
    const bool presentSharesGraphicsQueue = graphicsQueueIndex == presentQueueIndex;
    const bool transferSharesGraphicsQueue = graphicsQueueIndex == transferQueueIndex;
    unsigned int indexCount = 1;

    if (!presentSharesGraphicsQueue) {
        indexCount++;
    }
    if (!transferSharesGraphicsQueue) {
        indexCount++;
    }
    unsigned int indices[32];
    unsigned char index = 0;
    indices[index++] = graphicsQueueIndex;
    if (!presentSharesGraphicsQueue) {
        indices[index++] = presentQueueIndex;
    }
    if (!transferSharesGraphicsQueue) {
        indices[index++] = transferQueueIndex;
    }

    VkDeviceQueueCreateInfo queueCreateInfos[32]{};
    constexpr float queuePriority[] = {1.0f, 1.0f};
    for (unsigned int i = 0; i < indexCount; i++) {
        queueCreateInfos[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfos[i].queueFamilyIndex = indices[i];
        queueCreateInfos[i].queueCount = 1;

        //This won't work on some gpus.
        //if (indices[i] == graphicsQueueIndex) {
        //    queueCreateInfos[i].queueCount = 2;
        //}

        queueCreateInfos[i].flags = 0;
        queueCreateInfos[i].pNext = nullptr;
        queueCreateInfos[i].pQueuePriorities = queuePriority;
    }

    VkPhysicalDeviceFeatures deviceFeatures{};
    deviceFeatures.samplerAnisotropy = VK_TRUE;

    VkDeviceCreateInfo createInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    createInfo.queueCreateInfoCount = indexCount;
    createInfo.pQueueCreateInfos = queueCreateInfos;
    createInfo.pEnabledFeatures = &deviceFeatures;
    createInfo.enabledExtensionCount = 1;
    const auto extensionNames = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    createInfo.ppEnabledExtensionNames = &extensionNames;

    VulkanUtils::vulkanCheck(vkCreateDevice(physicalDevice, &createInfo, allocator, &logicalDevice));
    Logger::logInfo("Vulkan logical device created.");

    vkGetDeviceQueue(logicalDevice, graphicsQueueIndex, 0, &graphicsQueue);
    vkGetDeviceQueue(logicalDevice, presentQueueIndex, 0, &presentQueue);
    vkGetDeviceQueue(logicalDevice, transferQueueIndex, 0, &transferQueue);
    Logger::logInfo("Vulkan queues obtained.");

    VkCommandPoolCreateInfo poolCreateInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    poolCreateInfo.queueFamilyIndex = graphicsQueueIndex;
    poolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VulkanUtils::vulkanCheck(vkCreateCommandPool(logicalDevice, &poolCreateInfo, allocator, &commandPool));
    Logger::logInfo("Graphics command pool created.");

    return true;
}

bool VulkanDevice::selectPhysicalDevice(VkInstance& instance, VkSurfaceKHR& surface) {
    unsigned int deviceCount = 0;
    VulkanUtils::vulkanCheck(vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr));
    if (deviceCount == 0) {
        Logger::logFatal("No devices were found that support Vulkan.");
        return false;
    }

    VkPhysicalDevice devices[32];
    VulkanUtils::vulkanCheck(vkEnumeratePhysicalDevices(instance, &deviceCount, devices));

    //Requirements are request from engine. These are what the engine wants.
    PhysicalDeviceRequirements requirements{};
    requirements.graphics = true;
    requirements.present = true;
    requirements.transfer = true;
    requirements.samplerAnisotrophy = true;
    requirements.discreteGPU = true;
    requirements.extensionNames.initialize();
    requirements.extensionNames.push(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

    for (unsigned int i = 0; i < deviceCount; i++) {
        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(devices[i], &deviceProperties);

        VkPhysicalDeviceFeatures deviceFeatures;
        vkGetPhysicalDeviceFeatures(devices[i], &deviceFeatures);

        VkPhysicalDeviceMemoryProperties deviceMemoryProperties;
        vkGetPhysicalDeviceMemoryProperties(devices[i], &deviceMemoryProperties);

        //Check for local bit compat
        bool supportsDeviceLocalBit = false;
        for (unsigned int j = 0; j < deviceMemoryProperties.memoryTypeCount; j++) {
            if ((deviceMemoryProperties.memoryTypes[j].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0 &&
                (deviceMemoryProperties.memoryTypes[j].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) != 0) {
                supportsDeviceLocalBit = true;
                break;
            }
        }

        VulkanPhysicalDeviceFamilyInfo familyInfo{};
        const bool result = physicalDeviceMeetsRequirements(
            devices[i],
            surface,
            deviceProperties,
            deviceFeatures,
            requirements,
            familyInfo,
            swapChainSupportInfo
            );

        if (result) {
            Logger::logInfo("Selected device: " + String(deviceProperties.deviceName));
            switch (deviceProperties.deviceType) {
                default:
                case VK_PHYSICAL_DEVICE_TYPE_OTHER:
                    Logger::logInfo("GPU type is unknown.");
                    break;
                case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
                    Logger::logInfo("GPU type is integated GPU.");
                    break;
                case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
                    Logger::logInfo("GPU type is discrete GPU.");
                    break;
                case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
                    Logger::logInfo("GPU type is virtual GPU.");
                    break;
                case VK_PHYSICAL_DEVICE_TYPE_CPU:
                    Logger::logInfo("GPU type is CPU.");
                    break;
            }

            Logger::logInfo("GPU driver version: " +
                toString(VK_VERSION_MAJOR(deviceProperties.driverVersion)) +
                "." +
                toString(VK_VERSION_MINOR(deviceProperties.driverVersion)) +
                "." +
                toString(VK_VERSION_PATCH(deviceProperties.driverVersion)));

            Logger::logInfo("Vulkan API version: " +
                toString(VK_VERSION_MAJOR(deviceProperties.apiVersion)) +
                "." +
                toString(VK_VERSION_MINOR(deviceProperties.apiVersion)) +
                "." +
                toString(VK_VERSION_PATCH(deviceProperties.apiVersion)));

            for (unsigned int i = 0; i < deviceMemoryProperties.memoryHeapCount; i++) {
                float memorySizeGB = static_cast<float>(deviceMemoryProperties.memoryHeaps[i].size) / 1024.0f / 1024.0f / 1024.0f;
                if (deviceMemoryProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
                    std::ostringstream oss;
                    oss << "Local GPU memory: " << std::setprecision(2) << memorySizeGB << "GB";
                    String string{};
                    string.setString(oss.str().c_str(), oss.str().length());
                    Logger::logInfo(string);
                } else {
                    std::ostringstream oss;
                    oss << "Shared system memory: " << std::setprecision(2) << memorySizeGB << "GB";
                    String string{};
                    string.setString(oss.str().c_str(), oss.str().length());
                    Logger::logInfo(string);
                }
            }

            physicalDevice = devices[i];
            graphicsQueueIndex = static_cast<int>(familyInfo.graphicsFamily);
            presentQueueIndex = static_cast<int>(familyInfo.presentFamily);
            transferQueueIndex = static_cast<int>(familyInfo.transferFamily);

            physicalDeviceProperties = deviceProperties;
            physicalDeviceFeatures = deviceFeatures;
            physicalDeviceMemoryProperties = deviceMemoryProperties;
            bSupportsDeviceLocalBit = supportsDeviceLocalBit;
            break;
        }
    }

    requirements.extensionNames.shutdown();

    if (!physicalDevice) {
        Logger::logError("Failed to find a valid physical device.");
        return false;
    }

    Logger::logInfo("Physical device selected.");
    return true;
}

bool VulkanDevice::physicalDeviceMeetsRequirements(VkPhysicalDevice vulkanPhysicalDevice, VkSurfaceKHR surface,
                                                    VkPhysicalDeviceProperties& deviceProperties, VkPhysicalDeviceFeatures& deviceFeatures,
                                                    PhysicalDeviceRequirements& requirements, VulkanPhysicalDeviceFamilyInfo& physicalDeviceFamilyInfo,
                                                    VulkanSwapChainSupportInfo& swapChainSupport) {
    physicalDeviceFamilyInfo.graphicsFamily = -1;
    physicalDeviceFamilyInfo.presentFamily = -1;
    physicalDeviceFamilyInfo.computeFamily = -1;
    physicalDeviceFamilyInfo.transferFamily = -1;

    if (requirements.discreteGPU) {
        if (deviceProperties.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            Logger::logInfo(String(deviceProperties.deviceName) + " is not a discrete GPU. Skipping to next device.");
            return false;
        }
    }

    unsigned int familyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(vulkanPhysicalDevice, &familyCount, nullptr);
    VkQueueFamilyProperties queueFamilyProperties[32];
    vkGetPhysicalDeviceQueueFamilyProperties(vulkanPhysicalDevice, &familyCount, queueFamilyProperties);

    std::ostringstream oss1;
    oss1 << std::setw(8) << "Graphics" << std::setw(3) << " | " <<
        std::setw(7) << "Present" << std::setw(3) << " | " <<
            std::setw(7) << "Compute" << std::setw(3) << " | " <<
                std::setw(8) << "Transfer" << std::setw(3) << " | " <<
                    "Name";
    String string{};
    string.setString(oss1.str().c_str(), oss1.str().length());
    Logger::logInfo(string);

    //Whether this device meets requirements
    //If the requirement is set to false, set the validity to true since we can ignore it
    //If the requirement is set to true, set the validity to false so the below loop can check if it is valid
    bool validGraphics = !requirements.graphics;
    bool validPresent = !requirements.present;
    bool validTransfer = !requirements.transfer;
    bool validCompute = !requirements.compute;

    unsigned char minTransferScore = 255;
    for (unsigned int i = 0; i < familyCount; i++) {
        unsigned char currentScore = 0;

        if (queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            physicalDeviceFamilyInfo.graphicsFamily = i;
            validGraphics = true;
            ++currentScore;
        }
        if (queueFamilyProperties[i].queueFlags & VK_QUEUE_COMPUTE_BIT) {
            physicalDeviceFamilyInfo.computeFamily = i;
            validCompute = true;
            ++currentScore;
        }
        //Since we want the dedicated transfer family on the gpu, the lower the index, the more likely it's what we're looking for.
        if (queueFamilyProperties[i].queueFlags & VK_QUEUE_TRANSFER_BIT) {
            if (currentScore <= minTransferScore) {
                minTransferScore = currentScore;
                physicalDeviceFamilyInfo.transferFamily = i;
                validTransfer = true;
            }
        }
        VkBool32 supportsPresent = VK_FALSE;
        VulkanUtils::vulkanCheck(vkGetPhysicalDeviceSurfaceSupportKHR(vulkanPhysicalDevice, i, surface, &supportsPresent));
        if (supportsPresent) {
            physicalDeviceFamilyInfo.presentFamily = i;
            validPresent = true;
        }
    }

    std::ostringstream oss2;
    oss2 << std::setw(8) << toString(physicalDeviceFamilyInfo.graphicsFamily != -1).getAsCharString() << std::setw(3) << " | " <<
        std::setw(7) << toString(physicalDeviceFamilyInfo.presentFamily != -1).getAsCharString() << std::setw(3) << " | " <<
            std::setw(7) << toString(physicalDeviceFamilyInfo.computeFamily != -1).getAsCharString() << std::setw(3) << " | " <<
                std::setw(8) << toString(physicalDeviceFamilyInfo.transferFamily != -1).getAsCharString() << std::setw(3) << " | " <<
                    deviceProperties.deviceName;
    string.setString(oss2.str().c_str(), oss2.str().length());
    Logger::logInfo(string);
    oss2.clear();

    if (validGraphics && validPresent && validTransfer && validCompute) {
        Logger::logInfo(String(deviceProperties.deviceName) + " meets requirements.");
        Logger::logDebug("Graphics family index: " + toString(physicalDeviceFamilyInfo.graphicsFamily));
        Logger::logDebug("Present family index: " + toString(physicalDeviceFamilyInfo.presentFamily));
        Logger::logDebug("Transfer family index: " + toString(physicalDeviceFamilyInfo.transferFamily));
        Logger::logDebug("Compute family index: " + toString(physicalDeviceFamilyInfo.computeFamily));

        querySwapChainSupport(vulkanPhysicalDevice, surface, swapChainSupport);

        if (swapChainSupport.formatCount < 1 || swapChainSupport.presentCount < 1) {
            if (swapChainSupport.formats) {
                FF_Memory::ff_free_recursive<VkSurfaceFormatKHR>(swapChainSupport.formats, RENDER, swapChainSupport.formatCount);
            }
            if (swapChainSupport.presentModes) {
                FF_Memory::ff_free<VkPresentModeKHR>(swapChainSupport.presentModes, RENDER, swapChainSupport.presentCount);
            }
            Logger::logInfo("Nevermind, Swap chain is not supported by this device. Skipping to next device.");
            return false;
        }

        if (!requirements.extensionNames.isEmpty()) {
            unsigned int extensionCount = 0;
            VkExtensionProperties *availableExtensions = nullptr;
            VulkanUtils::vulkanCheck(vkEnumerateDeviceExtensionProperties(vulkanPhysicalDevice, nullptr, &extensionCount, nullptr));
            if (extensionCount != 0) {
                availableExtensions = FF_Memory::ff_allocate_recursive<VkExtensionProperties>(RENDER, extensionCount);
                VulkanUtils::vulkanCheck(vkEnumerateDeviceExtensionProperties(vulkanPhysicalDevice, nullptr, &extensionCount, availableExtensions));
                for (const char* extension : requirements.extensionNames) {
                    bool found = false;
                    for (unsigned int i = 0; i < extensionCount; i++) {
                        if (strcmp(extension, availableExtensions[i].extensionName) == 0) {
                            found = true;
                            break;
                        }
                    }

                    if (!found) {
                        Logger::logInfo(String(extension) + " not found. Skipping device.");
                        FF_Memory::ff_free_recursive<VkExtensionProperties>(availableExtensions, RENDER, extensionCount);
                        return false;
                    }
                }
            }
            FF_Memory::ff_free_recursive<VkExtensionProperties>(availableExtensions, RENDER, extensionCount);
        }

        if (requirements.samplerAnisotrophy && !deviceFeatures.samplerAnisotropy) {
            Logger::logInfo("Device does not support sampler anisotrophy, skipping.");
            return false;
        }

        return true;
    }

    return false;
}

void VulkanDevice::shutdown(const VkAllocationCallbacks* allocator) {
    FF_Memory::ff_clear(&getSwapChainSupportInfo().capabilities, sizeof(getSwapChainSupportInfo().capabilities));

    getGraphicsQueueIndex() = -1;
    getPresentQueueIndex() = -1;
    getTransferQueueIndex() = -1;

    if (getCommandPool()) {
        Logger::logDebug("Destroying command pools.");
        vkDestroyCommandPool(getLogicalDevice(), getCommandPool(), allocator);
        getCommandPool() = nullptr;
    }

    Logger::logDebug("Destroying logical device.");
    if (getLogicalDevice()) {
        vkDestroyDevice(getLogicalDevice(), allocator);
        getLogicalDevice() = nullptr;
    }

    Logger::logInfo("Releasing Vulkan device resources");
    getGraphicsQueue() = nullptr;
    getPresentQueue() = nullptr;
    getTransferQueue() = nullptr;

    if (getSwapChainSupportInfo().formats) {
        FF_Memory::ff_free_recursive<VkSurfaceFormatKHR>(getSwapChainSupportInfo().formats, RENDER, getSwapChainSupportInfo().formatCount);
        getSwapChainSupportInfo().formats = nullptr;
        getSwapChainSupportInfo().formatCount = 0;
    }

    if (getSwapChainSupportInfo().presentModes) {
        FF_Memory::ff_free_recursive<VkPresentModeKHR>(getSwapChainSupportInfo().presentModes, RENDER, getSwapChainSupportInfo().presentCount);
        getSwapChainSupportInfo().presentModes = nullptr;
        getSwapChainSupportInfo().presentCount = 0;
    }

    getPhysicalDevice() = nullptr;
}

void VulkanDevice::querySwapChainSupport(VkPhysicalDevice vulkanPhysicalDevice, VkSurfaceKHR surface, VulkanSwapChainSupportInfo& vulkanSwapchainSupportInfo) {
    VulkanUtils::vulkanCheck(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vulkanPhysicalDevice, surface, &vulkanSwapchainSupportInfo.capabilities));

    if (vulkanSwapchainSupportInfo.formats) {
        FF_Memory::ff_free_recursive<VkSurfaceFormatKHR>(vulkanSwapchainSupportInfo.formats,RENDER, vulkanSwapchainSupportInfo.formatCount);
        vulkanSwapchainSupportInfo.formats = nullptr;
        vulkanSwapchainSupportInfo.formatCount = 0;
    }

    if (vulkanSwapchainSupportInfo.presentModes) {
        FF_Memory::ff_free_recursive<VkPresentModeKHR>(vulkanSwapchainSupportInfo.presentModes,RENDER, vulkanSwapchainSupportInfo.presentCount);
        vulkanSwapchainSupportInfo.presentModes = nullptr;
        vulkanSwapchainSupportInfo.presentCount = 0;
    }

    VulkanUtils::vulkanCheck(vkGetPhysicalDeviceSurfaceFormatsKHR(vulkanPhysicalDevice, surface, &vulkanSwapchainSupportInfo.formatCount, nullptr));
    if (vulkanSwapchainSupportInfo.formatCount > 0) {
        vulkanSwapchainSupportInfo.formats = FF_Memory::ff_allocate_recursive<VkSurfaceFormatKHR>( RENDER, vulkanSwapchainSupportInfo.formatCount);
        VulkanUtils::vulkanCheck(vkGetPhysicalDeviceSurfaceFormatsKHR(vulkanPhysicalDevice, surface, &vulkanSwapchainSupportInfo.formatCount, vulkanSwapchainSupportInfo.formats));
    }

    VulkanUtils::vulkanCheck(vkGetPhysicalDeviceSurfacePresentModesKHR(vulkanPhysicalDevice, surface, &vulkanSwapchainSupportInfo.presentCount, nullptr));
    if (vulkanSwapchainSupportInfo.presentCount > 0) {
        vulkanSwapchainSupportInfo.presentModes = FF_Memory::ff_allocate_recursive<VkPresentModeKHR>( RENDER, vulkanSwapchainSupportInfo.presentCount);
        VulkanUtils::vulkanCheck(vkGetPhysicalDeviceSurfacePresentModesKHR(vulkanPhysicalDevice, surface, &vulkanSwapchainSupportInfo.presentCount, vulkanSwapchainSupportInfo.presentModes));
    }
}
