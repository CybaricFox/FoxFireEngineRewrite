//
// Created by cmorg on 7/1/2026.
//

#include "Application.h"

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

void Application::loadScene() {
    if (!bSceneLoaded) {
        Logger::logDebug("Loading models");
        bSceneLoaded = true;

        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(gameInstance->state);

        if (!MeshUtils::loadMeshFromResource("Maxwell", state.maxwell)) {
            Logger::logError("Failed to load Maxwell.");
        }
    }
}

void Application::unloadScene() {
    if (bSceneLoaded) {
        Logger::logDebug("Unloading models");

        const ApplicationState& state = *reinterpret_cast<ApplicationState *>(gameInstance->state);

        MeshUtils::unloadMesh(state.maxwell);
        bSceneLoaded = false;
    }
}

bool Application::configureRenderViews() {
    gameInstance->config.renderViews.initialize(4);

    //Load render views
    RenderViewConfig& worldConfig = *gameInstance->config.renderViews.emplace();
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

    RenderViewConfig& uiConfig = *gameInstance->config.renderViews.emplace();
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

    RenderViewConfig& skyboxConfig = *gameInstance->config.renderViews.emplace();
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

    RenderViewConfig& pickConfig = *gameInstance->config.renderViews.emplace();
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

void Application::createBasicKeymap() {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(gameInstance->state);

    auto basicKeymap = FF_Memory::ff_allocate<Keymap>(KEYMAP);

    KeymapCallback mCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Logger::logDebug(FF_Memory::getMemoryUsage());
        Logger::logDebug("Allocations: " + toString(state.allocationCount) + ". " + toString(static_cast<long>(state.allocationCount) - static_cast<long>(state.previousAllocationCount)) + " this frame.");
    };
    KeymapCallback leftCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::adjustYaw(camera, 1.0f * state.deltaTime);
    };
    KeymapCallback rightCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::adjustYaw(camera, -1.0f * state.deltaTime);
    };
    KeymapCallback upCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::adjustPitch(camera, 1.0f * state.deltaTime);
    };
    KeymapCallback downCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::adjustPitch(camera, -1.0f * state.deltaTime);
    };
    KeymapCallback wCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveForward(camera, moveSpeed * state.deltaTime);
    };
    KeymapCallback aCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveLeft(camera, moveSpeed * state.deltaTime);
    };
    KeymapCallback dCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveRight(camera, moveSpeed * state.deltaTime);
    };
    KeymapCallback sCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveBackward(camera, moveSpeed * state.deltaTime);
    };
    KeymapCallback spaceCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveUp(camera, moveSpeed * state.deltaTime);
    };
    KeymapCallback shiftCallback = []KeymapLambda{
        const ApplicationState& state = *static_cast<ApplicationState *>(data);
        Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);
        CameraUtils::moveDown(camera, moveSpeed * state.deltaTime);
    };

    basicKeymap->addBinding(KEY_M, KEYMAP_BIND_PRESS, 0, gameInstance->state, mCallback, "Game.LogAllocations");
    basicKeymap->addBinding(KEY_LEFT, KEYMAP_BIND_HOLD, 0, gameInstance->state, leftCallback, "Game.TurnLeft");
    basicKeymap->addBinding(KEY_RIGHT, KEYMAP_BIND_HOLD, 0, gameInstance->state, rightCallback, "Game.TurnRight");
    basicKeymap->addBinding(KEY_UP, KEYMAP_BIND_HOLD, 0, gameInstance->state, upCallback, "Game.TurnUp");
    basicKeymap->addBinding(KEY_DOWN, KEYMAP_BIND_HOLD, 0, gameInstance->state, downCallback, "Game.TurnDown");
    basicKeymap->addBinding(KEY_W, KEYMAP_BIND_HOLD, 0, gameInstance->state, wCallback, "Game.MoveForward");
    basicKeymap->addBinding(KEY_A, KEYMAP_BIND_HOLD, 0, gameInstance->state, aCallback, "Game.MoveLeft");
    basicKeymap->addBinding(KEY_S, KEYMAP_BIND_HOLD, 0, gameInstance->state, sCallback, "Game.MoveBackward");
    basicKeymap->addBinding(KEY_D, KEYMAP_BIND_HOLD, 0, gameInstance->state, dCallback, "Game.MoveRight");
    basicKeymap->addBinding(KEY_SPACE, KEYMAP_BIND_HOLD, 0, gameInstance->state, spaceCallback, "Game.MoveUp");
    basicKeymap->addBinding(KEY_LSHIFT, KEYMAP_BIND_HOLD, KEYMAP_MODIFIER_SHIFT, gameInstance->state, shiftCallback, "Game.MoveDown");
    basicKeymap->addBinding(KEY_ESCAPE, KEYMAP_BIND_PRESS, 0, nullptr, []KeymapLambda{SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->callEvent(QUIT);}, "Game.Quit");
    basicKeymap->addBinding(KEY_1, KEYMAP_BIND_PRESS, 0, nullptr, [this]KeymapLambda{swapTextureEvent.call();}, "Game.SwapTextures");
    basicKeymap->addBinding(KEY_2, KEYMAP_BIND_PRESS, 0, nullptr, [this]KeymapLambda{loadSceneEvent.call();}, "Game.LoadScene");
    basicKeymap->addBinding(KEY_3, KEYMAP_BIND_PRESS, 0, nullptr, [this]KeymapLambda{unloadSceneEvent.call();}, "Game.UnloadScene");
    basicKeymap->addBinding(KEY_4, KEYMAP_BIND_PRESS, 0, nullptr, [&state]KeymapLambda{state.debugConsole.setVisibility(!state.debugConsole.isVisible());}, "Game.DebugVisibility");

    SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT)->pushKeymap(basicKeymap);
}

void Application::reloadStart() {
    frameData.worldGeometries->shutdown();
    FF_Memory::ff_free<DynamicArray<GeometryRenderData>>(frameData.worldGeometries, DYNAMIC_ARRAY);

    frameAllocator.shutdown();

    loadSceneEvent.destroyEvent();
    unloadSceneEvent.destroyEvent();
    swapTextureEvent.destroyEvent();

    SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT)->pullKeymap();

    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->unsubscribe(FF_VAR_CHANGED, "Game.Vsync");
    SystemManager::getSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE)->removeCommand("vsync");
}

void Application::reloadFinish() {
    frameData.worldGeometries = FF_Memory::ff_allocate<DynamicArray<GeometryRenderData>>(DYNAMIC_ARRAY);
    frameData.worldGeometries->initialize(512);

    frameAllocator.initialize(MEBIBYTES(64));

    //Register events
    swapTextureEvent.registerEvent();
    loadSceneEvent.registerEvent();
    unloadSceneEvent.registerEvent();

    loadSceneEvent.subscribe([this](){loadScene();});
    unloadSceneEvent.subscribe([this](){unloadScene();});

    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->subscribe(FF_VAR_CHANGED, [this](const EngineEventContext& context){onVsyncChanged(context.stringData);}, "Game.Vsync");
    SystemManager::getSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE)->registerCommand("vsync", 0, [this](ConsoleCommandContext context){vsyncCommand();});

    WorldRenderView& worldRenderView = *reinterpret_cast<WorldRenderView *>(SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->getRenderView("Fox_Fire_World_View"));
    worldRenderView.subToEvent(swapTextureEvent);

    createBasicKeymap();
}

void Application::shutdown() {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(gameInstance->state);

    state.skybox.shutdown();
    state.bitmapText.destroy();
    state.systemText.destroy();

    swapTextureEvent.destroyEvent();

    frameData.worldGeometries->shutdown();
    FF_Memory::ff_free<DynamicArray<GeometryRenderData>>(frameData.worldGeometries, DYNAMIC_ARRAY);
}

bool Application::startup() {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(gameInstance->state);

    reloadFinish();

    state.debugConsole.load();

    //Assign the camera
    state.worldCamera = SystemManager::getSystem<CameraSystem>(SYSTEM_TYPE_CAMERA)->getDefaultCamera();
    CameraUtils::setPosition(*EntityComponentSystem::getComponent<Camera>(state.worldCamera), {10.5f, 5, 9.5f});

    //Create ui text objects
    if (!state.bitmapText.create(UI_TEXT_TYPE_BITMAP, "Ubuntu-px24", 48, "It says Gullible on the cieling.")) {
        Logger::logError("Failed to create bitmap UI text.");
        return false;
    }
    state.bitmapText.setPosition({20, static_cast<float>(gameInstance->config.startingHeight - 200), 0});

    if (!state.systemText.create(UI_TEXT_TYPE_SYSTEM, "Ubuntu-Regular", 24, "BOTTOM TEXT.")) {
        Logger::logError("Failed to create system UI text.");
        return false;
    }
    state.systemText.setPosition({50, 250, 0});

    //Create Skybox
    if (!state.skybox.initialize("Maxwell_Skybox")) {
        Logger::logError("Failed to initialize skybox.");
        return false;
    }

    //Create World Meshes
    for (unsigned int i = 0; i < 10; i++) {
        state.worldEntities[i] = INVALID_ID_U32;
        state.uiEntities[i] = INVALID_ID_U32;
    }

    state.worldEntities[0] = EntityComponentSystem::createEntity("Basic_Entity");
    Mesh& world1 = *EntityComponentSystem::getComponent<Mesh>(state.worldEntities[0]);
    world1.geometryCount = 1;
    world1.geometries.initialize(world1.geometryCount);
    GeometryConfig geometryConfig = SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->generateCubeConfig(10, 10, 10, 1, 1, "Test_Cube_1", "MaterialTemplate");
    world1.geometries.push(&SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->acquireGeometry(geometryConfig, true));
    world1.generation = 0;
    GeometryUtils::destroyConfig(&geometryConfig);

    state.worldEntities[1] = EntityComponentSystem::createEntity("Basic_Entity");
    Mesh& world2 = *EntityComponentSystem::getComponent<Mesh>(state.worldEntities[1]);
    world2.geometryCount = 1;
    world2.geometries.initialize(world2.geometryCount);
    GeometryConfig geometryConfig2 = SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->generateCubeConfig(5, 5, 5, 1, 1, "Test_Cube_2", "MaterialTemplate");
    world2.geometries.push(&SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->acquireGeometry(geometryConfig2, true));
    Transform& world2Transform = *EntityComponentSystem::getComponent<Transform>(state.worldEntities[1]);
    world2Transform.parent = state.worldEntities[0];
    world2Transform.position = Vector3f{10, 0, 1};
    world2Transform.bIsDirty = true;
    world2.generation = 0;
    GeometryUtils::destroyConfig(&geometryConfig2);

    state.worldEntities[2] = EntityComponentSystem::createEntity("Basic_Entity");
    Mesh* world3 = EntityComponentSystem::getComponent<Mesh>(state.worldEntities[2]);
    world3->geometryCount = 1;
    world3->geometries.initialize(world3->geometryCount);
    GeometryConfig geometryConfig3 = SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->generateCubeConfig(2, 2, 2, 1, 1, "Test_Cube_3", "MaterialTemplate");
    world3->geometries.push(&SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->acquireGeometry(geometryConfig3, true));
    Transform& world3Transform = *EntityComponentSystem::getComponent<Transform>(state.worldEntities[2]);
    world3Transform.position = Vector3f{5, 0, 1};
    world3Transform.parent = state.worldEntities[1];
    world3Transform.bIsDirty = true;
    world3->generation = 0;
    GeometryUtils::destroyConfig(&geometryConfig3);

    state.worldEntities[3] = EntityComponentSystem::createEntity("Basic_Entity");
    state.maxwell = state.worldEntities[3];

    auto& maxwellTransform = *EntityComponentSystem::getComponent<Transform>(state.maxwell);
    maxwellTransform.position = Vector3f{15, 0, 1};
    maxwellTransform.scale = Vector3f{10, 10, 10};
    maxwellTransform.bIsDirty = true;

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

    //Create point light entities and directional light
    state.directionalLight = {
        {0.8f, 0.8f, 0.8f, 1.0f},
        {-0.57735f, -0.57735f, -0.57735f, 0.0f}
    };
    SystemManager::getSystem<LightSystem>(SYSTEM_TYPE_LIGHT)->addDirectionalLight(&state.directionalLight);

    state.pointLightEntities[0] = EntityComponentSystem::createEntity("Basic_Entity");
    PointLightComponent& pointLightComponent = *EntityComponentSystem::addComponent<PointLightComponent>(state.pointLightEntities[0]);
    pointLightComponent.pointLight = {
        {1.0f, 0.0f, 0.0f, 1.0f},
        {-5.5f, 0.0f, -5.5f, 0.0f},
        1.0f,
        0.35f,
        0.44f
    };
    state.pointLightEntities[1] = EntityComponentSystem::createEntity("Basic_Entity");
    PointLightComponent& pointLightComponent1 = *EntityComponentSystem::addComponent<PointLightComponent>(state.pointLightEntities[1]);
    pointLightComponent1.pointLight = {
        {0.0f, 1.0f, 0.0f, 1.0f},
        {5.5f, 0.0f, -5.5f, 0.0f},
        1.0f,
        0.35f,
        0.44f
    };
    state.pointLightEntities[2] = EntityComponentSystem::createEntity("Basic_Entity");
    PointLightComponent& pointLightComponent2 = *EntityComponentSystem::addComponent<PointLightComponent>(state.pointLightEntities[2]);
    pointLightComponent2.pointLight = {
        {0.0f, 0.0f, 1.0f, 1.0f},
        {-5.5f, 0.0f, 5.5f, 0.0f},
        1.0f,
        0.35f,
        0.44f
    };

    SystemManager::getSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE)->registerCommand("exit", 0, [](ConsoleCommandContext context){SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->callEvent(QUIT);});

    return true;
}

bool Application::update(const float deltaTime) {
    InputSystem& inputSystem = *SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT);

    if (!frameData.worldGeometries->isEmpty()) {
        frameData.worldGeometries->clear();
    }

    frameAllocator.freeAll();

    auto& state = *reinterpret_cast<ApplicationState*>(gameInstance->state);

    state.updateClock.start();
    state.deltaTime = deltaTime;

    //This is VERY inconsistent do to frame timing inconsistency. This should probably be changed.
    state.previousAllocationCount = state.allocationCount;
    state.allocationCount = FF_Memory::getAllocationCount();

    Camera& camera = *EntityComponentSystem::getComponent<Camera>(state.worldCamera);

    //Rotate the cubes
    const Quat rotation = QuatUtils::getQuatFromAxisAngle({0, 1, 0}, 0.5f * deltaTime, false);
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

    //Update Frustum
    Vector3f forward = CameraUtils::getForward(camera);
    Vector3f right = CameraUtils::getRight(camera);
    Vector3f up = CameraUtils::getUp(camera);
    state.cameraFrustum = Frustum{CameraUtils::getPosition(camera), forward, right, up, static_cast<float>(state.width) / static_cast<float>(state.height), FF_Math::degreesToRadians(45.0f), 0.1f, 1000.0f};

    //Start world geometries
    unsigned int drawCount = 0;
    for (unsigned int worldEntity : state.worldEntities) {
        if (worldEntity == INVALID_ID_U32) continue;

        Mesh &mesh = *EntityComponentSystem::getComponent<Mesh>(worldEntity);

        if (mesh.generation == INVALID_ID_U8) continue;

        Transform &transform = *EntityComponentSystem::getComponent<Transform>(worldEntity);
        Mat4 model = TransformUtils::getWorldPos(transform);

         for (unsigned int j = 0; j < mesh.geometryCount; j++) {
             Geometry &geometry = *mesh.geometries[j];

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

             if (FF_Math::frustumIntersectsSquare(state.cameraFrustum, center, halfExtents)) {
                 GeometryRenderData data{};
                 data.model = model;
                 data.geometry = &geometry;
                 data.id = mesh.id;
                 frameData.worldGeometries->push(data);
                 drawCount++;
             }
         }

    }

    //Display frame data on UI Text.
    String display = "-----Debug Data-----\nFPS: " + toString(fps, 1) + "(" + toString(frameTime, 1) + "ms)\n" +
                     "POS: [" + vector3fToString(position, 3) + "]\n" +
                     "ROT: [" + vector3fToString(uiRotation, 3) + "]\n" +
                     "Mouse: X=" + toString(mouseX, 0) + " Y=" + toString(mouseY, 0) + " L=" + toString(leftDown) +
                     " R=" + toString(rightDown) + "\n" +
                     "NDC: X=" + toString(ndcMouseX, 6) + " Y=" + toString(ndcMouseY, 6) + "\n" +
                     "Hovered: ";
    display += state.hoveredId == INVALID_ID_U32 ? "None" : toString(state.hoveredId);
    display += " Drawn Geometries: " + toString(drawCount) + "\n";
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
    gameInstance = instance;
    metrics = newMetrics;

    std::construct_at(reinterpret_cast<ApplicationState *>(gameInstance->state));

    //Create plugins
    //Load plugins (DOES NOT WORK ON LINUX!)
    PluginLibrary& library = *plugins.emplace();
    if (!SystemManager::getSystem<Platform>(SYSTEM_TYPE_PLATFORM)->loadLibrary("Vulkan_Renderer", library)) {
        Logger::logFatal("Failed to load library.");
        return false;
    }

    return true;
}

bool Application::boot() {
    ApplicationState& state = *(reinterpret_cast<ApplicationState *>(gameInstance->state));

    state.debugConsole.initialize();

    //Setup font config
    gameInstance->config.fontConfig.bAutoRelease = false;
    gameInstance->config.fontConfig.defaultBitmapFontCount = 1;
    gameInstance->config.fontConfig.defaultSystemFontCount = 1;
    gameInstance->config.fontConfig.maxBitmapFonts = 101;
    gameInstance->config.fontConfig.maxSystemFonts = 101;

    BitmapFontConfig bitmapFontConfig{};
    bitmapFontConfig.name = "Ubuntu-px24";
    bitmapFontConfig.resourceName = "Ubuntu-px24";
    bitmapFontConfig.size = 24;
    gameInstance->config.fontConfig.bitmapFontConfigs = FF_Memory::ff_allocate_recursive<BitmapFontConfig>(ARRAY, 1);
    gameInstance->config.fontConfig.bitmapFontConfigs[0] = bitmapFontConfig;

    SystemFontConfig systemFontConfig{};
    systemFontConfig.defaultSize = 24;
    systemFontConfig.name = "Ubuntu";
    systemFontConfig.resourceName = "Ubuntu";
    gameInstance->config.fontConfig.systemFontConfigs = FF_Memory::ff_allocate_recursive<SystemFontConfig>(ARRAY, 1);
    gameInstance->config.fontConfig.systemFontConfigs[0] = systemFontConfig;

    if (!configureRenderViews()) {
        Logger::logError("Failed to create render views during boot.");
        return false;
    }

    return true;
}

bool Application::render(float deltaTime, RenderPacket &renderPacket) {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(gameInstance->state);

    RenderSystem& renderSystem = *SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER);

    state.renderClock.start();

    renderPacket.viewCount = 4;
    renderPacket.views = static_cast<RenderViewPacket *>(frameAllocator.allocate(sizeof(RenderViewPacket) * renderPacket.viewCount));
    for (unsigned int i = 0; i < renderPacket.viewCount; i++) {
        std::construct_at(&renderPacket.views[i]);
    }

    SkyboxPacketData skyboxPacketData{};
    skyboxPacketData.skybox = &state.skybox;
    if (!renderSystem.buildPacket(SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->getRenderView("Fox_Fire_Skybox_View"), &skyboxPacketData, renderPacket.views[0], frameAllocator)) {
        Logger::logError("Failed to build skybox packet.");
        return false;
    }

    if (!renderSystem.buildPacket(SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->getRenderView("Fox_Fire_World_View"), frameData.worldGeometries, renderPacket.views[1], frameAllocator)) {
        Logger::logError("Failed to build world packet.");
        return false;
    }

    UIPacketData uiPacketData{};
    unsigned int uiMeshCount = 0;
    constexpr unsigned int maxUIMeshes = 10;
    const auto uiMeshes = static_cast<unsigned int *>(frameAllocator.allocate(sizeof(unsigned int) * maxUIMeshes));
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
    const auto texts = static_cast<UIText **>(frameAllocator.allocate(sizeof(UIText*) * uiPacketData.textCount));
    texts[0] = &state.bitmapText;
    texts[1] = &state.systemText;
    if (renderConsole) {
        texts[2] = &state.debugConsole.getText();
        texts[3] = &state.debugConsole.getEntry();
    }
    uiPacketData.texts = texts;
    if (!renderSystem.buildPacket(SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->getRenderView("Fox_Fire_UI_View"), &uiPacketData, renderPacket.views[2], frameAllocator)) {
        Logger::logError("Failed to build ui packet.");
        return false;
    }

    PickPacketData pickPacketData{};
    pickPacketData.uiMeshData = uiPacketData.meshData;
    pickPacketData.worldMeshData = frameData.worldGeometries;
    pickPacketData.texts = uiPacketData.texts;
    pickPacketData.textCount = uiPacketData.textCount;

    if (!renderSystem.buildPacket(SystemManager::getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW)->getRenderView("Fox_Fire_Pick_View"), &pickPacketData, renderPacket.views[3], frameAllocator)) {
        Logger::logError("Failed to build pick packet.");
        return false;
    }

    state.renderClock.update();

    return true;
}

bool Application::resize(const unsigned short newWidth, const unsigned short newHeight) {
    ApplicationState& state = *reinterpret_cast<ApplicationState *>(gameInstance->state);

    state.width = newWidth;
    state.height = newHeight;

    state.bitmapText.setPosition({20, static_cast<float>(state.height - 200), 0});

    return true;
}
