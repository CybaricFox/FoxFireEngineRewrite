/**
*   @file RenderSystem.h
 *  @layer Engine
 *  @module Renderer
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 08-05-2026
 *
 *  @copyright (c) 2026
 */

#pragma once
#include "IRendererBackend.h"
#include "IRenderView.h"
#include "RenderBuffer.h"
#include "src/defines.h"
#include "src/modules/engine/Resources/EngineRendererTypes.h"
#include "src/modules/engine/Resources/ResourceSystem.h"
#include "src/modules/engine/Resources/Skybox.h"

enum RenderViewMode {
    RENDER_VIEW_DEFAULT,
    RENDER_VIEW_LIGHTING,
    RENDER_VIEW_NORMALS
};

struct RenderSystemConfig : ISystemConfig{
    String appName{};
    IPlugin* renderPlugin = nullptr;
    int majorVersion = 0;
    int minorVersion = 0;
    int patchVersion = 0;
};

/**
 * @brief Controls and coordinates all rendering.
 */
class FOXFIRE_API RenderSystem final : public ISystem {
private:
    /** @brief pointer to the backend in use */
    IRendererBackend* backend = nullptr;

    Skybox skybox{};

    unsigned char renderTargetCount = 0;
    unsigned int framebufferWidth = 0;
    unsigned int framebufferHeight = 0;
    bool bIsCurrentlyResizing = false;
    unsigned char framesSinceResizeRequested = 0;

    Texture createBlankTexture();

public:
    explicit RenderSystem(const ULong size)
        : ISystem(size) {
    }
    bool initializeSystem(ISystemConfig* config) override;
    void shutdownSystem() override;

    [[nodiscard]] bool isRenderSystemMultithreaded() const {return backend->isMultithreaded();}
    [[nodiscard]] unsigned int getWindowAttachmentCount() const;
    [[nodiscard]] bool rendererHasFlag(RendererConfigFlags flag) const;

    void setFlag(RendererConfigFlags flag, bool value) const;
    void setBackend(IRendererBackend* newBackend) {backend = newBackend;}

    [[nodiscard]] bool drawFrame(const RenderPacket &packet, FrameData &frameData);
    void onResize(unsigned short width, unsigned short height);
    bool buildPacket(IRenderView *renderView, void *meshData, RenderViewPacket &packet, LinearAllocator &allocator);

    bool acquireInstanceResources(const Shader &shader, unsigned int &outInstanceId, TextureMap **maps) const;
    bool createRenderBuffer(RenderBufferType type, ULong size, bool useFreeList, RenderBuffer& outBuffer) const;
    bool bindRenderBuffer(RenderBuffer &buffer, ULong offset) const;
    void destroyRenderBuffer(RenderBuffer& buffer) const;
    bool releaseInstanceResources(const Shader &shader, unsigned int instanceId) const;
    bool drawRenderBuffer(RenderBuffer &buffer, ULong offset, unsigned int elementCount, bool bindOnly) const;
    bool resizeRenderBuffer(RenderBuffer& buffer, ULong newSize) const;
    bool loadRenderBufferRange(RenderBuffer &buffer, ULong offset, ULong size, const void *data) const;
    void destroyTexture(Texture& texture) const;
    void createWritableTexture(Texture& texture) const;
    bool acquireTextureMapResources(TextureMap &textureMap) const;
    void releaseTextureMapResources(TextureMap &textureMap) const;
    bool beginRenderpass(Renderpass& renderpass, RenderTarget& renderTarget) const;
    void drawGeometry(const GeometryRenderData& data) const;
    bool endRenderpass(Renderpass& renderpass) const;
    void readPixel(Texture &texture, unsigned int x, unsigned int y, unsigned char **outData) const;
    bool bindShaderGlobals(Shader& shader) const;
    void createTexture(const unsigned char *pixels, Texture &texture) const;
    void writeTextureData(Texture &texture, unsigned offset, unsigned size, const unsigned char *data) const;
    bool createShader(Shader &shader, ShaderConfig &config, Renderpass &renderpass, unsigned char stageCount,DynamicArray<String> &stageFileNames, DynamicArray<ShaderStage> &stages) const;
    bool initializeShader(Shader &shader) const;
    bool useShader(Shader &shader) const;
    void bindShaderInstance(Shader &shader, unsigned int instanceId) const;
    bool setUniform(Shader &shader, ShaderUniform &uniform, void *value) const;
    bool applyShaderGlobals(Shader &shader) const;
    bool applyShaderInstance(Shader &shader, bool value) const;
    void destroyShader(Shader &shader) const;
    bool createRenderpass(RenderpassConfig &config, Renderpass &outRenderpass) const;
    void destroyRenderTarget(RenderTarget &target, bool freeMemory) const;
    [[nodiscard]] Texture * getWindowAttachment(unsigned char index) const;
    [[nodiscard]] Texture * getDepthAttachment(unsigned char index) const;
    void createRenderTarget(unsigned char attachmentCount, RenderTargetAttachment *attachments, Renderpass &renderpass, unsigned int width, unsigned int height, RenderTarget &renderTarget) const;
    void destroyRenderpass(Renderpass &renderpass) const;
    bool createGeometry(Geometry &geometry, unsigned int vertexSize, unsigned int vertexCount, Vertex *vertices, unsigned int indexSize, unsigned int indexCount, void *indices) const;
    void destroyGeometry(Geometry &geometry) const;
    void resizeTexture(Texture& texture, unsigned int width, unsigned int height) const;
};
