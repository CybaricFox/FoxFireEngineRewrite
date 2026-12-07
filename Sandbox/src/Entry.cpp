#include "src/modules/engine/Core/GameInstance.h"
#include "src/modules/engine/Core/Engine.h"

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

    PluginLibrary applicationLibrary{};
    Platform::loadLibrary("Sandbox_Library", applicationLibrary);

    if (applicationLibrary.plugin->getPluginType() != PLUGIN_TYPE_APPLICATION) {
        Logger::logFatal("Loaded plugin is not a type of application!");
        delete engine;
        return;
    }

    //Reminder: this function sets the engines application pointer.
    applicationLibrary.plugin->load();

    instance.memoryRequirement = engine->getApplicationStateSize();
    instance.state = FF_Memory::ff_allocate<BaseApplicationState>(GAME, instance.memoryRequirement);

    engine->setGameInstance(instance);
}
