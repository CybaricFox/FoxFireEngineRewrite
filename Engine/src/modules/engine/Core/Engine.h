/**
 *  @file Engine.h
 *  @layer Engine
 *  @module Core
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 08-05-2026
 *
 *  @copyright (c) 2026
 */

#pragma once

#include "../Library/Clock.h"
#include "GameInstance.h"
#include "foxfire_export.h"
#include "FrameData.h"
#include "IApplication.h"
#include "IPlugin.h"
#include "Metrics.h"
#include "SystemManager.h"
#include "src/modules/engine/Threads/JobSystem.h"

#define AVERAGE_COUNT 30 //How many frames should pass before taking the average frames per ms?

/**
 * @brief The core of the engine.
 */
class FOXFIRE_API Engine final {
private:
    static Engine* instance;

    SystemManager systemManager{};

    /** @brief Handler for the log file */
    FileHandler logHandler{};

    IApplication* application = nullptr;

    LinearAllocator frameAllocator{};
    FrameData frameData{};

    /** @brief Whether the engine is running correctly. */
    bool bIsRunning = false;
    /** @brief Whether the engine is paused for some reason. */
    bool bIsPaused = false;
    /** @brief Whether the engine has finished initialization. */
    bool bIsInitialized = false;

    void destroyApplication();

protected:
    /** @brief The amount of time the previous frame took */
    double lastTime = 0;

    //Protected Systems
    /** @brief Calculates system time */
    Clock clock{};

    //Holds config data
    /** @brief Holds Game-specific config data */
    GameInstance gameInstance{};

    Metrics engineMetrics{};

    DynamicArray<PluginLibrary> plugins{};

    /**
     * @brief Quits the application when called.
     */
    void quit();

    /**
     * @brief Runs startup commands after all systems have been initialized.
     */
     void startup();

    /**
     * @brief Resizes the window
     * @param newWidth The new width of the window.
     * @param newHeight The new height of the window.
     */
     void resize(unsigned short newWidth, unsigned short newHeight);

    [[nodiscard]] unsigned int getWindowAttachmentCount() const;

    /**
     * @brief Sets up configs needed to initialize systems. Runs after memory initialization but before initialize();
     * @return
     */
     [[nodiscard]] bool boot();

public:
    explicit Engine();
    ~Engine();

    /**
     * @brief Initializes systems.
     */
    void initialize();

    static ULong getApplicationStateSize() {return instance->application->getStateSize();}
    static PluginLibrary& getApplicationLibrary() {return instance->plugins[0];}
    static IApplication* getApplication() {return instance->application;}
    static Engine& getEngine() {return *instance;}

    FrameData& getFrameData() {return frameData;}
    GameInstance& getGameInstance() {return gameInstance;}

    /**
     * @brief Sets the engine pointer. Do not call manually.
     * @param newApplication
     * @param newApplication
     */
    void setApplication(IApplication *newApplication);
    void setGameInstance(const GameInstance& newGameInstance);

    /**
     * @brief Starts and continues the run loop.
     */
    void run();
};
