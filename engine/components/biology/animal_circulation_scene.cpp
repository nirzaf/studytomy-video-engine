#include "engine/components/biology/animal_circulation_scene.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <cmath>
#include <string>

namespace studytomy {

void RenderAnimalCirculationScene(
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
    const float cardsH = contentH * 0.77f;
    const float gap = 28.0f * scale;
    const float cardW = (w - 2.0f * marginX - 2.0f * gap) / 3.0f;
    const float t = static_cast<float>(frame.localTime);

    const int activeIdx = scene.animalCirculation.activeAnimal >= 0
        ? scene.animalCirculation.activeAnimal
        : (scene.focusAt(frame.localTime, static_cast<int>(std::floor(frame.normalizedProgress * 3.0f)) % 3));

    struct AnimalCard {
        const char* name;
        const char* loopType;
        const char* gasOrgan;
        const char* summary;
    };
    const AnimalCard animals[3] = {
        {"FISH", "Single Loop", "Gills", "Blood visits heart once per trip:\nHeart -> Gills -> Body -> Heart"},
        {"FROG (Amphibian)", "Dual Gas Pickup", "Lungs + Moist Skin", "3-chamber heart blends flows:\npicks up O2 at lungs and skin"},
        {"BIRD & MAMMAL", "Double Loop", "Lungs", "4-chamber heart keeps O2-rich &\nlow-O2 blood cleanly separated"},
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

        DrawRoundedCard({card.x + 24.0f * scale, card.y + 22.0f * scale, card.width - 48.0f * scale, 50.0f * scale}, 0.25f, brand::BRAND_NAVY, brand::BRAND_NAVY, 0.0f);
        DrawAlignedText(fonts.bold, animals[i].name, {card.x + 24.0f * scale, card.y + 32.0f * scale, card.width - 48.0f * scale, 30.0f * scale}, 26.0f * scale, brand::PURE_WHITE, TextAlign::Center);
        DrawAlignedText(fonts.bold, animals[i].loopType, {card.x + 24.0f * scale, card.y + 84.0f * scale, card.width - 48.0f * scale, 28.0f * scale}, 23.0f * scale, brand::BRAND_RED, TextAlign::Center);

        // Diagram box
        const Rectangle diag{card.x + 28.0f * scale, card.y + 124.0f * scale, card.width - 56.0f * scale, 290.0f * scale};
        DrawRoundedCard(diag, 0.06f, brand::PURE_WHITE, brand::WithAlpha(brand::BRAND_NAVY, 45), 1.5f * scale);

        const float midX = diag.x + diag.width * 0.5f;
        const float topNodeY = diag.y + 52.0f * scale;
        const float midNodeY = diag.y + diag.height * 0.5f;
        const float botNodeY = diag.y + diag.height - 52.0f * scale;
        const float beat = 1.0f + 0.09f * std::pow(std::max(0.0f, std::sin(t * 4.5f + static_cast<float>(i))), 3.0f);

        if (i == 0) {
            // Single loop: Heart -> Gills -> Body -> Heart
            DrawCircleLinesV({midX, midNodeY}, 90.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
            DrawRoundedCard({midX - 75.0f * scale, topNodeY - 22.0f * scale, 150.0f * scale, 42.0f * scale}, 0.25f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.0f * scale);
            DrawAlignedText(fonts.bold, "GILLS", {midX - 75.0f * scale, topNodeY - 13.0f * scale, 150.0f * scale, 24.0f * scale}, 20.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

            DrawRoundedCard({midX - 75.0f * scale, botNodeY - 22.0f * scale, 150.0f * scale, 42.0f * scale}, 0.25f, brand::PALE_BLUE, brand::BRAND_NAVY, 2.0f * scale);
            DrawAlignedText(fonts.bold, "BODY", {midX - 75.0f * scale, botNodeY - 13.0f * scale, 150.0f * scale, 24.0f * scale}, 20.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

            DrawCircleV({midX - 90.0f * scale, midNodeY}, 24.0f * scale * beat, ToRaylibColor(brand::BRAND_RED));
            DrawAlignedText(fonts.bold, "H", {midX - 110.0f * scale, midNodeY - 12.0f * scale, 40.0f * scale, 24.0f * scale}, 20.0f * scale, brand::PURE_WHITE, TextAlign::Center);

            const float ang = t * 1.6f;
            DrawCircleV({midX + 90.0f * scale * std::cos(ang), midNodeY + 90.0f * scale * std::sin(ang)}, 8.0f * scale, ToRaylibColor(brand::BRAND_ORANGE));
        } else if (i == 1) {
            // Frog: Heart in middle, Lungs + Skin at top, Body at bottom
            DrawCircleLinesV({midX, (topNodeY + midNodeY) * 0.5f}, 48.0f * scale, ToRaylibColor(brand::BRAND_ORANGE));
            DrawCircleLinesV({midX, (botNodeY + midNodeY) * 0.5f}, 48.0f * scale, ToRaylibColor(brand::BRAND_NAVY));

            DrawRoundedCard({midX - 115.0f * scale, topNodeY - 22.0f * scale, 230.0f * scale, 42.0f * scale}, 0.25f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.0f * scale);
            DrawAlignedText(fonts.bold, "LUNGS + SKIN", {midX - 115.0f * scale, topNodeY - 13.0f * scale, 230.0f * scale, 24.0f * scale}, 20.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

            DrawRoundedCard({midX - 75.0f * scale, botNodeY - 22.0f * scale, 150.0f * scale, 42.0f * scale}, 0.25f, brand::PALE_BLUE, brand::BRAND_NAVY, 2.0f * scale);
            DrawAlignedText(fonts.bold, "BODY", {midX - 75.0f * scale, botNodeY - 13.0f * scale, 150.0f * scale, 24.0f * scale}, 20.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

            DrawCircleV({midX, midNodeY}, 26.0f * scale * beat, ToRaylibColor(brand::BRAND_ORANGE));
            DrawAlignedText(fonts.bold, "3C", {midX - 20.0f * scale, midNodeY - 12.0f * scale, 40.0f * scale, 24.0f * scale}, 20.0f * scale, brand::PURE_WHITE, TextAlign::Center);

            const float ang = t * 1.8f;
            DrawCircleV({midX + 48.0f * scale * std::cos(ang), (topNodeY + midNodeY) * 0.5f + 48.0f * scale * std::sin(ang)}, 7.0f * scale, ToRaylibColor(brand::BRAND_RED));
            DrawCircleV({midX + 48.0f * scale * std::cos(-ang), (botNodeY + midNodeY) * 0.5f + 48.0f * scale * std::sin(-ang)}, 7.0f * scale, ToRaylibColor(brand::BRAND_NAVY));
        } else {
            // Bird / Mammal: clean double loop with 4-chamber heart
            DrawCircleLinesV({midX, (topNodeY + midNodeY) * 0.5f}, 48.0f * scale, ToRaylibColor(brand::BRAND_RED));
            DrawCircleLinesV({midX, (botNodeY + midNodeY) * 0.5f}, 48.0f * scale, ToRaylibColor(brand::BRAND_RED));

            DrawRoundedCard({midX - 85.0f * scale, topNodeY - 22.0f * scale, 170.0f * scale, 42.0f * scale}, 0.25f, brand::SOFT_PEACH, brand::BRAND_RED, 2.0f * scale);
            DrawAlignedText(fonts.bold, "LUNGS", {midX - 85.0f * scale, topNodeY - 13.0f * scale, 170.0f * scale, 24.0f * scale}, 20.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

            DrawRoundedCard({midX - 85.0f * scale, botNodeY - 22.0f * scale, 170.0f * scale, 42.0f * scale}, 0.25f, brand::PALE_BLUE, brand::BRAND_NAVY, 2.0f * scale);
            DrawAlignedText(fonts.bold, "BODY", {midX - 85.0f * scale, botNodeY - 13.0f * scale, 170.0f * scale, 24.0f * scale}, 20.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

            // 4-chamber heart split Navy / Red
            DrawGradientSector({midX, midNodeY}, 28.0f * scale * beat, 90.0f, 270.0f, brand::BRAND_NAVY, brand::NAVY_SECONDARY, 18);
            DrawGradientSector({midX, midNodeY}, 28.0f * scale * beat, -90.0f, 90.0f, brand::BRAND_ORANGE, brand::BRAND_RED, 18);
            DrawAlignedText(fonts.bold, "4C", {midX - 20.0f * scale, midNodeY - 12.0f * scale, 40.0f * scale, 24.0f * scale}, 20.0f * scale, brand::PURE_WHITE, TextAlign::Center);

            const float ang = t * 2.2f;
            DrawCircleV({midX + 48.0f * scale * std::cos(ang), (topNodeY + midNodeY) * 0.5f + 48.0f * scale * std::sin(ang)}, 7.5f * scale, ToRaylibColor(brand::BRAND_RED));
            DrawCircleV({midX + 48.0f * scale * std::cos(ang + 3.14f), (botNodeY + midNodeY) * 0.5f + 48.0f * scale * std::sin(ang + 3.14f)}, 7.5f * scale, ToRaylibColor(brand::BRAND_ORANGE));
        }

        DrawWrappedText(fonts.regular, animals[i].summary, {card.x + 24.0f * scale, card.y + 432.0f * scale, card.width - 48.0f * scale, 130.0f * scale}, 23.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Center);
    }

    const Rectangle hintBar{marginX, topY + cardsH + 22.0f * scale, w - 2.0f * marginX, contentH - cardsH - 22.0f * scale};
    DrawRoundedCard(hintBar, 0.08f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);
    DrawAlignedText(fonts.bold, "SHARED DESIGN ACROSS VERTEBRATES", {hintBar.x + 30.0f * scale, hintBar.y + 18.0f * scale, 520.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_RED, TextAlign::Left);
    const std::string hint = !scene.animalCirculation.hint.empty()
        ? scene.animalCirculation.hint
        : "Fish, frogs, birds, and humans all rely on a muscular heart, blood vessels, and blood to transport oxygen and remove waste.";
    DrawWrappedText(fonts.regular, hint, {hintBar.x + 30.0f * scale, hintBar.y + 54.0f * scale, hintBar.width - 60.0f * scale, hintBar.height - 68.0f * scale}, 26.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Left);
}

} // namespace studytomy
