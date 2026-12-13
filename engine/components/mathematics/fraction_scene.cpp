#include "engine/components/mathematics/fraction_scene.hpp"
#include "engine/animation/easing.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>
#include <cstdio>
#include <string>

namespace studytomy {

void RenderFractionScene(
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

    const Rectangle diagramPanel{marginX, topY, 1140.0f * scale, contentH};
    DrawRoundedCard(diagramPanel, 0.04f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 60), 2.5f * scale);

    const int denom = std::max(1, scene.fraction.denominator);
    const int numer = std::clamp(scene.fraction.numerator, 0, denom);
    const float rawT = std::clamp((frame.normalizedProgress - 0.10f) / 0.75f, 0.0f, 1.0f);
    const float eased = anim::ApplyEasing(scene.easing, rawT);
    const float shadedParts = static_cast<float>(numer) * eased;

    // Fraction bar inside Pale Blue panel
    const float barX = diagramPanel.x + 70.0f * scale;
    const float barY = diagramPanel.y + 84.0f * scale;
    const float barW = diagramPanel.width - 140.0f * scale;
    const float barH = 140.0f * scale;
    const float cellW = barW / static_cast<float>(denom);

    for (int i = 0; i < denom; ++i) {
        const Rectangle cell{barX + static_cast<float>(i) * cellW, barY, cellW, barH};
        DrawRectangleRec(cell, ToRaylibColor(brand::PURE_WHITE));
        const float partFill = std::clamp(shadedParts - static_cast<float>(i), 0.0f, 1.0f);
        if (partFill > 0.01f) {
            const Rectangle fillRect{cell.x, cell.y, cell.width * partFill, cell.height};
            const float t0 = static_cast<float>(i) / static_cast<float>(denom);
            const float t1 = static_cast<float>(i + 1) / static_cast<float>(denom);
            DrawGradientRectH(fillRect, brand::SampleOrangeToRed(t0), brand::SampleOrangeToRed(t1));
        }
        DrawRectangleLinesEx(cell, 4.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
    }

    // Optional fraction circle model below the bar
    if (scene.fraction.showCircle) {
        const Vector2 center{diagramPanel.x + diagramPanel.width * 0.5f, diagramPanel.y + diagramPanel.height * 0.66f};
        const float radius = 195.0f * scale;
        DrawCircleV(center, radius, ToRaylibColor(brand::PURE_WHITE));

        const float stepDeg = 360.0f / static_cast<float>(denom);
        const float totalSweep = shadedParts * stepDeg;
        if (totalSweep > 0.5f) {
            DrawGradientSector(center, radius, 90.0f, 90.0f - totalSweep, brand::BRAND_ORANGE, brand::BRAND_RED, 72);
        }
        DrawCircleLinesV(center, radius, ToRaylibColor(brand::BRAND_NAVY));
        for (int i = 0; i < denom; ++i) {
            const float angleDeg = 90.0f - static_cast<float>(i) * stepDeg;
            const float rad = angleDeg * 3.14159265f / 180.0f;
            DrawLineEx(
                center,
                Vector2{center.x + radius * std::cos(rad), center.y - radius * std::sin(rad)},
                3.5f * scale,
                ToRaylibColor(brand::BRAND_NAVY)
            );
        }
    }

    // Right column: Pale Blue fraction callout + Soft Peach hint
    const float colX = diagramPanel.x + diagramPanel.width + 36.0f * scale;
    const float colW = w - marginX - colX;
    const Rectangle infoCard{colX, topY, colW, contentH * 0.56f};
    DrawRoundedCard(infoCard, 0.06f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 70), 2.5f * scale);

    DrawAlignedText(
        fonts.bold,
        "FRACTION MODEL",
        Rectangle{infoCard.x + 32.0f * scale, infoCard.y + 28.0f * scale, infoCard.width - 64.0f * scale, 32.0f * scale},
        24.0f * scale,
        brand::BRAND_NAVY,
        TextAlign::Left
    );

    char fracBuf[32];
    std::snprintf(fracBuf, sizeof(fracBuf), "%d / %d", numer, denom);
    DrawAlignedText(
        fonts.bold,
        fracBuf,
        Rectangle{infoCard.x + 32.0f * scale, infoCard.y + 84.0f * scale, infoCard.width - 64.0f * scale, 110.0f * scale},
        96.0f * scale,
        brand::BRAND_RED,
        TextAlign::Left
    );

    if (!scene.fraction.label.empty()) {
        DrawWrappedText(
            fonts.regular,
            scene.fraction.label,
            Rectangle{infoCard.x + 32.0f * scale, infoCard.y + 225.0f * scale, infoCard.width - 64.0f * scale, 180.0f * scale},
            30.0f * scale,
            1.35f,
            brand::BRAND_NAVY,
            TextAlign::Left
        );
    }

    const Rectangle hintCard{
        colX,
        infoCard.y + infoCard.height + 28.0f * scale,
        colW,
        contentH - infoCard.height - 28.0f * scale
    };
    DrawRoundedCard(hintCard, 0.06f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);
    DrawAlignedText(
        fonts.bold,
        "REMEMBER",
        Rectangle{hintCard.x + 32.0f * scale, hintCard.y + 26.0f * scale, hintCard.width - 64.0f * scale, 32.0f * scale},
        24.0f * scale,
        brand::BRAND_RED,
        TextAlign::Left
    );
    const std::string hintText = !scene.fraction.hint.empty()
        ? scene.fraction.hint
        : "The denominator tells us how many equal parts make one whole.";
    DrawWrappedText(
        fonts.regular,
        hintText,
        Rectangle{hintCard.x + 32.0f * scale, hintCard.y + 70.0f * scale, hintCard.width - 64.0f * scale, hintCard.height - 96.0f * scale},
        28.0f * scale,
        1.35f,
        brand::BRAND_NAVY,
        TextAlign::Left
    );
}

} // namespace studytomy
