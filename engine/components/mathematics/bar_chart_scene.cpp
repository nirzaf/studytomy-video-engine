#include "engine/components/mathematics/bar_chart_scene.hpp"
#include "engine/animation/easing.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace studytomy {

void RenderBarChartScene(
    const CompiledTimeline& timeline,
    const ActiveSceneFrame& frame,
    const FontSet& fonts,
    int width,
    int height
) {
    const SceneSpec& scene = *frame.scene;
    const auto& bc = scene.barChart;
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
    const float mainH = contentH * 0.74f;

    // Left: Results Table + Average panel in Pale Blue (#E4EFF5)
    const Rectangle tableCard{marginX, topY, 640.0f * scale, mainH};
    DrawRoundedCard(tableCard, 0.04f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 70), 2.5f * scale);

    DrawAlignedText(fonts.bold, "PULSE RATE RESULTS TABLE", {tableCard.x + 28.0f * scale, tableCard.y + 24.0f * scale, tableCard.width - 56.0f * scale, 30.0f * scale}, 23.0f * scale, brand::BRAND_ORANGE, TextAlign::Left);

    // Table header row (Brand Navy with White text, unit in heading!)
    const float tblX = tableCard.x + 28.0f * scale;
    const float tblW = tableCard.width - 56.0f * scale;
    const float hdrY = tableCard.y + 72.0f * scale;
    const float rowH = 58.0f * scale;
    DrawRoundedCard({tblX, hdrY, tblW, rowH}, 0.12f, brand::BRAND_NAVY, brand::BRAND_NAVY, 0.0f);
    DrawAlignedText(fonts.bold, "Activity", {tblX + 20.0f * scale, hdrY + 14.0f * scale, tblW * 0.5f, 30.0f * scale}, 24.0f * scale, brand::PURE_WHITE, TextAlign::Left);
    const std::string valHdr = "Pulse (" + bc.unit + ")";
    DrawAlignedText(fonts.bold, valHdr, {tblX + tblW * 0.5f, hdrY + 14.0f * scale, tblW * 0.46f, 30.0f * scale}, 24.0f * scale, brand::PURE_WHITE, TextAlign::Right);

    const std::size_t n = bc.labels.size();
    for (std::size_t i = 0; i < n; ++i) {
        const float ry = hdrY + static_cast<float>(i + 1) * (rowH + 10.0f * scale);
        DrawRoundedCard({tblX, ry, tblW, rowH}, 0.12f, brand::PURE_WHITE, brand::WithAlpha(brand::BRAND_NAVY, 55), 1.5f * scale);
        DrawAlignedText(fonts.bold, bc.labels[i], {tblX + 20.0f * scale, ry + 14.0f * scale, tblW * 0.55f, 30.0f * scale}, 24.0f * scale, brand::BRAND_NAVY, TextAlign::Left);
        char vBuf[32];
        std::snprintf(vBuf, sizeof(vBuf), "%.0f", bc.values[i]);
        DrawAlignedText(fonts.bold, vBuf, {tblX + tblW * 0.5f, ry + 14.0f * scale, tblW * 0.46f, 30.0f * scale}, 26.0f * scale, brand::BRAND_RED, TextAlign::Right);
    }

    if (!bc.averageText.empty()) {
        const float avgY = tableCard.y + tableCard.height - 132.0f * scale;
        DrawRoundedCard({tblX, avgY, tblW, 106.0f * scale}, 0.14f, brand::PURE_WHITE, brand::BRAND_ORANGE, 2.0f * scale);
        DrawAlignedText(fonts.bold, "MEAN / BENCHMARK", {tblX + 18.0f * scale, avgY + 14.0f * scale, tblW - 36.0f * scale, 26.0f * scale}, 20.0f * scale, brand::BRAND_ORANGE, TextAlign::Left);
        DrawWrappedText(fonts.bold, bc.averageText, {tblX + 18.0f * scale, avgY + 44.0f * scale, tblW - 36.0f * scale, 54.0f * scale}, 22.0f * scale, 1.3f, brand::BRAND_NAVY, TextAlign::Left);
    }

    // Right: Animated Bar Graph in Pale Blue (#E4EFF5)
    const float chartX = tableCard.x + tableCard.width + 32.0f * scale;
    const Rectangle chartCard{chartX, topY, w - marginX - chartX, mainH};
    DrawRoundedCard(chartCard, 0.04f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 70), 2.5f * scale);

    DrawAlignedText(fonts.bold, "BAR GRAPH OF PULSE RATES", {chartCard.x + 32.0f * scale, chartCard.y + 24.0f * scale, chartCard.width - 64.0f * scale, 30.0f * scale}, 23.0f * scale, brand::BRAND_NAVY, TextAlign::Left);

    const Rectangle plot{chartCard.x + 110.0f * scale, chartCard.y + 84.0f * scale, chartCard.width - 160.0f * scale, chartCard.height - 170.0f * scale};

    // Equal vertical number steps & gridlines
    for (double v = 0.0; v <= bc.yMax + 1e-6; v += bc.yStep) {
        const float py = plot.y + plot.height - static_cast<float>(v / bc.yMax) * plot.height;
        DrawLineEx({plot.x, py}, {plot.x + plot.width, py}, 1.5f * scale, ToRaylibColor(brand::WithAlpha(brand::BRAND_NAVY, 38)));
        char yBuf[24];
        std::snprintf(yBuf, sizeof(yBuf), "%.0f", v);
        DrawAlignedText(fonts.bold, yBuf, {chartCard.x + 22.0f * scale, py - 14.0f * scale, 74.0f * scale, 28.0f * scale}, 22.0f * scale, brand::BRAND_NAVY, TextAlign::Right);
    }

    // Axes
    DrawArrow({plot.x, plot.y + plot.height}, {plot.x + plot.width + 14.0f * scale, plot.y + plot.height}, 4.5f * scale, 16.0f * scale, brand::BRAND_NAVY);
    DrawArrow({plot.x, plot.y + plot.height}, {plot.x, plot.y - 16.0f * scale}, 4.5f * scale, 16.0f * scale, brand::BRAND_NAVY);

    // Evenly spaced animated bars with Orange -> Red gradient
    const float rawT = std::clamp((frame.normalizedProgress - 0.04f) / 0.27f, 0.0f, 1.0f);
    const float eased = anim::ApplyEasing(scene.easing, rawT);
    const float slotW = plot.width / static_cast<float>(std::max<std::size_t>(1, n));
    const float barW = slotW * 0.52f;

    Vector2 firstTop{};
    Vector2 lastTop{};
    for (std::size_t i = 0; i < n; ++i) {
        const float barX = plot.x + static_cast<float>(i) * slotW + (slotW - barW) * 0.5f;
        const float fullH = static_cast<float>(std::clamp(bc.values[i] / bc.yMax, 0.0, 1.0)) * plot.height;
        const float curH = fullH * eased;
        const Rectangle barRect{barX, plot.y + plot.height - curH, barW, curH};
        if (curH > 2.0f) {
            DrawGradientRectH(barRect, brand::BRAND_ORANGE, brand::BRAND_RED);
            DrawRectangleLinesEx(barRect, 2.5f * scale, ToRaylibColor(brand::BRAND_NAVY));
        }

        const Vector2 topPt{barX + barW * 0.5f, barRect.y};
        if (i == 0) firstTop = topPt;
        lastTop = topPt;

        char valBuf[32];
        std::snprintf(valBuf, sizeof(valBuf), "%.0f %s", bc.values[i], bc.unit.c_str());
        if (rawT >= 1.f) DrawAlignedText(fonts.bold, valBuf, {barX - 24.0f * scale, barRect.y - 36.0f * scale, barW + 48.0f * scale, 30.0f * scale}, 23.0f * scale, brand::BRAND_NAVY, TextAlign::Center);
        DrawAlignedText(fonts.bold, bc.labels[i], {barX - 24.0f * scale, plot.y + plot.height + 16.0f * scale, barW + 48.0f * scale, 30.0f * scale}, 24.0f * scale, brand::BRAND_NAVY, TextAlign::Center);
    }

    if (eased > 0.88f && n >= 2) {
        DrawArrow({firstTop.x, firstTop.y - 46.0f * scale}, {lastTop.x, lastTop.y - 46.0f * scale}, 5.0f * scale, 18.0f * scale, brand::BRAND_ORANGE);
    }

    // Bottom Soft Peach conclusion card
    const Rectangle concCard{marginX, topY + mainH + 22.0f * scale, w - 2.0f * marginX, contentH - mainH - 22.0f * scale};
    DrawRoundedCard(concCard, 0.08f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);
    DrawAlignedText(fonts.bold, "PATTERN & CONCLUSION", {concCard.x + 30.0f * scale, concCard.y + 18.0f * scale, 360.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_RED, TextAlign::Left);
    const std::string concText = !bc.conclusion.empty() ? bc.conclusion : bc.hint;
    DrawWrappedText(fonts.regular, concText, {concCard.x + 30.0f * scale, concCard.y + 54.0f * scale, concCard.width - 60.0f * scale, concCard.height - 68.0f * scale}, 26.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Left);
}

} // namespace studytomy
