//
// Created by cmorg on 9/12/2026.
//

#include "WorldRenderView.h"

#include "src/modules/engine/ECS/EntityComponentSystem.h"
#include "src/modules/engine/ECS/Engine_Components/Mesh.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraSystem.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/TransformUtils.h"
#include "src/modules/engine/Renderer/RenderSystem.h"
#include "src/modules/engine/Renderer/RenderPacketTypes.h"

void WorldRenderView::onDebugEvent() {
    static char choice = 2;
    choice++;
    choice %= 3;

    switch (choice) {
        case 0: {
            Logger::logDebug("Render mode set to default.");
            renderMode = RENDER_VIEW_DEFAULT;
            break;
        }
        case 1: {
            Logger::logDebug("Render mode set to lighting.");
            renderMode = RENDER_VIEW_LIGHTING;
            break;
        }
        case 2: {
            Logger::logDebug("Render mode set to normals.");
            renderMode = RENDER_VIEW_NORMALS;
            break;
        }
        default: break;
    }
}

void WorldRenderView::quickSort(GeometryDistance* array, const int low, const int high, const bool ascending) {
    if (low < high) {
        const int partitionIndex = partition(array, low, high, ascending);

        quickSort(array, low, partitionIndex - 1, ascending);
        quickSort(array, partitionIndex + 1, high, ascending);
    }
}

void WorldRenderView::swapDistances(GeometryDistance& a, GeometryDistance& b) {
    const GeometryDistance temp = a;
    a = b;
    b = temp;
}

int WorldRenderView::partition(GeometryDistance* array, const int low, const int high, const bool ascending) {
    const GeometryDistance pivot = array[high];
    int i = low - 1;

    for (int j = low; j <= high - 1; j++) {
        if (ascending) {
            if (array[j].distance < pivot.distance) {
                i++;
                swapDistances(array[i], array[j]);
            }
        } else {
            if (array[j].distance > pivot.distance) {
                i++;
                swapDistances(array[i], array[j]);
            }
        }
    }

    swapDistances(array[i + 1], array[high]);
    return i + 1;
}

bool WorldRenderView::initialize(const unsigned long newSize) {
    IRenderView::initialize(newSize);
    String shaderName = "Fox_Fire_Material_Shader";
    Resource configResource{};
    if (!SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->load(shaderName, RESOURCE_TYPE_SHADER, configResource)) {
        Logger::logError("Failed to load material shader.");
        return false;
    }

    ShaderConfig& config = *static_cast<ShaderConfig *>(configResource.data);
    if (!SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER)->createShader(config, renderpasses[0])) {
        Logger::logError("Failed to create material shader.");
        return false;
    }

    SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->unload(configResource);

    shader = SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER)->getShader(!customShaderName.isEmpty() ? customShaderName : shaderName);
    nearClip = 0.1f;
    farClip = 1000;
    fov = FF_Math::degreesToRadians(45.0f);
    projectionMatrix = MatrixUtils::perspective(fov, 1280.0f / 720.0f, nearClip, farClip);
    ambientColor = {0.25f, 0.25f, 0.25f, 1};
    worldCamera = SystemManager::getSystem<CameraSystem>(SYSTEM_TYPE_CAMERA)->getDefaultCamera();
    return true;
}

void WorldRenderView::shutdown() {
    IRenderView::shutdown();
}

void WorldRenderView::resize(const unsigned int newWidth, const unsigned int newHeight) {
    if (width != newWidth || height != newHeight) {

        width = newWidth;
        height = newHeight;
        const float aspect = static_cast<float>(width) / static_cast<float>(height);
        projectionMatrix = MatrixUtils::perspective(fov, aspect, nearClip, farClip);

        for (unsigned int i = 0; i < renderpassCount; i++) {
            renderpasses[i].setRenderArea({0, 0, static_cast<float>(width), static_cast<float>(height)});
        }
    }
}

bool WorldRenderView::buildPacket(void *data, RenderViewPacket &outPacket, LinearAllocator &allocator) {
    if (!data) {
        Logger::logWarn("World packet data is null! It cannot be built!");
        return false;
    }
    DynamicArray<GeometryRenderData>& geometryData = *static_cast<DynamicArray<GeometryRenderData>*>(data);
    Camera& camera = *EntityComponentSystem::getComponent<Camera>(worldCamera);

    outPacket.geometries.initialize();
    outPacket.renderView = this;
    outPacket.projectionMatrix = projectionMatrix;
    outPacket.viewMatrix = CameraUtils::getViewMatrix(camera);
    outPacket.viewPosition = CameraUtils::getPosition(camera);
    outPacket.ambientColor = ambientColor;

    DynamicArray<GeometryDistance> geometryDistances{0};

    for (unsigned int i = 0; i < geometryData.getLength(); i++) {
        const GeometryRenderData& geometryRenderData = geometryData[i];
        if (!geometryRenderData.geometry) continue;

        if ((geometryRenderData.geometry->material->diffuseMap.texture->flags & TEXTURE_BIT_TRANSPARENT) == 0) {
            //Only add meshes that have no transparency
            outPacket.geometries.push(geometryData[i]);
            outPacket.geometryCount++;
        } else {
            const Vector3f center = VectorUtils::transformVector3(geometryRenderData.geometry->center, geometryRenderData.model);
            const float distance = VectorUtils::getVectorDistance(center, camera.position);

            GeometryDistance& geometryDistance = *geometryDistances.emplace();
            geometryDistance.distance = FF_Math::abs(distance);
            geometryDistance.data = geometryData[i];
        }
    }

    quickSort(geometryDistances.getData(), 0, static_cast<int>(geometryDistances.getLength()) - 1, false);

    //Now add transparent geometries
    for (GeometryDistance& geometryDistance : geometryDistances) {
        outPacket.geometries.push(geometryDistance.data);
        outPacket.geometryCount++;
    }

    geometryDistances.shutdown();

    return true;
}

bool WorldRenderView::render(RenderViewPacket &outPacket, const unsigned long frameNumber, const unsigned long renderTargetIndex) {
    const unsigned int shaderId = shader->getId();

    for (unsigned int j = 0; j < renderpassCount; j++) {
        Renderpass& renderpass = renderpasses[j];

        RenderSystem& renderSystem = *SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER);
        ShaderSystem& shaderSystem = *SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER);
        MaterialSystem& materialSystem = *SystemManager::getSystem<MaterialSystem>(SYSTEM_TYPE_MATERIAL);

        if (!renderSystem.beginRenderpass(renderpass, renderpass.getRenderTarget(renderTargetIndex))) {
            Logger::logError("Failed to begin material render pass.");
            return false;
        }
        if (!shaderSystem.use(shaderId)) {
            Logger::logError("Failed to use material shader.");
            return false;
        }
        if (!materialSystem.applyGlobal(shaderId, frameNumber, &outPacket.projectionMatrix, &outPacket.viewMatrix, &outPacket.ambientColor, &outPacket.viewPosition, renderMode)) {
            Logger::logError("Failed to apply globals for material shader.");
            return false;
        }

        const unsigned int count = outPacket.geometryCount;
        for (unsigned int i = 0; i < count; i++) {
            Material* material = nullptr;

            if (outPacket.geometries[i].geometry->material) {
                material = outPacket.geometries[i].geometry->material;
            } else {
                material = &materialSystem.getDefaultMaterial();
            }

            bool needsUpdate = material->frameNumber != frameNumber;

            if (!materialSystem.applyInstance(*material, needsUpdate)) {
                Logger::logWarn("Failed to apply material " + material->name + " to material apply instance.");
                continue;
            }

            material->frameNumber = frameNumber;

            if (!materialSystem.applyLocal(*material, &outPacket.geometries[i].model)) {
                Logger::logWarn("Failed to apply material " + material->name + " to material apply local.");
                continue;
            }

            //In this case, the default material has the default texture.
            renderSystem.drawGeometry(outPacket.geometries[i]);
        }

        if (!renderSystem.endRenderpass(renderpass)) {
            Logger::logError("Failed to end material render pass.");
            return false;
        }
    }

    return true;
}

void WorldRenderView::destroyPacket(RenderViewPacket &packet) {
    packet.geometries.shutdown();
}
