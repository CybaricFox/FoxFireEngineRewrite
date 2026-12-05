//
// Created by cmorg on 11/30/2026.
//

#pragma once

#include "foxfire_export.h"

/**
 *  @file IPlugin.h
 *  @layer 
 *  @module
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 11/30/2026
 *
 *  @copyright (c) 2026
 */

class FOXFIRE_API IPlugin {
public:
    virtual ~IPlugin() = default;
    virtual void load() = 0;
};