#include "engine/components/biology/blood_vessels_scene.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace studytomy {

void RenderBloodVesselsScene(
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
    const float cardsH = contentH * 0.76f;
    const float gap = 28.0f * scale;
    const float cardW = (w - 2.0f * marginX - 2.0f * gap) / 3.0f;
    const float t = static_cast<float>(frame.localTime);

    const int activeIdx = scene.bloodVessels.activeVessel >= 0
        ? scene.bloodVessels.activeVessel
        : (scene.focusAt(frame.localTime, static_cast<int>(std::floor(frame.normalizedProgress * 3.0f)) % 3));

    struct VesselInfo {
        const char* name;
        const char* analogy;
        const char* direction;
        const char* wall;
        Rgba accent;
    };
    const VesselInfo vessels[3] = {
        {"ARTERY", "Like a fire hose", "Carries blood AWAY from heart", "Thick, muscular & elastic wall\nfor high pressure", brand::BRAND_RED},
        {"CAPILLARY", "Like a garden sprinkler", "Connects arteries to veins", "Ultra-thin (1-cell) wall\nfor O2, food & CO2 exchange", brand::BRAND_ORANGE},
        {"VEIN", "Like a return pipe", "Returns blood TO the heart", "Thinner wall, wider tube\nwith one-way valves", brand::BRAND_NAVY},
    };

    for (int i = 0; i < 3; ++i) {
        const float cx = marginX + static_cast<float>(i) * (cardW + gap);
        const Rectangle card{cx, topY, cardW, cardsH};
        const bool isFocused = (i == activeIdx);
        if (!scene.focusTimes.empty() && i > activeIdx) {
            DrawRoundedCard(card, 0.05f, brand::PALE_BLUE, brand::PALE_BLUE, scale);
            DrawAlignedText(fonts.bold, std::to_string(i+1),
                {cx, topY + cardsH/2 - 46*scale, cardW, 92*scale}, 82*scale,
                brand::WithAlpha(brand::BRAND_NAVY, 64), TextAlign::Center);
            continue;
        }
        DrawRoundedCard(
            card,
            0.05f,
            brand::PALE_BLUE,
            isFocused ? brand::BRAND_ORANGE : brand::WithAlpha(brand::BRAND_NAVY, 70),
            isFocused ? 4.0f * scale : 2.0f * scale
        );

        // Top badge
        DrawRoundedCard({card.x + 24.0f * scale, card.y + 22.0f * scale, card.width - 48.0f * scale, 52.0f * scale}, 0.25f, vessels[i].accent, vessels[i].accent, 0.0f);
        DrawAlignedText(fonts.bold, vessels[i].name, {card.x + 24.0f * scale, card.y + 33.0f * scale, card.width - 48.0f * scale, 32.0f * scale}, 28.0f * scale, brand::PURE_WHITE, TextAlign::Center);

        DrawAlignedText(fonts.bold, vessels[i].analogy, {card.x + 20.0f * scale, card.y + 88.0f * scale, card.width - 40.0f * scale, 30.0f * scale}, 24.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

        // Animated vessel lumen box
        const Rectangle tubeArea{card.x + 30.0f * scale, card.y + 138.0f * scale, card.width - 60.0f * scale, 180.0f * scale};
        DrawRoundedCard(tubeArea, 0.08f, brand::PURE_WHITE, brand::WithAlpha(brand::BRAND_NAVY, 45), 1.5f * scale);

        const float midY = tubeArea.y + tubeArea.height * 0.5f;
        if (i == 0) {
            // Artery: thick wall, high-pressure pulsing cells moving right
            const float wallT = 26.0f * scale;
            const float lumenH = 56.0f * scale + 8.0f * scale * std::sin(t * 6.0f);
            DrawRectangleRec({tubeArea.x + 14.0f * scale, midY - lumenH * 0.5f - wallT, tubeArea.width - 28.0f * scale, wallT}, ToRaylibColor(brand::BRAND_NAVY));
            DrawRectangleRec({tubeArea.x + 14.0f * scale, midY + lumenH * 0.5f, tubeArea.width - 28.0f * scale, wallT}, ToRaylibColor(brand::BRAND_NAVY));
            DrawRectangleRec({tubeArea.x + 14.0f * scale, midY - lumenH * 0.5f, tubeArea.width - 28.0f * scale, lumenH}, ToRaylibColor(brand::SOFT_PEACH));
            for (int c = 0; c < 5; ++c) {
                const float p = std::fmod(t * 0.75f + static_cast<float>(c) * 0.2f, 1.0f);
                const float px = tubeArea.x + 26.0f * scale + p * (tubeArea.width - 52.0f * scale);
                DrawCircleV({px, midY + ((c % 2 == 0) ? -8.0f : 8.0f) * scale}, 11.0f * scale, ToRaylibColor(brand::BRAND_RED));
            }
            DrawArrow({tubeArea.x + 40.0f * scale, tubeArea.y + tubeArea.height - 18.0f * scale}, {tubeArea.x + tubeArea.width - 40.0f * scale, tubeArea.y + tubeArea.height - 18.0f * scale}, 4.5f * scale, 15.0f * scale, brand::BRAND_ORANGE);
        } else if (i == 1) {
            // Capillary: ultra-thin single-cell wall, single-file cells + diffusion particles
            const float lumenH = 34.0f * scale;
            DrawRectangleRec({tubeArea.x + 14.0f * scale, midY - lumenH * 0.5f, tubeArea.width - 28.0f * scale, lumenH}, ToRaylibColor(brand::WithAlpha(brand::BRAND_ORANGE, 55)));
            DrawLineEx({tubeArea.x + 14.0f * scale, midY - lumenH * 0.5f}, {tubeArea.x + tubeArea.width - 14.0f * scale, midY - lumenH * 0.5f}, 3.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
            DrawLineEx({tubeArea.x + 14.0f * scale, midY + lumenH * 0.5f}, {tubeArea.x + tubeArea.width - 14.0f * scale, midY + lumenH * 0.5f}, 3.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
            for (int c = 0; c < 4; ++c) {
                const float p = std::fmod(t * 0.40f + static_cast<float>(c) * 0.25f, 1.0f);
                const float px = tubeArea.x + 26.0f * scale + p * (tubeArea.width - 52.0f * scale);
                DrawCircleV({px, midY}, 9.5f * scale, ToRaylibColor(brand::BRAND_RED));
                // Diffusion dots (O2 out in Orange, CO2 in in Navy)
                const float dy = 24.0f * scale + 20.0f * scale * std::abs(std::sin(t * 2.5f + static_cast<float>(c)));
                DrawCircleV({px, midY - dy}, 5.0f * scale, ToRaylibColor(brand::BRAND_ORANGE));
                DrawCircleV({px, midY + dy}, 5.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
            }
            DrawAlignedText(fonts.bold, "O2 & food out / CO2 in", {tubeArea.x, tubeArea.y + 8.0f * scale, tubeArea.width, 24.0f * scale}, 18.0f * scale, brand::BRAND_ORANGE, TextAlign::Center);
        } else {
            // Vein: thinner wall, wider lumen, animated one-way valve flaps
            const float wallT = 10.0f * scale;
            const float lumenH = 82.0f * scale;
            DrawRectangleRec({tubeArea.x + 14.0f * scale, midY - lumenH * 0.5f - wallT, tubeArea.width - 28.0f * scale, wallT}, ToRaylibColor(brand::BRAND_NAVY));
            DrawRectangleRec({tubeArea.x + 14.0f * scale, midY + lumenH * 0.5f, tubeArea.width - 28.0f * scale, wallT}, ToRaylibColor(brand::BRAND_NAVY));
            DrawRectangleRec({tubeArea.x + 14.0f * scale, midY - lumenH * 0.5f, tubeArea.width - 28.0f * scale, lumenH}, ToRaylibColor(brand::PALE_BLUE));
            // Animated valve at center
            const float vx = tubeArea.x + tubeArea.width * 0.5f;
            const float openAmt = 14.0f * scale + 18.0f * scale * std::abs(std::sin(t * 2.2f));
            DrawLineEx({vx - 18.0f * scale, midY - lumenH * 0.5f}, {vx + 10.0f * scale, midY - openAmt}, 5.0f * scale, ToRaylibColor(brand::BRAND_ORANGE));
            DrawLineEx({vx - 18.0f * scale, midY + lumenH * 0.5f}, {vx + 10.0f * scale, midY + openAmt}, 5.0f * scale, ToRaylibColor(brand::BRAND_ORANGE));
            for (int c = 0; c < 4; ++c) {
                const float p = std::fmod(t * 0.45f + static_cast<float>(c) * 0.25f, 1.0f);
                const float px = tubeArea.x + 26.0f * scale + p * (tubeArea.width - 52.0f * scale);
                DrawCircleV({px, midY + ((c % 2 == 0) ? -12.0f : 12.0f) * scale}, 10.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
            }
            DrawAlignedText(fonts.bold, "One-way valve stops backflow", {tubeArea.x, tubeArea.y + tubeArea.height - 26.0f * scale, tubeArea.width, 22.0f * scale}, 18.0f * scale, brand::BRAND_NAVY, TextAlign::Center);
        }

        // Direction & Wall thickness text
        DrawWrappedText(fonts.bold, vessels[i].direction, {card.x + 24.0f * scale, card.y + 340.0f * scale, card.width - 48.0f * scale, 64.0f * scale}, 24.0f * scale, 1.25f, vessels[i].accent, TextAlign::Center);
        DrawWrappedText(fonts.regular, vessels[i].wall, {card.x + 24.0f * scale, card.y + 420.0f * scale, card.width - 48.0f * scale, 130.0f * scale}, 23.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Center);
    }

    // Bottom Soft Peach misconception alert bar
    const Rectangle hintBar{marginX, topY + cardsH + 22.0f * scale, w - 2.0f * marginX, contentH - cardsH - 22.0f * scale};
    DrawRoundedCard(hintBar, 0.08f, brand::SOFT_PEACH, brand::BRAND_RED, 2.5f * scale);
    DrawAlignedText(fonts.bold, "AVOID THIS MISTAKE", {hintBar.x + 30.0f * scale, hintBar.y + 18.0f * scale, 320.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_RED, TextAlign::Left);
    const std::string hintText = !scene.bloodVessels.hint.empty()
        ? scene.bloodVessels.hint
        : "Do not judge arteries vs. veins by colour alone! Judge by DIRECTION: Artery = Away from heart; Vein = Returns to heart (including the lung-to-heart vein carrying oxygen!).";
    DrawWrappedText(fonts.regular, hintText, {hintBar.x + 30.0f * scale, hintBar.y + 54.0f * scale, hintBar.width - 60.0f * scale, hintBar.height - 68.0f * scale}, 26.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Left);
}

} // namespace studytomy
