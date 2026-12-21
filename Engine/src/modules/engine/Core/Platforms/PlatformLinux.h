//
// Created by cmorg on 9/26/2026.
//

#pragma once
#include "src/modules/engine/Core/IPlatformState.h"

/**
 *  @file PlatformLinux.h
 *  @layer Engine
 *  @module Core
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 9/26/2026
 *
 *  @copyright (c) 2026
 */

#if FOXFIRE_PLATFORM_LINUX == 1

#include <xcb/xcb.h>
#include <X11/Xlib.h>
#include <X11/Xlib-xcb.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <sys/time.h>
#include <cstring>

#if _POSIX_C_SOURCE >= 199309L
    #include <ctime>
#else
    #include <unistd.h>
#endif

#include <pthread.h>
#include <sys/sysinfo.h>

#define VK_USE_PLATFORM_XCB_KHR
#include <vulkan/vulkan.h>

struct LinuxFileWatch {
    unsigned int id = INVALID_ID_U32;
    String filePath{};
    long lastWriteTime = 0;
};

class PlatformLinux final : public IPlatformState {
private:
    Display* display = nullptr;
    xcb_connection_t* connection = nullptr;
    xcb_window_t window{};
    xcb_screen_t* screen = nullptr;
    xcb_atom_t wm_protocols{};
    xcb_atom_t wm_delete_win{};
    VkSurfaceKHR surface{};
    ReusableArray<LinuxFileWatch> watches{};

    Keys translateKeycode(unsigned int keyCode);
    const char* getLibraryPrefix();
    void updateWatches();
    PlatformErrorCode closeHandles(const char *sourceFile, const char *destinationFile, int sourceFD, int destinationFD, PlatformErrorCode code);

public:
    explicit PlatformLinux()
        : IPlatformState(sizeof(PlatformLinux)) {
    }

    [[nodiscard]] xcb_connection_t* getConnection() const {return connection;}
    xcb_window_t& getWindow() {return window;}

    void printConsoleMessage(const char* message, unsigned char color) override;
    void printConsoleError(const char* message, unsigned char color) override;
    double getAbsoluteTime() override;
    bool processMessages() override;
    void getRequiredExtensions(DynamicArray<const char *> &extensions) override;
    void ff_sleep(unsigned long ms) override;

    bool initialize(const String &applicationName, int x, int y, int width, int height) override;

    void shutdown() override;
    void * allocate(const unsigned long size, bool align) override;
    void freeMemory(void *memory, bool align) override;
    void clear(void *memory, const unsigned long size) override;
    int getProcessorCount() override;
    bool createThread(ThreadFunction threadFunction, void* params, bool autoDetach, Thread& outThread) override;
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
    bool loadLibrary(String name, PluginLibrary &outContext) override;
    bool unloadLibrary(PluginLibrary &library) override;
    const char * getLibraryExtension() override;
    bool registerFileWatch(const char *path, unsigned &outId) override;
    bool unregisterFileWatch(unsigned id) override;
    PlatformErrorCode copyFile(const char *source, const char *destination, bool overwrite) override;
};

#endif