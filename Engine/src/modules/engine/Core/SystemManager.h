//
// Created by cmorg on 11/24/2026.
//

#pragma once
#include "GameInstance.h"
#include "ISystem.h"
#include "src/modules/engine/Memory/LinearAllocator.h"
#include "src/defines.h"
#include "foxfire_export.h"
#include "FrameData.h"
#include "IPlugin.h"

/**
 *  @file SystemManager.h
 *  @layer Engine
 *  @module Core
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 11/24/2026
 *
 *  @copyright (c) 2026
 */

class FOXFIRE_API SystemManager {
private:
    static SystemManager* instance;
    LinearAllocator allocater{};
    ISystem* systems[MAX_SYSTEM_TYPE_COUNT]{};

    template <typename T>
    requires std::derived_from<T, ISystem>
    bool registerSystem(unsigned short type, ISystemConfig* config);

public:
    bool initialize();
    void shutdown(GameInstance &gameInstance, DynamicArray<PluginLibrary> &plugins);

    template <typename T>
    requires std::derived_from<T, ISystem>
    static T* getSystem(const unsigned short type){return reinterpret_cast<T *>(instance->systems[type]);}

    bool update(FrameData &frameData) const;

    bool registerEngineSystemsPreBoot(const GameInstance &gameInstance, DynamicArray<PluginLibrary>& plugins);
    bool registerEngineSystemsPostBoot(GameInstance &gameInstance, DynamicArray<PluginLibrary>& plugins);
};

template<typename T>
requires std::derived_from<T, ISystem>
bool SystemManager::registerSystem(const unsigned short type, ISystemConfig *config) {
    if (type == SYSTEM_TYPE_MEMORY) {
        Logger::stdLog(INFO, "Memory system is registered during construction. It should not be called by registerSystem.");
        return true;
    }

    T* system = static_cast<T*>(allocater.allocate(sizeof(T)));
    std::construct_at(system, sizeof(T));

    systems[type] = system;

    if (!system->initializeSystem(config)) {
        Logger::stdLog(SEVERE, "Failed to register system.");
        return false;
    }

    return true;
}
