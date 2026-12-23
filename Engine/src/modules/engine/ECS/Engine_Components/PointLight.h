//
// Created by cmorg on 12/22/2026.
//

#pragma once
#include "src/modules/engine/ECS/ECSTypes.h"
#include "src/modules/engine/Library/Math/Vectors.h"
#include "foxfire_export.h"

/**
 *  @file PointLight.h
 *  @layer Engine
 *  @module ECS
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 12/22/2026
 *
 *  @copyright (c) 2026
 */

//This structure is required by glsl. It must be seperate from the component unfortunetly.
struct PointLight {
    Vector4f color{};
    Vector4f position{}; //ignore w
    float constant = 1;
    float linear = 0;
    float quadratic = 0;
    float padding = 0;
};

struct FOXFIRE_API PointLightComponent final : EntityComponentWrapper<PointLightComponent> {
    PointLight pointLight{};

    void onAddComponent(unsigned int entityId) override;
    void onRemoveComponent(unsigned int entityId) override;
};