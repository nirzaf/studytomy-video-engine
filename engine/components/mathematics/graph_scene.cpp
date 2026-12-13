#include "engine/components/mathematics/graph_scene.hpp"
#include "engine/animation/easing.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace studytomy {

void RenderGraphScene(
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

    const Rectangle plotPanel{marginX, topY, 1120.0f * scale, contentH};
    DrawRoundedCard(plotPanel, 0.04f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 60), 2.5f * scale);

    const float pad = 74.0f * scale;
    const Rectangle gridRect{plotPanel.x + pad, plotPanel.y + pad, plotPanel.width - 2.0f * pad, plotPanel.height - 2.0f * pad};

    const double minX = scene.graph.minX;
    const double maxX = scene.graph.maxX;
    const double minY = scene.graph.minY;
    const double maxY = scene.graph.maxY;

    auto mapX = [&](double x) -> float {
        return gridRect.x + static_cast<float>((x - minX) / (maxX - minX)) * gridRect.width;
    };
    auto mapY = [&](double y) -> float {
        return gridRect.y + gridRect.height - static_cast<float>((y - minY) / (maxY - minY)) * gridRect.height;
    };

    // Subtle grid lines
    const Color gridCol = ToRaylibColor(brand::WithAlpha(brand::BRAND_NAVY, 32));
    for (int gx = static_cast<int>(std::ceil(minX)); gx <= static_cast<int>(std::floor(maxX)); ++gx) {
        const float px = mapX(gx);
        DrawLineEx({px, gridRect.y}, {px, gridRect.y + gridRect.height}, 1.5f * scale, gridCol);
    }
    for (int gy = static_cast<int>(std::ceil(minY)); gy <= static_cast<int>(std::floor(maxY)); ++gy) {
        const float py = mapY(gy);
        DrawLineEx({gridRect.x, py}, {gridRect.x + gridRect.width, py}, 1.5f * scale, gridCol);
    }

    // X and Y axes in Brand Navy (#00304B)
    const float originX = mapX(std::clamp(0.0, minX, maxX));
    const float originY = mapY(std::clamp(0.0, minY, maxY));
    DrawArrow({gridRect.x, originY}, {gridRect.x + gridRect.width + 12.0f * scale, originY}, 4.5f * scale, 18.0f * scale, brand::BRAND_NAVY);
    DrawArrow({originX, gridRect.y + gridRect.height}, {originX, gridRect.y - 12.0f * scale}, 4.5f * scale, 18.0f * scale, brand::BRAND_NAVY);

    // Animated line plot in Brand Red (#D52928)
    const float rawT = std::clamp((frame.normalizedProgress - 0.12f) / 0.72f, 0.0f, 1.0f);
    const float eased = anim::ApplyEasing(scene.easing, rawT);
    const double curMaxX = minX + (maxX - minX) * static_cast<double>(eased);

    if (eased > 0.01f) {
        const int steps = 80;
        Vector2 prev{};
        bool hasPrev = false;
        for (int i = 0; i <= steps; ++i) {
            const double x = minX + (curMaxX - minX) * (static_cast<double>(i) / static_cast<double>(steps));
            const double y = scene.graph.slope * x + scene.graph.intercept;
            if (y >= minY && y <= maxY) {
                const Vector2 pt{mapX(x), mapY(y)};
                if (hasPrev) {
                    DrawLineEx(prev, pt, 7.0f * scale, ToRaylibColor(brand::BRAND_RED));
                }
                prev = pt;
                hasPrev = true;
            } else {
                hasPrev = false;
            }
        }
    }

    // Highlighted point in Brand Orange (#F47F20) once plot reaches highlightX
    const double hx = scene.graph.highlightX;
    const double hy = scene.graph.slope * hx + scene.graph.intercept;
    if (curMaxX >= hx && hy >= minY && hy <= maxY) {
        const Vector2 hp{mapX(hx), mapY(hy)};
        DrawDashedLine({hp.x, originY}, hp, 3.0f * scale, 10.0f * scale, 8.0f * scale, brand::BRAND_ORANGE);
        DrawDashedLine({originX, hp.y}, hp, 3.0f * scale, 10.0f * scale, 8.0f * scale, brand::BRAND_ORANGE);
        DrawCircleV(hp, 14.0f * scale, ToRaylibColor(brand::BRAND_ORANGE));
        DrawCircleV(hp, 6.0f * scale, ToRaylibColor(brand::PURE_WHITE));
    }

    // Right column
    const float colX = plotPanel.x + plotPanel.width + 36.0f * scale;
    const float colW = w - marginX - colX;
    const Rectangle eqCard{colX, topY, colW, contentH * 0.56f};
    DrawRoundedCard(eqCard, 0.06f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 70), 2.5f * scale);

    DrawAlignedText(
        fonts.bold,
        "LINEAR GRAPH",
        Rectangle{eqCard.x + 32.0f * scale, eqCard.y + 28.0f * scale, eqCard.width - 64.0f * scale, 32.0f * scale},
        24.0f * scale,
        brand::BRAND_NAVY,
        TextAlign::Left
    );
    DrawAlignedText(
        fonts.bold,
        scene.graph.equationLabel,
        Rectangle{eqCard.x + 32.0f * scale, eqCard.y + 84.0f * scale, eqCard.width - 64.0f * scale, 90.0f * scale},
        62.0f * scale,
        brand::BRAND_RED,
        TextAlign::Left
    );

    char ptBuf[64];
    std::snprintf(ptBuf, sizeof(ptBuf), "Highlighted point: (%.1f, %.1f)", hx, hy);
    DrawWrappedText(
        fonts.regular,
        ptBuf,
        Rectangle{eqCard.x + 32.0f * scale, eqCard.y + 204.0f * scale, eqCard.width - 64.0f * scale, 120.0f * scale},
        30.0f * scale,
        1.35f,
        brand::BRAND_NAVY,
        TextAlign::Left
    );

    const Rectangle hintCard{colX, eqCard.y + eqCard.height + 28.0f * scale, colW, contentH - eqCard.height - 28.0f * scale};
    DrawRoundedCard(hintCard, 0.06f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);
    DrawAlignedText(
        fonts.bold,
        "KEY INSIGHT",
        Rectangle{hintCard.x + 32.0f * scale, hintCard.y + 26.0f * scale, hintCard.width - 64.0f * scale, 32.0f * scale},
        24.0f * scale,
        brand::BRAND_RED,
        TextAlign::Left
    );
    DrawWrappedText(
        fonts.regular,
        scene.graph.hint.empty() ? "Each step right by 1 increases y by the gradient." : scene.graph.hint,
        Rectangle{hintCard.x + 32.0f * scale, hintCard.y + 70.0f * scale, hintCard.width - 64.0f * scale, hintCard.height - 96.0f * scale},
        28.0f * scale,
        1.35f,
        brand::BRAND_NAVY,
        TextAlign::Left
    );
}

} // namespace studytomy
