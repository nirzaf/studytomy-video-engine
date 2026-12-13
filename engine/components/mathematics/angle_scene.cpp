#include "engine/components/mathematics/angle_scene.hpp"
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

namespace {

std::string ClassifyAngle(double degrees) {
    if (std::abs(degrees - 90.0) < 0.75) {
        return "Right angle (90°)";
    }
    if (std::abs(degrees - 180.0) < 0.75) {
        return "Straight angle (180°)";
    }
    if (degrees > 0.5 && degrees < 90.0) {
        return "Acute angle (< 90°)";
    }
    if (degrees > 90.0 && degrees < 180.0) {
        return "Obtuse angle (90°–180°)";
    }
    if (degrees > 180.0 && degrees < 360.0) {
        return "Reflex angle (> 180°)";
    }
    return "Zero turn (0°)";
}

} // namespace

void RenderAngleScene(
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

    // Pause briefly at start & end of each scene for visual clarity
    const float rawT = std::clamp((frame.normalizedProgress - 0.12f) / 0.76f, 0.0f, 1.0f);
    const float eased = anim::ApplyEasing(scene.easing, rawT);
    const double currentDeg = scene.angle.fromDegrees +
        (scene.angle.toDegrees - scene.angle.fromDegrees) * static_cast<double>(eased);

    // Left diagram panel in Pale Blue (#E4EFF5)
    const float marginX = 72.0f * scale;
    const float topY = 152.0f * scale;
    const float contentH = h - topY - 96.0f * scale;
    const Rectangle diagramPanel{marginX, topY, 1080.0f * scale, contentH};
    DrawRoundedCard(diagramPanel, 0.04f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 60), 2.5f * scale);

    // Protractor origin centered horizontally inside Pale Blue panel so 0-180 arc fits cleanly
    const Vector2 origin{
        diagramPanel.x + diagramPanel.width * 0.50f,
        diagramPanel.y + diagramPanel.height * 0.74f
    };
    const float radius = 390.0f * scale;

    // Optional protractor scale arc & ticks in Brand Navy (#00304B)
    if (scene.angle.showProtractor) {
        const float arcR = radius * 0.88f;
        const Color tickCol = ToRaylibColor(brand::WithAlpha(brand::BRAND_NAVY, 110));
        const float degToRad = std::numbers::pi_v<float> / 180.0f;
        for (int deg = 0; deg <= 180; deg += 15) {
            const float rad = static_cast<float>(deg) * degToRad;
            const float innerR = (deg % 45 == 0) ? arcR - 22.0f * scale : arcR - 12.0f * scale;
            const Vector2 p0{origin.x + innerR * std::cos(rad), origin.y - innerR * std::sin(rad)};
            const Vector2 p1{origin.x + arcR * std::cos(rad), origin.y - arcR * std::sin(rad)};
            DrawLineEx(p0, p1, (deg % 45 == 0 ? 3.0f : 2.0f) * scale, tickCol);
        }
        // Subtle outer arc segments
        for (int deg = 0; deg < 180; deg += 5) {
            const float r0 = static_cast<float>(deg) * degToRad;
            const float r1 = static_cast<float>(deg + 5) * degToRad;
            DrawLineEx(
                Vector2{origin.x + arcR * std::cos(r0), origin.y - arcR * std::sin(r0)},
                Vector2{origin.x + arcR * std::cos(r1), origin.y - arcR * std::sin(r1)},
                2.0f * scale,
                ToRaylibColor(brand::WithAlpha(brand::BRAND_NAVY, 85))
            );
        }
    }

    // Orange -> Red gradient sector illustrating the turn
    if (currentDeg > 0.25) {
        DrawGradientSector(
            origin,
            radius * 0.62f,
            0.0f,
            static_cast<float>(currentDeg),
            brand::WithAlpha(brand::BRAND_ORANGE, 145),
            brand::WithAlpha(brand::BRAND_RED, 145),
            72
        );
    }

    // Fixed horizontal base ray in Brand Navy (#00304B)
    const Vector2 baseEnd{origin.x + radius, origin.y};
    DrawArrow(origin, baseEnd, 9.0f * scale, 28.0f * scale, brand::BRAND_NAVY);

    // Animated rotating ray in Brand Orange (#F47F20)
    const float rad = static_cast<float>(currentDeg) * std::numbers::pi_v<float> / 180.0f;
    const Vector2 rotEnd{origin.x + radius * std::cos(rad), origin.y - radius * std::sin(rad)};
    DrawArrow(origin, rotEnd, 9.0f * scale, 28.0f * scale, brand::BRAND_ORANGE);

    // Right-angle square marker in Brand Red (#D52928) when at 90 degrees
    if (scene.angle.showRightAngleSquare && std::abs(currentDeg - 90.0) < 0.75) {
        const float sq = 58.0f * scale;
        const Color redCol = ToRaylibColor(brand::BRAND_RED);
        DrawLineEx({origin.x + sq, origin.y}, {origin.x + sq, origin.y - sq}, 5.5f * scale, redCol);
        DrawLineEx({origin.x + sq, origin.y - sq}, {origin.x, origin.y - sq}, 5.5f * scale, redCol);
    }

    // Vertex dot in Brand Navy with white core
    DrawCircleV(origin, 14.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
    DrawCircleV(origin, 6.0f * scale, ToRaylibColor(brand::PURE_WHITE));

    // Right-side information column
    const float colX = diagramPanel.x + diagramPanel.width + 36.0f * scale;
    const float colW = w - marginX - colX;

    // Worked-example / readout card in Pale Blue (#E4EFF5)
    const Rectangle infoCard{colX, topY, colW, contentH * 0.56f};
    DrawRoundedCard(infoCard, 0.06f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 70), 2.5f * scale);

    DrawAlignedText(
        fonts.bold,
        "ANGLE MEASURE",
        Rectangle{infoCard.x + 32.0f * scale, infoCard.y + 28.0f * scale, infoCard.width - 64.0f * scale, 32.0f * scale},
        24.0f * scale,
        brand::BRAND_NAVY,
        TextAlign::Left
    );

    char degBuf[32];
    std::snprintf(degBuf, sizeof(degBuf), "%.0f°", std::round(currentDeg));
    DrawAlignedText(
        fonts.bold,
        degBuf,
        Rectangle{infoCard.x + 32.0f * scale, infoCard.y + 74.0f * scale, infoCard.width - 64.0f * scale, 120.0f * scale},
        110.0f * scale,
        brand::BRAND_NAVY,
        TextAlign::Left
    );

    // Classification badge (Brand Red for Right Angle emphasis, Brand Orange otherwise)
    const bool isRight = std::abs(currentDeg - 90.0) < 0.75;
    const Rgba badgeColor = isRight ? brand::BRAND_RED : brand::BRAND_ORANGE;
    const Rectangle classBadge{infoCard.x + 32.0f * scale, infoCard.y + 220.0f * scale, infoCard.width - 64.0f * scale, 64.0f * scale};
    DrawRoundedCard(classBadge, 0.25f, badgeColor, badgeColor, 0.0f);
    DrawAlignedText(
        fonts.bold,
        ClassifyAngle(currentDeg),
        Rectangle{classBadge.x + 16.0f * scale, classBadge.y + 14.0f * scale, classBadge.width - 32.0f * scale, 36.0f * scale},
        32.0f * scale,
        brand::PURE_WHITE,
        TextAlign::Center
    );

    const std::string desc = !scene.angle.label.empty() ? scene.angle.label : scene.subtitle;
    if (!desc.empty()) {
        DrawWrappedText(
            fonts.regular,
            desc,
            Rectangle{infoCard.x + 32.0f * scale, infoCard.y + 312.0f * scale, infoCard.width - 64.0f * scale, 140.0f * scale},
            30.0f * scale,
            1.35f,
            brand::BRAND_NAVY,
            TextAlign::Left
        );
    }

    // Hint / Key takeaway card in Soft Peach (#FFE4CF)
    const Rectangle hintCard{
        colX,
        infoCard.y + infoCard.height + 28.0f * scale,
        colW,
        contentH - infoCard.height - 28.0f * scale
    };
    DrawRoundedCard(hintCard, 0.06f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);
    DrawAlignedText(
        fonts.bold,
        "KEY IDEA",
        Rectangle{hintCard.x + 32.0f * scale, hintCard.y + 26.0f * scale, hintCard.width - 64.0f * scale, 32.0f * scale},
        24.0f * scale,
        brand::BRAND_RED,
        TextAlign::Left
    );
    const std::string hintText = !scene.angle.hint.empty()
        ? scene.angle.hint
        : "A full turn is 360°. A quarter turn is 90°, forming a right angle.";
    DrawWrappedText(
        fonts.regular,
        hintText,
        Rectangle{hintCard.x + 32.0f * scale, hintCard.y + 70.0f * scale, hintCard.width - 64.0f * scale, hintCard.height - 96.0f * scale},
        30.0f * scale,
        1.35f,
        brand::BRAND_NAVY,
        TextAlign::Left
    );
}

} // namespace studytomy
