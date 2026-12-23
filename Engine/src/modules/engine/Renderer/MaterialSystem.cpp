//
// Created by cmorg on 8/1/2026.
//

#include "MaterialSystem.h"

#include "TextureSystem.h"
#include "src/modules/engine/ECS/Engine_Components/PointLight.h"
#include "src/modules/engine/ECS/Engine_ECS_Systems/LightSystem.h"
#include "src/modules/engine/Resources/ResourceSystem.h"

bool MaterialSystem::createDefaultMaterial() {
    defaultMaterial = Material{};
    defaultMaterial.name = DEFAULT_MATERIAL_NAME;
    defaultMaterial.diffuseColor = oneVector4f();
    defaultMaterial.diffuseMap.use = TEXTURE_USE_MAP_DIFFUSE;
    defaultMaterial.diffuseMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultDiffuseTexture();
    defaultMaterial.specularMap.use = TEXTURE_USE_MAP_SPECULAR;
    defaultMaterial.specularMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultSpecularTexture();
    defaultMaterial.normalMap.use = TEXTURE_USE_MAP_NORMAL;
    defaultMaterial.normalMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultNormalTexture();

    TextureMap* maps[3]{&defaultMaterial.diffuseMap, &defaultMaterial.specularMap, &defaultMaterial.normalMap};
    const Shader* shader = shaderSystem->getShader("Fox_Fire_Material_Shader");
    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireInstanceResources(*shader, defaultMaterial.internalId, maps)) {
        Logger::logFatal("Failed to acquire resources for the default material.");
        return false;
    }

    defaultMaterial.shaderId = shader->getId();

    return true;
}

bool MaterialSystem::loadMaterial(const MaterialResourceData &newConfig, Material &material) const {
    material = Material{};
    material.name = newConfig.name;
    material.shaderId = shaderSystem->getId(newConfig.shaderName);
    material.diffuseColor = newConfig.diffuseColor;
    material.shine = newConfig.shine;

    material.diffuseMap.filterMin = TEXTURE_FILTER_BILINEAR;
    material.diffuseMap.filterMag = TEXTURE_FILTER_BILINEAR;
    material.diffuseMap.repeatU = TEXTURE_REPEAT;
    material.diffuseMap.repeatV = TEXTURE_REPEAT;
    material.diffuseMap.repeatW = TEXTURE_REPEAT;
    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireTextureMapResources(material.diffuseMap)) {
        Logger::logError("Failed to acquire resources for a materials diffuse map.");
        return false;
    }

    if (!newConfig.diffuseName.isEmpty()) {
        material.diffuseMap.use = TEXTURE_USE_MAP_DIFFUSE;
        material.diffuseMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->acquireTexture(true, false, newConfig.diffuseName, TEXTURE_USE_MAP_DIFFUSE);
        if (material.diffuseMap.texture == nullptr) {
            Logger::logWarn("Unable to load texture: " + newConfig.name + " for material: " + material.name);
            material.diffuseMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultDiffuseTexture();
        }
    } else {
        material.diffuseMap.use = TEXTURE_USE_UNKNOWN;
        material.diffuseMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultDiffuseTexture();
    }

    material.specularMap.filterMin = TEXTURE_FILTER_BILINEAR;
    material.specularMap.filterMag = TEXTURE_FILTER_BILINEAR;
    material.specularMap.repeatU = TEXTURE_REPEAT;
    material.specularMap.repeatV = TEXTURE_REPEAT;
    material.specularMap.repeatW = TEXTURE_REPEAT;
    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireTextureMapResources(material.specularMap)) {
        Logger::logError("Failed to acquire resources for a materials specular map.");
        return false;
    }

    if (!newConfig.specularName.isEmpty()) {
        material.specularMap.use = TEXTURE_USE_MAP_SPECULAR;
        material.specularMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->acquireTexture(true, false, newConfig.specularName, TEXTURE_USE_MAP_SPECULAR);
        if (material.specularMap.texture == nullptr) {
            Logger::logWarn("Unable to load texture: " + newConfig.name + " for material: " + material.name);
            material.specularMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultSpecularTexture();
        }
    } else {
        material.specularMap.use = TEXTURE_USE_UNKNOWN;
        material.specularMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultSpecularTexture();;
    }

    material.normalMap.filterMin = TEXTURE_FILTER_BILINEAR;
    material.normalMap.filterMag = TEXTURE_FILTER_BILINEAR;
    material.normalMap.repeatU = TEXTURE_REPEAT;
    material.normalMap.repeatV = TEXTURE_REPEAT;
    material.normalMap.repeatW = TEXTURE_REPEAT;
    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireTextureMapResources(material.normalMap)) {
        Logger::logError("Failed to acquire resources for a materials normal map.");
        return false;
    }

    if (!newConfig.normalName.isEmpty()) {
        material.normalMap.use = TEXTURE_USE_MAP_NORMAL;
        material.normalMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->acquireTexture(true, false, newConfig.normalName, TEXTURE_USE_MAP_NORMAL);
        if (material.normalMap.texture == nullptr) {
            Logger::logWarn("Unable to load texture: " + newConfig.name + " for material: " + material.name);
            material.normalMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultNormalTexture();
        }
    } else {
        material.normalMap.use = TEXTURE_USE_UNKNOWN;
        material.normalMap.texture = &SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->getDefaultNormalTexture();;
    }

    const Shader* shader = shaderSystem->getShader(newConfig.shaderName);
    if (!shader) {
        Logger::logError(material.name + " was unable to load its shader: " + newConfig.shaderName);
        return false;
    }

    TextureMap* maps[3]{&material.diffuseMap, &material.specularMap, &material.normalMap};
    if (!SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->acquireInstanceResources(*shader, material.internalId, maps)) {
        Logger::logError("Failed to acquire resources for material " + material.name + "!");
        return false;
    }

    return true;
}

void MaterialSystem::destroyMaterial(Material &material) const {
    Logger::logDebug("Destroying material: " + material.name);

    if (material.shaderId != INVALID_ID_U32 && material.internalId != INVALID_ID_U32) {
        SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseInstanceResources(*shaderSystem->getShader(material.shaderId), material.internalId);
    }

    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseTextureMapResources(material.diffuseMap);
    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseTextureMapResources(material.specularMap);
    SystemManager::getSystem<RenderSystem>(SYSTEM_TYPE_RENDER)->releaseTextureMapResources(material.normalMap);

    if (material.diffuseMap.texture != nullptr) {
        SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->releaseTexture(material.diffuseMap.texture->name);
    }

    if (material.specularMap.texture != nullptr) {
        SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->releaseTexture(material.specularMap.texture->name);
    }

    if (material.normalMap.texture != nullptr) {
        SystemManager::getSystem<TextureSystem>(SYSTEM_TYPE_TEXTURE)->releaseTexture(material.normalMap.texture->name);
    }

    material = Material{};
}

bool MaterialSystem::initializeSystem(ISystemConfig *newConfig) {
    const MaterialSystemConfig& materialSystemConfig = *reinterpret_cast<MaterialSystemConfig*>(newConfig);
    shaderSystem = SystemManager::getSystem<ShaderSystem>(SYSTEM_TYPE_SHADER);
    
    if (materialSystemConfig.maxMaterialCount == 0) {
        Logger::logFatal("Material system max material count must be greater than 0!");
        return false;
    }

    config = materialSystemConfig;

    assets.initialize(config.maxMaterialCount);

    if (!createDefaultMaterial()) {
        Logger::logFatal("Failed to create default material!");
        return false;
    }

    return true;
}

void MaterialSystem::shutdownSystem() {
    for (Material* material : assets.getAssetsAsArray()) {
        if (material->id != INVALID_ID_U32) {
            destroyMaterial(*material);
        }
    }

    assets.shutdown();

    destroyMaterial(defaultMaterial);
}

Material & MaterialSystem::acquireMaterial(const String &name) {
    Resource materialResource{};
    if (!SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->load(name, RESOURCE_TYPE_MATERIAL, materialResource)) {
        Logger::logError("Failed to load material resource!");
        return defaultMaterial;
    }

    Material* material = nullptr;
    if (materialResource.data) {
        material = &acquireMaterial(*static_cast<MaterialResourceData*>(materialResource.data));
    }

    SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->unload(materialResource);

    if (!material) {
        Logger::logError("Failed to unload material resource!");
        return defaultMaterial;
    }

    return *material;
}

Material & MaterialSystem::acquireMaterial(const MaterialResourceData &newConfig) {
    if (newConfig.name == DEFAULT_MATERIAL_NAME) {
        return defaultMaterial;
    }

    if (Material* material = assets.acquireAsset(newConfig.name)) {
        return *material;
    }

    Material* material = assets.createAsset(newConfig.name, newConfig.bAutoRelease);

    if (material == nullptr) return defaultMaterial;

    if (!loadMaterial(newConfig, *material)) {
        Logger::logError("Failed to load material: " + newConfig.name);
        return defaultMaterial;
    }

    Shader* shader = shaderSystem->getShader(material->shaderId);
    if (materialShaderId == INVALID_ID_U32 && newConfig.shaderName == "Fox_Fire_Material_Shader") {
        materialShaderId = shader->getId();
        materialLocations.projection = shaderSystem->getUniformIndex(*shader, "projection");
        materialLocations.view = shaderSystem->getUniformIndex(*shader, "view");
        materialLocations.viewPosition = shaderSystem->getUniformIndex(*shader, "view_position");
        materialLocations.ambientColor = shaderSystem->getUniformIndex(*shader, "ambient_color");
        materialLocations.diffuseColor = shaderSystem->getUniformIndex(*shader, "diffuse_color");
        materialLocations.diffuseTexture = shaderSystem->getUniformIndex(*shader, "diffuse_texture");
        materialLocations.specularTexture = shaderSystem->getUniformIndex(*shader, "specular_texture");
        materialLocations.normalTexture = shaderSystem->getUniformIndex(*shader, "normal_texture");
        materialLocations.shine = shaderSystem->getUniformIndex(*shader, "shine");
        materialLocations.model = shaderSystem->getUniformIndex(*shader, "model");
        materialLocations.renderMode = shaderSystem->getUniformIndex(*shader, "mode");
        materialLocations.directionalLight = shaderSystem->getUniformIndex(*shader, "directional_light");
        materialLocations.pointLights = shaderSystem->getUniformIndex(*shader, "point_lights");
        materialLocations.pointLightCount = shaderSystem->getUniformIndex(*shader, "point_light_count");
    } else if (uiShaderId == INVALID_ID_U32 && newConfig.shaderName == "Fox_Fire_UI_Shader"){
        uiShaderId = shader->getId();
        uiShaderLocations.projection = shaderSystem->getUniformIndex(*shader, "projection");
        uiShaderLocations.view = shaderSystem->getUniformIndex(*shader, "view");
        uiShaderLocations.diffuseColor = shaderSystem->getUniformIndex(*shader, "diffuse_color");
        uiShaderLocations.diffuseTexture = shaderSystem->getUniformIndex(*shader, "diffuse_texture");
        uiShaderLocations.model = shaderSystem->getUniformIndex(*shader, "model");
    }

    if (material->generation == INVALID_ID_U32) {
        material->generation = 0;
    } else {
        material->generation++;
    }

    material->id = assets.getAssetIndex(newConfig.name);
    Logger::logDebug("Successfully created new material: " + newConfig.name);

    return *material;
}

void MaterialSystem::releaseMaterial(const String &name) {
    if (name == DEFAULT_MATERIAL_NAME) {
        Logger::logWarn("Cannot release the default material!");
        return;
    }

    Material* material = nullptr;
    if (assets.releaseAsset(name, material)) {
        destroyMaterial(*material);
    }
}

bool MaterialSystem::applyGlobal(const unsigned int shaderId, const unsigned long frameNumber, Mat4 *projection, Mat4 *view, Vector4f *ambientColor, Vector3f *viewPosition, unsigned int renderMode) const {
    Shader* shader = shaderSystem->getShader(shaderId);
    if (!shader) return false;
    if (shader->getFrameNumber() == frameNumber) return true;

    if (shaderId == materialShaderId) {
        if (!shaderSystem->setUniform(materialLocations.projection, projection)) {
            Logger::logError("Failed to apply global material.");
            return false;
        }
        if (!shaderSystem->setUniform(materialLocations.view, view)) {
            Logger::logError("Failed to apply global material.");
            return false;
        }
        if (!shaderSystem->setUniform(materialLocations.ambientColor, ambientColor)) {
            Logger::logError("Failed to apply global material.");
            return false;
        }
        if (!shaderSystem->setUniform(materialLocations.viewPosition, &viewPosition)) {
            Logger::logError("Failed to apply global material.");
            return false;
        }
        if (!shaderSystem->setUniform(materialLocations.renderMode, &renderMode)) {
            Logger::logError("Failed to apply global material.");
            return false;
        }
    } else if (shaderId == uiShaderId) {
        if (!shaderSystem->setUniform(uiShaderLocations.projection, projection)) {
            Logger::logError("Failed to apply global material.");
            return false;
        }
        if (!shaderSystem->setUniform(uiShaderLocations.view, view)) {
            Logger::logError("Failed to apply global material.");
            return false;
        }
    } else {
        Logger::logError("Invalid shader id: " + toString(shaderId));
        return false;
    }

    if (!shaderSystem->applyGlobal()) {
        Logger::logWarn("Failed to apply global material.");
        return false;
    }

    shader->setFrameNumber(frameNumber);

    return true;
}

bool MaterialSystem::applyInstance(Material &material, const bool update) const {
    if (!shaderSystem->bindInstance(material.internalId)) {
        Logger::logError("Failed to bind material.");
        return false;
    }

    if (update) {
        if (material.shaderId == materialShaderId) {
            if (!shaderSystem->setUniform(materialLocations.diffuseColor, &material.diffuseColor)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }
            if (!shaderSystem->setUniform(materialLocations.diffuseTexture, &material.diffuseMap)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }
            if (!shaderSystem->setUniform(materialLocations.specularTexture, &material.specularMap)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }
            if (!shaderSystem->setUniform(materialLocations.normalTexture, &material.normalMap)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }
            if (!shaderSystem->setUniform(materialLocations.shine, &material.shine)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }

            LightSystem& lightSystem = *SystemManager::getSystem<LightSystem>(SYSTEM_TYPE_LIGHT);

            DirectionalLight* directionalLight = lightSystem.getDirectionalLight();
            int pointLightCount = lightSystem.getPointLightCount();
            const auto pointLights = static_cast<PointLight *>(FF_Memory::ff_allocate_raw(sizeof(PointLight) * 3, ARRAY));
            lightSystem.getPointLights(pointLights);

            if (!shaderSystem->setUniform(materialLocations.directionalLight, directionalLight)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }
            if (!shaderSystem->setUniform(materialLocations.pointLights, pointLights)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }
            //Free the memory after because setUniform performs a copy.
            FF_Memory::ff_free_raw(pointLights, sizeof(PointLight) * 3, ARRAY);
            if (!shaderSystem->setUniform(materialLocations.pointLightCount, &pointLightCount)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }

        } else if (material.shaderId == uiShaderId) {
            if (!shaderSystem->setUniform(uiShaderLocations.diffuseColor, &material.diffuseColor)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }
            if (!shaderSystem->setUniform(uiShaderLocations.diffuseTexture, &material.diffuseMap)) {
                Logger::logError("Failed to apply instance material.");
                return false;
            }
        } else {
            Logger::logError("Invalid shader id: " + toString(material.shaderId));
            return false;
        }
    }

    if (!shaderSystem->applyInstance(update)) {
        Logger::logWarn("Failed to apply shader instance!");
        return false;
    }
    return true;
}

bool MaterialSystem::applyLocal(const Material &material, Mat4 *model) const {
    if (material.shaderId == materialShaderId) {
        return shaderSystem->setUniform(materialLocations.model, model);
    }
    if (material.shaderId == uiShaderId) {
        return shaderSystem->setUniform(uiShaderLocations.model, model);
    }

    Logger::logError("Invalid shader id: " + toString(material.shaderId));
    return false;
}
