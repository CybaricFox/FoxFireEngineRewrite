//
// Created by cmorg on 11/30/2026.
//

#pragma once
#include "src/modules/engine/Core/IPlugin.h"

/**
 *  @file VulkanMain.h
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

class VulkanMain final : public IPlugin {
public:
    VulkanMain();
    void load() override;
};