//
// Created by cmorg on 9/12/2026.
//

#include "CameraSystem.h"

#include "src/modules/engine/Core/SystemManager.h"
#include "src/modules/engine/ECS/EntityComponentSystem.h"
#include "src/modules/engine/ECS/Engine_Components/Transform.h"

bool CameraSystem::initializeSystem(ISystemConfig* newConfig) {
    const CameraSystemConfig& systemConfig = *reinterpret_cast<CameraSystemConfig*>(newConfig);

    if (systemConfig.maxCameraCount == 0) {
        Logger::logFatal("Camera system config contains a max camera count of 0!");
        return false;
    }

    //Create a camera entity and set the default camera
    Entity* cameraEntity = SystemManager::getSystem<EntityComponentSystem>(SYSTEM_TYPE_ECS)->createEntityType("Camera_Entity");

    cameraEntity->components.initialize(0, ECS);
    const auto cameraTransform = FF_Memory::ff_allocate<Transform>(ECS);
    cameraEntity->components.push(cameraTransform);
    const auto cameraComponent = FF_Memory::ff_allocate<Camera>(ECS);
    cameraComponent->bIsDirty = true;
    cameraEntity->components.push(cameraComponent);

    //Create a default camera. This camera will be used as a fallback.
    const unsigned int camera = EntityComponentSystem::createEntity("Camera_Entity");
    defaultId = camera;

    return true;
}

Camera * CameraSystem::aquireCamera(const unsigned int id) const {
    if (id == defaultId) {
        const auto camera = EntityComponentSystem::getComponent<Camera>(id);
        camera->referenceCount++;
        return camera;
    }

    const auto camera = EntityComponentSystem::getComponent<Camera>(id);
    if (!camera) {
        EntityComponentSystem::addComponent<Camera>(id);
        return nullptr;
    }

    camera->referenceCount++;
    return camera;
}

void CameraSystem::releaseCamera(const unsigned int id) {
    const auto camera = EntityComponentSystem::getComponent<Camera>(id);
    camera->referenceCount--;

    if (camera->referenceCount == 0 && camera->bAutoRelease) {
        EntityComponentSystem::removeComponent<Camera>(id);
    }
}
