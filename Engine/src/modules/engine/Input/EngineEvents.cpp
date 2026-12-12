//
// Created by cmorg on 7/1/2026.
//

#include "EngineEvents.h"

#include <cstring>
#include <functional>

#include "src/modules/engine/Memory/DynamicArray.h"

bool EngineEvents::initializeSystem(ISystemConfig* config) {
    subscribers.initialize(MAX_EVENT);
    for (int i = 0; i < MAX_EVENT; i++) {
        subscribers.emplace();
        subscribers[i].initialize();
    }

    return true;
}

void EngineEvents::shutdownSystem() {
    for (int i = 0; i < MAX_EVENT; i++) {
        subscribers[i].shutdown();
    }
    subscribers.shutdown();
}

void EngineEvents::closeApplication() {
    callEvent(QUIT, EngineEventContext{});
}

void EngineEvents::resizeApplication(const EngineEventContext &context) {
    callEvent(RESIZED, context);
}

void EngineEvents::subscribe(const EngineEventCode code, const std::function<void(EngineEventContext)>& function, const String& id, Keys key) {
    if (key == MAX_KEYS) {
        subscribers[code].emplace(id, function);
    } else {
        subscribers[code].emplace(id, function, key);
    }
}

void EngineEvents::unsubscribe(const EngineEventCode code, const String& id) {
    DynamicArray<EngineEventCallback>& event = subscribers[code];

    unsigned long index = -1;
    for (unsigned long i = 0; i < event.getLength(); ++i) {
        if (strcmp(event[i].id.getAsCharString(), id.getAsCharString()) == 0) {
            index = i;
            break;
        }
    }
    if (index != -1) {
        event.pop(index);
    }
}

void EngineEvents::callEvent(const EngineEventCode code, const EngineEventContext &context) {
    for (const auto& event = subscribers[code]; const EngineEventCallback& callback : event) {
        if (callback.expectedKey == MAX_KEYS || callback.expectedKey == context.key) {
            callback.function(context);
        }
    }
}

void EngineEvents::callEvent(const EngineEventCode code) {
    for (const auto& event = subscribers[code]; const EngineEventCallback& callback : event) {
        if (callback.expectedKey == MAX_KEYS) {
            callback.function({});
        }
    }
}
