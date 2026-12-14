#include "engine/components/common/title_scene.hpp"
#include "engine/animation/easing.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/particles.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>

namespace studytomy {

void RenderTitleOrRecapScene(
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
    const float marginX = 110.0f * scale;

    // Dark Brand Navy (#00304B) full-bleed card
    ClearBackground(ToRaylibColor(brand::BRAND_NAVY));

    // Subtle deterministic background particles + White circuit lines
    ParticleSystem particles(
        scene.seed,
        18,
        Rectangle{0.0f, 0.0f, w, h},
        brand::WithAlpha(brand::PURE_WHITE, 26),
        brand::WithAlpha(brand::BRAND_ORANGE, 32)
    );
    particles.DrawAtTime(static_cast<float>(frame.localTime));
    DrawCircuitAccent(Rectangle{0.0f, 0.0f, w, h}, scale * 1.35f, 44);

    DrawAlignedText(fonts.bold, "STUDYTOMY", {marginX, 80*scale, 410*scale, 40*scale},
                    30*scale, brand::PURE_WHITE, TextAlign::Left, 4*scale);

    // Narrated cards use the actual start of each spoken line.
    const auto& card = scene.titleRecap;
    if (!card.bullets.empty() && card.bullets.size() <= 4 &&
        scene.focusTimes.size() == card.bullets.size()) {
        auto box = [scale](float x, float y, float width, float height) {
            return Rectangle{x*scale, y*scale, width*scale, height*scale};
        };
        const std::string badge = card.badgeText.empty() ? timeline.subject : card.badgeText;
        DrawAlignedText(fonts.bold, badge, box(110,278,690,48), 30*scale, brand::BRAND_ORANGE);
        DrawWrappedText(fonts.bold, card.heading, box(110,365,670,258), 70*scale, 1.12f, brand::PURE_WHITE);
        DrawGradientRectH(box(110,650,155,8), brand::BRAND_ORANGE, brand::BRAND_RED);
        DrawWrappedText(fonts.regular, card.subheading, box(110,705,655,172), 35*scale, 1.24f, brand::PALE_BLUE);
        for (std::size_t i=0; i<card.bullets.size(); ++i) {
            const float age = float(frame.localTime - scene.focusTimes[i]);
            const float reveal = anim::EaseOut(std::clamp(age / .34f, 0.f, 1.f));
            const bool current = age >= 0 && (i+1 == card.bullets.size() || frame.localTime < scene.focusTimes[i+1]);
            const float y = 546.f - 93.f*card.bullets.size() + 186.f*i;
            const float x = 825.f + 30.f*(1-reveal);
            const auto accent = current ? brand::BRAND_ORANGE : brand::WithAlpha(brand::PURE_WHITE, 68);
            DrawRoundedCard(box(x,y,935,160), .18f, age<0 ? brand::NAVY_SECONDARY :
                            (current ? brand::SOFT_PEACH : brand::PALE_BLUE), accent, 3*scale);
            DrawAlignedText(fonts.bold, "0"+std::to_string(i+1), box(x+30,y+52,90,54),
                            45*scale, age<0 ? accent : brand::BRAND_RED, TextAlign::Center);
            if (age >= 0) {
                DrawWrappedText(fonts.bold, card.bullets[i], box(x+155,y+34,746,108),
                                37*scale, 1.21f, brand::WithAlpha(brand::BRAND_NAVY, static_cast<unsigned char>(255*reveal)));
            }
        }
        return;
    }

    // Subject / Year pill in Secondary Navy (#003148)
    std::string badgeText = scene.titleRecap.badgeText;
    if (badgeText.empty()) {
        if (!timeline.subject.empty()) {
            badgeText = timeline.subject + "  •  Year " + std::to_string(timeline.year);
        } else if (scene.type == SceneType::RecapCard) {
            badgeText = "Lesson Recap";
        }
    }
    if (!badgeText.empty()) {
        const float pillW = 420.0f * scale;
        const float pillH = 54.0f * scale;
        const Rectangle pill{marginX, 210.0f * scale, pillW, pillH};
        DrawRoundedCard(pill, 0.45f, brand::NAVY_SECONDARY, brand::WithAlpha(brand::PURE_WHITE, 100), 2.0f * scale);
        DrawAlignedText(
            fonts.bold,
            badgeText,
            Rectangle{pill.x + 20.0f * scale, pill.y + 12.0f * scale, pill.width - 40.0f * scale, 32.0f * scale},
            26.0f * scale,
            brand::PURE_WHITE,
            TextAlign::Center
        );
    }

    const float enterT = anim::EaseOut(std::clamp(frame.normalizedProgress * 3.0f, 0.0f, 1.0f));
    const float slideOffset = (1.0f - enterT) * 32.0f * scale;

    const std::string heading = !scene.titleRecap.heading.empty()
        ? scene.titleRecap.heading
        : (!scene.title.empty() ? scene.title : timeline.title);

    DrawWrappedText(
        fonts.bold,
        heading,
        Rectangle{marginX, 300.0f * scale + slideOffset, w - 2.0f * marginX, 220.0f * scale},
        84.0f * scale,
        1.15f,
        brand::PURE_WHITE,
        TextAlign::Left
    );

    // Thin Orange -> Red gradient highlight bar
    const float barW = 240.0f * scale * enterT;
    if (barW > 4.0f) {
        DrawGradientRectH(
            Rectangle{marginX, 498.0f * scale, barW, 10.0f * scale},
            brand::BRAND_ORANGE,
            brand::BRAND_RED
        );
    }

    const std::string subheading = !scene.titleRecap.subheading.empty()
        ? scene.titleRecap.subheading
        : scene.subtitle;
    if (!subheading.empty()) {
        DrawWrappedText(
            fonts.regular,
            subheading,
            Rectangle{marginX, 540.0f * scale + slideOffset * 0.5f, w * 0.72f, 140.0f * scale},
            40.0f * scale,
            1.3f,
            brand::WithAlpha(brand::PURE_WHITE, 230),
            TextAlign::Left
        );
    }

    // Recap bullets (staggered reveal)
    if (!scene.titleRecap.bullets.empty()) {
        float y = 650.0f * scale;
        const std::size_t count = scene.titleRecap.bullets.size();
        for (std::size_t i = 0; i < count; ++i) {
            const float threshold = 0.12f + 0.16f * static_cast<float>(i);
            const float bt = anim::EaseOut(std::clamp((frame.normalizedProgress - threshold) * 4.0f, 0.0f, 1.0f));
            if (bt <= 0.02f) {
                continue;
            }
            const std::uint8_t alpha = static_cast<std::uint8_t>(255.0f * bt);
            const float bx = marginX + (1.0f - bt) * 24.0f * scale;
            DrawCircleV(Vector2{bx + 12.0f * scale, y + 20.0f * scale}, 9.0f * scale, ToRaylibColor(brand::WithAlpha(brand::BRAND_ORANGE, alpha)));
            DrawAlignedText(
                fonts.regular,
                scene.titleRecap.bullets[i],
                Rectangle{bx + 36.0f * scale, y, w * 0.75f, 44.0f * scale},
                34.0f * scale,
                brand::WithAlpha(brand::PURE_WHITE, alpha),
                TextAlign::Left
            );
            y += 62.0f * scale;
        }
    }
}

} // namespace studytomy
