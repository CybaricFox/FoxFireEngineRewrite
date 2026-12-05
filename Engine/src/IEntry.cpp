#include "modules/engine/Core/Engine.h"
#include "modules/engine/Core/GameInstance.h"
#include "modules/engine/Core/IPlugin.h"
#include "modules/engine/Core/Platforms/PlatformWindows.h"

using CreatePlugin = IPlugin* (*)();
using DestroyPlugin = void (*)(IPlugin*);

extern void createApplication(GameInstance& game, Engine*& engine);

int main() {
    GameInstance instance{};
    Engine* engine = nullptr;

    //Load plugins (DOES NOT WORK ON LINUX!)
    HMODULE module = LoadLibraryA("Plugins/Vulkan_Renderer.dll");
    if (!module) {
        return 1;
    }
    const auto createPlugin = reinterpret_cast<CreatePlugin>(GetProcAddress(module, "createPlugin"));
    const auto destroyPlugin = reinterpret_cast<DestroyPlugin>(GetProcAddress(module, "destroyPlugin"));

    if (!createPlugin || !destroyPlugin) {
        FreeLibrary(module);
        return 1;
    }

    IPlugin* mainTest = createPlugin();
    mainTest->load();

    createApplication(instance, engine);
    engine->setEngineRef(*engine);

    if (engine != nullptr) {
        engine->initialize();
    }

    delete engine;

    return 0;
}
