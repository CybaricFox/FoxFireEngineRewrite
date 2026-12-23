//
// Created by cmorg on 12/22/2026.
//

#include "PointLight.h"

#include "src/modules/engine/Core/SystemManager.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/LightSystem.h"


void PointLightComponent::onAddComponent(const unsigned int entityId) {
    SystemManager::getSystem<LightSystem>(SYSTEM_TYPE_LIGHT)->addPointLight(entityId);
}

void PointLightComponent::onRemoveComponent(const unsigned int entityId) {
    SystemManager::getSystem<LightSystem>(SYSTEM_TYPE_LIGHT)->removePointLight(entityId);
}
