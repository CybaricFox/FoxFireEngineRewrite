//
// Created by cmorg on 12/4/2026.
//

#include "VulkanMain.h"
#include "src/modules/engine/Memory/FF_Memory.h"

#if defined(_WIN32)
    #define PLUGIN_EXPORT __declspec(dllexport)
#else
    #define PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

extern "C" __declspec(dllexport) IPlugin* createPlugin() {
    return FF_Memory::ff_allocate<VulkanMain>(PLUGIN);
}

extern "C" __declspec(dllexport) void destroyPlugin(IPlugin* plugin) {
    FF_Memory::ff_free<VulkanMain>(plugin, PLUGIN);
}