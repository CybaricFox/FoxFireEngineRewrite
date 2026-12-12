//
// Created by cmorg on 12/7/2026.
//

#pragma once
#include "IPlugin.h"
#include "Metrics.h"
#include "src/modules/engine/Memory/DynamicArray.h"
#include "src/modules/engine/Core/GameInstance.h"

/**
 *  @file IApplication.h
 *  @layer 
 *  @module
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 12/7/2026
 *
 *  @copyright (c) 2026
 */

class IApplication {
private:
    ULong size = 0;
    ULong stateSize = 0;

protected:
    GameInstance* gameInstance = nullptr;
    Metrics* metrics = nullptr;
    void setSize(const ULong newSize) {size = newSize;}
    void setStateSize(const ULong newStateSize) {stateSize = newStateSize;}

public:
    virtual ~IApplication() = default;
    virtual bool boot() = 0;
    virtual bool startup() = 0;
    virtual bool initialize(DynamicArray<PluginLibrary> &, GameInstance *instance, Metrics *metrics) = 0;
    virtual void shutdown() = 0;
    /**
     * @brief Called before the application is reloaded. Essentially a shutdown.
     */
    virtual void reloadStart() = 0;

    /**
     * @brief Called after the application has reloaded. Essentially an initialize.
     */
    virtual void reloadFinish() = 0;

    [[nodiscard]] ULong getSize() const {return size;}
    [[nodiscard]] ULong getStateSize() const {return stateSize;}

    void setGameInstance(GameInstance* instance) {gameInstance = instance;}
    void setMetrics(Metrics* newMetrics) {metrics = newMetrics;}

    virtual bool update(float deltaTime) = 0;
    virtual bool render(float deltaTime, RenderPacket& packet) = 0;
    virtual bool resize(unsigned short newWidth, unsigned short newHeight) = 0;
};