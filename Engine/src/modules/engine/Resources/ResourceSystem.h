/**
*   @file ResourceSystem.h
 *  @layer Engine
 *  @module Resources
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 08-05-2026
 *
 *  @copyright (c) 2026
 */

#pragma once
#include "IResourceLoader.h"
#include "src/modules/engine/Memory/DynamicArray.h"
#include "foxfire_export.h"

struct ResourceSystemConfig : ISystemConfig{
    String path{};
    unsigned int initialCapacity = 0;
};

/**
 * @brief Controls resource loading and management
 */
class FOXFIRE_API ResourceSystem final : public ISystem{
private:
    /** @brief The relative path to the Assets folder */
    String assetsPath;
    /** @brief An array of loaders */
    DynamicArray<IResourceLoader*> loaders{};

    bool registerLoader(IResourceLoader *loader);

public:
    explicit ResourceSystem(const ULong size)
        : ISystem(size) {
    }
    bool initializeSystem(ISystemConfig* config) override;
    void shutdownSystem() override;

    String getAssetPath() {return assetsPath;}

    bool load(const String &name, ResourceType type, Resource &outResource, ILoaderParameters *params = nullptr);
    bool loadCustom(const String &name, const String &type, Resource &outResource, ILoaderParameters *params = nullptr);
    void unload(Resource& resource);
};
