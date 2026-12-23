//
// Created by cmorg on 11/10/2026.
//

#pragma once
#include <cassert>

#include "foxfire_export.h"
#include "EngineTextureTypes.h"
#include "EngineTypes.h"
#include "src/modules/engine/Library/GeometryUtils.h"

/**
 *  @file Skybox.h
 *  @layer Engine
 *  @module Resources
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 11/10/2026
 *
 *  @copyright (c) 2026
 */

struct SkyboxConfig {
    String name{};
    GeometryConfig geometryConfig{};

    SkyboxConfig() = default;
    SkyboxConfig(const SkyboxConfig &other) {
        name = other.name;
        //Geometry config is not copied.
    }

    SkyboxConfig & operator=(const SkyboxConfig &other) {
        if (this == &other) return *this;
        name = other.name;
        assert(other.geometryConfig.name.isEmpty() && "Skybox config is being copied after initialization. This is not allowed!");
        //Do not copy geometryConfig!
        return *this;
    }
};

class FOXFIRE_API Skybox {
private:
    TextureMap map{};
    Geometry* geometry = nullptr;
    unsigned int instanceId = INVALID_ID_U32;
    ULong frameNumber = INVALID_ID_U64;
    SkyboxConfig config{};

public:
    bool create(const SkyboxConfig &newConfig);
    bool initialize();
    void shutdown();

    [[nodiscard]] unsigned int getInstanceId() const { return instanceId; }
    TextureMap& getTextureMap() { return map; }
    [[nodiscard]] ULong getFrameNumber() const { return frameNumber; }
    [[nodiscard]] Geometry* getGeometry() const { return geometry; }

    bool load();
    bool unload();
};