//
// Created by cmorg on 7/1/2026.
//

#include "Application.h"

#include "src/modules/engine/Core/Engine.h"
#include "src/modules/engine/Core/MasterConsole.h"
#include "src/modules/engine/ECS/EntityComponentSystem.h"
#include "src/modules/engine/ECS/Engine_Components/UITextContainer.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraSystem.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/MeshUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/TransformUtils.h"
#include "src/modules/engine/Library/Logger.h"
#include "src/modules/engine/Renderer/RenderPacketTypes.h"
#include "src/modules/engine/Renderer/RenderViewSystem.h"
#include "src/modules/system/FoxFire_Renders/WorldRenderView.h"

static constexpr float moveSpeed = 50.0f;

void Application::loadScene(const GameInstance& instance) {
    if (!bSceneLoaded) {
        Logger::logDebug("Loading models");
        bSceneLoaded = true;

        ApplicationState& state = *reinterpret_cast<ApplicationState *>(instance.state);

        state.worldEntities[3] = EntityComponentSystem::createEntity("Basic_Entity");
        Mesh& maxwellMesh = *EntityComponentSystem::getComponent<Mesh>(state.worldEntities[3]);

        MeshConfig maxwellConfig{};
        maxwellConfig.resource = "Maxwell";
        auto& maxwellTransform = *EntityComponentSystem::getComponent<Transform>(state.worldEntities[3]);
        maxwellTransform.position = Vector3f{15, 0, 1};
        maxwellTransform.scale = Vector3f{10, 10, 10};
        maxwellTransform.bIsDirty = true;
        if (!MeshUtils::createMesh(maxwellConfig, maxwellMesh)) {
            Logger::logError("Failed to create maxwell mesh");
            return;
        }
        if (!state.mainScene.addEntity(state.worldEntities[3])) {
            Logger::logError("Failed to add maxwell entity to scene.");
        }
    }
}

void Application::unloadScene(const GameInstance& instance) {
    if (bSceneLoaded) {
        Logger::logDebug("Unloading models");

        ApplicationState& state = *reinterpret_cast<ApplicationState *>(instance.state);

        state.mainScene.removeEntity(state.worldEntities[3]);
        state.worldEntities[3] = INVALID_ID_U32;
        bSceneLoaded = false;
    }
}

bool Application::configureRenderViews(GameInstance& instance) {
    instance.config.renderViews.initialize(4);

    //Load render views
    RenderViewConfig& worldConfig = *instance.config.renderViews.emplace();
    worldConfig.type = RENDER_VIEW_WORLD;
    worldConfig.width = 0;
    worldConfig.height = 0;
    worldConfig.name = "Fox_Fire_World_View";
    worldConfig.viewSource = RENDER_VIEW_MATRIX_SOURCE_SCENE;
    worldConfig.renderpasses.initialize(1);
    RenderpassConfig& worldPassConfig = *worldConfig.renderpasses.emplace();
    worldPassConfig.name = "Fox_Fire_World_Renderpass";
    worldPassConfig.renderArea = {0, 0, 1280, 720};
    worldPassConfig.clearColor = {0, 0, 0.2f, 1};
    worldPassConfig.clearFlags = RENDERPASS_CLEAR_DEPTH | RENDERPASS_CLEAR_STENCIL;
    worldPassConfig.depth = 1;
    worldPassConfig.stencil = 0;
    worldPassConfig.targetConfig.attachments.initialize(2);
    RenderTargetAttachmentConfig& worldAttachment1 = *worldPassConfig.targetConfig.attachments.emplace();
    worldAttachment1.type = RENDER_TARGET_ATTACHMENT_TYPE_COLOR;
    worldAttachment1.source = RENDER_TARGET_ATTACHMENT_SOURCE_DEFAULT;
    worldAttachment1.loadOperation = RENDER_TARGET_ATTACHMENT_LOAD_OP_LOAD;
    worldAttachment1.storeOperation = RENDER_TARGET_ATTACHMENT_STORE_OP_STORE;
    worldAttachment1.bPresentAfter = false;
    RenderTargetAttachmentConfig& worldAttachment2 = *worldPassConfig.targetConfig.attachments.emplace();
    worldAttachment2.type = RENDER_TARGET_ATTACHMENT_TYPE_DEPTH;
    worldAttachment2.source = RENDER_TARGET_ATTACHMENT_SOURCE_DEFAULT;
    worldAttachment2.loadOperation = RENDER_TARGET_ATTACHMENT_LOAD_OP_DONT_CARE;
    worldAttachment2.storeOperation = RENDER_TARGET_ATTACHMENT_STORE_OP_STORE;
    worldAttachment2.bPresentAfter = false;
    worldPassConfig.renderTargetCount = SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->getWindowAttachmentCount();

    RenderViewConfig& uiConfig = *instance.config.renderViews.emplace();
    uiConfig.type = RENDER_VIEW_UI;
    uiConfig.width = 0;
    uiConfig.height = 0;
    uiConfig.name = "Fox_Fire_UI_View";
    uiConfig.viewSource = RENDER_VIEW_MATRIX_SOURCE_SCENE;
    uiConfig.renderpasses.initialize(1);
    RenderpassConfig& uiPassConfig = *uiConfig.renderpasses.emplace();
    uiPassConfig.name = "Fox_Fire_UI_Renderpass";
    uiPassConfig.renderArea = {0, 0, 1280, 720};
    uiPassConfig.clearColor = {0, 0, 0.2f, 1};
    uiPassConfig.clearFlags = RENDERPASS_CLEAR_NONE;
    uiPassConfig.depth = 1;
    uiPassConfig.stencil = 0;
    uiPassConfig.targetConfig.attachments.initialize(1);
    RenderTargetAttachmentConfig& uiAttachment = *uiPassConfig.targetConfig.attachments.emplace();
    uiAttachment.type = RENDER_TARGET_ATTACHMENT_TYPE_COLOR;
    uiAttachment.source = RENDER_TARGET_ATTACHMENT_SOURCE_DEFAULT;
    uiAttachment.loadOperation = RENDER_TARGET_ATTACHMENT_LOAD_OP_LOAD;
    uiAttachment.storeOperation = RENDER_TARGET_ATTACHMENT_STORE_OP_STORE;
    uiAttachment.bPresentAfter = true;
    uiPassConfig.renderTargetCount = SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->getWindowAttachmentCount();

    RenderViewConfig& skyboxConfig = *instance.config.renderViews.emplace();
    skyboxConfig.type = RENDER_VIEW_SKYBOX;
    skyboxConfig.width = 0;
    skyboxConfig.height = 0;
    skyboxConfig.name = "Fox_Fire_Skybox_View";
    skyboxConfig.viewSource = RENDER_VIEW_MATRIX_SOURCE_SCENE;
    skyboxConfig.renderpasses.initialize(1);
    RenderpassConfig& skyboxPassConfig = *skyboxConfig.renderpasses.emplace();
    skyboxPassConfig.name = "Fox_Fire_Skybox_Renderpass";
    skyboxPassConfig.renderArea = {0, 0, 1280, 720};
    skyboxPassConfig.clearColor = {0, 0, 0.2f, 1};
    skyboxPassConfig.clearFlags = RENDERPASS_CLEAR_COLOR;
    skyboxPassConfig.depth = 1;
    skyboxPassConfig.stencil = 0;
    skyboxPassConfig.targetConfig.attachments.initialize(1);
    RenderTargetAttachmentConfig& skyboxAttachment = *skyboxPassConfig.targetConfig.attachments.emplace();
    skyboxAttachment.type = RENDER_TARGET_ATTACHMENT_TYPE_COLOR;
    skyboxAttachment.source = RENDER_TARGET_ATTACHMENT_SOURCE_DEFAULT;
    skyboxAttachment.loadOperation = RENDER_TARGET_ATTACHMENT_LOAD_OP_DONT_CARE;
    skyboxAttachment.storeOperation = RENDER_TARGET_ATTACHMENT_STORE_OP_STORE;
    skyboxAttachment.bPresentAfter = false;
    skyboxPassConfig.renderTargetCount = SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->getWindowAttachmentCount();

    RenderViewConfig& pickConfig = *instance.config.renderViews.emplace();
    pickConfig.type = RENDER_VIEW_PICK;
    pickConfig.width = 0;
    pickConfig.height = 0;
    pickConfig.name = "Fox_Fire_Pick_View";
    pickConfig.viewSource = RENDER_VIEW_MATRIX_SOURCE_SCENE;
    pickConfig.renderpasses.initialize(2);
    RenderpassConfig& pickPassConfig1 = *pickConfig.renderpasses.emplace();
    pickPassConfig1.name = "Fox_Fire_World_Pick_Renderpass";
    pickPassConfig1.renderArea = {0, 0, 1280, 720};
    pickPassConfig1.clearColor = {1, 1, 1, 1};
    pickPassConfig1.clearFlags = RENDERPASS_CLEAR_COLOR | RENDERPASS_CLEAR_DEPTH;
    pickPassConfig1.depth = 1;
    pickPassConfig1.stencil = 0;
    pickPassConfig1.targetConfig.attachments.initialize(1);
    RenderTargetAttachmentConfig& pickAttachment1 = *pickPassConfig1.targetConfig.attachments.emplace();
    pickAttachment1.type = RENDER_TARGET_ATTACHMENT_TYPE_COLOR;
    pickAttachment1.source = RENDER_TARGET_ATTACHMENT_SOURCE_VIEW;
    pickAttachment1.loadOperation = RENDER_TARGET_ATTACHMENT_LOAD_OP_DONT_CARE;
    pickAttachment1.storeOperation = RENDER_TARGET_ATTACHMENT_STORE_OP_STORE;
    pickAttachment1.bPresentAfter = false;
    RenderTargetAttachmentConfig& pickAttachment2 = *pickPassConfig1.targetConfig.attachments.emplace();
    pickAttachment2.type = RENDER_TARGET_ATTACHMENT_TYPE_DEPTH;
    pickAttachment2.source = RENDER_TARGET_ATTACHMENT_SOURCE_VIEW;
    pickAttachment2.loadOperation = RENDER_TARGET_ATTACHMENT_LOAD_OP_DONT_CARE;
    pickAttachment2.storeOperation = RENDER_TARGET_ATTACHMENT_STORE_OP_STORE;
    pickAttachment2.bPresentAfter = false;
    pickPassConfig1.renderTargetCount = 1;
    RenderpassConfig& pickPassConfig2 = *pickConfig.renderpasses.emplace();
    pickPassConfig2.name = "Fox_Fire_UI_Pick_Renderpass";
    pickPassConfig2.renderArea = {0, 0, 1280, 720};
    pickPassConfig2.clearColor = {1, 1, 1, 1};
    pickPassConfig2.clearFlags = RENDERPASS_CLEAR_NONE;
    pickPassConfig2.depth = 1;
    pickPassConfig2.stencil = 0;
    pickPassConfig2.targetConfig.attachments.initialize(1);
    RenderTargetAttachmentConfig& pick2Attachment1 = *pickPassConfig2.targetConfig.attachments.emplace();
    pick2Attachment1.type = RENDER_TARGET_ATTACHMENT_TYPE_COLOR;
    pick2Attachment1.source = RENDER_TARGET_ATTACHMENT_SOURCE_VIEW;
    pick2Attachment1.loadOperation = RENDER_TARGET_ATTACHMENT_LOAD_OP_LOAD;
    pick2Attachment1.storeOperation = RENDER_TARGET_ATTACHMENT_STORE_OP_STORE;
    pick2Attachment1.bPresentAfter = false;
    pickPassConfig2.renderTargetCount = 1;

    return true;
}

void Application::toggleVsync() const {
    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->setFlag(RENDERER_CONFIG_FLAG_VSYNC, !SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->rendererHasFlag(RENDERER_CONFIG_FLAG_VSYNC));
}

void Application::onVsyncChanged(const String &name) const {
    if (name == "vsync") {
        toggleVsync();
    }
}

void Application::vsyncCommand() const {
    const int value = !SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->rendererHasFlag(RENDERER_CONFIG_FLAG_VSYNC);
    SystemManager::getSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE)->executeCommand("set_int vsync " + toString(value));
}

void Application::createBasicKeymap(Engine& engine) {
    auto basicKeymap = FF_Memory::ff_allocate<Keymap>(KEYMAP);

    KeymapCallback mCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Logger::logDebug(FF_Memory::getMemoryUsage());
        Logger::logDebug("Allocations: " + toString(state.allocationCount) + ". " + toString(static_cast<long>(state.allocationCount) - static_cast<long>(state.previousAllocationCount)) + " this frame.");
    };
    KeymapCallback leftCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::adjustYaw(camera, 1.0f * frameData.deltaTime);
    };
    KeymapCallback rightCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::adjustYaw(camera, -1.0f * frameData.deltaTime);
    };
    KeymapCallback upCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::adjustPitch(camera, 1.0f * frameData.deltaTime);
    };
    KeymapCallback downCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::adjustPitch(camera, -1.0f * frameData.deltaTime);
    };
    KeymapCallback wCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveForward(camera, moveSpeed * frameData.deltaTime);
    };
    KeymapCallback aCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveLeft(camera, moveSpeed * frameData.deltaTime);
    };
    KeymapCallback dCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveRight(camera, moveSpeed * frameData.deltaTime);
    };
    KeymapCallback sCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveBackward(camera, moveSpeed * frameData.deltaTime);
    };
    KeymapCallback spaceCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveUp(camera, moveSpeed * frameData.deltaTime);
    };
    KeymapCallback shiftCallback = []KeymapLambda{
        Engine& e = *static_cast<Engine*>(data);
        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(e.getGameInstance().state);
        const FrameData& frameData = e.getFrameData();
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveDown(camera, moveSpeed * frameData.deltaTime);
    };
    KeymapCallback consoleCallback = []KeymapLambda{
        ApplicationState& state = *static_cast<ApplicationState *>(data);
        state.debugConsole.setVisibility(!state.debugConsole.isVisible());
    };
    KeymapCallback swapTextureCallback = []KeymapLambda{
        Application& app = *static_cast<Application *>(data);
        app.swapTextureEvent.call();
    };
    KeymapCallback loadSceneCallback = []KeymapLambda{
        Application& app = *static_cast<Application *>(data);
        app.loadSceneEvent.call();
    };
    KeymapCallback unloadSceneCallback = []KeymapLambda{
        Application& app = *static_cast<Application *>(data);
        app.unloadSceneEvent.call();
    };

    auto state = reinterpret_cast<ApplicationState *>(engine.getGameInstance().state);

    basicKeymap->addBinding(KEY_M, KEYMAP_BIND_PRESS, 0, state, mCallback, "Game.LogAllocations");
    basicKeymap->addBinding(KEY_LEFT, KEYMAP_BIND_HOLD, 0, &engine, leftCallback, "Game.TurnLeft");
    basicKeymap->addBinding(KEY_RIGHT, KEYMAP_BIND_HOLD, 0, &engine, rightCallback, "Game.TurnRight");
    basicKeymap->addBinding(KEY_UP, KEYMAP_BIND_HOLD, 0, &engine, upCallback, "Game.TurnUp");
    basicKeymap->addBinding(KEY_DOWN, KEYMAP_BIND_HOLD, 0, &engine, downCallback, "Game.TurnDown");
    basicKeymap->addBinding(KEY_W, KEYMAP_BIND_HOLD, 0, &engine, wCallback, "Game.MoveForward");
    basicKeymap->addBinding(KEY_A, KEYMAP_BIND_HOLD, 0, &engine, aCallback, "Game.MoveLeft");
    basicKeymap->addBinding(KEY_S, KEYMAP_BIND_HOLD, 0, &engine, sCallback, "Game.MoveBackward");
    basicKeymap->addBinding(KEY_D, KEYMAP_BIND_HOLD, 0, &engine, dCallback, "Game.MoveRight");
    basicKeymap->addBinding(KEY_SPACE, KEYMAP_BIND_HOLD, 0, &engine, spaceCallback, "Game.MoveUp");
    basicKeymap->addBinding(KEY_LSHIFT, KEYMAP_BIND_HOLD, KEYMAP_MODIFIER_SHIFT, &engine, shiftCallback, "Game.MoveDown");
    basicKeymap->addBinding(KEY_ESCAPE, KEYMAP_BIND_PRESS, 0, nullptr, []KeymapLambda{SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->callEvent(QUIT);}, "Game.Quit");
    basicKeymap->addBinding(KEY_1, KEYMAP_BIND_PRESS, 0, this, swapTextureCallback, "Game.SwapTextures");
    basicKeymap->addBinding(KEY_2, KEYMAP_BIND_PRESS, 0, this, loadSceneCallback, "Game.LoadScene");
    basicKeymap->addBinding(KEY_3, KEYMAP_BIND_PRESS, 0, this, unloadSceneCallback, "Game.UnloadScene");
    basicKeymap->addBinding(KEY_4, KEYMAP_BIND_PRESS, 0, state, consoleCallback, "Game.DebugVisibility");

    SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT)->pushKeymap(basicKeymap);
}

void Application::reloadStart() {
    Engine& engine = Engine::getEngine();
    const FrameData& frameData = engine.getFrameData();

    std::destroy_at(static_cast<ApplicationFrameData *>(frameData.applicationFrameData));

    loadSceneEvent.destroyEvent();
    unloadSceneEvent.destroyEvent();
    swapTextureEvent.destroyEvent();

    SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT)->pullKeymap();

    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->unsubscribe(FF_VAR_CHANGED, "Game.Vsync");
    SystemManager::getSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE)->removeCommand("vsync");
}

void Application::reloadFinish() {
    Engine& engine = Engine::getEngine();
    FrameData& frameData = engine.getFrameData();

    std::construct_at(static_cast<ApplicationFrameData *>(frameData.applicationFrameData));

    //Register events
    swapTextureEvent.registerEvent();
    loadSceneEvent.registerEvent();
    unloadSceneEvent.registerEvent();

    loadSceneEvent.subscribe([this](){loadScene(Engine::getEngine().getGameInstance());});
    unloadSceneEvent.subscribe([this](){unloadScene(Engine::getEngine().getGameInstance());});

    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->subscribe(FF_VAR_CHANGED, [this](const EngineEventContext& context){onVsyncChanged(context.stringData);}, "Game.Vsync");
    SystemManager::getSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE)->registerCommand("vsync", 0, [this](ConsoleCommandContext context){vsyncCommand();});

    WorldRenderView& worldRenderView = *reinterpret_cast<WorldRenderView *>(SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->getRenderView("Fox_Fire_World_View"));
    worldRenderView.subToEvent(swapTextureEvent);

    createBasicKeymap(engine);
}

void Application::shutdown(GameInstance& instance, FrameData& frameData) {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(instance.state);
    ApplicationFrameData& applicationFrameData = *static_cast<ApplicationFrameData *>(frameData.applicationFrameData);

    state.skybox.shutdown();
    state.bitmapText.destroy();
    state.systemText.destroy();
    state.mainScene.shutdown();

    swapTextureEvent.destroyEvent();

    std::destroy_at(&applicationFrameData);
}

bool Application::startup(GameInstance& instance) {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(instance.state);

    reloadFinish();

    state.debugConsole.load();

    //Assign the camera
    state.worldCamera = SystemManager::getSystem<CameraSystem>(SYSTEM_TYPE_CAMERA)->getDefaultCamera();
    CameraUtils::setPosition(*EntityComponentSystem::getComponent<Camera>(state.worldCamera), {10.5f, 5, 9.5f});

    //Create World Meshes
    for (unsigned int i = 0; i < 10; i++) {
        state.worldEntities[i] = INVALID_ID_U32;
        state.uiEntities[i] = INVALID_ID_U32;
    }

    //Create Scene
    if (!state.mainScene.create(nullptr)) {
        Logger::logFatal("Failed to create main scene");
        return false;
    }

    //Add objects to scene
    SkyboxConfig skyboxConfig{};
    skyboxConfig.name = "Maxwell_Skybox";
    if (!state.skybox.create(skyboxConfig)) {
        Logger::logError("Failed to create skybox.");
        return false;
    }
    if (!state.mainScene.addSkybox(&state.skybox)) {
        Logger::logFatal("Failed to add skybox to main scene.");
        return false;
    }

    //Cube 1
    state.worldEntities[0] = EntityComponentSystem::createEntity("Basic_Entity");
    Mesh& cube1Mesh = *EntityComponentSystem::getComponent<Mesh>(state.worldEntities[0]);
    MeshConfig cube1MeshConfig{};
    cube1MeshConfig.geometryCount = 1;
    cube1MeshConfig.geometryConfigs = FF_Memory::ff_allocate_recursive<GeometryConfig>(ARRAY, cube1MeshConfig.geometryCount);
    SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->generateCubeConfig(10, 10, 10, 1, 1, "Test_Cube_1", "MaterialTemplate", cube1MeshConfig.geometryConfigs[0]);
    if (!MeshUtils::createMesh(cube1MeshConfig, cube1Mesh)) {
        Logger::logFatal("Failed to create cube mesh 1.");
        return false;
    }
    if (!state.mainScene.addEntity(state.worldEntities[0])) {
        Logger::logFatal("Failed to add entity 0 to main scene.");
        return false;
    }
    //Cube 2
    state.worldEntities[1] = EntityComponentSystem::createEntity("Basic_Entity");
    Mesh& cube2Mesh = *EntityComponentSystem::getComponent<Mesh>(state.worldEntities[1]);
    MeshConfig cube2MeshConfig{};
    cube2MeshConfig.geometryCount = 1;
    cube2MeshConfig.geometryConfigs = FF_Memory::ff_allocate_recursive<GeometryConfig>(ARRAY, cube2MeshConfig.geometryCount);
    SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->generateCubeConfig(5, 5, 5, 1, 1, "Test_Cube_2", "MaterialTemplate", cube2MeshConfig.geometryConfigs[0]);
    if (!MeshUtils::createMesh(cube2MeshConfig, cube2Mesh)) {
        Logger::logFatal("Failed to create cube mesh 2.");
        return false;
    }
    if (!state.mainScene.addEntity(state.worldEntities[1])) {
        Logger::logFatal("Failed to add entity 1 to main scene.");
        return false;
    }
    Transform& world2Transform = *EntityComponentSystem::getComponent<Transform>(state.worldEntities[1]);
    world2Transform.parent = state.worldEntities[0];
    world2Transform.position = Vector3f{10, 0, 1};
    world2Transform.bIsDirty = true;
    //Cube 3
    state.worldEntities[2] = EntityComponentSystem::createEntity("Basic_Entity");
    Mesh& cube3Mesh = *EntityComponentSystem::getComponent<Mesh>(state.worldEntities[2]);
    MeshConfig cube3MeshConfig{};
    cube3MeshConfig.geometryCount = 1;
    cube3MeshConfig.geometryConfigs = FF_Memory::ff_allocate_recursive<GeometryConfig>(ARRAY, cube3MeshConfig.geometryCount);
    SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->generateCubeConfig(2, 2, 2, 1, 1, "Test_Cube_3", "MaterialTemplate", cube3MeshConfig.geometryConfigs[0]);
    if (!MeshUtils::createMesh(cube3MeshConfig, cube3Mesh)) {
        Logger::logFatal("Failed to create cube mesh 3.");
        return false;
    }
    if (!state.mainScene.addEntity(state.worldEntities[2])) {
        Logger::logFatal("Failed to add entity 3 to main scene.");
        return false;
    }
    Transform& world3Transform = *EntityComponentSystem::getComponent<Transform>(state.worldEntities[2]);
    world3Transform.position = Vector3f{5, 0, 1};
    world3Transform.parent = state.worldEntities[1];
    world3Transform.bIsDirty = true;

    //Create point light entities and directional light
    state.directionalLight = {
        {0.8f, 0.8f, 0.8f, 1.0f},
        {-0.57735f, -0.57735f, -0.57735f, 0.0f}
    };
    if (!state.mainScene.addDirectionalLight(&state.directionalLight)) {
        Logger::logError("Failed to add directional light to main scene.");
    }

    state.pointLightEntities[0] = EntityComponentSystem::createEntity("Basic_Entity");
    PointLightComponent& pointLightComponent = *EntityComponentSystem::addComponent<PointLightComponent>(state.pointLightEntities[0]);
    pointLightComponent.pointLight = {
        {1.0f, 0.0f, 0.0f, 1.0f},
        {-5.5f, 0.0f, -5.5f, 0.0f},
        1.0f,
        0.35f,
        0.44f
    };
    state.mainScene.addEntity(state.pointLightEntities[0]);

    state.pointLightEntities[1] = EntityComponentSystem::createEntity("Basic_Entity");
    PointLightComponent& pointLightComponent1 = *EntityComponentSystem::addComponent<PointLightComponent>(state.pointLightEntities[1]);
    pointLightComponent1.pointLight = {
        {0.0f, 1.0f, 0.0f, 1.0f},
        {5.5f, 0.0f, -5.5f, 0.0f},
        1.0f,
        0.35f,
        0.44f
    };
    state.mainScene.addEntity(state.pointLightEntities[1]);

    state.pointLightEntities[2] = EntityComponentSystem::createEntity("Basic_Entity");
    PointLightComponent& pointLightComponent2 = *EntityComponentSystem::addComponent<PointLightComponent>(state.pointLightEntities[2]);
    pointLightComponent2.pointLight = {
        {0.0f, 0.0f, 1.0f, 1.0f},
        {-5.5f, 0.0f, 5.5f, 0.0f},
        1.0f,
        0.35f,
        0.44f
    };
    state.mainScene.addEntity(state.pointLightEntities[2]);

    //Finish loading scene
    if (!state.mainScene.initialize()) {
        Logger::logFatal("Failed to initialize main scene.");
        return false;
    }
    if (!state.mainScene.load()) {
        Logger::logFatal("Failed to initialize main scene");
        return false;
    }

    //Create ui text objects
    if (!state.bitmapText.create(UI_TEXT_TYPE_BITMAP, "Ubuntu-px24", 48, "It says Gullible on the cieling.")) {
        Logger::logError("Failed to create bitmap UI text.");
        return false;
    }
    state.bitmapText.setPosition({20, static_cast<float>(instance.config.startingHeight - 200), 0});

    if (!state.systemText.create(UI_TEXT_TYPE_SYSTEM, "Ubuntu-Regular", 24, "BOTTOM TEXT.")) {
        Logger::logError("Failed to create system UI text.");
        return false;
    }
    state.systemText.setPosition({50, 250, 0});

    //Create UI Meshes
    state.uiEntities[0] = EntityComponentSystem::createEntity("Basic_UI");
    Mesh& ui1Mesh = *EntityComponentSystem::getComponent<Mesh>(state.uiEntities[0]);
    ui1Mesh.geometryCount = 1;
    ui1Mesh.geometries.initialize(ui1Mesh.geometryCount);

    GeometryConfig configUI{};
    configUI.vertices.initialize<Vertex2d>(4);
    configUI.indices.initialize<unsigned int>(6);
    configUI.materialName = "GenericUI";
    configUI.name = "test ui geometry";

    constexpr float w = 512;
    constexpr float h = 256;
    auto array = reinterpret_cast<Vertex2d *>(configUI.vertices.getVertex(0));
    array[0].position.x = 0;
    array[0].position.y = 0;
    array[0].textureCoordinate.x = 0;
    array[0].textureCoordinate.y = 0;
    array[1].position.x = w;
    array[1].position.y = h;
    array[1].textureCoordinate.x = 1;
    array[1].textureCoordinate.y = 1;
    array[2].position.x = 0;
    array[2].position.y = h;
    array[2].textureCoordinate.x = 0;
    array[2].textureCoordinate.y = 1;
    array[3].position.x = w;
    array[3].position.y = 0;
    array[3].textureCoordinate.x = 1;
    array[3].textureCoordinate.y = 0;

    const unsigned int uiIndices[6] = {2, 1, 0, 3, 0, 1};
    for (unsigned int i = 0; i < 6; i++) {
        configUI.indices.setIndex(uiIndices[i], i);
    }

    ui1Mesh.geometries[0] = &SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->acquireGeometry(configUI, true);
    ui1Mesh.generation = 0;

    SystemManager::getSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE)->registerCommand("exit", 0, [](ConsoleCommandContext context){SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->callEvent(QUIT);});

    return true;
}

bool Application::update(GameInstance& instance, FrameData& frameData) {
    InputSystem& inputSystem = *SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT);
    auto& applicationFrameData = *static_cast<ApplicationFrameData *>(frameData.applicationFrameData);

    auto& state = *reinterpret_cast<ApplicationState*>(instance.state);

    state.updateClock.start();

    //This is VERY inconsistent do to frame timing inconsistency. This should probably be changed.
    state.previousAllocationCount = state.allocationCount;
    state.allocationCount = FF_Memory::getAllocationCount();

    Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);

    //Rotate the cubes
    const Quat rotation = QuatUtils::getQuatFromAxisAngle({0, 1, 0}, 0.5f * frameData.deltaTime, false);
    TransformUtils::addRotation(*EntityComponentSystem::getComponent<Transform>(state.worldEntities[0]), rotation);
    TransformUtils::addRotation(*EntityComponentSystem::getComponent<Transform>(state.worldEntities[1]), rotation);
    TransformUtils::addRotation(*EntityComponentSystem::getComponent<Transform>(state.worldEntities[2]), rotation);

    //Update ui text
    const Vector3f position = CameraUtils::getPosition(camera);
    const Vector3f uiRotation = CameraUtils::getRotation(camera);

    //Get Mouse State
    const bool leftDown = inputSystem.isButtonDown(BUTTON_LEFT);
    const bool rightDown = inputSystem.isButtonDown(BUTTON_RIGHT);
    int mouseX = 0;
    int mouseY = 0;
    inputSystem.getMousePosition(mouseX, mouseY);

    //Convert to NDC
    const float ndcMouseX = FF_Math::convertFloatRange(static_cast<float>(mouseX), 0, state.width, -1, 1);
    const float ndcMouseY = FF_Math::convertFloatRange(static_cast<float>(mouseY), 0, state.height, -1, 1);

    //Calculate frame average
    double fps = 0;
    double frameTime = 0;
    metrics->getFrameMetrics(fps, frameTime);

    // //Update Frustum
    // Vector3f forward = CameraUtils::getForward(camera);
    // Vector3f right = CameraUtils::getRight(camera);
    // Vector3f up = CameraUtils::getUp(camera);
    // state.cameraFrustum = Frustum{CameraUtils::getPosition(camera), forward, right, up, static_cast<float>(state.width) / static_cast<float>(state.height), FF_Math::degreesToRadians(45.0f), 0.1f, 1000.0f};
    //
    // //Start world geometries
    // unsigned int drawCount = 0;
    // for (unsigned int worldEntity : state.worldEntities) {
    //     if (worldEntity == INVALID_ID_U32) continue;
    //
    //     Mesh &mesh = *EntityComponentSystem::getComponent<Mesh>(worldEntity);
    //
    //     if (mesh.generation == INVALID_ID_U8) continue;
    //
    //     Transform &transform = *EntityComponentSystem::getComponent<Transform>(worldEntity);
    //     Mat4 model = TransformUtils::getWorldPos(transform);
    //
    //      for (unsigned int j = 0; j < mesh.geometryCount; j++) {
    //          Geometry &geometry = *mesh.geometries[j];
    //
    //          //Sphere Detection
    //          //     Vector3f minExtents = geometry.extent.min * model;
    //          //     Vector3f maxExtents = geometry.extent.max * model;
    //          //     float min = FF_Math::min(FF_Math::min(minExtents.x, minExtents.y), minExtents.z);
    //          //     float max = FF_Math::max(FF_Math::max(maxExtents.x, maxExtents.y), maxExtents.z);
    //          //     float dif = FF_Math::abs(max - min);
    //          //     float radius = dif * 0.5f;
    //          //
    //          //     Vector3f center = geometry.center * model;
    //          //
    //          //     if (FF_Math::frustumIntersectsSphere(state.cameraFrustum, center, radius)) {
    //          //         GeometryRenderData data{};
    //          //         data.model = model;
    //          //         data.geometry = &geometry;
    //          //         data.id = mesh.id;
    //          //         frameData.worldGeometries->push(data);
    //          //         drawCount++;
    //          //     }
    //          //
    //
    //          //Cube Detection
    //          Vector3f maxExtents = geometry.extent.max * model;
    //          Vector3f center = geometry.center * model;
    //          Vector3f halfExtents = {
    //              FF_Math::abs(maxExtents.x - center.x),
    //              FF_Math::abs(maxExtents.y - center.y),
    //              FF_Math::abs(maxExtents.z - center.z)
    //          };
    //
    //          if (FF_Math::frustumIntersectsSquare(state.cameraFrustum, center, halfExtents)) {
    //              GeometryRenderData data{};
    //              data.model = model;
    //              data.geometry = &geometry;
    //              data.id = mesh.id;
    //              applicationFrameData.worldGeometries.push(data);
    //              drawCount++;
    //          }
    //      }
    //
    // }

    //Display frame data on UI Text.
    String display = "-----Debug Data-----\nFPS: " + toString(fps, 1) + "(" + toString(frameTime, 1) + "ms)\n" +
                     "POS: [" + vector3fToString(position, 3) + "]\n" +
                     "ROT: [" + vector3fToString(uiRotation, 3) + "]\n" +
                     "Mouse: X=" + toString(mouseX, 0) + " Y=" + toString(mouseY, 0) + " L=" + toString(leftDown) +
                     " R=" + toString(rightDown) + "\n" +
                     "NDC: X=" + toString(ndcMouseX, 6) + " Y=" + toString(ndcMouseY, 6) + "\n" +
                     "Hovered: ";
    display += state.hoveredId == INVALID_ID_U32 ? "None" : toString(state.hoveredId);
    display += " Drawn Geometries: " + toString(frameData.drawCount) + "\n";
    display += "V-SYNC: ";
    display += SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->rendererHasFlag(RENDERER_CONFIG_FLAG_VSYNC) ? "ON" : "OFF";
    display += "\nUpdate Time: " + toString(state.lastUpdateTime * 1000000, 3) + "us Render Time: " + toString(state.renderClock.getElapsedTime() * 1000000, 3) + "us";

    state.bitmapText.setText(display);

    state.debugConsole.update();

    state.updateClock.update();
    state.lastUpdateTime = state.updateClock.getElapsedTime();

    return true;
}

bool Application::initialize(DynamicArray<PluginLibrary> &plugins, GameInstance *instance, Metrics *newMetrics) {
    metrics = newMetrics;

    std::construct_at(reinterpret_cast<ApplicationState *>(instance->state));

    //Create plugins
    //Load plugins (DOES NOT WORK ON LINUX!)
    PluginLibrary& library = *plugins.emplace();
    if (!SystemManager::getSystem<Platform>(SYSTEM_TYPE_PLATFORM)->loadLibrary("Vulkan_Renderer", library)) {
        Logger::logFatal("Failed to load library.");
        return false;
    }

    return true;
}

bool Application::boot(GameInstance& instance) {
    ApplicationState& state = *(reinterpret_cast<ApplicationState *>(instance.state));

    instance.config.frameAllocatorSize = MEBIBYTES(64);
    instance.config.applicationFrameDataSize = sizeof(ApplicationFrameData);

    state.debugConsole.initialize();

    //Setup font config
    instance.config.fontConfig.bAutoRelease = false;
    instance.config.fontConfig.defaultBitmapFontCount = 1;
    instance.config.fontConfig.defaultSystemFontCount = 1;
    instance.config.fontConfig.maxBitmapFonts = 101;
    instance.config.fontConfig.maxSystemFonts = 101;

    BitmapFontConfig bitmapFontConfig{};
    bitmapFontConfig.name = "Ubuntu-px24";
    bitmapFontConfig.resourceName = "Ubuntu-px24";
    bitmapFontConfig.size = 24;
    instance.config.fontConfig.bitmapFontConfigs = FF_Memory::ff_allocate_recursive<BitmapFontConfig>(ARRAY, 1);
    instance.config.fontConfig.bitmapFontConfigs[0] = bitmapFontConfig;

    SystemFontConfig systemFontConfig{};
    systemFontConfig.defaultSize = 24;
    systemFontConfig.name = "Ubuntu";
    systemFontConfig.resourceName = "Ubuntu";
    instance.config.fontConfig.systemFontConfigs = FF_Memory::ff_allocate_recursive<SystemFontConfig>(ARRAY, 1);
    instance.config.fontConfig.systemFontConfigs[0] = systemFontConfig;

    if (!configureRenderViews(instance)) {
        Logger::logError("Failed to create render views during boot.");
        return false;
    }

    return true;
}

bool Application::render(GameInstance &instance, FrameData& frameData, RenderPacket &packet) {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(instance.state);
    ApplicationFrameData& applicationFrameData = *static_cast<ApplicationFrameData *>(frameData.applicationFrameData);

    RenderViewSystem& renderViewSystem = *SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW);

    state.renderClock.start();

    packet.viewCount = 4;
    packet.views = static_cast<RenderViewPacket *>(frameData.frameAllocator->allocate(sizeof(RenderViewPacket) * packet.viewCount));
    for (unsigned int i = 0; i < packet.viewCount; i++) {
        std::construct_at(&packet.views[i]);
    }
    packet.views[0].renderView = renderViewSystem.getRenderView("Fox_Fire_Skybox_View");
    packet.views[1].renderView = renderViewSystem.getRenderView("Fox_Fire_World_View");
    packet.views[2].renderView = renderViewSystem.getRenderView("Fox_Fire_UI_View");
    packet.views[3].renderView = renderViewSystem.getRenderView("Fox_Fire_Pick_View");

    if (!state.mainScene.setupRenderPacket(frameData, packet, state.worldCamera, static_cast<float>(state.width) / static_cast<float>(state.height))) {
        Logger::logError("Main scene failed to setup render packet.");
        return false;
    }

    UIPacketData uiPacketData{};
    unsigned int uiMeshCount = 0;
    constexpr unsigned int maxUIMeshes = 10;
    const auto uiMeshes = static_cast<unsigned int *>(frameData.frameAllocator->allocate(sizeof(unsigned int) * maxUIMeshes));
    for (const unsigned int uiEntity : state.uiEntities) {
        if (uiEntity != INVALID_ID_U32) {
            uiMeshes[uiMeshCount] = uiEntity;
            uiMeshCount++;
        }
    }
    uiPacketData.meshData.meshCount = uiMeshCount;
    uiPacketData.meshData.meshes = uiMeshes;
    uiPacketData.textCount = 2;
    const bool renderConsole = state.debugConsole.isVisible();
    if (renderConsole) uiPacketData.textCount += 2;
    const auto texts = static_cast<UIText **>(frameData.frameAllocator->allocate(sizeof(UIText*) * uiPacketData.textCount));
    texts[0] = &state.bitmapText;
    texts[1] = &state.systemText;
    if (renderConsole) {
        texts[2] = &state.debugConsole.getText();
        texts[3] = &state.debugConsole.getEntry();
    }
    uiPacketData.texts = texts;
    if (!renderViewSystem.buildPacket(renderViewSystem.getRenderView("Fox_Fire_UI_View"), &uiPacketData, packet.views[2], *frameData.frameAllocator)) {
        Logger::logError("Failed to build ui packet.");
        return false;
    }

    PickPacketData pickPacketData{};
    pickPacketData.uiMeshData = uiPacketData.meshData;
    pickPacketData.worldMeshData = &packet.views[1].geometries;
    pickPacketData.texts = uiPacketData.texts;
    pickPacketData.textCount = uiPacketData.textCount;

    if (!renderViewSystem.buildPacket(renderViewSystem.getRenderView("Fox_Fire_Pick_View"), &pickPacketData, packet.views[3], *frameData.frameAllocator)) {
        Logger::logError("Failed to build pick packet.");
        return false;
    }

    state.renderClock.update();

    return true;
}

bool Application::resize(GameInstance& instance, const unsigned short newWidth, const unsigned short newHeight) {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(instance.state);

    state.width = newWidth;
    state.height = newHeight;

    state.bitmapText.setPosition({20, static_cast<float>(state.height - 200), 0});

    return true;
}
