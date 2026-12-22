//
// Created by cmorg on 12/22/2026.
//

#pragma once
#include "src/defines.h"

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

class Scene {
private:
    unsigned int id = INVALID_ID_U32;
    SceneState state = SCENE_STATE_UNINITIALIZED;
    bool bIsEnabled = false;

public:
    bool initialize();
    bool shutdown();
    bool update(float deltaTime);

    bool setConfig(void* config);

    bool load();
    bool unload();
};