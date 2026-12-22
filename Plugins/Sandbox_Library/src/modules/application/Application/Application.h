#pragma once
#include "src/modules/engine/Core/IApplication.h"
#include "src/modules/engine/Core/Metrics.h"
#include "src/modules/engine/Core/Consoles/DebugConsole.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/LightSystem.h"
#include "src/modules/engine/Library/Clock.h"
#include "src/modules/engine/Resources/Skybox.h"

struct ApplicationState : BaseApplicationState {
    float deltaTime = 0;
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
    DynamicArray<GeometryRenderData>* worldGeometries = nullptr;
};

class Application final : public IApplication {
private:
    ApplicationFrameData frameData{};
    bool bSceneLoaded = false;
    LinearAllocator frameAllocator{};

    void loadScene();
    void unloadScene();
    bool configureRenderViews();
    void toggleVsync() const;
    void onVsyncChanged(const String &name) const;
    void vsyncCommand() const;
    void createBasicKeymap();

public:
    Application() {
        setSize(sizeof(Application));
        setStateSize(sizeof(ApplicationState));
    }
    void shutdown() override;

    Event<void> swapTextureEvent{};
    Event<void> loadSceneEvent{};
    Event<void> unloadSceneEvent{};

    bool startup() override;
    bool update(float deltaTime) override;

    bool initialize(DynamicArray<PluginLibrary> &plugins, GameInstance* instance, Metrics* newMetrics) override;

    void reloadStart() override;
    void reloadFinish() override;

    bool boot() override;

    bool render(float deltaTime, RenderPacket& packet) override;
    bool resize(unsigned short newWidth, unsigned short newHeight) override;
};


