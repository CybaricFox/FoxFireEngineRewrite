//
// Created by cmorg on 6/30/2026.
//

#include "Platform.h"
#include "src/defines.h"

#include <iostream>
#include <ostream>

#include "src/modules/engine/Memory/DynamicArray.h"
#include "../Input/EngineEvents.h"

#include "Platforms/PlatformLinux.h"
#include "Platforms/PlatformWindows.h"

IPlatformState* Platform::platformState = nullptr;


void Platform::processInputs() const {
    platformState->processInputs(*inputSystemRef);
}

bool Platform::loadLibrary(const String &name, PluginLibrary &outLibrary) {
    return platformState->loadLibrary(name, outLibrary);
}

bool Platform::unloadLibrary(PluginLibrary &library) {
    return platformState->unloadLibrary(library);
}

bool Platform::initializeSystem(ISystemConfig *config) {
    if (!platformState) return false;

    PlatformConfig& newConfig = *reinterpret_cast<PlatformConfig *>(config);

    inputSystemRef = SystemManager::getSystem<InputSystem>(SYSTEM_TYPE_INPUT);

    return platformState->initialize(newConfig.applicationName, newConfig.x, newConfig.y, newConfig.width, newConfig.height);
}

void Platform::setPlatform() {
#if FOXFIRE_PLATFORM_WINDOWS == 1
    platformState = new PlatformWindows{};
#endif
#if FOXFIRE_PLATFORM_LINUX == 1
    platformState = new PlatformLinux{};
#endif
}

void Platform::ff_sleep(const unsigned long ms) {
    platformState->ff_sleep(ms);
}

void Platform::getRequiredExtensions(DynamicArray<const char*>& extensions) {
    platformState->getRequiredExtensions(extensions);
}

const char * Platform::getLibraryExtension() {
    return platformState->getLibraryExtension();
}

void* Platform::platform_allocate(const unsigned long size, bool align) {
    return platformState->allocate(size, align);
}

void Platform::platform_free(void *memory, bool align) {
    platformState->freeMemory(memory, align);
}

void Platform::platform_clear(void *memory, const unsigned long size) {
    platformState->clear(memory, size);
}

bool Platform::createMutex(Mutex &mutex) {
    return platformState->createMutex(mutex);
}

void Platform::destroyMutex(Mutex &mutex) {
    platformState->destroyMutex(mutex);
}

bool Platform::lockMutex(Mutex &mutex) {
    return platformState->lockMutex(mutex);
}

bool Platform::unlockMutex(Mutex &mutex) {
    return platformState->unlockMutex(mutex);
}

bool Platform::registerFileWatch(const char *path, unsigned int &outId) {
    return platformState->registerFileWatch(path, outId);
}

bool Platform::unregisterFileWatch(const unsigned int id) {
    return platformState->unregisterFileWatch(id);
}

PlatformErrorCode Platform::copyFile(const char *source, const char *destination, const bool overwrite) {
    return platformState->copyFile(source, destination, overwrite);
}

void Platform::printConsoleMessage(const char* message, const unsigned char color) {
    platformState->printConsoleMessage(message, color);
}

void Platform::printConsoleError(const char* message, const unsigned char color) {
    platformState->printConsoleError(message, color);
}

double Platform::getAbsoluteTime() {
    return platformState->getAbsoluteTime();
}

void Platform::shutdownSystem() {
    platformState->shutdown();
}

//Tells the platform to process the windows messages to OS.
bool Platform::processMessages() {
    return platformState->processMessages();
}