//
// Created by cmorg on 12/5/2026.
//

#pragma once
#include "VulkanCommandBuffer.h"
#include "VulkanSwapchain.h"
#include "src/modules/engine/Library/ReusableArray.h"
#include "src/modules/engine/Resources/EngineResourceTypes.h"

struct VulkanContext {
    VkInstance instance = nullptr;
    VkAllocationCallbacks* allocator = nullptr;
    VkSurfaceKHR surface = nullptr;
    unsigned int frameBufferWidth = 0;
    unsigned int frameBufferHeight = 0;
    unsigned int imageIndex = 0;
    unsigned int currentFrame = 0;
    VulkanCommandBuffer* commandBuffers = nullptr;
    VkSemaphore* imageAvailableSemaphores = nullptr;
    VkSemaphore* queueCompleteSemaphores = nullptr;
    unsigned int inFlightFenceCount = 0;
    VkFence inFlightFences[2]{};
    DynamicArray<VkFence*> imagesInFlight{};
    RenderBuffer vertexBuffer{};
    RenderBuffer indexBuffer{};
    float deltaTime = 0.0f;
    ReusableArray<GeometryData> geometries{};
    RenderTarget worldRenderTargets[3]{};
    bool bIsMultithreaded = false;
    Vector4f viewportRect{};
    Vector4f scissorRect{};

    VulkanDevice* device = nullptr;
    VulkanSwapchain* swapchain = nullptr;

#if ENABLE_DEBUG_LOGGING == true
    VkDebugUtilsMessengerEXT debugMessenger{};
#endif

    VkSemaphore& getCurrentQueueCompleteSemaphore() const {return queueCompleteSemaphores[imageIndex];}
    VkFence& getCurrentInFlightFence() {return inFlightFences[currentFrame];}
    VkSemaphore& getCurrentImageAvailable() const {return imageAvailableSemaphores[currentFrame];}
    VkFence*& getCurrentImageInFlight() {return imagesInFlight[imageIndex];}
    GeometryData& getGeometry(const unsigned int id) { return *geometries.get(id); }

    void clearImagesInFlight() {
        for (unsigned int i = 0; i < swapchain->getImageCount(); i++) {
            imagesInFlight[i] = nullptr;
        }
    }
    [[nodiscard]] bool isCommandBufferValid(const unsigned int i) const {return &commandBuffers[i] != nullptr;}
    void createCommandBuffers() {
        if (!commandBuffers) {
            commandBuffers = FF_Memory::ff_allocate_recursive<VulkanCommandBuffer>(ARRAY, swapchain->getImageCount());
        }
    }
    [[nodiscard]] VulkanCommandBuffer& getCurrentCommandBuffer() const {return commandBuffers[imageIndex];}
    void destroySyncObjects() {
        if (!device->getLogicalDevice()) return;

        //Destroy sync objects
        if (imageAvailableSemaphores) {
            for (unsigned char i = 0; i < swapchain->getMaxFramesInFlight(); i++) {
                if (imageAvailableSemaphores[i]) {
                    vkDestroySemaphore(device->getLogicalDevice(), imageAvailableSemaphores[i], allocator);
                    imageAvailableSemaphores[i] = nullptr;
                }

                vkDestroyFence(device->getLogicalDevice(), inFlightFences[i], allocator);
            }
            FF_Memory::ff_free_recursive<VkSemaphore>(imageAvailableSemaphores, ARRAY, swapchain->getMaxFramesInFlight());
            imageAvailableSemaphores = nullptr;
        }

        if (queueCompleteSemaphores) {
            for (unsigned int i = 0; i < swapchain->getImageCount(); i++) {
                if (queueCompleteSemaphores[i]) {
                    vkDestroySemaphore(device->getLogicalDevice(), queueCompleteSemaphores[i], allocator);
                    queueCompleteSemaphores[i] = nullptr;
                }
            }
            FF_Memory::ff_free_recursive<VkSemaphore>(queueCompleteSemaphores, ARRAY, swapchain->getImageCount());
            queueCompleteSemaphores = nullptr;
        }

        imagesInFlight.shutdown();
    }
    void destroyCommandBuffers() {
        FF_Memory::ff_free_recursive<VulkanCommandBuffer>(commandBuffers, ARRAY, swapchain->getImageCount());
        commandBuffers = nullptr;
    }
    void destroyContext() {
        geometries.shutdown();

    #if ENABLE_DEBUG_LOGGING == true
        Logger::logDebug("Destroying Vulkan debugger.");
        if (debugMessenger != nullptr) {
            if (const auto function = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))) {
                function(instance, debugMessenger, nullptr);
            }

            debugMessenger = nullptr;
        }
    #endif

        if (surface) {
            Logger::logDebug("Destroying Vulkan surface.");
            vkDestroySurfaceKHR(instance, surface, allocator);
            surface = nullptr;
        }

        if (instance) {
            Logger::logDebug("Destroying Vulkan instance.");
            vkDestroyInstance(instance, allocator);
            instance = nullptr;
        }

        if (allocator) {
            FF_Memory::ff_free<VkAllocationCallbacks>(allocator,  RENDER);
            allocator = nullptr;
        }
    }
    void createSyncObjects() {
        imageAvailableSemaphores = FF_Memory::ff_allocate_recursive<VkSemaphore>(ARRAY, swapchain->getMaxFramesInFlight());
        queueCompleteSemaphores = FF_Memory::ff_allocate_recursive<VkSemaphore>(ARRAY, swapchain->getImageCount());

        imagesInFlight.initialize(swapchain->getImageCount());
    }
    void updateCurrentImageInFlight() {imagesInFlight[imageIndex] = &inFlightFences[currentFrame];}
};
