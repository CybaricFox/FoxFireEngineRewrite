//
// Created by cmorg on 11/9/2026.
//

#include "PickRenderView.h"

#include "src/modules/engine/ECS/EntityComponentSystem.h"
#include "src/modules/engine/ECS/Engine_Components/Mesh.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraSystem.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/TransformUtils.h"
#include "src/modules/engine/Library/UUID.h"
#include "src/modules/engine/Renderer/RenderSystem.h"
#include "src/modules/engine/Renderer/RenderPacketTypes.h"
#include "src/modules/engine/Renderer/ShaderSystem.h"
#include "src/modules/engine/Resources/ResourceSystem.h"

void PickRenderView::onMouseMoved(const EngineEventContext context) {
    mouseX = context.mouseX;
    mouseY = context.mouseY;
}

void PickRenderView::acquireShaderInstances() {
    unsigned int instance = 0;

    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireInstanceResources(*uiShaderData.shader, instance, nullptr)) {
        Logger::logFatal("Pick Render View failed to acquire shader resources for the ui.");
        return;
    }
    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireInstanceResources(*worldShaderData.shader, instance, nullptr)) {
        Logger::logFatal("Pick Render View failed to acquire shader resources for the world.");
        return;
    }

    instanceCount++;
    bIsInstanceUpdated.push(false);
}

void PickRenderView::releaseShaderInstances() {
    for (unsigned int i = 0; i < instanceCount; i++) {
        if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseInstanceResources(*uiShaderData.shader, i)) {
            Logger::logWarn("Failed to release shader resources for the ui in pick view.");
        }
        if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseInstanceResources(*worldShaderData.shader, i)) {
            Logger::logWarn("Failed to release shader resources for the world in pick view.");
        }
    }

    bIsInstanceUpdated.shutdown();
}

bool PickRenderView::initialize(const unsigned long newSize) {
    bIsInstanceUpdated.initialize(0);
    worldShaderData.renderpass = &renderpasses[0];
    uiShaderData.renderpass = &renderpasses[1];

    //UI Shader
    const String uiShaderName = "Fox_Fire_UI_Pick_Shader";
    Resource resource{};
    if (!SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->load(uiShaderName, RESOURCE_TYPE_SHADER, resource)) {
        Logger::logError("Failed to load UI pick shader!");
        return false;
    }

    ShaderSystem& shaderSystem = *SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER);

    ShaderConfig& config = *static_cast<ShaderConfig *>(resource.data);
    if (!shaderSystem.createShader(config, *uiShaderData.renderpass)) {
        Logger::logError("Failed to create UI pick shader!");
        return false;
    }

    SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->unload(resource);

    uiShaderData.shader = shaderSystem.getShader(uiShaderName);

    uiShaderData.idColorLocation = shaderSystem.getUniformIndex(*uiShaderData.shader, "id_color");
    uiShaderData.modelLocation = shaderSystem.getUniformIndex(*uiShaderData.shader, "model");
    uiShaderData.projectionLocation = shaderSystem.getUniformIndex(*uiShaderData.shader, "projection");
    uiShaderData.viewLocation = shaderSystem.getUniformIndex(*uiShaderData.shader, "view");

    uiShaderData.nearClip = -100;
    uiShaderData.farClip = 100;
    uiShaderData.fov = 0;
    uiShaderData.projection = MatrixUtils::orthographic(0, 1280, 720, 0, uiShaderData.nearClip, uiShaderData.farClip);
    uiShaderData.view = MatrixUtils::matrixIdentity();

    //World Shader
    const String worldShaderName = "Fox_Fire_World_Pick_Shader";
    Resource worldResource{};
    if (!SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->load(worldShaderName, RESOURCE_TYPE_SHADER, worldResource)) {
        Logger::logError("Failed to load UI pick shader!");
        return false;
    }

    ShaderConfig& worldConfig = *static_cast<ShaderConfig *>(worldResource.data);
    if (!shaderSystem.createShader(worldConfig, *worldShaderData.renderpass)) {
        Logger::logError("Failed to create UI pick shader!");
        return false;
    }

    SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->unload(worldResource);

    worldShaderData.shader = shaderSystem.getShader(worldShaderName);

    worldShaderData.idColorLocation = shaderSystem.getUniformIndex(*worldShaderData.shader, "id_color");
    worldShaderData.modelLocation = shaderSystem.getUniformIndex(*worldShaderData.shader, "model");
    worldShaderData.projectionLocation = shaderSystem.getUniformIndex(*worldShaderData.shader, "projection");
    worldShaderData.viewLocation = shaderSystem.getUniformIndex(*worldShaderData.shader, "view");

    worldShaderData.nearClip = 0.1f;
    worldShaderData.farClip = 1000;
    worldShaderData.fov = FF_Math::degreesToRadians(45);
    worldShaderData.projection = MatrixUtils::perspective(worldShaderData.fov, 1280 / 720.0f, worldShaderData.nearClip, worldShaderData.farClip);
    worldShaderData.view = MatrixUtils::matrixIdentity();

    //Register Events
    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->subscribe(MOUSE_MOVED, [this](const EngineEventContext context){onMouseMoved(context);}, "Pick_Render_View");

    return IRenderView::initialize(newSize);
}

void PickRenderView::shutdown() {
    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->unsubscribe(MOUSE_MOVED, "Pick_Render_View");

    releaseShaderInstances();
    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->destroyTexture(colorTargetAttachmentTexture);
    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->destroyTexture(depthTargetAttachmentTexture);

    bIsInstanceUpdated.shutdown();

    IRenderView::shutdown();
}

void PickRenderView::resize(const unsigned newWidth, const unsigned newHeight) {
    width = newWidth;
    height = newHeight;

    uiShaderData.projection = MatrixUtils::orthographic(0, width, height, 0, uiShaderData.nearClip, uiShaderData.farClip);

    const float aspect = static_cast<float>(width) / static_cast<float>(height);
    worldShaderData.projection = MatrixUtils::perspective(worldShaderData.fov, aspect, worldShaderData.nearClip, worldShaderData.farClip);

    for (unsigned int i = 0; i < renderpassCount; i++) {
        renderpasses[i].setRenderArea({0, 0, static_cast<float>(width), static_cast<float>(height)});
    }
}

bool PickRenderView::buildPacket(void *data, RenderViewPacket &outPacket, LinearAllocator &allocator) {
    if (!data) {
        Logger::logWarn("Pick Render View packet data cannot be null!");
        return false;
    }

    PickPacketData& packetData = *static_cast<PickPacketData *>(data);

    outPacket.geometries.initialize(0);
    outPacket.renderView = this;
    Camera& camera = *EntityComponentSystem::getComponent<Camera>(SystemManager::getSystem<CameraSystem>(SYSTEM_TYPE_CAMERA)->getDefaultCamera());
    worldShaderData.view = CameraUtils::getViewMatrix(camera);
    outPacket.data = allocator.allocate(sizeof(PickPacketData));

    unsigned int worldGeometryCount = !packetData.worldMeshData ? 0 : packetData.worldMeshData->getLength();
    int highestInstanceId = 0;
    for (unsigned int i = 0; i < worldGeometryCount; i++) {
        outPacket.geometries.push(packetData.worldMeshData->getData()[i]);

        if (packetData.worldMeshData->getData()[i].id > highestInstanceId) {
            highestInstanceId = static_cast<int>(packetData.worldMeshData->getData()[i].id);
        }
    }

    for (unsigned int i = 0; i < packetData.uiMeshData.meshCount; i++) {
        Mesh& mesh = *EntityComponentSystem::getComponent<Mesh>(packetData.uiMeshData.meshes[i]);
        for (unsigned int j = 0; j < mesh.geometryCount; j++) {
            GeometryRenderData renderData{};
            renderData.geometry = mesh.geometries[j];
            renderData.model = TransformUtils::getWorldPos(*EntityComponentSystem::getComponent<Transform>(packetData.uiMeshData.meshes[i]));
            renderData.id = mesh.id;
            outPacket.geometries.push(renderData);
            outPacket.geometryCount++;
            packetData.uiGeometryCount++;
        }

        if (mesh.id > highestInstanceId) {
            highestInstanceId = static_cast<int>(mesh.id);
        }
    }

    for (unsigned int i = 0; i < packetData.textCount; i++) {
        if (packetData.texts[i]->getId() > highestInstanceId) {
            highestInstanceId = static_cast<int>(packetData.texts[i]->getId());
        }
    }

    const unsigned int requiredInstanceCount = highestInstanceId + 1;

    if (requiredInstanceCount > instanceCount) {
        const unsigned int difference = requiredInstanceCount - instanceCount;
        for (unsigned int i = 0; i < difference; i++) {
            acquireShaderInstances();
        }
    }

    FF_Memory::ff_copy(outPacket.data, &packetData, sizeof(PickPacketData));

    return true;
}

bool PickRenderView::render(RenderViewPacket &outPacket, unsigned long frameNumber, unsigned long renderTargetIndex) {
    unsigned int p = 0;
    Renderpass* renderpass = &renderpasses[p];

    ShaderSystem& shaderSystem = *SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER);
    RenderSystem& renderSystem = *SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER);

    if (renderTargetIndex == 0) {
        for (bool& value : bIsInstanceUpdated) {
            value = false;
        }

        if (!renderSystem.beginRenderpass(*renderpass, renderpass->getRenderTarget(renderTargetIndex))) {
            Logger::logError("Pick Render View failed to start renderpass at target " + toString(renderTargetIndex));
            return false;
        }

        const PickPacketData& packetData = *static_cast<PickPacketData *>(outPacket.data);
        int currentInstanceId = 0;

        if (!shaderSystem.use(worldShaderData.shader->getId())) {
            Logger::logError("Pick Render View failed to use shader " + worldShaderData.shader->getName());
            return false;
        }

        if (!shaderSystem.setUniform(worldShaderData.projectionLocation, &worldShaderData.projection)) {
            Logger::logError("Failed to apply projection matrix to Pick Render View.");
        }
        if (!shaderSystem.setUniform(worldShaderData.viewLocation, &worldShaderData.view)) {
            Logger::logError("Failed to apply view matrix to Pick Render View.");
        }

        shaderSystem.applyGlobal();

        unsigned int worldGeometryCount = !packetData.worldMeshData ? 0 : packetData.worldMeshData->getLength();
        for (unsigned int i = 0; i < worldGeometryCount; i++) {
            GeometryRenderData& geometry = outPacket.geometries[i];
            currentInstanceId = static_cast<int>(geometry.id);
            shaderSystem.bindInstance(currentInstanceId);

            Vector3f idColor{};
            unsigned int r, g, b = 0;
            FF_Math::uIntToRGB(geometry.id, r, g, b);
            idColor = rgbToVector3(r, g, b);

            if (!shaderSystem.setUniform(worldShaderData.idColorLocation, &idColor)) {
                Logger::logError("Failed to apply id color uniform.");
                return false;
            }

            const bool needsUpdate = !bIsInstanceUpdated[currentInstanceId];
            shaderSystem.applyInstance(needsUpdate);
            bIsInstanceUpdated[currentInstanceId] = true;

            if (!shaderSystem.setUniform(worldShaderData.modelLocation, &geometry.model)) {
                Logger::logError("Failed to apply model uniform.");
            }

            renderSystem.drawGeometry(outPacket.geometries[i]);
        }

        if (!renderSystem.endRenderpass(*renderpass)) {
            Logger::logError("Failed to end world renderpass at index " + toString(p));
            return false;
        }

        p++;
        renderpass = &renderpasses[p];

        if (!renderSystem.beginRenderpass(*renderpass, renderpass->getRenderTarget(renderTargetIndex))) {
            Logger::logError("Failed to begin renderpass at index " + toString(p));
            return false;
        }

        if (!shaderSystem.use(uiShaderData.shader->getId())) {
            Logger::logError("Failed to use ui shader.");
            return false;
        }

        if (!shaderSystem.setUniform(uiShaderData.projectionLocation, &uiShaderData.projection)) {
            Logger::logError("Failed to set projection matrix for the ui shader.");
        }
        if (!shaderSystem.setUniform(uiShaderData.viewLocation, &uiShaderData.view)) {
            Logger::logError("Failed to set view matrix for the ui shader.");
        }

        shaderSystem.applyGlobal();

        for (unsigned int i = worldGeometryCount; i < outPacket.geometryCount; i++) {
            GeometryRenderData& geometry = outPacket.geometries[i];
            currentInstanceId = static_cast<int>(geometry.id);

            shaderSystem.bindInstance(currentInstanceId);

            Vector3f idColor{};
            unsigned int r, g, b = 0;
            FF_Math::uIntToRGB(geometry.id, r, g, b);
            idColor = rgbToVector3(r, g, b);

            if (!shaderSystem.setUniform(uiShaderData.idColorLocation, &idColor)) {
                Logger::logError("Failed to apply id color uniform.");
                return false;
            }

            const bool needsUpdate = !bIsInstanceUpdated[currentInstanceId];
            shaderSystem.applyInstance(needsUpdate);
            bIsInstanceUpdated[currentInstanceId] = true;

            if (!shaderSystem.setUniform(uiShaderData.modelLocation, &geometry.model)) {
                Logger::logError("Failed to apply model uniform.");
            }

            renderSystem.drawGeometry(outPacket.geometries[i]);
        }

        for (unsigned int i = 0; i < packetData.textCount; i++) {
            UIText& text = *packetData.texts[i];
            currentInstanceId = static_cast<int>(text.getId());
            shaderSystem.bindInstance(currentInstanceId);

            Vector3f idColor{};
            unsigned int r, g, b = 0;
            FF_Math::uIntToRGB(text.getId(), r, g, b);
            idColor = rgbToVector3(r, g, b);

            if (!shaderSystem.setUniform(uiShaderData.idColorLocation, &idColor)) {
                Logger::logError("Failed to apply id color uniform.");
                return false;
            }

            shaderSystem.applyInstance(true);

            Mat4 model = TransformUtils::getWorldPos(text.getTransform());
            if (!shaderSystem.setUniform(uiShaderData.modelLocation, &model)) {
                Logger::logError("Failed to apply model uniform.");
            }

            text.draw();
        }

        if (!renderSystem.endRenderpass(*renderpass)) {
            Logger::logError("Failed to end ui renderpass at index " + toString(p));
            return false;
        }
    }

    unsigned char pixels[4]{};
    unsigned char* pixel = &pixels[0];

    unsigned short xCoord = std::clamp<short>(mouseX, 0, static_cast<short>(static_cast<short>(width) - 1));
    unsigned short yCoord = std::clamp<short>(mouseY, 0, static_cast<short>(static_cast<short>(width) - 1));

    renderSystem.readPixel(colorTargetAttachmentTexture, xCoord, yCoord, &pixel);

    unsigned int id = FF_Math::rgbToUInt(pixel[0], pixel[1], pixel[2]);
    if (id == 0x00FFFFFF) {
        id = INVALID_ID_U32;
    }

    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->callMouseHover(static_cast<short>(id));

    return true;
}

void PickRenderView::destroyPacket(RenderViewPacket &packet) {
    packet.geometries.shutdown();
}

bool PickRenderView::regenerateAttachmentTarget(const unsigned passIndex, RenderTargetAttachment &attachment) {
    if (attachment.type == RENDER_TARGET_ATTACHMENT_TYPE_COLOR) {
        attachment.texture = &colorTargetAttachmentTexture;
    } else if (attachment.type == RENDER_TARGET_ATTACHMENT_TYPE_DEPTH) {
        attachment.texture = &depthTargetAttachmentTexture;
    } else {
        Logger::logError("Invalid attachment type.");
        return false;
    }

    if (passIndex == 1) return true;

    if (attachment.texture->data) {
        SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->destroyTexture(*attachment.texture);
    }

    const UUID textureUUID = UUIDUtils::generate();

    const auto width = static_cast<unsigned int>(renderpasses[passIndex].getRenderArea().z);
    const auto height = static_cast<unsigned int>(renderpasses[passIndex].getRenderArea().w);
    constexpr bool isTransparent = false;

    attachment.texture->id = INVALID_ID_U32;
    attachment.texture->type = TEXTURE_2D;
    attachment.texture->name = textureUUID.id;
    attachment.texture->width = width;
    attachment.texture->height = height;
    attachment.texture->channelCount = 4;
    attachment.texture->generation = INVALID_ID_U32;
    attachment.texture->flags |= isTransparent ? TEXTURE_BIT_TRANSPARENT : 0;
    attachment.texture->flags |= TEXTURE_BIT_WRITABLE;

    if (attachment.type == RENDER_TARGET_ATTACHMENT_TYPE_DEPTH) {
        attachment.texture->flags |= TEXTURE_BIT_DEPTH;
    }

    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->createWritableTexture(*attachment.texture);

    return true;
}
