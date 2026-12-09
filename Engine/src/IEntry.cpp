#include "modules/engine/Core/Engine.h"
#include "modules/engine/Core/GameInstance.h"

extern void createApplication(GameInstance& game, Engine*& engine);
extern void watchedFileUpdated(const EngineEventContext& context);

int main() {
    GameInstance instance{};
    Engine* engine = nullptr;

    createApplication(instance, engine);

    if (engine != nullptr) {
        engine->initialize();

        SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->subscribe(PLATFORM_FILE_WRITTEN, watchedFileUpdated, "static.WatchFile");
        if (!Platform::registerFileWatch("Assets/Test.txt", engine->getApplicationLibrary().watchId)) {
            return -1;
        }

        engine->run();
    }

    delete engine;

    return 0;
}
