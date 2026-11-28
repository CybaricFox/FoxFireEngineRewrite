//
// Created by cmorg on 10/31/2026.
//

#pragma once
#include "../UserInterface/UIText.h"
#include "src/modules/engine/Library/AssetMap.h"
#include "src/modules/engine/Library/String.h"
#include "src/modules/engine/Resources/EngineResourceTypes.h"
#include "src/modules/engine/Resources/FontTypes.h"
#include "foxfire_export.h"

/**
 *  @file FontSystem.h
 *  @layer Engine
 *  @module UserInterface
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 10/31/2026
 *
 *  @copyright (c) 2026
 */

struct BitmapFontData {
    Resource loadedResource{};
    BitmapFontResourceData* resourceData = nullptr;
};

struct SystemFontVariantData {
    DynamicArray<int> codepoints{};
    float scale = 0;
};

struct SystemFontData;

class FOXFIRE_API FontSystem final : public ISystem {
private:
    FontSystemConfig config{};
    AssetMap<BitmapFontData> bitmapFonts{};

    bool loadSystemFont(const SystemFontConfig& newConfig);
    bool loadBitmapFont(const BitmapFontConfig& newConfig);
    bool setupFontData(FontData& font) const;
    void cleanupFontData(FontData& font) const;
    bool createSystemFontVariant(const SystemFontData &font, unsigned short size, const String &fontName, FontData &outVariant);
    bool rebuildSystemFontVariantAtlas(const SystemFontData& font, FontData& variant);
    bool verifySystemFontVariantSize(const SystemFontData &font, FontData &variant, const String &text);

public:
    explicit FontSystem(const ULong size)
        : ISystem(size) {
    }
    bool initializeSystem(ISystemConfig* newConfig) override;
    void shutdownSystem() override;

    bool acquireFont(const String &fontName, unsigned short fontSize, UIText& text);
    bool releaseFont(UIText &text);

    /**
     * @brief Verifies that a system font has all characters in the given string.
     * @param font The font to check.
     * @param text The string to check.
     * @return
     */
    bool verifyAtlas(FontData &font, const String &text);
};