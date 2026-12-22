//
// Created by cmorg on 12/22/2026.
//

#pragma once
#include "src/modules/engine/Core/ISystem.h"
#include "src/modules/engine/ECS/Engine_Components/PointLight.h"
#include "src/modules/engine/Library/Math/Vectors.h"
#include "foxfire_export.h"

/**
 *  @file LightSystem.h
 *  @layer Engine
 *  @module ECS
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 12/22/2026
 *
 *  @copyright (c) 2026
 */

struct DirectionalLight {
    Vector4f color{};
    Vector4f direction{}; //ignore w
};

#define MAX_POINT_LIGHTS 10

class FOXFIRE_API LightSystem final : public ISystem {
private:
    DirectionalLight* directionalLight = nullptr;
    unsigned int pointLights[MAX_POINT_LIGHTS]{};

public:
    explicit LightSystem(const ULong size)
        : ISystem(size) {
        for (unsigned int& pointLight : pointLights) pointLight = INVALID_ID_U32;
    }

    bool initializeSystem(ISystemConfig *systemConfig) override {return true;}
    void shutdownSystem() override {}

    int getPointLightCount();
    bool getPointLights(PointLight *lightArray);
    [[nodiscard]] DirectionalLight* getDirectionalLight() const {return directionalLight;}

    bool addDirectionalLight(DirectionalLight* light);
    bool removeDirectionalLight(const DirectionalLight* light);
    bool addPointLight(unsigned int entity);
    bool removePointLight(unsigned int entity);
};