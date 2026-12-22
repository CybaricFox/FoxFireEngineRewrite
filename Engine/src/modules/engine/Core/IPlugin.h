//
// Created by cmorg on 11/30/2026.
//

#pragma once

#include "foxfire_export.h"
#include "src/defines.h"
#include "src/modules/engine/Library/String.h"

/**
 *  @file IPlugin.h
 *  @layer 
 *  @module
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 11/30/2026
 *
 *  @copyright (c) 2026
 */

class IPlugin;

using CreatePlugin = IPlugin* (*)();
using DestroyPlugin = void (*)(IPlugin*);

struct PluginLibrary {
    ULong size = 0;
    void* data = nullptr;
    String name{};
    String fileName{};
    IPlugin* plugin = nullptr;
    DestroyPlugin destructor = nullptr;
    unsigned int watchId = INVALID_ID_U32;
};

enum PluginType {
    PLUGIN_TYPE_CUSTOM,
    PLUGIN_TYPE_RENDER_BACKEND,
    PLUGIN_TYPE_APPLICATION
};

class FOXFIRE_API IPlugin {
protected:
    PluginType pluginType = PLUGIN_TYPE_CUSTOM;

public:
    virtual ~IPlugin() = default;
    virtual void load() = 0;

    [[nodiscard]] PluginType getPluginType() const {return pluginType;}
};

