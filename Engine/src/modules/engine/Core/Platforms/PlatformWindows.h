//
// Created by cmorg on 9/26/2026.
//

#pragma once
#include "src/modules/engine/Core/IPlatformState.h"

#if FOXFIRE_PLATFORM_WINDOWS == 1

#include "windows.h"

/**
 *  @file PlatformWindows.h
 *  @layer Engine
 *  @module Core
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 9/26/2026
 *
 *  @copyright (c) 2026
 */

struct WindowsFileWatch {
    unsigned int id = INVALID_ID_U32;
    String filePath{};
    FILETIME lastWriteTime{};
};

class PlatformWindows final : public IPlatformState{
private:
    HINSTANCE instance{};
    HWND hwnd{};
    double clockFrequency = 0;
    LARGE_INTEGER startTime{};
    ReusableArray<WindowsFileWatch> watches{};
    CONSOLE_SCREEN_BUFFER_INFO stdOutputCSBI{};
    CONSOLE_SCREEN_BUFFER_INFO stdErrorCSBI{};

    void setupClock();
    void updateWatches();

public:
    static PlatformWindows* self;

    PlatformWindows();

    HWND& getWindowHandle() {return hwnd;}
    HINSTANCE& getInstance() {return instance;}


    bool initialize(const String &applicationName, int x, int y, int width, int height) override;
    void addKeyInput(Buttons button, Keys key, bool isPressed);
    void addMouseInput(int x, int y, int z);

    void printConsoleMessage(const char* message, unsigned char color) override;
    void printConsoleError(const char* message, unsigned char color) override;
    double getAbsoluteTime() override;
    void shutdown() override;
    bool processMessages() override;
    void getRequiredExtensions(DynamicArray<const char*>& extensions) override;
    void ff_sleep(unsigned long ms) override;

    void *allocate(ULong size, bool align) override;
    void freeMemory(void *memory, bool align) override;
    void clear(void *memory, ULong size) override;
    int getProcessorCount() override;

    bool createThread(ThreadFunction threadFunction, void *params, bool autoDetach, Thread &outThread) override;
    void destroyThread(Thread &thread) override;
    void cancelThread(Thread &thread) override;
    void detachThread(Thread &thread) override;
    bool isThreadActive(Thread &thread) override;
    void pauseThread(Thread &thread, ULong ms) override;
    ULong getCurrentThreadId() override;
    bool createMutex(Mutex &outMutex) override;
    void destroyMutex(Mutex &mutex) override;
    bool lockMutex(Mutex &mutex) override;
    bool unlockMutex(Mutex &mutex) override;
    bool loadLibrary(String name, PluginLibrary &outLibrary) override;
    bool unloadLibrary(PluginLibrary &library) override;
    bool registerFileWatch(const char* path, unsigned int& outId) override;
    bool unregisterFileWatch(unsigned int id) override;
    const char * getLibraryExtension() override;
    PlatformErrorCode copyFile(const char *source, const char *destination, bool overwrite) override;
};

#endif