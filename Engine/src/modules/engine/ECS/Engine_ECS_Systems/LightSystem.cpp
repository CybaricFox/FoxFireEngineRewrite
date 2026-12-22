//
// Created by cmorg on 12/22/2026.
//

#include "LightSystem.h"

#include "src/modules/engine/ECS/EntityComponentSystem.h"

int LightSystem::getPointLightCount() {
    int count = 0;
    for (const unsigned int& pointLight : pointLights) {
        if (pointLight != INVALID_ID_U32) count++;
    }

    return count;
}

bool LightSystem::getPointLights(PointLight *lightArray) {
    if (!lightArray) return false;

    int currentIndex = 0;
    for (const unsigned int& entity : pointLights) {
        if (entity == INVALID_ID_U32) continue;

        const auto lightComponent = EntityComponentSystem::getComponent<PointLightComponent>(entity);
        if (!lightComponent) {
            Logger::logError("Entity " + toString(entity) + " does not have a point light component but is registered in the light system.");
            continue;
        }

        lightArray[currentIndex] = lightComponent->pointLight;
        currentIndex++;
    }

    return true;
}

bool LightSystem::addDirectionalLight(DirectionalLight* light) {
    if (!light) return false;

    directionalLight = light;

    return true;
}

bool LightSystem::removeDirectionalLight(const DirectionalLight *light) {
    if (light == directionalLight) {
        directionalLight = nullptr;
        return true;
    }

    return false;
}

bool LightSystem::addPointLight(const unsigned int entity) {
    const auto light = EntityComponentSystem::getComponent<PointLightComponent>(entity);

    if (!light) {
        Logger::logError("Entity " + toString(entity) + " does not have a point light component.");
        return false;
    }

    for (unsigned int& pointLight : pointLights) {
        if (pointLight == INVALID_ID_U32) {
            pointLight = entity;
            return true;
        }
    }

    Logger::logError("Light System has reached maximum point lights and cannot add more.");
    return false;
}

bool LightSystem::removePointLight(const unsigned int entity) {
    for (unsigned int& pointLight : pointLights) {
        if (pointLight == entity) {
            pointLight = INVALID_ID_U32;
            return true;
        }
    }

    Logger::logError("Entity " + toString(entity) + " is not a registered point light in the light system.");
    return false;
}
