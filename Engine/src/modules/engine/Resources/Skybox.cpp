//
// Created by cmorg on 11/10/2026.
//

#include "Skybox.h"

#include "src/modules/engine/Renderer/GeometrySystem.h"
#include "src/modules/engine/Renderer/RenderSystem.h"
#include "src/modules/engine/Renderer/ShaderSystem.h"
#include "src/modules/engine/Renderer/TextureSystem.h"

bool Skybox::create(const SkyboxConfig &newConfig) {
    config = newConfig;

    return true;
}

bool Skybox::initialize() {
    map.filterMag = TEXTURE_FILTER_BILINEAR;
    map.filterMin = TEXTURE_FILTER_BILINEAR;
    map.repeatU = TEXTURE_CLAMP_TO_EDGE;
    map.repeatV = TEXTURE_CLAMP_TO_EDGE;
    map.repeatW = TEXTURE_CLAMP_TO_EDGE;
    map.use = TEXTURE_USE_MAP_CUBE;

    SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->generateCubeConfig(10, 10, 10, 1, 1, config.name, {}, config.geometryConfig);
    config.geometryConfig.materialName.destroy();

    return true;
}

void Skybox::shutdown() {
    if (instanceId != INVALID_ID_U32) {
        if (!unload()) {
            Logger::logError("Failed to shutdown skybox!");
        }
    }
}

bool Skybox::load() {
    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireTextureMapResources(map)) {
        Logger::logFatal("Failed to acquire resources for the skybox texture map.");
        return false;
    }

    map.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->acquireCubeTexture(config.name, true);
    geometry = &SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->acquireGeometry(config.geometryConfig, true);
    frameNumber = INVALID_ID_U64;
    const Shader& skyboxShader = *SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER)->getShader("Fox_Fire_Skybox_Shader");

    TextureMap* maps[1]{&map};

    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireInstanceResources(skyboxShader, instanceId, maps)) {
        Logger::logFatal("Failed to acquire shader resources for the skybox texture map.");
        return false;
    }

    return true;
}

bool Skybox::unload() {
    const Shader* shader = SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER)->getShader("Fox_Fire_Skybox_Shader");

    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseInstanceResources(*shader, instanceId);
    instanceId = INVALID_ID_U32;

    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseTextureMapResources(map);
    frameNumber = INVALID_ID_U64;

    GeometryUtils::destroyConfig(&config.geometryConfig);
    if (!config.name.isEmpty()) {
        if (map.texture) {
            SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->releaseTexture(config.name);
        }
        config.name.destroy();
    }
    SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->releaseGeometry(*geometry);

    return true;
}
