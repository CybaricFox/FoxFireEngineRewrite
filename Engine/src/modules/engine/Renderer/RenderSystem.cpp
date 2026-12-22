//
// Created by cmorg on 7/2/2026.
//

#include "RenderSystem.h"

#include "RenderViewSystem.h"
#include "../Library/Logger.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/MeshUtils.h"
#include "src/modules/engine/Library/FoxfireVar.h"
#include "src/modules/engine/Resources/EngineRendererTypes.h"

Texture RenderSystem::createBlankTexture() {
    Texture texture{};
    texture.generation = INVALID_ID_U32;
    return texture;
}

bool RenderSystem::createRenderBuffer(const RenderBufferType type, const ULong size, const bool useFreeList, RenderBuffer &outBuffer) const {
    outBuffer.initialize(type, size, useFreeList);
    if (!backend->createBuffer(outBuffer)) {
        Logger::logFatal("Failed to create render buffer");
        return false;
    }

    return true;
}

bool RenderSystem::bindRenderBuffer(RenderBuffer & buffer, const ULong offset) const {
    return backend->bindBuffer(buffer, offset);
}

void RenderSystem::destroyRenderBuffer(RenderBuffer &buffer) const {
    buffer.shutdown();
    backend->destroyBuffer(buffer);
}

bool RenderSystem::releaseInstanceResources(const Shader &shader, const unsigned int instanceId) const {
    return backend->releaseInstanceResources(shader, instanceId);
}

bool RenderSystem::drawRenderBuffer(RenderBuffer & buffer, const ULong offset, const unsigned int elementCount, const bool bindOnly) const {
    return backend->drawBuffer(buffer, offset, elementCount, bindOnly);
}

bool RenderSystem::resizeRenderBuffer(RenderBuffer &buffer, const ULong newSize) const {
    bool result = buffer.resizeBuffer(newSize);
    if (!result) return false;

    result = backend->resizeBuffer(buffer, newSize);
    if (result) {
        buffer.setTotalSize(newSize);
    } else {
        Logger::logError("Failed to resize backend render buffer");
    }
    return result;
}

bool RenderSystem::loadRenderBufferRange(RenderBuffer & buffer, const ULong offset, ULong size, const void *data) const {
    if (size == 0) size = 1;
    return backend->loadBufferRange(buffer, offset, size, data);
}

void RenderSystem::destroyTexture(Texture &texture) const {
    backend->destroyTexture(texture);
}

void RenderSystem::createWritableTexture(Texture &texture) const {
    return backend->createWritableTexture(texture);
}

bool RenderSystem::acquireTextureMapResources(TextureMap &textureMap) const {
    return backend->acquireTextureMapResources(textureMap);
}

void RenderSystem::releaseTextureMapResources(TextureMap &textureMap) const {
    backend->releaseTextureMapResources(textureMap);
}

bool RenderSystem::beginRenderpass(Renderpass &renderpass, RenderTarget &renderTarget) const {
    return backend->beginRenderpass(renderpass, renderTarget);
}

void RenderSystem::drawGeometry(const GeometryRenderData &data) const {
    backend->drawGeometry(data);
}

bool RenderSystem::endRenderpass(Renderpass &renderpass) const {
    return backend->endRenderpass(renderpass);
}

void RenderSystem::readPixel(Texture &texture, const unsigned int x, const unsigned int y, unsigned char **outData) const {
    backend->readPixel(texture, x, y, outData);
}

bool RenderSystem::bindShaderGlobals(Shader &shader) const {
    return backend->bindShaderGlobals(shader);
}

void RenderSystem::createTexture(const unsigned char* pixels, Texture& texture) const {
    backend->createTexture(pixels, texture);
}

void RenderSystem::writeTextureData(Texture &texture, const unsigned offset, const unsigned size, const unsigned char *data) const {
    backend->writeTextureData(texture, offset, size, data);
}

bool RenderSystem::createShader(Shader &shader, ShaderConfig &config, Renderpass &renderpass,const unsigned char stageCount, DynamicArray<String> &stageFileNames, DynamicArray<ShaderStage> &stages) const {
    return backend->createShader(shader, config, renderpass, stageCount, stageFileNames, stages);
}

bool RenderSystem::initializeShader(Shader& shader) const {
    return backend->initializeShader(shader);
}

bool RenderSystem::useShader(Shader& shader) const {
    return backend->useShader(shader);
}

void RenderSystem::bindShaderInstance(Shader& shader, const unsigned int instanceId) const {
    backend->bindShaderInstance(shader, instanceId);
}

bool RenderSystem::setUniform(Shader &shader, ShaderUniform &uniform, void *value) const {
    return backend->setUniform(shader, uniform, value);
}

bool RenderSystem::applyShaderGlobals(Shader &shader) const {
    return backend->applyShaderGlobals(shader);
}

bool RenderSystem::applyShaderInstance(Shader& shader, const bool value) const {
    return backend->applyShaderInstance(shader, value);
}

void RenderSystem::destroyShader(Shader &shader) const {
    backend->destroyShader(shader);
}

bool RenderSystem::createRenderpass(RenderpassConfig& config, Renderpass& outRenderpass) const {
    return backend->createRenderpass(config, outRenderpass);
}

void RenderSystem::destroyRenderTarget(RenderTarget &target, const bool freeMemory) const {
    backend->destroyRenderTarget(target, freeMemory);
}

Texture * RenderSystem::getWindowAttachment(const unsigned char index) const {
    return backend->getWindowAttachment(index);
}

Texture * RenderSystem::getDepthAttachment(const unsigned char index) const {
    return backend->getDepthAttachment(index);
}

void RenderSystem::createRenderTarget(const unsigned char attachmentCount, RenderTargetAttachment *attachments, Renderpass &renderpass, const unsigned int width, const unsigned int height, RenderTarget &renderTarget) const {
    backend->createRenderTarget(attachmentCount, attachments, renderpass, width, height, renderTarget);
}

void RenderSystem::destroyRenderpass(Renderpass &renderpass) const {
    backend->destroyRenderpass(renderpass);
}

bool RenderSystem::createGeometry(Geometry &geometry, const unsigned int vertexSize, const unsigned int vertexCount, Vertex* vertices, const unsigned int indexSize, const unsigned int indexCount, void* indices) const {
    return backend->createGeometry(geometry, vertexSize, vertexCount, vertices, indexSize, indexCount, indices);
}

void RenderSystem::destroyGeometry(Geometry &geometry) const {
    backend->destroyGeometry(geometry);
}

void RenderSystem::resizeTexture(Texture &texture, const unsigned int width, const unsigned int height) const {
    backend->resizeTexture(texture, width, height);
}

bool RenderSystem::buildPacket(IRenderView *renderView, void* meshData, RenderViewPacket &packet, LinearAllocator& allocator) {
    return renderView->buildPacket(meshData, packet, allocator);
}

bool RenderSystem::acquireInstanceResources(const Shader &shader, unsigned int &outInstanceId, TextureMap **maps) const {
    return backend->acquireInstanceResources(shader, outInstanceId, maps);
}

bool RenderSystem::initializeSystem(ISystemConfig *config) {
    const RenderSystemConfig& renderConfig = *reinterpret_cast<RenderSystemConfig *>(config);

    framebufferWidth = 1280;
    framebufferHeight = 720;
    bIsCurrentlyResizing = false;
    framesSinceResizeRequested = 0;

    if (!renderConfig.renderPlugin) {
        Logger::logFatal("No render plugin was provided to the render system!");
        return false;
    }

    renderConfig.renderPlugin->load();

    if (backend == nullptr) {
        Logger::logFatal("Failed to create the backend renderer!");
        return false;
    }

    backend->clearFrameNumber();

    RendererBackendConfig backendConfig{};
    backendConfig.appName = renderConfig.appName;
    backendConfig.flags = RENDERER_CONFIG_FLAG_VSYNC | RENDERER_CONFIG_FLAG_POWER_SAVING;
    SystemManager::getSystem<FoxfireVar>(SYSTEM_TYPE_VARS)->createInt("vsync", (backendConfig.flags & RENDERER_CONFIG_FLAG_VSYNC) != 0 ? 1 : 0);

    if (!backend->initialize(*SystemManager::getSystem<Platform>(SYSTEM_TYPE_PLATFORM), backendConfig, renderTargetCount)) {
        Logger::logFatal("Renderer Backend failed to initialize!");
        return false;
    }

    return true;
}

void RenderSystem::shutdownSystem() {
    //Not sure where to put this so it goes here for now.
    UIText::shutdown();

    const ULong backendSize = backend->getSize();
    FF_Memory::ff_free<IRendererBackend>(backend, RENDER_BACKEND_MANUAL, backendSize);
    backend = nullptr;
}

unsigned int RenderSystem::getWindowAttachmentCount() const {
    return backend->getWindowAttachmentCount();
}

bool RenderSystem::rendererHasFlag(const RendererConfigFlags flag) const {
    return backend->hasFlag(flag);
}

void RenderSystem::setFlag(const RendererConfigFlags flag, const bool value) const {
    backend->setFlag(flag, value);
}

bool RenderSystem::drawFrame(const RenderPacket& packet, FrameData& frameData) {
    backend->incrementFrameNumber();

    if (bIsCurrentlyResizing) {
        framesSinceResizeRequested++;

        if (framesSinceResizeRequested >= 30) {
            const auto width = static_cast<float>(framebufferWidth);
            const auto height = static_cast<float>(framebufferHeight);
            SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->resize(static_cast<unsigned int>(width), static_cast<unsigned int>(height));
            backend->resize(static_cast<unsigned short>(width), static_cast<unsigned short>(height));

            SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->resize(static_cast<unsigned int>(width), static_cast<unsigned int>(height));

            framesSinceResizeRequested = 0;
            bIsCurrentlyResizing = false;
        } else {
            Platform::ff_sleep(16);
            return true;
        }
    }

    if (!backend->beginFrame(frameData)) {
        return true;
    }

    const unsigned char attachmentIndex = backend->getWindowAttachmentIndex();

    for (unsigned int i = 0; i < packet.viewCount; i++) {
        if (!SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->render(*packet.views[i].renderView, packet.views[i], backend->getFrameNumber(), attachmentIndex)) {
            Logger::logError("Failed to render view " + toString(i));
            return false;
        }
    }

    const bool result = backend->endFrame(frameData);
    if (!result) {
        Logger::logError("Failed to end frame!");
        return false;
    }

    return true;
}

void RenderSystem::onResize(const unsigned short width, const unsigned short height) {
    if (backend) {
        bIsCurrentlyResizing = true;
        framebufferWidth = width;
        framebufferHeight = height;
        framesSinceResizeRequested = 0;
    } else {
        Logger::logWarn("Backend cannot resize because it does not exist.");
    }
}
