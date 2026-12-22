#include "../../Plugins/Sandbox_Library/src/modules/application/Application/Application.h"
#include "src/modules/engine/Core/GameInstance.h"
#include "src/modules/engine/Core/Engine.h"
#include "src/modules/engine/Core/Platform.h"

void watchedFileUpdated(const EngineEventContext &context) {
    if (context.intData == Engine::getApplicationLibrary().watchId) {
        Logger::logInfo("Hot reloading application.");

        Engine::getApplication()->reloadStart();

        FF_Memory::ff_free<IApplication>(Engine::getApplication(), GAME, Engine::getApplication()->getSize());

        if (!Platform::unloadLibrary(Engine::getApplicationLibrary())) {
            Logger::logError("Failed to unload application library.");
            return;
        }

        Platform::ff_sleep(100);
        if (!Platform::loadLibrary("Sandbox_Library", Engine::getApplicationLibrary())) {
            Logger::logFatal("Failed to reload Sandbox_Library.");
            return;
        }

        Engine::getApplicationLibrary().plugin->load();

        Engine::getApplication()->reloadFinish();
    }
}

//Function that creates the game on the engine side
void createApplication(GameInstance& instance, Engine*& engine) {
    instance.config.startingX = 100;
    instance.config.startingY = 100;
    instance.config.startingWidth = 1280;
    instance.config.startingHeight = 720;
    instance.config.appName = "FoxFire Engine Sandbox";

    instance.config.gameVersionMajor = 0;
    instance.config.gameVersionMinor = 0;
    instance.config.gameVersionPatch = 0;

    engine = new Engine();

    Platform::loadLibrary("Sandbox_Library", Engine::getApplicationLibrary());

    const String fileName = "Plugins/" + Engine::getApplicationLibrary().name + Platform::getLibraryExtension();
    if (!Platform::registerFileWatch(fileName.getAsCharString(), Engine::getApplicationLibrary().watchId)) {
        delete engine;
        return;
    }

    if (Engine::getApplicationLibrary().plugin->getPluginType() != PLUGIN_TYPE_APPLICATION) {
        Logger::logFatal("Loaded plugin is not a type of application!");
        delete engine;
        return;
    }

    //Reminder: this function sets the engines application pointer.
    Engine::getApplicationLibrary().plugin->load();

    instance.memoryRequirement = Engine::getApplicationStateSize();
    instance.state = FF_Memory::ff_allocate<BaseApplicationState>(GAME, instance.memoryRequirement);

    engine->setGameInstance(instance);
}
