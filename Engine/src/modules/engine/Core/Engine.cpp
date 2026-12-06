//
// Created by cmorg on 7/1/2026.
//

#include "Engine.h"

#include "../Library/Logger.h"
#include "src/modules/engine/ECS/Engine_Components/Mesh.h"
#include "src/modules/engine/ECS/Engine_Components/UITextContainer.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/MeshUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/TransformUtils.h"
#include "src/modules/engine/Library/FoxfireVar.h"
#include "src/modules/engine/Library/JsonHandler.h"
#include "src/modules/engine/Library/UUID.h"
#include "src/modules/system/FoxFire_Renders/WorldRenderView.h"

void Engine::startup()
{
    if (bIsInitialized) {
        Logger::logError("Startup was already called!");
        return;
    }

    Logger::logInfo("Beginning startup sequence");

    resize(gameInstance.config.startingWidth, gameInstance.config.startingHeight);

    //Setup builtin engine events
    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->subscribe(QUIT, [this](const EngineEventContext context) {quit();}, "Static.quit");
    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->subscribe(RESIZED, [this](const EngineEventContext context) {resize(context.mouseX, context.mouseY);}, "Static.resize");
    //Setup hover event here when ready

    bIsInitialized = true;
    bIsRunning = true;
    bIsPaused = false;

    run();
}

void Engine::run() {
    Logger::logInfo("Beginning run loop");

    clock.start();
    clock.update();
    lastTime = clock.getElapsedTime();
    unsigned char frameCount = 0;
    constexpr double targetTime = 1.0f / 60;
    double elapsedTime = 0;

    //Debug gets memory usage before starting the run loop
    //note that memory usage only shows tracked memory, not full memory.
    Logger::logInfo(FF_Memory::getMemoryUsage());

    while (bIsRunning) {
        //Input detection.
        if (!platform->processMessages()) {
            bIsRunning = false;
        }

        if (!bIsPaused) {
            //Update clock
            clock.update();
            const double currentTime = clock.getElapsedTime();
            const double deltaTime = currentTime - lastTime;
            const double frameStartTime = Platform::getAbsoluteTime();

            //Updates jobs
            jobSystem->update();

            engineMetrics.update(elapsedTime);

            if (!engine->update(static_cast<float>(deltaTime))) {
                Logger::logFatal("Game update tick failed!");
                bIsRunning = false;
            }

            RenderPacket packet{};
            packet.deltaTime = static_cast<float>(deltaTime);

            if (!engine->render(static_cast<float>(deltaTime), packet)) {
                Logger::logFatal("Render tick failed!");
                bIsRunning = false;
                break;
            }

            if (!renderSystem->drawFrame(packet)) {
                Logger::logFatal("Failed to draw frame!");
                bIsRunning = false;
            }

            //Cleanup Packet
            for (unsigned int i = 0; i < packet.viewCount; i++) {
                packet.views[i].renderView->destroyPacket(packet.views[i]);
                std::destroy_at(&packet.views[i]);
            }

            //How long did the frame take
            const double endTime = Platform::getAbsoluteTime();
            elapsedTime = endTime - frameStartTime;
            const double remainingTime = targetTime - elapsedTime;
            //Time left is given back to the OS
            if (remainingTime > 0) {
                const auto remainingMS = static_cast<ULong>(remainingTime * 1000);
                constexpr bool limitFrames = false;
                if (remainingMS > 0 && limitFrames) {
                    Platform::ff_sleep(remainingMS - 1);
                }

                frameCount++;
            }

            //Handle input at the end
            //Must be update -> processInputs or key state wont be tracked correctly
            inputSystem->update(deltaTime);
            platform->processInputs();

            //Update last time
            lastTime = currentTime;
        }
    }

    bIsRunning = false;
}

void Engine::resize(const unsigned short newWidth, const unsigned short newHeight) {
    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->onResize(newWidth, newHeight);
}

bool Engine::update(float deltaTime) {
    return true;
}

unsigned int Engine::getWindowAttachmentCount() const {
    return SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->getWindowAttachmentCount();
}

Engine::Engine(const GameInstance& instance)
{
    Platform::setPlatform();

    if (!systemManager.initialize()) throw;

    Logger::initializeFile(logHandler);

    gameInstance = instance;
    gameInstance.state = FF_Memory::ff_allocate<BaseApplicationState>(GAME, instance.memoryRequirement);

    //Register components
    ComponentRegister<Transform>::registerComponent();
    ComponentRegister<Mesh>::registerComponent();
    ComponentRegister<Camera>::registerComponent();
    ComponentRegister<UITextContainer>::registerComponent();
}

void Engine::quit() {
    Logger::logInfo("User Quit. Shutting Down.\n");
    bIsRunning = false;
}

void Engine::initialize() {
    if (bIsInitialized) {
        Logger::logError("Initialize was already called!");
        return;
    }

    Logger::logInfo("Initializing Game");

    //Initialize UUID seed
    UUIDUtils::setSeed(101);

    if (!systemManager.registerEngineSystemsPreBoot(gameInstance, plugins)) {
        Logger::logFatal("Failed to register systems pre-boot.");
        return;
    }

    inputSystem = SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT);
    platform = SystemManager::getSystem<Platform>(SYSTEM_TYPE_PLATFORM);
    jobSystem = SystemManager::getSystem<JobSystem>(SYSTEM_TYPE_JOB);
    renderSystem = SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER);

    //Setup configs
    engine->boot();

    if (!systemManager.registerEngineSystemsPostBoot(gameInstance, plugins)) {
        Logger::logFatal("Failed to register systems post-boot.");
        return;
    }

    startup();
}

Engine::~Engine() {
    bIsRunning = false;
    engine = nullptr;

    frameAllocator.shutdown();

    FF_Memory::ff_free_recursive<BitmapFontConfig>(gameInstance.config.fontConfig.bitmapFontConfigs, ARRAY, gameInstance.config.fontConfig.defaultBitmapFontCount);
    FF_Memory::ff_free_recursive<SystemFontConfig>(gameInstance.config.fontConfig.systemFontConfigs, ARRAY, gameInstance.config.fontConfig.defaultSystemFontCount);

    systemManager.shutdown(gameInstance, plugins);

    //cleanup logger after memory shutdown so memory errors output to log file.
    Logger::cleanup();
}

void Engine::setEngineRef(Engine& derivedEngine) {
    if (engine != nullptr) return;

    engine = &derivedEngine;
}
