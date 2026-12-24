//
// Created by cmorg on 12/22/2026.
//

#pragma once
#include "Skybox.h"
#include "src/defines.h"
#include "src/modules/engine/Core/FrameData.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/LightSystem.h"
#include "src/modules/engine/Library/GeometryUtils.h"
#include "src/modules/engine/Renderer/IRenderView.h"
#include "foxfire_export.h"

/**
 *  @file Scene.h
 *  @layer Engine
 *  @module Resources
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 12/22/2026
 *
 *  @copyright (c) 2026
 */

enum SceneState {
    SCENE_STATE_UNINITIALIZED, //Scene object created
    SCENE_STATE_INITIALIZED, //Scene config loaded
    SCENE_STATE_LOADING, //Scene is loading
    SCENE_STATE_LOADED, //Scene is fully loaded
    SCENE_STATE_UNLOADING, //Scene is unloading
    SCENE_STATE_UNLOADED //Scene is unloaded and can be safely destroyed
};

struct PendingMesh {
    unsigned int entity = INVALID_ID_U32;
    String resourceName{};
    unsigned int geometryConfigCount = 0;
    DynamicArray<GeometryConfig*> geometryConfigs{};
};

class FOXFIRE_API Scene {
private:
    unsigned int id = INVALID_ID_U32;
    SceneState state = SCENE_STATE_UNINITIALIZED;
    bool bIsEnabled = false;
    Transform transform{};
    DirectionalLight* directionalLight = nullptr;
    Skybox* skybox = nullptr;
    DynamicArray<unsigned int> entityIds{};
    DynamicArray<PendingMesh> pendingMeshes{};

public:
    bool initialize();
    bool update(FrameData& frameData);

    [[nodiscard]] SceneState getState() const {return state;}

    bool create(void* config);
    bool load();
    void startUnload();
    bool unload();
    [[nodiscard]] bool setupRenderPacket(FrameData &frameData, const RenderPacket &renderPacket, unsigned int currentCameraEntity, float aspect) const;
    bool addDirectionalLight(DirectionalLight* light);
    bool addEntity(unsigned int entity);
    bool addSkybox(Skybox* newSkybox);
    bool removeDirectionalLight(const DirectionalLight* light);
    bool removeEntity(unsigned int entity);
    bool removeSkybox(Skybox* skybox);
};