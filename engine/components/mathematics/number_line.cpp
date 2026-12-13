#include "engine/components/mathematics/number_line.hpp"
#include "engine/animation/easing.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

namespace studytomy {

void RenderNumberLineScene(
    const CompiledTimeline& timeline,
    const ActiveSceneFrame& frame,
    const FontSet& fonts,
    int width,
    int height
) {
    const SceneSpec& scene = *frame.scene;
    const float scale = static_cast<float>(width) / 1920.0f;
    const float w = static_cast<float>(width);
    const float h = static_cast<float>(height);
    const float overallProgress = timeline.totalDuration > 0.0
        ? static_cast<float>((scene.startTime + frame.localTime) / timeline.totalDuration)
        : 0.0f;

    const std::string subjectYear = !timeline.subject.empty()
        ? (timeline.subject + "  •  Year " + std::to_string(timeline.year))
        : "";
    DrawSlideChrome(width, height, fonts, timeline.title, scene.title, subjectYear, overallProgress);

    const float marginX = 72.0f * scale;
    const float topY = 152.0f * scale;
    const float contentH = h - topY - 96.0f * scale;

    // Main diagram panel in Pale Blue (#E4EFF5)
    const Rectangle diagramPanel{marginX, topY, w - 2.0f * marginX, contentH * 0.64f};
    DrawRoundedCard(diagramPanel, 0.04f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 60), 2.5f * scale);

    const double minV = scene.numberLine.minValue;
    const double maxV = scene.numberLine.maxValue;
    const double span = std::max(1e-6, maxV - minV);
    const float lineLeft = diagramPanel.x + 100.0f * scale;
    const float lineRight = diagramPanel.x + diagramPanel.width - 100.0f * scale;
    const float lineY = diagramPanel.y + diagramPanel.height * 0.65f;

    auto valueToX = [&](double val) -> float {
        const float ratio = static_cast<float>((val - minV) / span);
        return lineLeft + ratio * (lineRight - lineLeft);
    };

    // Axis line with arrows on both ends in Brand Navy (#00304B)
    DrawArrow(Vector2{lineLeft + 20.0f * scale, lineY}, Vector2{lineRight + 24.0f * scale, lineY}, 6.0f * scale, 22.0f * scale, brand::BRAND_NAVY);
    DrawArrow(Vector2{lineRight - 20.0f * scale, lineY}, Vector2{lineLeft - 24.0f * scale, lineY}, 6.0f * scale, 22.0f * scale, brand::BRAND_NAVY);

    // Ticks and labels
    const int maxTicks = 50;
    int tickIdx = 0;
    for (double v = minV; v <= maxV + 1e-6 && tickIdx < maxTicks; v += scene.numberLine.step, ++tickIdx) {
        const float tx = valueToX(v);
        DrawLineEx(Vector2{tx, lineY - 18.0f * scale}, Vector2{tx, lineY + 18.0f * scale}, 4.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
        char buf[32];
        if (std::abs(v - std::round(v)) < 1e-4) {
            std::snprintf(buf, sizeof(buf), "%.0f", std::round(v));
        } else {
            std::snprintf(buf, sizeof(buf), "%.1f", v);
        }
        DrawAlignedText(
            fonts.bold,
            buf,
            Rectangle{tx - 40.0f * scale, lineY + 28.0f * scale, 80.0f * scale, 36.0f * scale},
            28.0f * scale,
            brand::BRAND_NAVY,
            TextAlign::Center
        );
    }

    // Animated jump arcs in Brand Orange (#F47F20)
    const int jumps = std::max(0, scene.numberLine.jumpCount);
    const float rawT = std::clamp((frame.normalizedProgress - 0.12f) / 0.76f, 0.0f, 1.0f);
    const float totalJumpProgress = anim::ApplyEasing(scene.easing, rawT) * static_cast<float>(std::max(1, jumps));

    double currentPos = scene.numberLine.startValue;
    for (int j = 0; j < jumps; ++j) {
        const float jp = std::clamp(totalJumpProgress - static_cast<float>(j), 0.0f, 1.0f);
        if (jp <= 0.001f) {
            break;
        }
        const double v0 = scene.numberLine.startValue + scene.numberLine.jumpDelta * static_cast<double>(j);
        const double v1 = v0 + scene.numberLine.jumpDelta;
        const float x0 = valueToX(v0);
        const float x1 = valueToX(v1);
        const float arcHeight = 115.0f * scale;
        const int segs = 28;
        const int drawSegs = std::max(1, static_cast<int>(std::ceil(jp * segs)));
        for (int s = 0; s < drawSegs; ++s) {
            const float u0 = static_cast<float>(s) / static_cast<float>(segs);
            const float u1 = std::min(jp, static_cast<float>(s + 1) / static_cast<float>(segs));
            const float px0 = x0 + (x1 - x0) * u0;
            const float py0 = lineY - std::sin(u0 * std::numbers::pi_v<float>) * arcHeight;
            const float px1 = x0 + (x1 - x0) * u1;
            const float py1 = lineY - std::sin(u1 * std::numbers::pi_v<float>) * arcHeight;
            DrawLineEx(Vector2{px0, py0}, Vector2{px1, py1}, 6.0f * scale, ToRaylibColor(brand::BRAND_ORANGE));
        }
        currentPos = v0 + scene.numberLine.jumpDelta * static_cast<double>(jp);

        if (jp > 0.35f) {
            char jBuf[32];
            std::snprintf(jBuf, sizeof(jBuf), "%+.0f", scene.numberLine.jumpDelta);
            DrawAlignedText(
                fonts.bold,
                jBuf,
                Rectangle{(x0 + x1) * 0.5f - 45.0f * scale, lineY - arcHeight - 44.0f * scale, 90.0f * scale, 36.0f * scale},
                30.0f * scale,
                brand::BRAND_ORANGE,
                TextAlign::Center
            );
        }
    }

    // Start marker (Brand Navy) and moving/target marker (Brand Red #D52928)
    const float startX = valueToX(scene.numberLine.startValue);
    DrawCircleV(Vector2{startX, lineY}, 12.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
    const float curX = valueToX(currentPos);
    DrawCircleV(Vector2{curX, lineY}, 16.0f * scale, ToRaylibColor(brand::BRAND_RED));
    DrawCircleV(Vector2{curX, lineY}, 6.0f * scale, ToRaylibColor(brand::PURE_WHITE));

    // Bottom row: Left Pale Blue result card + Right Soft Peach hint card
    const float bottomY = diagramPanel.y + diagramPanel.height + 28.0f * scale;
    const float bottomH = contentH - diagramPanel.height - 28.0f * scale;
    const Rectangle eqCard{marginX, bottomY, (w - 2.0f * marginX) * 0.48f, bottomH};
    const Rectangle hintCard{eqCard.x + eqCard.width + 28.0f * scale, bottomY, (w - 2.0f * marginX) - eqCard.width - 28.0f * scale, bottomH};

    DrawRoundedCard(eqCard, 0.08f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 70), 2.5f * scale);
    const double finalVal = scene.numberLine.startValue + scene.numberLine.jumpDelta * static_cast<double>(jumps);
    char eqBuf[96];
    std::snprintf(eqBuf, sizeof(eqBuf), "%.0f  +  (%d × %.0f)  =  %.0f", scene.numberLine.startValue, jumps, scene.numberLine.jumpDelta, finalVal);
    DrawAlignedText(
        fonts.bold,
        "WORKED EXAMPLE",
        Rectangle{eqCard.x + 28.0f * scale, eqCard.y + 22.0f * scale, eqCard.width - 56.0f * scale, 30.0f * scale},
        22.0f * scale,
        brand::BRAND_NAVY,
        TextAlign::Left
    );
    DrawAlignedText(
        fonts.bold,
        scene.numberLine.label.empty() ? std::string(eqBuf) : scene.numberLine.label,
        Rectangle{eqCard.x + 28.0f * scale, eqCard.y + 74.0f * scale, eqCard.width - 56.0f * scale, 60.0f * scale},
        46.0f * scale,
        brand::BRAND_RED,
        TextAlign::Left
    );

    DrawRoundedCard(hintCard, 0.08f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);
    DrawAlignedText(
        fonts.bold,
        "STEP-BY-STEP HINT",
        Rectangle{hintCard.x + 28.0f * scale, hintCard.y + 22.0f * scale, hintCard.width - 56.0f * scale, 30.0f * scale},
        22.0f * scale,
        brand::BRAND_RED,
        TextAlign::Left
    );
    DrawWrappedText(
        fonts.regular,
        scene.numberLine.hint.empty() ? "Count each equal jump along the number line from the starting mark." : scene.numberLine.hint,
        Rectangle{hintCard.x + 28.0f * scale, hintCard.y + 66.0f * scale, hintCard.width - 56.0f * scale, hintCard.height - 84.0f * scale},
        28.0f * scale,
        1.35f,
        brand::BRAND_NAVY,
        TextAlign::Left
    );
}

} // namespace studytomy
