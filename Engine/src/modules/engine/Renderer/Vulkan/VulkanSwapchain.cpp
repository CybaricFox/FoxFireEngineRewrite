//
// Created by cmorg on 7/10/2026.
//

#include "VulkanSwapchain.h"

#include <algorithm>

#include "VulkanBackend.h"
#include "VulkanImage.h"
#include "VulkanUtils.h"
#include "src/modules/engine/Library/Logger.h"
#include "src/modules/engine/Renderer/TextureUtils.h"
#include "src/modules/engine/Resources/EngineRendererTypes.h"

void VulkanSwapchain::setFlag(const RendererConfigFlags flag, const bool value) {
    value ? flags |= flag : flags &= ~flag;
}

bool VulkanSwapchain::createSwapchain(const unsigned int frameBufferWidth, const unsigned int frameBufferHeight, VulkanDevice& device, const VkSurfaceKHR& surface, unsigned int& currentFrame, IRendererBackend* backendRef, VkAllocationCallbacks* allocator, unsigned int newFlags) {
    VkExtent2D swapchainExtent{frameBufferWidth, frameBufferHeight};

    bool found = false;
    for (unsigned int i = 0; i < device.getSwapChainSupportInfo().formatCount; i++) {
        VkSurfaceFormatKHR surfaceFormat = device.getSwapChainSupportInfo().formats[i];
        //This format is preferred
        if (surfaceFormat.format == VK_FORMAT_B8G8R8A8_UNORM && surfaceFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            imageFormat = surfaceFormat;
            found = true;
            break;
        }
    }

    //If not found, just use the first one
    if (!found) {
        imageFormat = device.getSwapChainSupportInfo().formats[0];
    }

    //Either use V-Sync or don't use V-Sync
    flags = newFlags;
    VkPresentModeKHR presentMode;
    if ((flags & RENDERER_CONFIG_FLAG_VSYNC) != 0) {
        //FIFO is gurarnteed. Use it as the default.
        presentMode = VK_PRESENT_MODE_FIFO_KHR;

        //Only check for mailbox if not in power saving mode
        if ((flags & RENDERER_CONFIG_FLAG_POWER_SAVING) == 0) {
            for (unsigned int i = 0; i < device.getSwapChainSupportInfo().presentCount; i++) {
                VkPresentModeKHR mode = device.getSwapChainSupportInfo().presentModes[i];
                if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
                    presentMode = mode;
                    break;
                }
            }
        }
    } else {
        presentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
    }

    device.querySwapChainSupport(device.getPhysicalDevice(), surface, device.getSwapChainSupportInfo());

    if (device.getSwapChainSupportInfo().capabilities.currentExtent.width != UINT32_MAX) {
        swapchainExtent = device.getSwapChainSupportInfo().capabilities.currentExtent;
    }

    VkExtent2D min = device.getSwapChainSupportInfo().capabilities.minImageExtent;
    VkExtent2D max = device.getSwapChainSupportInfo().capabilities.maxImageExtent;
    swapchainExtent.width = std::clamp(swapchainExtent.width, min.width, max.width);
    swapchainExtent.height = std::clamp(swapchainExtent.height, min.height, max.height);

    unsigned int _imageCount = device.getSwapChainSupportInfo().capabilities.minImageCount + 1;
    if (device.getSwapChainSupportInfo().capabilities.maxImageCount > 0 && _imageCount > device.getSwapChainSupportInfo().capabilities.maxImageCount) {
        _imageCount = device.getSwapChainSupportInfo().capabilities.maxImageCount;
    }

    maxFramesInFlight = _imageCount - 1;

    VkSwapchainCreateInfoKHR swapChainCreateInfo{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    swapChainCreateInfo.surface = surface;
    swapChainCreateInfo.minImageCount = _imageCount;
    swapChainCreateInfo.imageFormat = imageFormat.format;
    swapChainCreateInfo.imageColorSpace = imageFormat.colorSpace;
    swapChainCreateInfo.imageExtent = swapchainExtent;
    swapChainCreateInfo.imageArrayLayers = 1;
    swapChainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    const unsigned int queueFamilyIndices[] = {static_cast<unsigned int>(device.getGraphicsQueueIndex()), static_cast<unsigned int>(device.getPresentQueueIndex())};

    if (device.getGraphicsQueueIndex() != device.getPresentQueueIndex()) {
        swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        swapChainCreateInfo.queueFamilyIndexCount = 2;
        swapChainCreateInfo.pQueueFamilyIndices = queueFamilyIndices;
    } else {
        swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        swapChainCreateInfo.queueFamilyIndexCount = 0;
        swapChainCreateInfo.pQueueFamilyIndices = nullptr;
    }

    swapChainCreateInfo.preTransform = device.getSwapChainSupportInfo().capabilities.currentTransform;
    swapChainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    swapChainCreateInfo.presentMode = presentMode;
    swapChainCreateInfo.clipped = true;
    swapChainCreateInfo.oldSwapchain = nullptr;

    if (!VulkanUtils::vulkanCheck(vkCreateSwapchainKHR(device.getLogicalDevice(), &swapChainCreateInfo, allocator, &handle))) return false;

    currentFrame = 0;
    imageCount = 0;
    if (!VulkanUtils::vulkanCheck(vkGetSwapchainImagesKHR(device.getLogicalDevice(), handle, &imageCount, nullptr))) return false;

    if (!textures) {
        textures = FF_Memory::ff_allocate_recursive<Texture>(TEXTURE, imageCount);

        for (unsigned int i = 0; i < imageCount; i++) {
            void* data = FF_Memory::ff_allocate<VulkanImage>( TEXTURE);
            String textureName = "Vulkan_Swapchain_Image_0" + toString(i);

            SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->wrapTexture(textureName, swapchainExtent.width, swapchainExtent.height, 4, false, true, false, data, textures[i]);
            if (!textures[i].data) {
                Logger::logFatal("Failed to generate swapchain image textures!");
                return false;
            }
        }
    } else {
        for (unsigned int i = 0; i < imageCount; i++) {
            TextureUtils::resizeTexture(textures[i], swapchainExtent.width, swapchainExtent.height, false, backendRef);
        }
    }

    VkImage images[32]{};
    if (!VulkanUtils::vulkanCheck(vkGetSwapchainImagesKHR(device.getLogicalDevice(), handle, &imageCount, images))) return false;

    for (unsigned int i = 0; i < imageCount; i++) {
        VulkanImage& image = *static_cast<VulkanImage *>(textures[i].data);
        image.setImage(images[i]);
        image.setWidth(swapchainExtent.width);
        image.setHeight(swapchainExtent.height);
    }

    for (unsigned int i = 0; i < imageCount; i++) {
        VulkanImage& image = *static_cast<VulkanImage *>(textures[i].data);
        VkImageViewCreateInfo viewCreateInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        viewCreateInfo.image = image.getImage();
        viewCreateInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewCreateInfo.format = imageFormat.format;
        viewCreateInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewCreateInfo.subresourceRange.baseMipLevel = 0;
        viewCreateInfo.subresourceRange.levelCount = 1;
        viewCreateInfo.subresourceRange.baseArrayLayer = 0;
        viewCreateInfo.subresourceRange.layerCount = 1;

        if (!VulkanUtils::vulkanCheck(vkCreateImageView(device.getLogicalDevice(), &viewCreateInfo, allocator, &image.getImageView()))) return false;
    }

    if (!detectDepthFormat(device)) {
        device.getDepthFormat() = VK_FORMAT_UNDEFINED;
        Logger::logFatal("Failed to find a supported format!");
        return false;
    }

    if (!depthTextures) {
        depthTextures = FF_Memory::ff_allocate_recursive<Texture>(TEXTURE, imageCount);

        for (unsigned int i = 0; i < imageCount; i++) {
            auto image = FF_Memory::ff_allocate<VulkanImage>(TEXTURE);
            image->createImage(TEXTURE_2D,
                               swapchainExtent.width,
                               swapchainExtent.height,
                               device.getDepthFormat(),
                               VK_IMAGE_TILING_OPTIMAL,
                               VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                               VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                               true,
                               VK_IMAGE_ASPECT_DEPTH_BIT,
                               device, allocator
            );

            SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->wrapTexture("Fox_Fire_Default_Depth_Texture", swapchainExtent.width, swapchainExtent.height, device.getChannelCount(), false, true, false, image, depthTextures[i]);
        }
    }

    Logger::logInfo("Successfully created swapchain!");
    return true;
}

bool VulkanSwapchain::detectDepthFormat(VulkanDevice& device) {
    constexpr unsigned long candidateCount = 3;
    VkFormat candidates[candidateCount]{VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};
    constexpr unsigned char sizes[3] = {4, 4, 3};

    constexpr unsigned int flags = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT;

    for (unsigned long i = 0; i < candidateCount; i++) {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(device.getPhysicalDevice(), candidates[i], &properties);

        if ((properties.linearTilingFeatures & flags) == flags) {
            device.setDepthFormat(candidates[i]);
            device.setChannelCount(sizes[i]);
            return true;
        }
        if ((properties.optimalTilingFeatures & flags) == flags) {
            device.setDepthFormat(candidates[i]);
            device.setChannelCount(sizes[i]);
            return true;
        }
    }

    return false;
}

void VulkanSwapchain::destroySwapchain(VulkanDevice& device, const VkAllocationCallbacks* allocator) {
    vkDeviceWaitIdle(device.getLogicalDevice());

    for (unsigned int i = 0; i < imageCount; i++) {
        static_cast<VulkanImage *>(depthTextures[i].data)->destroy(device, allocator);
        FF_Memory::ff_free<VulkanImage>(depthTextures[i].data,  TEXTURE);
        depthTextures[i].data = nullptr;

        VulkanImage& image = *static_cast<VulkanImage *>(textures[i].data);
        vkDestroyImageView(device.getLogicalDevice(), image.getImageView(), allocator);
        FF_Memory::ff_free<VulkanImage>(textures[i].data, TEXTURE);
        textures[i].data = nullptr;
    }

    if (handle) {
        vkDestroySwapchainKHR(device.getLogicalDevice(), handle, allocator);
        handle = nullptr;
    }

    FF_Memory::ff_free_recursive<Texture>(textures, TEXTURE, imageCount);
    FF_Memory::ff_free_recursive<Texture>(depthTextures, TEXTURE, imageCount);
    textures = nullptr;
    depthTextures = nullptr;

    imageCount = 0;
}
