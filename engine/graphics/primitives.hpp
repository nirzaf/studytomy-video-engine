#pragma once

#include "engine/core/types.hpp"
#include "engine/typography/text_block.hpp"
#include "raylib.h"
#include <string>

namespace studytomy {

Color ToRaylibColor(Rgba c);

/// Draws a rounded card with fill and optional border.
void DrawRoundedCard(Rectangle rect, float roundness, Rgba fill, Rgba border, float borderThickness = 2.0f);

/// Draws a horizontal gradient rectangle (for highlights/illustrations only).
void DrawGradientRectH(Rectangle rect, Rgba leftColor, Rgba rightColor);

/// Draws a smooth gradient sector fan from startDeg to endDeg (degrees, math convention CCW from +X).
void DrawGradientSector(
    Vector2 center,
    float radius,
    float startDeg,
    float endDeg,
    Rgba startColor,
    Rgba endColor,
    int segments = 72
);

/// Draws a line with an arrowhead at `to`.
void DrawArrow(Vector2 from, Vector2 to, float thickness, float headLength, Rgba color);

/// Draws a dashed line between two points.
void DrawDashedLine(Vector2 from, Vector2 to, float thickness, float dashLen, float gapLen, Rgba color);

/// Draws subtle crisp White circuit-line accents on Brand Navy surfaces.
void DrawCircuitAccent(Rectangle area, float scale, std::uint8_t alpha = 48);

/// Draws the geometric Studytomy brain-circuit emblem (two logo gradients + white circuit details) and wordmark.
void DrawStudytomyBadge(Vector2 topLeft, float scale, const FontSet& fonts, bool darkSurface);

/// Draws the standard light lesson slide chrome:
/// Warm White (#FFF7EE) background, Brand Navy (#00304B) top header with White title + circuit lines,
/// thin Orange->Red highlight rule, and clean footer with Studytomy wordmark + progress bar.
void DrawSlideChrome(
    int width,
    int height,
    const FontSet& fonts,
    const std::string& lessonTitle,
    const std::string& sceneTitle,
    const std::string& subjectYear,
    float overallProgress
);

} // namespace studytomy
