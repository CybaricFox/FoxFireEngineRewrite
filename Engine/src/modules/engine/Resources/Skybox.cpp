//
// Created by cmorg on 11/10/2026.
//

#include "Skybox.h"

#include "src/modules/engine/Renderer/GeometrySystem.h"
#include "src/modules/engine/Renderer/RenderSystem.h"
#include "src/modules/engine/Renderer/ShaderSystem.h"
#include "src/modules/engine/Renderer/TextureSystem.h"

bool Skybox::initialize(const String &name) {
    map.filterMag = TEXTURE_FILTER_BILINEAR;
    map.filterMin = TEXTURE_FILTER_BILINEAR;
    map.repeatU = TEXTURE_CLAMP_TO_EDGE;
    map.repeatV = TEXTURE_CLAMP_TO_EDGE;
    map.repeatW = TEXTURE_CLAMP_TO_EDGE;
    map.use = TEXTURE_USE_MAP_CUBE;

    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireTextureMapResources(map)) {
        Logger::logFatal("Failed to acquire resources for the skybox texture map.");
        return false;
    }

    map.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->acquireCubeTexture("Maxwell_Skybox", true);
    GeometryConfig config = SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->generateCubeConfig(10, 10, 10, 1, 1, name, {});
    config.materialName.destroy();
    geometry = &SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->acquireGeometry(config, true);
    frameNumber = INVALID_ID_U64;
    const Shader& skyboxShader = *SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER)->getShader("Fox_Fire_Skybox_Shader");
    TextureMap* maps[1]{&map};

    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireInstanceResources(skyboxShader, instanceId, maps)) {
        Logger::logFatal("Failed to acquire shader resources for the skybox texture map.");
        return false;
    }

    return true;
}

void Skybox::shutdown() {
    Shader* shader = SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER)->getShader("Fox_Fire_Skybox_Shader");

    if (shader && instanceId != INVALID_ID_U32) {
        SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseInstanceResources(*shader, instanceId);
        instanceId = INVALID_ID_U32;
    }

    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseTextureMapResources(map);
}
