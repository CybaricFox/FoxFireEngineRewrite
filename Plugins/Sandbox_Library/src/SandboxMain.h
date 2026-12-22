//
// Created by cmorg on 11/30/2026.
//

#pragma once
#include "src/modules/engine/Core/IPlugin.h"

/**
 *  @file SandboxMain.h
 *  @layer System
 *  @module Main
 *  @plugin Vulkan_Renderer
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 11/30/2026
 *
 *  @copyright (c) 2026
 */

class SandboxMain final : public IPlugin {
public:
    SandboxMain();
    void load() override;
};