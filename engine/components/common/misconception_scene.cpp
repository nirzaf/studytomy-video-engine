#include "engine/components/common/misconception_scene.hpp"
#include "engine/animation/easing.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>
#include <string>

namespace studytomy {

void RenderMisconceptionScene(
    const CompiledTimeline& timeline,
    const ActiveSceneFrame& frame,
    const FontSet& fonts,
    int width,
    int height
) {
    const SceneSpec& scene = *frame.scene;
    const auto& mc = scene.misconception;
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
    const float listH = contentH * 0.80f;

    const std::size_t count = std::min<std::size_t>(3, mc.items.size());
    const float rowGap = 22.0f * scale;
    const float rowH = (listH - rowGap * static_cast<float>(std::max<std::size_t>(1, count) - 1)) / static_cast<float>(std::max<std::size_t>(1, count));
    const float colW = (w - 2.0f * marginX - 110.0f * scale) * 0.5f;

    for (std::size_t i = 0; i < count; ++i) {
        const float threshold = 0.06f + 0.20f * static_cast<float>(i);
        const float rt = anim::EaseOut(std::clamp((frame.normalizedProgress - threshold) * 4.0f, 0.0f, 1.0f));
        if (rt <= 0.02f) {
            continue;
        }

        const float y = topY + static_cast<float>(i) * (rowH + rowGap);
        const Rectangle leftCard{marginX, y, colW, rowH};
        const Rectangle rightCard{marginX + colW + 110.0f * scale, y, colW, rowH};

        // Left: Common Mistake / Warning in Brand Red (#D52928) on Pale Blue
        DrawRoundedCard(leftCard, 0.06f, brand::PALE_BLUE, brand::BRAND_RED, 3.0f * scale);
        DrawRoundedCard({leftCard.x + 22.0f * scale, leftCard.y + 18.0f * scale, 220.0f * scale, 34.0f * scale}, 0.3f, brand::BRAND_RED, brand::BRAND_RED, 0.0f);
        DrawAlignedText(fonts.bold, "COMMON MISTAKE", {leftCard.x + 22.0f * scale, leftCard.y + 23.0f * scale, 220.0f * scale, 24.0f * scale}, 19.0f * scale, brand::PURE_WHITE, TextAlign::Center);
        DrawWrappedText(fonts.regular, mc.items[i].mistake, {leftCard.x + 24.0f * scale, leftCard.y + 64.0f * scale, leftCard.width - 48.0f * scale, leftCard.height - 76.0f * scale}, 25.0f * scale, 1.3f, brand::BRAND_NAVY, TextAlign::Left);

        // Animated Brand Orange arrow between before & after
        const float arrowX0 = leftCard.x + leftCard.width + 18.0f * scale;
        const float arrowX1 = rightCard.x - 18.0f * scale;
        const float arrowY = y + rowH * 0.5f;
        DrawArrow({arrowX0, arrowY}, {arrowX0 + (arrowX1 - arrowX0) * rt, arrowY}, 7.0f * scale, 22.0f * scale, brand::BRAND_ORANGE);

        // Right: Correct Scientific Method in Soft Peach (#FFE4CF) with Brand Navy border
        DrawRoundedCard(rightCard, 0.06f, brand::SOFT_PEACH, brand::BRAND_NAVY, 3.0f * scale);
        DrawRoundedCard({rightCard.x + 22.0f * scale, rightCard.y + 18.0f * scale, 240.0f * scale, 34.0f * scale}, 0.3f, brand::BRAND_NAVY, brand::BRAND_NAVY, 0.0f);
        DrawAlignedText(fonts.bold, "SCIENTIFIC METHOD", {rightCard.x + 22.0f * scale, rightCard.y + 23.0f * scale, 240.0f * scale, 24.0f * scale}, 19.0f * scale, brand::PURE_WHITE, TextAlign::Center);
        DrawWrappedText(fonts.bold, mc.items[i].fix, {rightCard.x + 24.0f * scale, rightCard.y + 64.0f * scale, rightCard.width - 48.0f * scale, rightCard.height - 76.0f * scale}, 25.0f * scale, 1.3f, brand::BRAND_NAVY, TextAlign::Left);
    }

    // Bottom hint bar
    const Rectangle hintBar{marginX, topY + listH + 22.0f * scale, w - 2.0f * marginX, contentH - listH - 22.0f * scale};
    DrawRoundedCard(hintBar, 0.08f, brand::BRAND_NAVY, brand::BRAND_ORANGE, 2.5f * scale);
    const std::string hint = !mc.hint.empty()
        ? mc.hint
        : "Fair test rule: change ONE thing, measure pulse rate accurately, and keep everything else the same.";
    DrawWrappedText(fonts.bold, hint, {hintBar.x + 32.0f * scale, hintBar.y + 34.0f * scale, hintBar.width - 64.0f * scale, hintBar.height - 48.0f * scale}, 27.0f * scale, 1.3f, brand::PURE_WHITE, TextAlign::Center);
}

} // namespace studytomy
