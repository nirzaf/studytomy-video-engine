#include "engine/components/common/practice_question.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

namespace studytomy {

void RenderPracticeQuestionScene(
    const CompiledTimeline& timeline,
    const ActiveSceneFrame& frame,
    const FontSet& fonts,
    int width,
    int height
) {
    const SceneSpec& scene = *frame.scene;
    const auto& p = scene.practice;
    const float scale = static_cast<float>(width) / 1920.0f;
    const float w = static_cast<float>(width);
    const float h = static_cast<float>(height);
    const double absTime = scene.startTime + frame.localTime;
    const float overallProgress = timeline.totalDuration > 0.0
        ? static_cast<float>(absTime / timeline.totalDuration)
        : 0.0f;

    const std::string subjectYear = !timeline.subject.empty()
        ? (timeline.subject + "  •  Year " + std::to_string(timeline.year))
        : "";
    DrawSlideChrome(width, height, fonts, timeline.title, scene.title.empty() ? "Your Turn" : scene.title, subjectYear, overallProgress);

    const float marginX = 72.0f * scale;
    const float topY = 152.0f * scale;
    const float contentH = h - topY - 96.0f * scale;

    // Determine phase from explicit cue timestamps if provided, else fallback to progress thirds
    bool inThinking = false;
    bool inAnswer = false;
    double thinkingRemaining = 0.0;
    float thinkingProgress = 0.0f;

    if (p.answerEnd > p.questionStart) {
        if (absTime >= p.answerStart) {
            inAnswer = true;
        } else if (absTime >= p.thinkingStart && p.thinkingEnd > p.thinkingStart) {
            inThinking = true;
            thinkingRemaining = std::max(0.0, p.thinkingEnd - absTime);
            thinkingProgress = static_cast<float>(std::clamp((absTime - p.thinkingStart) / (p.thinkingEnd - p.thinkingStart), 0.0, 1.0));
        }
    } else {
        if (frame.normalizedProgress >= 0.72f) {
            inAnswer = true;
        } else if (frame.normalizedProgress >= 0.30f) {
            inThinking = true;
            thinkingProgress = (frame.normalizedProgress - 0.30f) / 0.42f;
            thinkingRemaining = std::max(0.0, (0.72f - frame.normalizedProgress) * frame.duration);
        }
    }

    float rightColX = marginX;
    float rightColW = w - 2.0f * marginX;

    // Optional angle diagram on the left inside a Pale Blue (#E4EFF5) panel
    if (p.showAngleDiagram) {
        const Rectangle diag{marginX, topY, 680.0f * scale, contentH};
        DrawRoundedCard(diag, 0.04f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 60), 2.5f * scale);

        const Vector2 origin{diag.x + 165.0f * scale, diag.y + diag.height * 0.74f};
        const float r = 340.0f * scale;
        const float deg = static_cast<float>(p.visualAngleDegrees);
        const float rad = deg * std::numbers::pi_v<float> / 180.0f;

        DrawGradientSector(
            origin,
            r * 0.6f,
            0.0f,
            deg,
            brand::WithAlpha(brand::BRAND_ORANGE, 145),
            brand::WithAlpha(brand::BRAND_RED, 145),
            48
        );
        DrawArrow(origin, Vector2{origin.x + r, origin.y}, 8.0f * scale, 24.0f * scale, brand::BRAND_NAVY);
        DrawArrow(origin, Vector2{origin.x + r * std::cos(rad), origin.y - r * std::sin(rad)}, 8.0f * scale, 24.0f * scale, brand::BRAND_ORANGE);
        DrawCircleV(origin, 11.0f * scale, ToRaylibColor(brand::BRAND_NAVY));

        char degBuf[24];
        std::snprintf(degBuf, sizeof(degBuf), "%.0f°", p.visualAngleDegrees);
        DrawAlignedText(
            fonts.bold,
            degBuf,
            Rectangle{diag.x + 40.0f * scale, diag.y + 44.0f * scale, diag.width - 80.0f * scale, 64.0f * scale},
            64.0f * scale,
            brand::BRAND_NAVY,
            TextAlign::Left
        );

        rightColX = diag.x + diag.width + 36.0f * scale;
        rightColW = w - marginX - rightColX;
    }

    // Question card in Pale Blue (#E4EFF5)
    const Rectangle qCard{rightColX, topY, rightColW, 250.0f * scale};
    DrawRoundedCard(qCard, 0.05f, brand::PALE_BLUE, brand::BRAND_NAVY, 2.5f * scale);
    DrawAlignedText(
        fonts.bold,
        "PRACTICE QUESTION",
        Rectangle{qCard.x + 34.0f * scale, qCard.y + 26.0f * scale, qCard.width - 68.0f * scale, 32.0f * scale},
        24.0f * scale,
        brand::BRAND_ORANGE,
        TextAlign::Left
    );
    DrawWrappedText(
        fonts.bold,
        p.question,
        Rectangle{qCard.x + 34.0f * scale, qCard.y + 74.0f * scale, qCard.width - 68.0f * scale, 150.0f * scale},
        44.0f * scale,
        1.25f,
        brand::BRAND_NAVY,
        TextAlign::Left
    );

    const float lowerY = qCard.y + qCard.height + 28.0f * scale;
    const float lowerH = contentH - qCard.height - 28.0f * scale;

    if (!inAnswer) {
        // Hint & Thinking Time card in Soft Peach (#FFE4CF)
        const Rectangle thinkCard{rightColX, lowerY, rightColW, lowerH};
        DrawRoundedCard(thinkCard, 0.05f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);

        DrawAlignedText(
            fonts.bold,
            inThinking ? "THINKING TIME" : "READ CAREFULLY",
            Rectangle{thinkCard.x + 34.0f * scale, thinkCard.y + 30.0f * scale, thinkCard.width - 68.0f * scale, 34.0f * scale},
            26.0f * scale,
            brand::BRAND_RED,
            TextAlign::Left
        );

        const std::string hint = !p.hint.empty()
            ? p.hint
            : "Compare the turn against a 90° right angle.";
        DrawWrappedText(
            fonts.regular,
            hint,
            Rectangle{thinkCard.x + 34.0f * scale, thinkCard.y + 84.0f * scale, thinkCard.width - 68.0f * scale, 160.0f * scale},
            34.0f * scale,
            1.35f,
            brand::BRAND_NAVY,
            TextAlign::Left
        );

        if (inThinking) {
            char timerBuf[48];
            std::snprintf(timerBuf, sizeof(timerBuf), "Answer reveals in %.0fs", std::ceil(thinkingRemaining));
            DrawAlignedText(
                fonts.bold,
                timerBuf,
                Rectangle{thinkCard.x + 34.0f * scale, thinkCard.y + thinkCard.height - 118.0f * scale, thinkCard.width - 68.0f * scale, 36.0f * scale},
                30.0f * scale,
                brand::BRAND_NAVY,
                TextAlign::Left
            );

            const Rectangle track{thinkCard.x + 34.0f * scale, thinkCard.y + thinkCard.height - 62.0f * scale, thinkCard.width - 68.0f * scale, 20.0f * scale};
            DrawRoundedCard(track, 0.5f, brand::PURE_WHITE, brand::WithAlpha(brand::BRAND_NAVY, 60), 1.5f);
            const float fillW = track.width * std::clamp(thinkingProgress, 0.0f, 1.0f);
            if (fillW > 2.0f) {
                DrawGradientRectH(Rectangle{track.x, track.y, fillW, track.height}, brand::BRAND_ORANGE, brand::BRAND_RED);
            }
        }
    } else {
        // Answer card in Brand Navy (#00304B) with White text and Orange->Red accent
        const Rectangle ansCard{rightColX, lowerY, rightColW, lowerH};
        DrawRoundedCard(ansCard, 0.05f, brand::BRAND_NAVY, brand::BRAND_ORANGE, 3.0f * scale);
        DrawGradientRectH(Rectangle{ansCard.x, ansCard.y, ansCard.width, 8.0f * scale}, brand::BRAND_ORANGE, brand::BRAND_RED);

        DrawAlignedText(
            fonts.bold,
            "ANSWER",
            Rectangle{ansCard.x + 34.0f * scale, ansCard.y + 32.0f * scale, ansCard.width - 68.0f * scale, 32.0f * scale},
            24.0f * scale,
            brand::BRAND_ORANGE,
            TextAlign::Left
        );

        DrawWrappedText(
            fonts.bold,
            p.answer,
            Rectangle{ansCard.x + 34.0f * scale, ansCard.y + 80.0f * scale, ansCard.width - 68.0f * scale, 96.0f * scale},
            54.0f * scale,
            1.2f,
            brand::PURE_WHITE,
            TextAlign::Left
        );

        if (!p.explanation.empty()) {
            DrawWrappedText(
                fonts.regular,
                p.explanation,
                Rectangle{ansCard.x + 34.0f * scale, ansCard.y + 186.0f * scale, ansCard.width - 68.0f * scale, ansCard.height - 210.0f * scale},
                32.0f * scale,
                1.35f,
                brand::WithAlpha(brand::PURE_WHITE, 235),
                TextAlign::Left
            );
        }
    }
}

} // namespace studytomy
