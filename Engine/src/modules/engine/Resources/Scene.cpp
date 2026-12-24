//
// Created by cmorg on 12/22/2026.
//

#include "Scene.h"

#include "src/modules/engine/Core/SystemManager.h"
#include "src/modules/engine/ECS/EntityComponentSystem.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/MeshUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/TransformUtils.h"
#include "src/modules/engine/Renderer/RenderPacketTypes.h"
#include "src/modules/engine/Renderer/RenderViewSystem.h"

static unsigned int globalSceneId = 0;

bool Scene::initialize() {
    if (skybox) {
        if (!skybox->initialize()) {
            Logger::logError("Failed to initialize skybox!");
            skybox = nullptr;
            return false;
        }
    }

    for (unsigned int i = 0; i < entityIds.getLength(); i++) {
        Mesh* mesh = EntityComponentSystem::getComponent<Mesh>(entityIds[i]);
        if (mesh) {
            if (!MeshUtils::initializeMesh(*mesh)) {
                Logger::logDebug("Scene Initialize: Entity " + toString(entityIds[i]) + " has a blank mesh.");
                continue;
            }
        }
    }

    state = SCENE_STATE_INITIALIZED;
    return true;
}

bool Scene::update(FrameData &frameData) {
    if (state == SCENE_STATE_UNLOADING) {
        Logger::logDebug("Unloading scene");
        if (!unload()) {
            Logger::logError("Failed to shutdown scene");
        }
    }

    return true;
}

bool Scene::create(void *config) {
    id = globalSceneId;
    globalSceneId++;
    entityIds.initialize();

    return true;
}

bool Scene::load() {
    state = SCENE_STATE_LOADING;

    if (skybox && skybox->getInstanceId() == INVALID_ID_U32) {
        if (!skybox->load()) {
            Logger::logError("Failed to load skybox!");
            skybox = nullptr;
            return false;
        }
    }

    for (unsigned int i = 0; i < entityIds.getLength(); i++) {
        Mesh* mesh = EntityComponentSystem::getComponent<Mesh>(entityIds[i]);
        if (mesh) {
            if (!MeshUtils::loadMesh(*mesh)) {
                Logger::logDebug("Scene Load: Entity " + toString(entityIds[i]) + " has a blank mesh.");
                continue;
            }
        }
    }

    state = SCENE_STATE_LOADED;
    return true;
}

void Scene::startUnload() {
    state = SCENE_STATE_UNLOADING;
}

bool Scene::unload() {
    if (skybox) {
        if (!skybox->unload()) {
            Logger::logError("Failed to unload skybox in main scene!");
        }
        skybox = nullptr;
    }

    for (unsigned int i = 0; i < entityIds.getLength(); i++) {
        EntityComponentSystem::destroyEntity(entityIds[i]);
    }
    entityIds.shutdown();

    if (directionalLight) {
        if (!removeDirectionalLight(directionalLight)) {
            Logger::logError("Failed to remove directional light!");
        }
    }

    state = SCENE_STATE_UNLOADED;
    state = SCENE_STATE_UNINITIALIZED;
    return true;
}

bool Scene::setupRenderPacket(FrameData &frameData, const RenderPacket &renderPacket, unsigned int currentCameraEntity, float aspect) const {
    RenderViewSystem& renderViewSystem = *SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW);

    frameData.drawCount = 0;

    for (unsigned int i = 0; i < renderPacket.viewCount; i++) {
        switch (renderPacket.views[i].renderView->getType()) {
            case RENDER_VIEW_SKYBOX: {
                if (!skybox) break;
                SkyboxPacketData skyboxPacketData{};
                skyboxPacketData.skybox = skybox;
                if (!renderViewSystem.buildPacket(renderPacket.views[i].renderView, &skyboxPacketData, renderPacket.views[i], *frameData.frameAllocator)) {
                    Logger::logError("Failed to build skybox packet.");
                    return false;
                }
                break;
            }
            case RENDER_VIEW_WORLD: {
                //Update Frustum
                auto camera = EntityComponentSystem::getComponent<Camera>(currentCameraEntity);
                if (!camera) {
                    Logger::logFatal("Entity " + toString(currentCameraEntity) + " does not have a camera. Cannot continue creating scene render packet!");
                    return false;
                }
                Vector3f forward = CameraUtils::getForward(*camera);
                Vector3f right = CameraUtils::getRight(*camera);
                Vector3f up = CameraUtils::getUp(*camera);
                Frustum frustum{CameraUtils::getPosition(*camera), forward, right, up, aspect, FF_Math::degreesToRadians(45.0f), 0.1f, 1000.0f};

                //Start world geometries
                DynamicArray<GeometryRenderData> worldGeometries{512};
                for (unsigned int worldEntity : entityIds) {
                    if (worldEntity == INVALID_ID_U32) continue;

                    Mesh* mesh = EntityComponentSystem::getComponent<Mesh>(worldEntity);

                    if (!mesh || mesh->generation == INVALID_ID_U8) continue;

                    Transform &entityTransform = *EntityComponentSystem::getComponent<Transform>(worldEntity);
                    Mat4 model = TransformUtils::getWorldPos(entityTransform);

                     for (unsigned int j = 0; j < mesh->geometryCount; j++) {
                         Geometry &geometry = *mesh->geometries[j];

                         //Sphere Detection
                         //     Vector3f minExtents = geometry.extent.min * model;
                         //     Vector3f maxExtents = geometry.extent.max * model;
                         //     float min = FF_Math::min(FF_Math::min(minExtents.x, minExtents.y), minExtents.z);
                         //     float max = FF_Math::max(FF_Math::max(maxExtents.x, maxExtents.y), maxExtents.z);
                         //     float dif = FF_Math::abs(max - min);
                         //     float radius = dif * 0.5f;
                         //
                         //     Vector3f center = geometry.center * model;
                         //
                         //     if (FF_Math::frustumIntersectsSphere(state.cameraFrustum, center, radius)) {
                         //         GeometryRenderData data{};
                         //         data.model = model;
                         //         data.geometry = &geometry;
                         //         data.id = mesh.id;
                         //         frameData.worldGeometries->push(data);
                         //         drawCount++;
                         //     }
                         //

                         //Cube Detection
                         Vector3f maxExtents = geometry.extent.max * model;
                         Vector3f center = geometry.center * model;
                         Vector3f halfExtents = {
                             FF_Math::abs(maxExtents.x - center.x),
                             FF_Math::abs(maxExtents.y - center.y),
                             FF_Math::abs(maxExtents.z - center.z)
                         };

                         if (FF_Math::frustumIntersectsSquare(frustum, center, halfExtents)) {
                             GeometryRenderData data{};
                             data.model = model;
                             data.geometry = &geometry;
                             data.id = mesh->id;
                             worldGeometries.push(data);
                             frameData.drawCount++;
                         }
                     }

                }

                if (!renderViewSystem.buildPacket(renderViewSystem.getRenderView("Fox_Fire_World_View"), &worldGeometries, renderPacket.views[i], *frameData.frameAllocator)) {
                    Logger::logError("Failed to build world packet.");
                    return false;
                }

                worldGeometries.shutdown();
                break;
            }
            default: break;
        }
    }

    return true;
}

bool Scene::addDirectionalLight(DirectionalLight *light) {
    directionalLight = light;
    if (!SystemManager::getSystem<LightSystem>(SYSTEM_TYPE_LIGHT)->addDirectionalLight(light)) {
        Logger::logError("Failed to add directional light to light system from scene.");
        return false;
    }


    return true;
}

bool Scene::addEntity(const unsigned int entity) {
    Mesh& mesh = *EntityComponentSystem::getComponent<Mesh>(entity);
    if (state > SCENE_STATE_INITIALIZED) {
        if (!MeshUtils::initializeMesh(mesh)) {
            Logger::logDebug("Scene Add Entity: Entity " + toString(entity) + " has a blank mesh.");
            return false;
        }
    }
    if (state >= SCENE_STATE_LOADED) {
        if (!MeshUtils::loadMesh(mesh)) {
            Logger::logDebug("Scene Add Entity: Entity " + toString(entity) + " has a blank mesh.");
            return false;
        }
    }

    entityIds.push(entity);
    return true;
}

bool Scene::addSkybox(Skybox *newSkybox) {
    skybox = newSkybox;

    if (state > SCENE_STATE_INITIALIZED) {
        if (!skybox->initialize()) {
            Logger::logError("Failed to initialize skybox!");
            skybox = nullptr;
            return false;
        }
    }

    if (state >= SCENE_STATE_LOADED) {
        if (!skybox->load()) {
            Logger::logError("Failed to load skybox!");
            skybox = nullptr;
            return false;
        }
    }

    return true;
}

bool Scene::removeDirectionalLight(const DirectionalLight *light) {
    if (!light) return false;

    if (light != directionalLight) {
        Logger::logError("Failed to remove directional light from scene. Directional Light given is not the same memory location.");
        return false;
    }

    if (!SystemManager::getSystem<LightSystem>(SYSTEM_TYPE_LIGHT)->removeDirectionalLight(light)) {
        Logger::logError("Failed to remove directional light from light system.");
        return false;
    }

    directionalLight = nullptr;
    return true;
}

bool Scene::removeEntity(const unsigned int entity) {
    for (unsigned int i = 0; i < entityIds.getLength(); i++) {
        if (entityIds[i] == entity) {
            entityIds.pop(i);
            EntityComponentSystem::destroyEntity(entity);
            return true;
        }
    }

    Logger::logWarn("Failed to remove entity " + toString(entity) + ". Entity not found in scene.");
    return false;
}
