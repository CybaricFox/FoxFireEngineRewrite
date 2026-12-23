//
// Created by cmorg on 12/22/2026.
//

#include "Scene.h"

static unsigned int globalSceneId = 0;

bool Scene::initialize() {
    return true;
}

bool Scene::shutdown() {
    if (state == SCENE_STATE_LOADED) {
        if (!unload()) {
            Logger::logError("Failed to unload scene during shutdown.");
            return false;
        }
    }

    entityIds.shutdown();

    return true;
}

bool Scene::setConfig(void *config) {
    id = globalSceneId;
    globalSceneId++;
    entityIds.initialize();

    return true;
}

bool Scene::load() {

}

bool Scene::unload() {

}
