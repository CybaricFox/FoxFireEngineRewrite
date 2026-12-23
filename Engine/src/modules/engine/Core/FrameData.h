//
// Created by cmorg on 12/22/2026.
//

#pragma once
#include "src/modules/engine/Memory/LinearAllocator.h"

struct FrameData {
    /** @brief time since last frame **/
    float deltaTime = 0;
    /** @brief total time the application has been running **/
    double totalTime = 0;
    LinearAllocator* frameAllocator = nullptr;
    unsigned int drawCount = 0;

    void* applicationFrameData = nullptr;
};
