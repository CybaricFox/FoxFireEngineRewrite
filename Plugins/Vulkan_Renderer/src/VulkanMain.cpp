//
// Created by cmorg on 11/30/2026.
//

#include "VulkanMain.h"

#include <iostream>

#include "modules/system/Vulkan/VulkanBackend.h"
#include "src/modules/engine/Renderer/RenderSystem.h"

VulkanMain::VulkanMain() {
    pluginType = PLUGIN_TYPE_RENDER_BACKEND;
}

void VulkanMain::load() {
    std::cout << "Loading Vulkan Plugin" << std::endl;
    auto* backend = FF_Memory::ff_allocate<VulkanBackend>(RENDER_BACKEND_MANUAL);
    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->setBackend(backend);
    std::cout << "Vulkan Plugin Loaded Successfully!" << std::endl;
}
