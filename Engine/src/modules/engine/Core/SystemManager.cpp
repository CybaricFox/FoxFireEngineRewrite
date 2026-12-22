//
// Created by cmorg on 11/24/2026.
//

#include "SystemManager.h"

#include "GameInstance.h"
#include "MasterConsole.h"
#include "Platform.h"
#include "src/modules/engine/ECS/EntityComponentSystem.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/CameraSystem.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/LightSystem.h"
#include "src/modules/engine/Input/EngineEvents.h"
#include "src/modules/engine/Input/InputSystem.h"
#include "src/modules/engine/Library/FoxfireVar.h"
#include "src/modules/engine/Renderer/FontSystem.h"
#include "src/modules/engine/Renderer/GeometrySystem.h"
#include "src/modules/engine/Renderer/RenderSystem.h"
#include "src/modules/engine/Renderer/MaterialSystem.h"
#include "src/modules/engine/Renderer/RenderViewSystem.h"
#include "src/modules/engine/Renderer/TextureSystem.h"
#include "src/modules/engine/Resources/ResourceSystem.h"
#include "src/modules/engine/Threads/JobSystem.h"

SystemManager* SystemManager::instance = nullptr;

bool SystemManager::initialize() {
    instance = this;

    MemoryConfig config{};
    config.totalAllocationSize = GIBIBYTES(1);
    FF_Memory* memory = FF_Memory::initialize(&config);
    if (!memory) {
        Logger::logFatal("Failed to initialize memory!");
        return false;
    }

    allocater.initialize(MEBIBYTES(64));

    systems[SYSTEM_TYPE_MEMORY] = memory;

    return true;
}

void SystemManager::shutdown(GameInstance& gameInstance, DynamicArray<PluginLibrary>& plugins) {
    for (unsigned int i = MAX_SYSTEM_TYPE_COUNT - 1; i > 0; i--) {
        ISystem* system = systems[i];

        if (!system || i == SYSTEM_TYPE_MEMORY || i == SYSTEM_TYPE_PLATFORM || system->getSystemSize() == 0) continue;

        system->shutdownSystem();
        std::destroy_at(systems[i]);
        systems[i] = nullptr;
    }

    allocater.shutdown();

    gameInstance.shutdown();

    for (PluginLibrary& library : plugins) {
        Platform::unloadLibrary(library);
    }
    plugins.shutdown();

    getSystem<Platform>(SYSTEM_TYPE_PLATFORM)->shutdownSystem();
    std::destroy_at(systems[SYSTEM_TYPE_PLATFORM]);
    systems[SYSTEM_TYPE_PLATFORM] = nullptr;

    Logger::logInfo(FF_Memory::getMemoryUsage());

    systems[SYSTEM_TYPE_MEMORY]->shutdownSystem();

    instance = nullptr;
}

bool SystemManager::update(FrameData &frameData) const {
    for (unsigned int i = 1; i < MAX_SYSTEM_TYPE_COUNT; i++) {
        if (systems[i] == nullptr) continue;
        if (!systems[i]->updateSystem(frameData)) {
            Logger::logError("Failed to update system " + toString(i));
        }
    }

    return true;
}

bool SystemManager::registerEngineSystemsPreBoot(const GameInstance &gameInstance, DynamicArray<PluginLibrary> &plugins) {
    if (!registerSystem<EngineEvents>(SYSTEM_TYPE_EVENTS, nullptr)) {
        Logger::logFatal("Failed to register engine events!");
        return false;
    }
    if (!registerSystem<InputSystem>(SYSTEM_TYPE_INPUT, nullptr)) {
        Logger::logFatal("Failed to register engine events!");
        return false;
    }

    PlatformConfig platformConfig{};
    platformConfig.applicationName = gameInstance.config.appName;
    platformConfig.x = gameInstance.config.startingX;
    platformConfig.y = gameInstance.config.startingY;
    platformConfig.width = gameInstance.config.startingWidth;
    platformConfig.height = gameInstance.config.startingHeight;
    if (!registerSystem<Platform>(SYSTEM_TYPE_PLATFORM, &platformConfig)) {
        Logger::logFatal("Failed to register platform!");
        return false;
    }

    ResourceSystemConfig resourceConfig{};
    resourceConfig.path = "Assets";
    resourceConfig.initialCapacity = 32;
    if (!registerSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE, &resourceConfig)) {
        Logger::logFatal("Failed to register resource system!");
        return false;
    }

    if (!registerSystem<FoxfireVar>(SYSTEM_TYPE_VARS, nullptr)) {
        Logger::logFatal("Failed to register foxfire vars!");
        return false;
    }

    RenderSystemConfig renderConfig{};
    renderConfig.appName = gameInstance.config.appName;
    renderConfig.majorVersion = gameInstance.config.gameVersionMajor;
    renderConfig.minorVersion = gameInstance.config.gameVersionMinor;
    renderConfig.patchVersion = gameInstance.config.gameVersionPatch;
    for (const PluginLibrary& library : plugins) {
        if (library.plugin->getPluginType() == PLUGIN_TYPE_RENDER_BACKEND) {
            if (renderConfig.renderPlugin) {
                Logger::logFatal("Multiple render plugins detected in the plugin list! Please select 1!");
                return false;
            }
            renderConfig.renderPlugin = library.plugin;
        }
    }
    if (!registerSystem<RenderSystem>(SYSTEM_TYPE_RENDER, &renderConfig)) {
        Logger::logFatal("Failed to initialize the render system!");
        return false;
    }

    ShaderSystemConfig shaderConfig{};
    shaderConfig.maxShaderCount = 1024;
    shaderConfig.maxUniformCount = 128;
    shaderConfig.maxGlobalTextures = 31;
    shaderConfig.maxInstanceTextures = 31;
    if (!registerSystem<ShaderSystem>(SYSTEM_TYPE_SHADER, &shaderConfig)) {
        Logger::logFatal("Failed to initialize the shader system.");
        return false;
    }

    if (!registerSystem<MasterConsole>(SYSTEM_TYPE_CONSOLE, nullptr)) {
        Logger::logFatal("Failed to register master console!");
        return false;
    }

    //Initialize multithreading
    const bool multithreadRenderer = false; //masterRenderSystem.isRenderSystemMultithreaded();
    int threadCount = getSystem<Platform>(SYSTEM_TYPE_PLATFORM)->getProcessorCount() - 1;
    if (threadCount < 1) {
        Logger::logFatal("Platform reported " + toString(threadCount) + " extra threads. At least 1 extra thread is required for this engine.");
        return false;
    }
    Logger::logDebug("Extra threads available: " + toString(threadCount));
    if (threadCount > MAX_THREAD_COUNT) {
        Logger::logDebug("Extra threads will be capped to " + toString(MAX_THREAD_COUNT) + ".");
        threadCount = MAX_THREAD_COUNT;
    }
    JobSystemConfig jobSystemConfig{};
    jobSystemConfig.maxThreadCount = threadCount;
    for (unsigned int& threadType : jobSystemConfig.typeMasks) {
        threadType = GENERAL_JOB;
    }
    if (threadCount == 1 || !multithreadRenderer) {
        jobSystemConfig.typeMasks[0] |= (GPU_JOB | RESOURCE_LOAD_JOB);
    } else if (threadCount == 2) {
        jobSystemConfig.typeMasks[0] |= GPU_JOB;
        jobSystemConfig.typeMasks[1] |= RESOURCE_LOAD_JOB;
    } else {
        jobSystemConfig.typeMasks[0] = GPU_JOB;
        jobSystemConfig.typeMasks[1] = RESOURCE_LOAD_JOB;
    }

    if (!registerSystem<JobSystem>(SYSTEM_TYPE_JOB, &jobSystemConfig)) {
        Logger::logFatal("Failed to initialize the job system.");
        return false;
    }

    return true;
}

bool SystemManager::registerEngineSystemsPostBoot(GameInstance &gameInstance, DynamicArray<PluginLibrary> &plugins) {
    if (!registerSystem<EntityComponentSystem>(SYSTEM_TYPE_ECS, nullptr)) {
        Logger::logFatal("Failed to initialize the ecs system.");
        return false;
    }

    CameraSystemConfig cameraConfig{};
    cameraConfig.maxCameraCount = 16; //NOTE: THIS DOES NOTHING.
    if (!registerSystem<CameraSystem>(SYSTEM_TYPE_CAMERA, &cameraConfig)) {
        Logger::logFatal("Failed to initialize the camera system.");
        return false;
    }
    TextureSystemConfig textureConfig{};
    textureConfig.initialCapacity = 65536;
    if (!registerSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE, &textureConfig)) {
        Logger::logFatal("Failed to initialize the texture system.");
        return false;
    }

    RenderViewSystemConfig renderViewConfig{};
    renderViewConfig.maxViewCount = 251;
    if (!registerSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW, &renderViewConfig)) {
        Logger::logFatal("Failed to initialize the render view system.");
        return false;
    }
    RenderViewSystem& renderViewSystem = *getSystem<RenderViewSystem>(SYSTEM_TYPE_RENDER_VIEW);
    const unsigned int viewCount = gameInstance.config.renderViews.getLength();
    for (unsigned int i = 0; i < viewCount; i++) {
        RenderViewConfig& viewConfig = gameInstance.config.renderViews[i];
        if (!renderViewSystem.createRenderView(viewConfig)) {
            Logger::logFatal("Failed to create the render view " + viewConfig.name + "!");
            return false;
        }
    }
    gameInstance.config.renderViews.shutdown();

    MaterialSystemConfig materialConfig{};
    materialConfig.maxMaterialCount = 4096;
    if (!registerSystem<MaterialSystem>(SYSTEM_TYPE_MATERIAL, &materialConfig)) {
        Logger::logFatal("Failed to initialize the material system.");
        return false;
    }
    GeometrySystemConfig geometryConfig{};
    geometryConfig.initialCapacity = 4096;
    if (!registerSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY, &geometryConfig)) {
        Logger::logFatal("Failed to initialize the geometry system.");
        return false;
    }
    if (!registerSystem<FontSystem>(SYSTEM_TYPE_FONT, &gameInstance.config.fontConfig)) {
        Logger::logFatal("Failed to initialize the font system.");
        return false;
    }
    if (!registerSystem<LightSystem>(SYSTEM_TYPE_LIGHT, nullptr)) {
        Logger::logFatal("Failed to initialize the light system.");
        return false;
    }

    return true;
}
