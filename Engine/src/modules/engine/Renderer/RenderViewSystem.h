//
// Created by cmorg on 9/12/2026.
//

#pragma once
#include "IRenderView.h"
#include "RenderSystem.h"
#include "src/modules/engine/Library/AssetMap.h"

/**
 *  @file RenderViewSystem.h
 *  @layer Engine
 *  @module Renderer
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 9/12/2026
 *
 *  @copyright (c) 2026
 */

struct RenderViewSystemConfig : ISystemConfig {
    unsigned short maxViewCount = 0;
};

class FOXFIRE_API RenderViewSystem final : public ISystem{
private:
    AssetMap<IRenderView*> assets{};
    unsigned int maxViewCount = 0;

    void regenerateRenderTargets(IRenderView& view) const;

public:
    explicit RenderViewSystem(const ULong size)
        : ISystem(size) {
    }
    bool initializeSystem(ISystemConfig* newConfig) override;
    void shutdownSystem() override;

    IRenderView *getRenderView(const String &name);

    bool createRenderView(RenderViewConfig &config);
    bool createRenderpass(RenderpassConfig &config, Renderpass &outRenderpass) const;
    void resize(unsigned int width, unsigned int height);

    bool render(IRenderView &renderView, RenderViewPacket &packet, unsigned long frameNumber, unsigned long targetIndex) const;
    bool buildPacket(IRenderView *renderView, void *meshData, RenderViewPacket &packet, LinearAllocator &allocator);
};