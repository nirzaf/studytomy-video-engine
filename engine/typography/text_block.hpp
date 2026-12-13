#pragma once

#include "engine/core/types.hpp"
#include "raylib.h"
#include <string>
#include <vector>

namespace studytomy {

enum class TextAlign {
    Left,
    Center,
    Right
};

struct FontSet {
    Font regular{};
    Font bold{};
    bool regularLoaded{false};
    bool boldLoaded{false};
};

/// Loads regular and bold TrueType fonts with OS fallbacks, or falls back to raylib default font.
FontSet LoadEngineFonts(const std::string& regularPath = "", const std::string& boldPath = "", int baseSize = 64);

/// Unloads fonts owned by FontSet.
void UnloadEngineFonts(FontSet& fonts);

/// Measures text width/height using raylib's Font.
Vector2 MeasureEngineText(const Font& font, const std::string& text, float fontSize, float spacing = 1.0f);

/// Draws single-line aligned text.
void DrawAlignedText(
    const Font& font,
    const std::string& text,
    Rectangle bounds,
    float fontSize,
    Rgba color,
    TextAlign align = TextAlign::Left,
    float spacing = 1.0f
);

/// Word-wraps and draws text inside bounds, returning total height consumed.
float DrawWrappedText(
    const Font& font,
    const std::string& text,
    Rectangle bounds,
    float fontSize,
    float lineHeightRatio,
    Rgba color,
    TextAlign align = TextAlign::Left,
    float spacing = 1.0f
);

} // namespace studytomy
