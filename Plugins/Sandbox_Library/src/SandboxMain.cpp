//
// Created by cmorg on 11/30/2026.
//

#include "SandboxMain.h"

#include "modules/application/Application/Application.h"
#include "src/modules/engine/Core/Engine.h"

SandboxMain::SandboxMain() {
    pluginType = PLUGIN_TYPE_APPLICATION;
}

void SandboxMain::load() {
    Logger::logDebug("Loading Application Plugin");
    auto* application = FF_Memory::ff_allocate<Application>(GAME);
    Engine::getEngine().setApplication(application);
    Logger::logDebug("Application Plugin Loaded Successfully!");
}
