//
// Created by cmorg on 11/24/2026.
//

#pragma once

#include "FrameData.h"
#include "src/defines.h"

/**
 *  @file ISystem.h
 *  @layer Engine
 *  @module Core
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 11/24/2026
 *
 *  @copyright (c) 2026
 */

#define MAX_SYSTEM_TYPE_COUNT 512

enum SystemType {
    SYSTEM_TYPE_MEMORY = 1,
    SYSTEM_TYPE_EVENTS,
    SYSTEM_TYPE_INPUT,
    SYSTEM_TYPE_PLATFORM,
    SYSTEM_TYPE_RESOURCE,
    SYSTEM_TYPE_VARS,
    SYSTEM_TYPE_RENDER,
    SYSTEM_TYPE_SHADER,
    SYSTEM_TYPE_CONSOLE,
    SYSTEM_TYPE_JOB,
    SYSTEM_TYPE_ECS,
    SYSTEM_TYPE_CAMERA,
    SYSTEM_TYPE_TEXTURE,
    SYSTEM_TYPE_RENDER_VIEW,
    SYSTEM_TYPE_MATERIAL,
    SYSTEM_TYPE_GEOMETRY,
    SYSTEM_TYPE_FONT,
    SYSTEM_TYPE_LIGHT,
    SYSTEM_TYPE_ENGINE_MAX = 255,
    SYSTEM_TYPE_MAX_CUSTOM = MAX_SYSTEM_TYPE_COUNT,
    SYSTEM_TYPE_MAX = SYSTEM_TYPE_MAX_CUSTOM
};

struct ISystemConfig {};

class ISystem {
private:
    ULong systemSize = 0;

public:
    explicit ISystem(const ULong size) {systemSize = size;}
    virtual ~ISystem() = default;

    [[nodiscard]] ULong getSystemSize() const {return systemSize;}

    virtual bool initializeSystem(ISystemConfig* systemConfig) = 0;
    virtual void shutdownSystem() = 0;
    virtual bool updateSystem(FrameData& frameData) {return true;}
};