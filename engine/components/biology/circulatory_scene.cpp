#include "engine/components/biology/circulatory_scene.hpp"
#include "engine/animation/easing.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

namespace studytomy {

namespace {

Vector2 QuadBezier(Vector2 p0, Vector2 p1, Vector2 p2, float t) {
    const float u = 1.0f - t;
    return Vector2{
        u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x,
        u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y
    };
}

void DrawQuadTube(Vector2 p0, Vector2 p1, Vector2 p2, float thickness, Rgba color, int segs = 32) {
    const Color rc = ToRaylibColor(color);
    Vector2 prev = p0;
    for (int i = 1; i <= segs; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segs);
        const Vector2 cur = QuadBezier(p0, p1, p2, t);
        DrawLineEx(prev, cur, thickness, rc);
        prev = cur;
    }
}

void DrawBloodCellsAlongQuad(
    Vector2 p0,
    Vector2 p1,
    Vector2 p2,
    float timeSec,
    float speed,
    int count,
    float radius,
    Rgba cellColor,
    Rgba coreColor
) {
    for (int i = 0; i < count; ++i) {
        const float phase = std::fmod(timeSec * speed + static_cast<float>(i) / static_cast<float>(count), 1.0f);
        const Vector2 pos = QuadBezier(p0, p1, p2, phase);
        DrawCircleV(pos, radius, ToRaylibColor(cellColor));
        DrawCircleV(pos, radius * 0.45f, ToRaylibColor(coreColor));
    }
}

void DrawQuadMidArrow(Vector2 p0, Vector2 p1, Vector2 p2, float t, float thickness, float headLen, Rgba color) {
    const Vector2 a = QuadBezier(p0, p1, p2, std::max(0.0f, t - 0.04f));
    const Vector2 b = QuadBezier(p0, p1, p2, std::min(1.0f, t + 0.04f));
    DrawArrow(a, b, thickness, headLen, color);
}

void DrawHeartBadge(Vector2 center, float radius, float pulseBeat, Rgba leftColor, Rgba rightColor, float scale) {
    const float s = 1.0f + 0.11f * pulseBeat;
    const float r = radius * s;
    // Right half (learner's left on diagram): Brand Navy (low-O2 blood)
    DrawGradientSector(center, r, 90.0f, 270.0f, rightColor, brand::NAVY_SECONDARY, 28);
    // Left half (learner's right on diagram): Orange->Red gradient (O2-rich blood)
    DrawGradientSector(center, r, -90.0f, 90.0f, leftColor, brand::BRAND_RED, 28);
    // Septum divider
    DrawLineEx(
        {center.x, center.y - r * 0.88f},
        {center.x, center.y + r * 0.88f},
        4.0f * scale,
        ToRaylibColor(brand::PURE_WHITE)
    );
    DrawCircleLinesV(center, r, ToRaylibColor(brand::BRAND_NAVY));
}

void RenderOverviewMode(
    const SceneSpec& scene,
    const ActiveSceneFrame& frame,
    const FontSet& fonts,
    Rectangle panel,
    Rectangle infoCard,
    Rectangle hintCard,
    float scale,
    float pulseBeat
) {
    const float t = static_cast<float>(frame.localTime);
    const Vector2 heart{panel.x + panel.width * 0.50f, panel.y + panel.height * 0.44f};
    const Vector2 lungs{panel.x + panel.width * 0.50f, panel.y + panel.height * 0.17f};
    const Vector2 body{panel.x + panel.width * 0.50f, panel.y + panel.height * 0.78f};

    // Subtle human torso silhouette in Pale Blue / White
    DrawRoundedCard(
        Rectangle{panel.x + panel.width * 0.19f, panel.y + 24.0f * scale, panel.width * 0.62f, panel.height - 48.0f * scale},
        0.16f,
        brand::WithAlpha(brand::PURE_WHITE, 210),
        brand::WithAlpha(brand::BRAND_NAVY, 55),
        2.5f * scale
    );

    // Ribcage protective arcs around heart
    for (int i = -1; i <= 1; ++i) {
        const float ry = heart.y + static_cast<float>(i) * 28.0f * scale;
        DrawDashedLine(
            {heart.x - 105.0f * scale, ry},
            {heart.x + 105.0f * scale, ry},
            3.0f * scale,
            10.0f * scale,
            8.0f * scale,
            brand::WithAlpha(brand::BRAND_NAVY, 55)
        );
    }

    // Vessels connecting Heart <-> Lungs and Heart <-> Body
    // 1. Heart -> Lungs (Right side, Brand Navy)
    const Vector2 hl0{heart.x - 42.0f * scale, heart.y - 36.0f * scale};
    const Vector2 hl1{heart.x - 175.0f * scale, (heart.y + lungs.y) * 0.5f};
    const Vector2 hl2{lungs.x - 75.0f * scale, lungs.y + 32.0f * scale};
    DrawQuadTube(hl0, hl1, hl2, 13.0f * scale, brand::WithAlpha(brand::BRAND_NAVY, 190));
    DrawBloodCellsAlongQuad(hl0, hl1, hl2, t, 0.35f, 4, 7.0f * scale, brand::BRAND_NAVY, brand::PURE_WHITE);
    DrawQuadMidArrow(hl0, hl1, hl2, 0.52f, 5.0f * scale, 18.0f * scale, brand::BRAND_ORANGE);

    // 2. Lungs -> Heart (Oxygenated return, Brand Red)
    const Vector2 lh0{lungs.x + 75.0f * scale, lungs.y + 32.0f * scale};
    const Vector2 lh1{heart.x + 175.0f * scale, (heart.y + lungs.y) * 0.5f};
    const Vector2 lh2{heart.x + 42.0f * scale, heart.y - 36.0f * scale};
    DrawQuadTube(lh0, lh1, lh2, 13.0f * scale, brand::WithAlpha(brand::BRAND_RED, 200));
    DrawBloodCellsAlongQuad(lh0, lh1, lh2, t, 0.35f, 4, 7.0f * scale, brand::BRAND_RED, brand::BRAND_ORANGE);
    DrawQuadMidArrow(lh0, lh1, lh2, 0.52f, 5.0f * scale, 18.0f * scale, brand::BRAND_ORANGE);

    // 3. Heart -> Body Muscles (Oxygen + Food delivery, Brand Red)
    const Vector2 hb0{heart.x + 44.0f * scale, heart.y + 38.0f * scale};
    const Vector2 hb1{heart.x + 215.0f * scale, (heart.y + body.y) * 0.52f};
    const Vector2 hb2{body.x + 95.0f * scale, body.y - 26.0f * scale};
    DrawQuadTube(hb0, hb1, hb2, 15.0f * scale, brand::WithAlpha(brand::BRAND_RED, 215));
    DrawBloodCellsAlongQuad(hb0, hb1, hb2, t, 0.32f, 5, 7.5f * scale, brand::BRAND_RED, brand::BRAND_ORANGE);
    DrawQuadMidArrow(hb0, hb1, hb2, 0.50f, 5.0f * scale, 20.0f * scale, brand::BRAND_ORANGE);

    // 4. Body -> Heart (CO2 waste return, Brand Navy)
    const Vector2 bh0{body.x - 95.0f * scale, body.y - 26.0f * scale};
    const Vector2 bh1{heart.x - 215.0f * scale, (heart.y + body.y) * 0.52f};
    const Vector2 bh2{heart.x - 44.0f * scale, heart.y + 38.0f * scale};
    DrawQuadTube(bh0, bh1, bh2, 15.0f * scale, brand::WithAlpha(brand::BRAND_NAVY, 195));
    DrawBloodCellsAlongQuad(bh0, bh1, bh2, t, 0.32f, 5, 7.5f * scale, brand::BRAND_NAVY, brand::PURE_WHITE);
    DrawQuadMidArrow(bh0, bh1, bh2, 0.50f, 5.0f * scale, 20.0f * scale, brand::BRAND_ORANGE);

    // Organ nodes: Lungs, Heart, Active Muscles, plus Teamwork badges (Digestive & Kidneys)
    const Rectangle lungsBox{lungs.x - 150.0f * scale, lungs.y - 42.0f * scale, 300.0f * scale, 84.0f * scale};
    DrawRoundedCard(lungsBox, 0.25f, brand::PALE_BLUE, brand::BRAND_NAVY, 2.5f * scale);
    DrawAlignedText(fonts.bold, "LUNGS", {lungsBox.x, lungsBox.y + 12.0f * scale, lungsBox.width, 30.0f * scale}, 26.0f * scale, brand::BRAND_NAVY, TextAlign::Center);
    DrawAlignedText(fonts.regular, "O2 in  |  CO2 out", {lungsBox.x, lungsBox.y + 44.0f * scale, lungsBox.width, 26.0f * scale}, 20.0f * scale, brand::BRAND_RED, TextAlign::Center);

    DrawHeartBadge(heart, 58.0f * scale, pulseBeat, brand::BRAND_ORANGE, brand::BRAND_NAVY, scale);
    DrawAlignedText(fonts.bold, "HEART", {heart.x - 80.0f * scale, heart.y + 68.0f * scale, 160.0f * scale, 28.0f * scale}, 22.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

    const Rectangle bodyBox{body.x - 170.0f * scale, body.y - 42.0f * scale, 340.0f * scale, 86.0f * scale};
    DrawRoundedCard(bodyBox, 0.22f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);
    DrawAlignedText(fonts.bold, "ACTIVE MUSCLES & ORGANS", {bodyBox.x, bodyBox.y + 12.0f * scale, bodyBox.width, 30.0f * scale}, 22.0f * scale, brand::BRAND_NAVY, TextAlign::Center);
    DrawAlignedText(fonts.regular, "Use food + O2 -> release energy", {bodyBox.x, bodyBox.y + 46.0f * scale, bodyBox.width, 26.0f * scale}, 20.0f * scale, brand::BRAND_RED, TextAlign::Center);

    // Side organ teamwork pills
    const Rectangle digPill{panel.x + 28.0f * scale, panel.y + panel.height * 0.43f, 200.0f * scale, 68.0f * scale};
    DrawRoundedCard(digPill, 0.22f, brand::PURE_WHITE, brand::BRAND_ORANGE, 2.0f * scale);
    DrawAlignedText(fonts.bold, "Digestive System", {digPill.x + 8.0f * scale, digPill.y + 10.0f * scale, digPill.width - 16.0f * scale, 24.0f * scale}, 19.0f * scale, brand::BRAND_NAVY, TextAlign::Center);
    DrawAlignedText(fonts.regular, "Supplies food", {digPill.x + 8.0f * scale, digPill.y + 36.0f * scale, digPill.width - 16.0f * scale, 22.0f * scale}, 18.0f * scale, brand::BRAND_ORANGE, TextAlign::Center);

    const Rectangle kidPill{panel.x + panel.width - 228.0f * scale, panel.y + panel.height * 0.43f, 200.0f * scale, 68.0f * scale};
    DrawRoundedCard(kidPill, 0.22f, brand::PURE_WHITE, brand::BRAND_NAVY, 2.0f * scale);
    DrawAlignedText(fonts.bold, "Kidneys", {kidPill.x + 8.0f * scale, kidPill.y + 10.0f * scale, kidPill.width - 16.0f * scale, 24.0f * scale}, 19.0f * scale, brand::BRAND_NAVY, TextAlign::Center);
    DrawAlignedText(fonts.regular, "Filter liquid waste", {kidPill.x + 8.0f * scale, kidPill.y + 36.0f * scale, kidPill.width - 16.0f * scale, 22.0f * scale}, 18.0f * scale, brand::BRAND_RED, TextAlign::Center);

    // Right info & hint cards
    DrawAlignedText(fonts.bold, "3 MAIN PARTS", {infoCard.x + 32.0f * scale, infoCard.y + 26.0f * scale, infoCard.width - 64.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_ORANGE, TextAlign::Left);
    const char* parts[3] = {"1. Heart — fist-sized pump", "2. Blood vessels — body's tubes", "3. Blood — delivery & waste van"};
    for (int i = 0; i < 3; ++i) {
        const float y = infoCard.y + 72.0f * scale + static_cast<float>(i) * 58.0f * scale;
        DrawRoundedCard(Rectangle{infoCard.x + 28.0f * scale, y, infoCard.width - 56.0f * scale, 46.0f * scale}, 0.25f, brand::PURE_WHITE, brand::WithAlpha(brand::BRAND_NAVY, 70), 1.5f * scale);
        DrawAlignedText(fonts.bold, parts[i], {infoCard.x + 44.0f * scale, y + 9.0f * scale, infoCard.width - 88.0f * scale, 28.0f * scale}, 24.0f * scale, brand::BRAND_NAVY, TextAlign::Left);
    }

    char bpmBuf[48];
    std::snprintf(bpmBuf, sizeof(bpmBuf), "Live Pulse: %.0f bpm", scene.circulatory.bpm);
    DrawRoundedCard(Rectangle{infoCard.x + 28.0f * scale, infoCard.y + 268.0f * scale, infoCard.width - 56.0f * scale, 56.0f * scale}, 0.25f, brand::BRAND_NAVY, brand::BRAND_ORANGE, 2.0f * scale);
    DrawAlignedText(fonts.bold, bpmBuf, {infoCard.x + 44.0f * scale, infoCard.y + 281.0f * scale, infoCard.width - 88.0f * scale, 32.0f * scale}, 26.0f * scale, brand::PURE_WHITE, TextAlign::Center);

    const std::string desc = !scene.circulatory.label.empty() ? scene.circulatory.label : "Blood delivers food and oxygen while clearing carbon dioxide.";
    DrawWrappedText(fonts.regular, desc, {infoCard.x + 32.0f * scale, infoCard.y + 344.0f * scale, infoCard.width - 64.0f * scale, 110.0f * scale}, 26.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Left);

    DrawAlignedText(fonts.bold, "REAL-LIFE LINK", {hintCard.x + 32.0f * scale, hintCard.y + 24.0f * scale, hintCard.width - 64.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_RED, TextAlign::Left);
    const std::string hint = !scene.circulatory.hint.empty() ? scene.circulatory.hint : "Make a fist to see your heart size. Active muscles need faster deliveries!";
    DrawWrappedText(fonts.regular, hint, {hintCard.x + 32.0f * scale, hintCard.y + 64.0f * scale, hintCard.width - 64.0f * scale, hintCard.height - 84.0f * scale}, 26.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Left);
}

void RenderHeartChambersMode(
    const SceneSpec& scene,
    const ActiveSceneFrame& frame,
    const FontSet& fonts,
    Rectangle panel,
    Rectangle infoCard,
    Rectangle hintCard,
    float scale,
    float pulseBeat
) {
    const float t = static_cast<float>(frame.localTime);
    const float beatScale = 1.0f + 0.045f * pulseBeat;
    const float cx = panel.x + panel.width * 0.5f;
    const float cy = panel.y + panel.height * 0.52f;
    const float boxW = 470.0f * scale * beatScale;
    const float boxH = 440.0f * scale * beatScale;

    // Right side of heart (on viewer's LEFT): Brand Navy -> low-O2 blood to Lungs
    const Rectangle rightSide{cx - boxW * 0.5f, cy - boxH * 0.5f, boxW * 0.49f, boxH};
    // Left side of heart (on viewer's RIGHT): Brand Red -> O2-rich blood to Body
    const Rectangle leftSide{cx + boxW * 0.01f, cy - boxH * 0.5f, boxW * 0.49f, boxH};

    DrawRoundedCard(rightSide, 0.14f, brand::BRAND_NAVY, brand::PURE_WHITE, 3.0f * scale);
    DrawRoundedCard(leftSide, 0.14f, brand::BRAND_RED, brand::BRAND_ORANGE, 3.0f * scale);

    // Atrium / Ventricle horizontal valve dividers
    const float valveGap = 24.0f * scale + 12.0f * scale * (1.0f - pulseBeat);
    const float midY = cy - 18.0f * scale;
    DrawLineEx({rightSide.x + 14.0f * scale, midY}, {cx - valveGap, midY}, 5.0f * scale, ToRaylibColor(brand::PURE_WHITE));
    DrawLineEx({leftSide.x + valveGap, midY}, {leftSide.x + leftSide.width - 14.0f * scale, midY}, 5.0f * scale, ToRaylibColor(brand::PURE_WHITE));

    // Chamber labels
    DrawAlignedText(fonts.bold, "RIGHT SIDE", {rightSide.x, rightSide.y + 22.0f * scale, rightSide.width, 32.0f * scale}, 26.0f * scale, brand::PURE_WHITE, TextAlign::Center);
    DrawAlignedText(fonts.regular, "(Low-O2 blood)", {rightSide.x, rightSide.y + 58.0f * scale, rightSide.width, 26.0f * scale}, 20.0f * scale, brand::PALE_BLUE, TextAlign::Center);
    DrawWrappedText(fonts.bold, "Pumps to\nLUNGS", {rightSide.x + 16.0f * scale, cy + 56.0f * scale, rightSide.width - 32.0f * scale, 80.0f * scale}, 28.0f * scale, 1.25f, brand::PURE_WHITE, TextAlign::Center);

    DrawAlignedText(fonts.bold, "LEFT SIDE", {leftSide.x, leftSide.y + 22.0f * scale, leftSide.width, 32.0f * scale}, 26.0f * scale, brand::PURE_WHITE, TextAlign::Center);
    DrawAlignedText(fonts.regular, "(O2-rich blood)", {leftSide.x, leftSide.y + 58.0f * scale, leftSide.width, 26.0f * scale}, 20.0f * scale, brand::SOFT_PEACH, TextAlign::Center);
    DrawWrappedText(fonts.bold, "Pumps to\nBODY", {leftSide.x + 16.0f * scale, cy + 56.0f * scale, leftSide.width - 32.0f * scale, 80.0f * scale}, 28.0f * scale, 1.25f, brand::PURE_WHITE, TextAlign::Center);

    // Animated blood flow arrows entering/leaving top of heart
    DrawArrow({rightSide.x - 110.0f * scale, cy - 110.0f * scale}, {rightSide.x + 12.0f * scale, cy - 110.0f * scale}, 7.0f * scale, 20.0f * scale, brand::BRAND_NAVY);
    DrawAlignedText(fonts.bold, "From Body", {panel.x + 30.0f * scale, cy - 152.0f * scale, 210.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

    DrawArrow({rightSide.x + rightSide.width * 0.5f, rightSide.y - 6.0f * scale}, {rightSide.x + rightSide.width * 0.5f, panel.y + 54.0f * scale}, 7.0f * scale, 20.0f * scale, brand::BRAND_ORANGE);
    DrawAlignedText(fonts.bold, "To lungs", {rightSide.x - 10.0f * scale, panel.y + 18.0f * scale, rightSide.width + 10.0f * scale, 30.0f * scale}, 21.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

    DrawArrow({leftSide.x + leftSide.width + 110.0f * scale, cy - 110.0f * scale}, {leftSide.x + leftSide.width - 12.0f * scale, cy - 110.0f * scale}, 7.0f * scale, 20.0f * scale, brand::BRAND_RED);
    DrawAlignedText(fonts.bold, "From Lungs", {leftSide.x + leftSide.width + 18.0f * scale, cy - 152.0f * scale, 200.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_RED, TextAlign::Center);

    DrawArrow({leftSide.x + leftSide.width * 0.5f, leftSide.y - 6.0f * scale}, {leftSide.x + leftSide.width * 0.5f, panel.y + 54.0f * scale}, 8.0f * scale, 22.0f * scale, brand::BRAND_RED);
    DrawAlignedText(fonts.bold, "To body", {leftSide.x, panel.y + 18.0f * scale, leftSide.width + 20.0f * scale, 30.0f * scale}, 21.0f * scale, brand::BRAND_RED, TextAlign::Center);

    // Animated cells circulating inside the chambers
    for (int i = 0; i < 4; ++i) {
        const float p = std::fmod(t * 0.45f + static_cast<float>(i) * 0.25f, 1.0f);
        const float ry = rightSide.y + 100.0f * scale + p * (rightSide.height - 130.0f * scale);
        DrawCircleV({rightSide.x + rightSide.width * 0.5f, ry}, 8.0f * scale, ToRaylibColor(brand::PALE_BLUE));
        DrawCircleV({leftSide.x + leftSide.width * 0.5f, ry}, 8.0f * scale, ToRaylibColor(brand::BRAND_ORANGE));
    }

    // Bottom wall thickness note
    DrawRoundedCard(Rectangle{panel.x + 36.0f * scale, panel.y + panel.height - 74.0f * scale, panel.width - 72.0f * scale, 52.0f * scale}, 0.25f, brand::PURE_WHITE, brand::BRAND_NAVY, 2.0f * scale);
    DrawAlignedText(fonts.bold, "The left side has a thicker wall to pump blood farther.", {panel.x + 52.0f * scale, panel.y + panel.height - 60.0f * scale, panel.width - 104.0f * scale, 28.0f * scale}, 20.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

    // Info & Hint cards
    DrawAlignedText(fonts.bold, "TWO SIDES OF THE HEART", {infoCard.x + 32.0f * scale, infoCard.y + 26.0f * scale, infoCard.width - 64.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_ORANGE, TextAlign::Left);
    DrawWrappedText(fonts.regular, "Why does the heart have two sides?\n\n• Right side pumps low-oxygen blood to the lungs.\n\n• Left side pumps oxygen-rich blood to the rest of the body.", {infoCard.x + 32.0f * scale, infoCard.y + 72.0f * scale, infoCard.width - 64.0f * scale, 320.0f * scale}, 27.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Left);

    DrawAlignedText(fonts.bold, "DIAGRAM TIP", {hintCard.x + 32.0f * scale, hintCard.y + 24.0f * scale, hintCard.width - 64.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_RED, TextAlign::Left);
    const std::string hint = !scene.circulatory.hint.empty() ? scene.circulatory.hint : "Diagrams show the heart facing you — so the patient's Right side appears on your Left!";
    DrawWrappedText(fonts.regular, hint, {hintCard.x + 32.0f * scale, hintCard.y + 64.0f * scale, hintCard.width - 64.0f * scale, hintCard.height - 84.0f * scale}, 26.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Left);
}

void RenderDoubleLoopMode(
    const SceneSpec& scene,
    const ActiveSceneFrame& frame,
    const FontSet& fonts,
    Rectangle panel,
    Rectangle infoCard,
    Rectangle hintCard,
    float scale,
    float pulseBeat
) {
    const int activeStep = scene.focusAt(frame.localTime, static_cast<int>(std::floor(frame.normalizedProgress * 4.0f)) % 4);
    const float t = static_cast<float>(frame.localTime);

    const Vector2 heart{panel.x + panel.width * 0.50f, panel.y + panel.height * 0.50f};
    const Vector2 lungs{panel.x + panel.width * 0.50f, panel.y + panel.height * 0.16f};
    const Vector2 body{panel.x + panel.width * 0.50f, panel.y + panel.height * 0.84f};

    // Four pathway steps around the figure-8 double loop
    struct StepArc {
        Vector2 p0, p1, p2;
        Rgba baseCol;
        const char* title;
    };
    const StepArc steps[4] = {
        {{heart.x - 40.0f * scale, heart.y - 34.0f * scale}, {heart.x - 240.0f * scale, (heart.y + lungs.y) * 0.5f}, {lungs.x - 80.0f * scale, lungs.y + 20.0f * scale}, brand::BRAND_NAVY, "1. Heart -> Lungs"},
        {{lungs.x + 80.0f * scale, lungs.y + 20.0f * scale}, {heart.x + 240.0f * scale, (heart.y + lungs.y) * 0.5f}, {heart.x + 40.0f * scale, heart.y - 34.0f * scale}, brand::BRAND_RED, "2. Lungs -> Heart (O2 vein!)"},
        {{heart.x + 40.0f * scale, heart.y + 34.0f * scale}, {heart.x + 260.0f * scale, (heart.y + body.y) * 0.5f}, {body.x + 85.0f * scale, body.y - 20.0f * scale}, brand::BRAND_RED, "3. Heart -> Body"},
        {{body.x - 85.0f * scale, body.y - 20.0f * scale}, {heart.x - 260.0f * scale, (heart.y + body.y) * 0.5f}, {heart.x - 40.0f * scale, heart.y + 34.0f * scale}, brand::BRAND_NAVY, "4. Body -> Heart"},
    };

    for (int i = 0; i < 4; ++i) {
        const bool isActive = (i == activeStep);
        const float thick = isActive ? 18.0f * scale : 11.0f * scale;
        const Rgba col = isActive ? brand::BRAND_ORANGE : brand::WithAlpha(steps[i].baseCol, 150);
        DrawQuadTube(steps[i].p0, steps[i].p1, steps[i].p2, thick, col);
        DrawBloodCellsAlongQuad(steps[i].p0, steps[i].p1, steps[i].p2, t, isActive ? 0.45f : 0.25f, isActive ? 5 : 3, isActive ? 8.5f * scale : 6.0f * scale, steps[i].baseCol, brand::PURE_WHITE);
        DrawQuadMidArrow(steps[i].p0, steps[i].p1, steps[i].p2, 0.50f, 5.0f * scale, 22.0f * scale, isActive ? brand::BRAND_RED : brand::BRAND_NAVY);
    }

    // Organ pills
    DrawRoundedCard({lungs.x - 135.0f * scale, lungs.y - 36.0f * scale, 270.0f * scale, 66.0f * scale}, 0.25f, brand::PURE_WHITE, brand::BRAND_NAVY, 2.5f * scale);
    DrawAlignedText(fonts.bold, "LUNGS (Gas Exchange)", {lungs.x - 135.0f * scale, lungs.y - 18.0f * scale, 270.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

    DrawHeartBadge(heart, 56.0f * scale, pulseBeat, brand::BRAND_ORANGE, brand::BRAND_NAVY, scale);

    DrawRoundedCard({body.x - 145.0f * scale, body.y - 34.0f * scale, 290.0f * scale, 66.0f * scale}, 0.25f, brand::PURE_WHITE, brand::BRAND_NAVY, 2.5f * scale);
    DrawAlignedText(fonts.bold, "BODY CELLS & MUSCLES", {body.x - 145.0f * scale, body.y - 16.0f * scale, 290.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_NAVY, TextAlign::Center);

    // Step list in right infoCard
    DrawAlignedText(fonts.bold, "4-STEP BLOOD PATHWAY", {infoCard.x + 32.0f * scale, infoCard.y + 26.0f * scale, infoCard.width - 64.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_ORANGE, TextAlign::Left);
    for (int i = 0; i < 4; ++i) {
        const float y = infoCard.y + 76.0f * scale + static_cast<float>(i) * 86.0f * scale;
        const bool isActive = (i == activeStep);
        if (!scene.focusTimes.empty() && i > activeStep) continue;
        const Rgba fill = isActive ? brand::BRAND_NAVY : brand::PURE_WHITE;
        const Rgba border = isActive ? brand::BRAND_ORANGE : brand::WithAlpha(brand::BRAND_NAVY, 70);
        const Rgba txt = isActive ? brand::PURE_WHITE : brand::BRAND_NAVY;
        DrawRoundedCard({infoCard.x + 28.0f * scale, y, infoCard.width - 56.0f * scale, 70.0f * scale}, 0.2f, fill, border, isActive ? 3.0f * scale : 1.5f * scale);
        DrawAlignedText(fonts.bold, steps[i].title, {infoCard.x + 46.0f * scale, y + 20.0f * scale, infoCard.width - 92.0f * scale, 30.0f * scale}, 25.0f * scale, txt, TextAlign::Left);
    }

    DrawAlignedText(fonts.bold, "KEY EXCEPTION", {hintCard.x + 32.0f * scale, hintCard.y + 24.0f * scale, hintCard.width - 64.0f * scale, 30.0f * scale}, 22.0f * scale, brand::BRAND_RED, TextAlign::Left);
    const std::string hint = !scene.circulatory.hint.empty() ? scene.circulatory.hint : "Step 2 (Lungs -> Heart) is a VEIN returning to the heart — yet it carries O2-rich blood!";
    DrawWrappedText(fonts.regular, hint, {hintCard.x + 32.0f * scale, hintCard.y + 64.0f * scale, hintCard.width - 64.0f * scale, hintCard.height - 84.0f * scale}, 26.0f * scale, 1.35f, brand::BRAND_NAVY, TextAlign::Left);
}

} // namespace

void RenderCirculatoryScene(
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

    const Rectangle panel{marginX, topY, 1080.0f * scale, contentH};
    DrawRoundedCard(panel, 0.04f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 60), 2.5f * scale);

    const float colX = panel.x + panel.width + 36.0f * scale;
    const float colW = w - marginX - colX;
    const Rectangle infoCard{colX, topY, colW, contentH * 0.60f};
    DrawRoundedCard(infoCard, 0.06f, brand::PALE_BLUE, brand::WithAlpha(brand::BRAND_NAVY, 70), 2.5f * scale);

    const Rectangle hintCard{colX, infoCard.y + infoCard.height + 24.0f * scale, colW, contentH - infoCard.height - 24.0f * scale};
    DrawRoundedCard(hintCard, 0.06f, brand::SOFT_PEACH, brand::BRAND_ORANGE, 2.5f * scale);

    // Real-time systolic/diastolic beat envelope driven by BPM
    const double beatsPerSec = scene.circulatory.bpm / 60.0;
    const float phase = static_cast<float>(std::fmod(frame.localTime * beatsPerSec, 1.0));
    const float pulseBeat = std::pow(std::max(0.0f, std::sin(phase * std::numbers::pi_v<float>)), 3.0f);

    if (scene.circulatory.mode == "heart_chambers") {
        RenderHeartChambersMode(scene, frame, fonts, panel, infoCard, hintCard, scale, pulseBeat);
    } else if (scene.circulatory.mode == "double_loop_pathway") {
        RenderDoubleLoopMode(scene, frame, fonts, panel, infoCard, hintCard, scale, pulseBeat);
    } else {
        RenderOverviewMode(scene, frame, fonts, panel, infoCard, hintCard, scale, pulseBeat);
    }
}

} // namespace studytomy
