//
// Created by cmorg on 8/7/2026.
//

#pragma once
#include "IBackendShader.h"
#include "src/defines.h"
#include "src/modules/engine/Library/AssetMap.h"
#include "src/modules/engine/Memory/DynamicArray.h"
#include "src/modules/engine/Resources/EngineShaderTypes.h"
#include "foxfire_export.h"
#include "src/modules/engine/Resources/EngineTextureTypes.h"

/**
 *  @file Shader.h
 *  @layer Engine
 *  @module Renderer
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 8/7/2026
 *
 *  @copyright (c) 2026
 */

enum ShaderState {
    SHADER_STATE_NOT_CREATED,
    SHADER_STATE_NOT_INITIALIZED,
    SHADER_STATE_INITIALIZED
};

struct ShaderUniform {
    ULong offset = 0;
    unsigned short location = 0;
    unsigned short index = INVALID_ID_U16;
    unsigned short size = 0;
    unsigned char descriptorIndex = INVALID_ID_U8;
    ShaderScope scope{};
    ShaderUniformType type{};
};

struct ShaderAttribute {
    String name{};
    ShaderAttributeType type{};
    unsigned int size = 0;
};

struct ShaderAttributeConfig {
    String name{};
    unsigned char size = 0;
    ShaderAttributeType type{};
};

struct ShaderUniformConfig {
    String name{};
    unsigned short size = 0;
    unsigned int location = 0;
    ShaderUniformType type{};
    ShaderScope scope{};
};

struct ShaderConfig {
    String name{};
    CullMode cullMode = CULL_MODE_BACK;
    unsigned char attributeCount = 0;
    DynamicArray<ShaderAttributeConfig> attributes{};
    unsigned char uniformCount = 0;
    DynamicArray<ShaderUniformConfig> uniforms{};
    unsigned char stageCount = 0;
    DynamicArray<ShaderStage> stages{};
    DynamicArray<String> stageNames{};
    DynamicArray<String> stageFileNames{};
    bool bDepthTest = false;
    bool bDepthWrite = false;
};

class FOXFIRE_API Shader {
private:
    unsigned int id = INVALID_ID_U32;
    String name{};
    ULong requiredAlignment = 0;
    ULong globalSize = 0;
    ULong globalStride = 0;
    ULong globalOffset = 0;
    ULong instanceSize = 0;
    ULong instanceStride = 0;
    ULong pushConstantSize = 0;
    ULong pushConstantStride = 0;
    DynamicArray<TextureMap*> globalTextureMaps{};
    unsigned char instanceTextureCount = 0;
    ShaderScope boundScope{};
    unsigned int boundInstanceId = INVALID_ID_U32;
    unsigned int boundOffset = 0;
    AssetMap<ShaderUniform> uniforms{};
    DynamicArray<ShaderAttribute> attributes{};
    ShaderState state{};
    unsigned char pushConstantRangeCount = 0;
    MemoryRange pushConstantRanges[32]{};
    unsigned short attributeStride = 0;
    ULong frameNumber = INVALID_ID_U64;
    int flags{};

    IBackendShader* backendShader = nullptr;

public:
    [[nodiscard]] IBackendShader* getBackendShader() const {return backendShader;}
    [[nodiscard]] String const& getName() const { return name; }
    [[nodiscard]] DynamicArray<ShaderAttribute> const& getAttributes() const { return attributes; }
    ShaderAttribute& getAttribute(const unsigned int index) {return attributes[index];}
    DynamicArray<ShaderUniform*> getUniforms() {return uniforms.getAssetsAsArray();}
    [[nodiscard]] unsigned short getAttributeStride() const {return attributeStride;}
    [[nodiscard]] unsigned int getAttributeCount() const {return attributes.getLength();}
    [[nodiscard]] unsigned char getPushConstantRangeCount() const {return pushConstantRangeCount;}
    MemoryRange* getPushConstantRanges() {return pushConstantRanges;}
    [[nodiscard]] ULong getGlobalStride() const {return globalStride;}
    [[nodiscard]] ULong getInstanceStride() const {return instanceStride;}
    [[nodiscard]] ULong& getGlobalOffset() {return globalOffset;}
    [[nodiscard]] unsigned int getBoundInstanceId() const {return boundInstanceId;}
    Texture& getUniformTexture(const unsigned short location) {return *globalTextureMaps[location]->texture;}
    [[nodiscard]] unsigned int getBoundOffset() const {return boundOffset;}
    [[nodiscard]] unsigned char getInstanceTextureCount() const {return instanceTextureCount;}
    [[nodiscard]] unsigned int getId() const {return id;}
    unsigned int getUniformIndex(const String &uniformName){return uniforms.getAssetIndex(uniformName);}
    ShaderUniform& getUniform(const unsigned int index){return *uniforms.getAssetAtIndex(index);}
    [[nodiscard]] ShaderScope getBoundScope() const {return boundScope;}
    void increaseAttributeStride(const unsigned short stride) {attributeStride += stride;}
    [[nodiscard]] ULong getGlobalTextureCount() const {return globalTextureMaps.getLength();}
    [[nodiscard]] unsigned int getUniformCount() const {return uniforms.getAssetCount();}
    [[nodiscard]] ULong getGlobalSize() const {return globalSize;}
    [[nodiscard]] ULong getInstanceSize() const {return instanceSize;}
    [[nodiscard]] ULong getPushConstantSize() const {return pushConstantSize;}
    [[nodiscard]] ShaderState getState() const {return state;}
    [[nodiscard]] ULong getFrameNumber() const {return frameNumber;}
    int getFlags() const {return flags;}

    template<typename T>
    requires std::derived_from<T, IBackendShader>
    T* getBackendShader() const {return reinterpret_cast<T*>(backendShader);}

    void setBackendShader(IBackendShader* shader) {backendShader = shader;}
    void setRequiredAlignment(const ULong value) {requiredAlignment = value;}
    void setBoundOffset(const unsigned int value) {boundOffset = value;}
    void setBoundInstanceId(const unsigned int value) {boundInstanceId = value;}
    void setUniformTexture(const unsigned short location, Texture& texture) {globalTextureMaps[location]->texture = &texture;}
    void setState(const ShaderState newState) {state = newState;}
    void addAttribute(const ShaderAttribute& attribute) {attributes.push(attribute);}
    void addGlobalTextureMap(TextureMap* map) {globalTextureMaps.push(map);}
    void incrementInstanceTextureCount() {++instanceTextureCount;}
    void increaseGlobalSize(const unsigned int size) {globalSize += size;}
    void increaseInstanceSize(const unsigned int size) {instanceSize += size;}
    void setFrameNumber(const ULong value) {frameNumber = value;}
    void setFlags(const int newFlags) {flags = newFlags;}

    void setGlobalStride();
    void setInstanceStride();
    bool initializeShader(const ShaderConfig &config, unsigned int newId);
    ShaderUniform* createUniform(const String &uniformName, bool autoRelease);
    void setPushConstantRange(MemoryRange range);
    bool isUniformNameValid(const String &uniformName);
    void clearName() const;
    void setTextureMap(unsigned int index, TextureMap* map);
    void destroyTextureMaps();
    void ensureAttributeAlignment();

};