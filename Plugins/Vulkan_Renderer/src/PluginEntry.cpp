//
// Created by cmorg on 12/4/2026.
//

#include "VulkanMain.h"

#if defined(_WIN32)
    #define PLUGIN_EXPORT __declspec(dllexport)
#else
    #define PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

extern "C" __declspec(dllexport) IPlugin* createPlugin() {
    return new VulkanMain();
}

extern "C" __declspec(dllexport) void destroyPlugin(const IPlugin* plugin) {
    delete plugin;
}