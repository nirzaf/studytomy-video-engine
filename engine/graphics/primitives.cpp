#include "engine/graphics/primitives.hpp"
#include "engine/core/brand_theme.hpp"
#include "rlgl.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace studytomy {

Color ToRaylibColor(Rgba c) {
    return Color{c.r, c.g, c.b, c.a};
}

void DrawRoundedCard(Rectangle rect, float roundness, Rgba fill, Rgba border, float borderThickness) {
    DrawRectangleRounded(rect, roundness, 12, ToRaylibColor(fill));
    if (borderThickness > 0.0f && border.a > 0) {
        DrawRectangleRoundedLinesEx(rect, roundness, 12, borderThickness, ToRaylibColor(border));
    }
}

void DrawGradientRectH(Rectangle rect, Rgba leftColor, Rgba rightColor) {
    DrawRectangleGradientH(
        static_cast<int>(std::lround(rect.x)),
        static_cast<int>(std::lround(rect.y)),
        static_cast<int>(std::lround(rect.width)),
        static_cast<int>(std::lround(rect.height)),
        ToRaylibColor(leftColor),
        ToRaylibColor(rightColor)
    );
}

void DrawGradientSector(
    Vector2 center,
    float radius,
    float startDeg,
    float endDeg,
    Rgba startColor,
    Rgba endColor,
    int segments
) {
    if (std::abs(endDeg - startDeg) < 0.05f || radius <= 0.0f) {
        return;
    }
    const int steps = std::max(4, segments);
    const float degToRad = std::numbers::pi_v<float> / 180.0f;

    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < steps; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(steps);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(steps);
        const float a0 = (startDeg + (endDeg - startDeg) * t0) * degToRad;
        const float a1 = (startDeg + (endDeg - startDeg) * t1) * degToRad;

        const Vector2 p0{center.x + radius * std::cos(a0), center.y - radius * std::sin(a0)};
        const Vector2 p1{center.x + radius * std::cos(a1), center.y - radius * std::sin(a1)};

        const Rgba c0 = brand::LerpRgba(startColor, endColor, t0);
        const Rgba c1 = brand::LerpRgba(startColor, endColor, t1);

        // Render CCW in screen space (y down) so culling never drops the triangle
        rlColor4ub(c0.r, c0.g, c0.b, c0.a);
        rlVertex2f(center.x, center.y);
        rlColor4ub(c0.r, c0.g, c0.b, c0.a);
        rlVertex2f(p0.x, p0.y);
        rlColor4ub(c1.r, c1.g, c1.b, c1.a);
        rlVertex2f(p1.x, p1.y);

        rlColor4ub(c0.r, c0.g, c0.b, c0.a);
        rlVertex2f(center.x, center.y);
        rlColor4ub(c1.r, c1.g, c1.b, c1.a);
        rlVertex2f(p1.x, p1.y);
        rlColor4ub(c0.r, c0.g, c0.b, c0.a);
        rlVertex2f(p0.x, p0.y);
    }
    rlEnd();
}

void DrawArrow(Vector2 from, Vector2 to, float thickness, float headLength, Rgba color) {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float len = std::hypot(dx, dy);
    if (len < 1e-3f) {
        return;
    }
    const float ux = dx / len;
    const float uy = dy / len;
    const float px = -uy;
    const float py = ux;

    const float clampedHead = std::min(headLength, len * 0.45f);
    const Vector2 shaftEnd{to.x - ux * clampedHead * 0.75f, to.y - uy * clampedHead * 0.75f};
    const Color rc = ToRaylibColor(color);

    DrawLineEx(from, shaftEnd, thickness, rc);
    const Vector2 leftWing{
        to.x - ux * clampedHead + px * clampedHead * 0.52f,
        to.y - uy * clampedHead + py * clampedHead * 0.52f
    };
    const Vector2 rightWing{
        to.x - ux * clampedHead - px * clampedHead * 0.52f,
        to.y - uy * clampedHead - py * clampedHead * 0.52f
    };
    DrawTriangle(to, leftWing, rightWing, rc);
    DrawTriangle(to, rightWing, leftWing, rc);
}

void DrawDashedLine(Vector2 from, Vector2 to, float thickness, float dashLen, float gapLen, Rgba color) {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float totalLen = std::hypot(dx, dy);
    if (totalLen < 1e-3f) {
        return;
    }
    const float ux = dx / totalLen;
    const float uy = dy / totalLen;
    const Color rc = ToRaylibColor(color);

    float pos = 0.0f;
    while (pos < totalLen) {
        const float segEnd = std::min(pos + dashLen, totalLen);
        const Vector2 p0{from.x + ux * pos, from.y + uy * pos};
        const Vector2 p1{from.x + ux * segEnd, from.y + uy * segEnd};
        DrawLineEx(p0, p1, thickness, rc);
        pos += dashLen + gapLen;
    }
}

void DrawCircuitAccent(Rectangle area, float scale, std::uint8_t alpha) {
    const Color lineCol = ToRaylibColor(brand::WithAlpha(brand::PURE_WHITE, alpha));
    const Color nodeFill = ToRaylibColor(brand::WithAlpha(brand::PURE_WHITE, static_cast<std::uint8_t>(std::min<int>(255, alpha + 35))));
    const float lw = std::max(1.5f, 2.5f * scale);
    const float r = std::max(3.0f, 5.5f * scale);

    // Right-side stylized circuit traces
    const float x0 = area.x + area.width * 0.72f;
    const float x1 = area.x + area.width * 0.84f;
    const float x2 = area.x + area.width * 0.94f;
    const float y0 = area.y + area.height * 0.28f;
    const float y1 = area.y + area.height * 0.52f;
    const float y2 = area.y + area.height * 0.76f;

    DrawLineEx({x0, y0}, {x1, y0}, lw, lineCol);
    DrawLineEx({x1, y0}, {x1 + 28.0f * scale, y1}, lw, lineCol);
    DrawLineEx({x1 + 28.0f * scale, y1}, {x2, y1}, lw, lineCol);

    DrawLineEx({x0 + 40.0f * scale, y2}, {x1 + 10.0f * scale, y2}, lw, lineCol);
    DrawLineEx({x1 + 10.0f * scale, y2}, {x2 - 20.0f * scale, y1 + 30.0f * scale}, lw, lineCol);

    DrawCircleV({x0, y0}, r, nodeFill);
    DrawCircleV({x2, y1}, r, nodeFill);
    DrawCircleV({x0 + 40.0f * scale, y2}, r, nodeFill);
    DrawCircleV({x2 - 20.0f * scale, y1 + 30.0f * scale}, r, nodeFill);
}

void DrawStudytomyBadge(Vector2 topLeft, float scale, const FontSet& fonts, bool darkSurface) {
    const float iconSize = 36.0f * scale;
    const Vector2 center{topLeft.x + iconSize * 0.5f, topLeft.y + iconSize * 0.5f};

    // Left lobe: Navy (#003049) -> Red (#D52928) gradient circle segment
    DrawGradientSector(center, iconSize * 0.48f, 90.0f, 270.0f, brand::NAVY_GRADIENT_START, brand::BRAND_RED, 24);
    // Right lobe: Orange (#F47F20) -> Red (#D52928) gradient circle segment
    DrawGradientSector(center, iconSize * 0.48f, -90.0f, 90.0f, brand::BRAND_ORANGE, brand::BRAND_RED, 24);

    // Crisp White (#FFFFFF) circuit lines inside the brain emblem
    const Color circuitWhite = ToRaylibColor(brand::PURE_WHITE);
    const float lw = std::max(1.2f, 2.0f * scale);
    DrawLineEx({center.x, center.y - iconSize * 0.36f}, {center.x, center.y + iconSize * 0.36f}, lw, circuitWhite);
    DrawLineEx({center.x - iconSize * 0.25f, center.y - iconSize * 0.12f}, {center.x, center.y - iconSize * 0.02f}, lw, circuitWhite);
    DrawLineEx({center.x + iconSize * 0.24f, center.y + iconSize * 0.12f}, {center.x, center.y + iconSize * 0.02f}, lw, circuitWhite);
    DrawCircleV({center.x - iconSize * 0.26f, center.y - iconSize * 0.13f}, 2.6f * scale, circuitWhite);
    DrawCircleV({center.x + iconSize * 0.25f, center.y + iconSize * 0.13f}, 2.6f * scale, circuitWhite);

    const Rgba wordColor = darkSurface ? brand::PURE_WHITE : brand::BRAND_NAVY;
    DrawAlignedText(
        fonts.bold,
        "Studytomy",
        Rectangle{topLeft.x + iconSize + 10.0f * scale, topLeft.y + 3.0f * scale, 280.0f * scale, iconSize},
        26.0f * scale,
        wordColor,
        TextAlign::Left
    );
}

void DrawSlideChrome(
    int width,
    int height,
    const FontSet& fonts,
    const std::string& lessonTitle,
    const std::string& sceneTitle,
    const std::string& subjectYear,
    float overallProgress
) {
    const float scale = static_cast<float>(width) / 1920.0f;
    const float w = static_cast<float>(width);
    const float h = static_cast<float>(height);
    const float headerH = 112.0f * scale;
    const float ruleH = 6.0f * scale;
    const float footerH = 68.0f * scale;
    const float marginX = 72.0f * scale;

    // 1. Warm White (#FFF7EE) main lesson background
    ClearBackground(ToRaylibColor(brand::WARM_WHITE));

    // 2. Top Brand Navy (#00304B) header bar with subtle White circuit lines
    DrawRectangle(0, 0, width, static_cast<int>(std::lround(headerH)), ToRaylibColor(brand::BRAND_NAVY));
    DrawCircuitAccent(Rectangle{0.0f, 0.0f, w, headerH}, scale * 0.85f, 38);

    // 3. Thin Orange -> Red highlight rule under header
    DrawGradientRectH(Rectangle{0.0f, headerH, w, ruleH}, brand::BRAND_ORANGE, brand::BRAND_RED);

    // Header text (White #FFFFFF on Brand Navy)
    const std::string displayHeading = sceneTitle.empty() ? lessonTitle : sceneTitle;
    DrawAlignedText(
        fonts.bold,
        displayHeading,
        Rectangle{marginX, 24.0f * scale, w * 0.65f, 52.0f * scale},
        42.0f * scale,
        brand::PURE_WHITE,
        TextAlign::Left
    );
    if (!subjectYear.empty()) {
        const float pillW = 350.0f * scale;
        const float pillH = 44.0f * scale;
        const Rectangle pill{w - marginX - pillW, 34.0f * scale, pillW, pillH};
        DrawRoundedCard(pill, 0.45f, brand::NAVY_SECONDARY, brand::WithAlpha(brand::PURE_WHITE, 90), 1.5f * scale);
        DrawAlignedText(
            fonts.regular,
            subjectYear,
            Rectangle{pill.x + 12.0f * scale, pill.y + 9.0f * scale, pill.width - 24.0f * scale, 28.0f * scale},
            24.0f * scale,
            brand::PURE_WHITE,
            TextAlign::Center
        );
    }

    // 4. Footer on Warm White (#FFF7EE)
    const float footerY = h - footerH;
    DrawLineEx(
        Vector2{marginX, footerY},
        Vector2{w - marginX, footerY},
        1.5f * scale,
        ToRaylibColor(brand::WithAlpha(brand::BRAND_NAVY, 40))
    );

    DrawStudytomyBadge(Vector2{marginX, footerY + 15.0f * scale}, scale * 0.95f, fonts, false);

    // Progress bar in footer
    const float barW = 360.0f * scale;
    const float barH = 10.0f * scale;
    const float barX = w - marginX - barW;
    const float barY = footerY + (footerH - barH) * 0.5f;
    DrawRoundedCard(Rectangle{barX, barY, barW, barH}, 0.5f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 60), 1.0f);
    const float fillW = std::clamp(overallProgress, 0.0f, 1.0f) * barW;
    if (fillW > 2.0f) {
        DrawGradientRectH(Rectangle{barX, barY, fillW, barH}, brand::BRAND_ORANGE, brand::BRAND_RED);
    }
}

} // namespace studytomy
