#pragma once
#include "src/modules/engine/Core/Engine.h"
#include "src/modules/engine/Core/IApplication.h"
#include "src/modules/engine/Core/Metrics.h"
#include "src/modules/engine/Core/Consoles/DebugConsole.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/LightSystem.h"
#include "src/modules/engine/Library/Clock.h"
#include "src/modules/engine/Resources/Skybox.h"

struct ApplicationState : BaseApplicationState {
    unsigned int worldCamera = INVALID_ID_U32;
    unsigned short width = 0;
    unsigned short height = 0;
    Skybox skybox{};
    unsigned int worldEntities[10]{};
    unsigned int uiEntities[10]{};
    unsigned int maxwell = INVALID_ID_U32;
    bool bModelsLoaded = false;
    UIText bitmapText{};
    UIText systemText{};
    unsigned int hoveredId = 0;
    Frustum cameraFrustum{};
    DebugConsole debugConsole{};
    ULong allocationCount = 0;
    ULong previousAllocationCount = 0;
    Clock updateClock{};
    double lastUpdateTime = 0;
    Clock renderClock{};
    double lastRenderTime = 0;
    DirectionalLight directionalLight{};
    unsigned int pointLightEntities[3]{};
};

struct ApplicationFrameData {
    DynamicArray<GeometryRenderData> worldGeometries{};

    ApplicationFrameData() {
        worldGeometries.initialize(512);
    }
    ~ApplicationFrameData() {
        if (worldGeometries.getCapacity() != 0) {
            worldGeometries.shutdown();
        }
    }
};

class Application final : public IApplication {
private:
    bool bSceneLoaded = false;

    void loadScene(const GameInstance &instance);
    void unloadScene(const GameInstance &instance);
    bool configureRenderViews(GameInstance &instance);
    void toggleVsync() const;
    void onVsyncChanged(const String &name) const;
    void vsyncCommand() const;
    void createBasicKeymap(Engine &engine);

public:
    Application() {
        setSize(sizeof(Application));
        setStateSize(sizeof(ApplicationState));
    }
    void shutdown(GameInstance &instance, FrameData &frameData) override;

    Event<void> swapTextureEvent{};
    Event<void> loadSceneEvent{};
    Event<void> unloadSceneEvent{};

    bool startup(GameInstance &instance) override;
    bool update(GameInstance &instance, FrameData &frameData) override;

    bool initialize(DynamicArray<PluginLibrary> &plugins, GameInstance *instance, Metrics *newMetrics) override;

    void reloadStart() override;
    void reloadFinish() override;

    bool boot(GameInstance& instance) override;

    bool render(GameInstance &instance, FrameData &frameData, RenderPacket &packet) override;
    bool resize(GameInstance &instance, unsigned short newWidth, unsigned short newHeight) override;
};


