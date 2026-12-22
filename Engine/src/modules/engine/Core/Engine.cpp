//
// Created by cmorg on 7/1/2026.
//

#include "Engine.h"

#include "../Library/Logger.h"
#include "src/modules/engine/ECS/Engine_Components/Mesh.h"
#include "src/modules/engine/ECS/Engine_Components/PointLight.h"
#include "src/modules/engine/ECS/Engine_Components/UITextContainer.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/MeshUtils.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/TransformUtils.h"
#include "src/modules/engine/Library/FoxfireVar.h"
#include "src/modules/engine/Library/JsonHandler.h"
#include "src/modules/engine/Library/UUID.h"
#include "src/modules/system/FoxFire_Renders/WorldRenderView.h"

IApplication* Engine::application = nullptr;
Engine* Engine::instance = nullptr;

void Engine::startup()
{
    if (bIsInitialized) {
        Logger::logError("Startup was already called!");
        return;
    }

    Logger::logInfo("Beginning startup sequence");

    if (!application->startup(gameInstance)) {
        Logger::logFatal("Application failed to start up!");
        return;
    }

    resize(gameInstance.config.startingWidth, gameInstance.config.startingHeight);

    //Setup builtin engine events
    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->subscribe(QUIT, [this](const EngineEventContext context) {quit();}, "Static.quit");
    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->subscribe(RESIZED, [this](const EngineEventContext context) {resize(context.mouseX, context.mouseY);}, "Static.resize");
    //Setup hover event here when ready

    bIsInitialized = true;
    bIsRunning = true;
    bIsPaused = false;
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
        if (!SystemManager::getSystem<Platform>(SYSTEM_TYPE_PLATFORM)->processMessages()) {
            bIsRunning = false;
        }

        if (!bIsPaused) {
            //Update clock
            clock.update();
            const double currentTime = clock.getElapsedTime();
            const double deltaTime = currentTime - lastTime;
            const double frameStartTime = Platform::getAbsoluteTime();

            frameData.totalTime = currentTime;
            frameData.deltaTime = static_cast<float>(deltaTime);
            frameAllocator.freeAll();

            systemManager.update(frameData);

            engineMetrics.update(elapsedTime);

            if (!application->update(gameInstance, frameData)) {
                Logger::logFatal("Game update tick failed!");
                bIsRunning = false;
            }

            RenderPacket packet{};

            if (!application->render(gameInstance, frameData, packet)) {
                Logger::logFatal("Render tick failed!");
                bIsRunning = false;
                break;
            }

            if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->drawFrame(packet, frameData)) {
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
            SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT)->update(frameData);
            SystemManager::getSystem<Platform>(SYSTEM_TYPE_PLATFORM)->processInputs();

            //Update last time
            lastTime = currentTime;
        }
    }

    bIsRunning = false;
}

void Engine::resize(const unsigned short newWidth, const unsigned short newHeight) {
    application->resize(gameInstance, newWidth, newHeight);

    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->onResize(newWidth, newHeight);
}

unsigned int Engine::getWindowAttachmentCount() const {
    return SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->getWindowAttachmentCount();
}

bool Engine::boot() {
    if (!application) {
        Logger::logFatal("Cannot boot! Application is null!");
        return false;
    }

    return application->boot(gameInstance);
}

Engine::Engine()
{
    instance = this;

    Platform::setPlatform();

    if (!systemManager.initialize()) throw;

    Logger::initializeFile(logHandler);

    //Register components
    ComponentRegister<Transform>::registerComponent();
    ComponentRegister<Mesh>::registerComponent();
    ComponentRegister<Camera>::registerComponent();
    ComponentRegister<UITextContainer>::registerComponent();
    ComponentRegister<PointLightComponent>::registerComponent();

    plugins.initialize(1);
    plugins.emplace(); //Plugin 0 is always the application plugin
}

void Engine::destroyApplication() {
    application->shutdown(gameInstance, frameData);

    FF_Memory::ff_free<IApplication>(application, GAME, application->getSize());
    application = nullptr;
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

    Logger::logInfo("Initializing Application");

    if (!application->initialize(plugins, &gameInstance, &engineMetrics)) {
        Logger::logFatal("Failed to initialize game!");
        return;
    }

    //Initialize UUID seed
    UUIDUtils::setSeed(101);

    if (!systemManager.registerEngineSystemsPreBoot(gameInstance, plugins)) {
        Logger::logFatal("Failed to register systems pre-boot.");
        return;
    }

    //Setup configs
    application->boot(gameInstance);

    frameAllocator.initialize(gameInstance.config.frameAllocatorSize);
    frameData.frameAllocator = &frameAllocator;
    if (gameInstance.config.applicationFrameDataSize > 0) {
        frameData.applicationFrameData = FF_Memory::ff_allocate_raw(gameInstance.config.applicationFrameDataSize, GAME);
    }

    if (!systemManager.registerEngineSystemsPostBoot(gameInstance, plugins)) {
        Logger::logFatal("Failed to register systems post-boot.");
        return;
    }

    startup();
}

Engine::~Engine() {
    bIsRunning = false;

    destroyApplication();

    frameAllocator.shutdown();
    frameData.frameAllocator = nullptr;
    FF_Memory::ff_free_raw(frameData.applicationFrameData, gameInstance.config.applicationFrameDataSize, GAME);

    FF_Memory::ff_free_recursive<BitmapFontConfig>(gameInstance.config.fontConfig.bitmapFontConfigs, ARRAY, gameInstance.config.fontConfig.defaultBitmapFontCount);
    FF_Memory::ff_free_recursive<SystemFontConfig>(gameInstance.config.fontConfig.systemFontConfigs, ARRAY, gameInstance.config.fontConfig.defaultSystemFontCount);

    systemManager.shutdown(gameInstance, plugins);

    //cleanup logger after memory shutdown so memory errors output to log file.
    Logger::cleanup();
}

void Engine::setApplication(IApplication* newApplication) {
    //For hot reloading
    if (application) {
        newApplication->setMetrics(&instance->engineMetrics);
    }

    application = newApplication;
}

void Engine::setGameInstance(const GameInstance &newGameInstance) {
    gameInstance = newGameInstance;
}
