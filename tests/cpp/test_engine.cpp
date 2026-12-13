#include "engine/animation/easing.hpp"
#include "engine/animation/timeline.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/core/json_loader.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#define TEST_ASSERT(cond)                                                              \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            std::fprintf(stderr, "TEST FAILED (%s:%d): %s\n", __FILE__, __LINE__, #cond); \
            std::exit(1);                                                              \
        }                                                                              \
    } while (false)

namespace {

void TestBrandPalette() {
    using namespace studytomy::brand;
    TEST_ASSERT((BRAND_NAVY == studytomy::Rgba{0, 48, 75, 255}));
    TEST_ASSERT((WARM_WHITE == studytomy::Rgba{255, 247, 238, 255}));
    TEST_ASSERT((BRAND_ORANGE == studytomy::Rgba{244, 127, 32, 255}));
    TEST_ASSERT((BRAND_RED == studytomy::Rgba{213, 41, 40, 255}));
    TEST_ASSERT((PALE_BLUE == studytomy::Rgba{228, 239, 245, 255}));
    TEST_ASSERT((SOFT_PEACH == studytomy::Rgba{255, 228, 207, 255}));
    TEST_ASSERT((PURE_WHITE == studytomy::Rgba{255, 255, 255, 255}));
    TEST_ASSERT((NAVY_SECONDARY == studytomy::Rgba{0, 49, 72, 255}));
    TEST_ASSERT((NAVY_GRADIENT_START == studytomy::Rgba{0, 48, 73, 255}));

    const auto mid = SampleOrangeToRed(0.5f);
    TEST_ASSERT(mid.r >= 213 && mid.r <= 244);
    TEST_ASSERT(mid.g >= 41 && mid.g <= 127);
}

void TestEasingFunctions() {
    using namespace studytomy::anim;
    TEST_ASSERT(std::abs(Linear(0.0f) - 0.0f) < 1e-5f);
    TEST_ASSERT(std::abs(Linear(1.0f) - 1.0f) < 1e-5f);
    TEST_ASSERT(std::abs(EaseIn(0.0f) - 0.0f) < 1e-5f);
    TEST_ASSERT(std::abs(EaseIn(1.0f) - 1.0f) < 1e-5f);
    TEST_ASSERT(std::abs(EaseOut(0.0f) - 0.0f) < 1e-5f);
    TEST_ASSERT(std::abs(EaseOut(1.0f) - 1.0f) < 1e-5f);
    TEST_ASSERT(std::abs(EaseInOut(0.0f) - 0.0f) < 1e-5f);
    TEST_ASSERT(std::abs(EaseInOut(0.5f) - 0.5f) < 1e-5f);
    TEST_ASSERT(std::abs(EaseInOut(1.0f) - 1.0f) < 1e-5f);

    float prev = -1.0f;
    for (int i = 0; i <= 20; ++i) {
        const float t = static_cast<float>(i) / 20.0f;
        const float v = EaseInOut(t);
        TEST_ASSERT(v >= prev);
        prev = v;
    }
}

void TestTimelineAndFrameClock() {
    using namespace studytomy;
    TEST_ASSERT(std::abs(TimelineEvaluator::FrameTime(0, 30) - 0.0) < 1e-9);
    TEST_ASSERT(std::abs(TimelineEvaluator::FrameTime(15, 30) - 0.5) < 1e-9);
    TEST_ASSERT(std::abs(TimelineEvaluator::FrameTime(900, 30) - 30.0) < 1e-9);
    TEST_ASSERT(TimelineEvaluator::TotalFrames(30.0, 30) == 900);

    const std::string validJson = R"({
      "schemaVersion": 1,
      "id": "unit-test",
      "title": "Test Lesson",
      "subject": "Mathematics",
      "year": 5,
      "theme": "studytomy",
      "video": {"width": 1920, "height": 1080, "fps": 30},
      "totalDuration": 10.0,
      "scenes": [
        {
          "id": "s1",
          "type": "title_card",
          "startTime": 0.0,
          "endTime": 4.0,
          "params": {"heading": "Hello"}
        },
        {
          "id": "s2",
          "type": "angle_animation",
          "startTime": 4.0,
          "endTime": 10.0,
          "easing": "easeInOut",
          "params": {"from": 0, "to": 90}
        }
      ]
    })";

    const LoadResult res = LoadCompiledTimelineFromString(validJson);
    TEST_ASSERT(res.ok);
    TimelineEvaluator eval(res.timeline);
    const auto f1 = eval.EvaluateAt(2.0);
    TEST_ASSERT(f1.has_value() && f1->scene->id == "s1");
    TEST_ASSERT(std::abs(f1->normalizedProgress - 0.5f) < 1e-4f);

    const auto f2 = eval.EvaluateAt(7.0);
    TEST_ASSERT(f2.has_value() && f2->scene->id == "s2");
    TEST_ASSERT(std::abs(f2->normalizedProgress - 0.5f) < 1e-4f);

    const std::string cadJson = R"({
      "schemaVersion": 1, "id": "cad-test", "title": "Solid",
      "video": {"width": 960, "height": 540, "fps": 30}, "totalDuration": 2,
      "scenes": [{"id":"cad","type":"precision_geometry","startTime":0,"endTime":2,
                  "params":{"views":45,"label":"dimensions","formula":"volume","result":"result"}}]
    })";
    auto cad = LoadCompiledTimelineFromString(cadJson);
    TEST_ASSERT(cad.ok && cad.timeline.scenes[0].type == SceneType::PrecisionGeometry);
    TEST_ASSERT(cad.timeline.scenes[0].geometryViews == 45);
    auto unsafe = cadJson;
    unsafe.replace(unsafe.find("\"cad\""), 5, "\"../cad\"");
    TEST_ASSERT(!LoadCompiledTimelineFromString(unsafe).ok);

    const std::string bioJson = R"({
      "schemaVersion": 1,
      "id": "bio-test",
      "title": "Circulatory System",
      "subject": "Primary Science",
      "year": 6,
      "video": {"width": 1920, "height": 1080, "fps": 30},
      "totalDuration": 25.0,
      "scenes": [
        {"id": "c1", "type": "circulatory_system", "startTime": 0, "endTime": 5, "params": {"mode": "overview", "bpm": 85}},
        {"id": "c2", "type": "blood_vessels", "startTime": 5, "endTime": 10, "params": {"activeVessel": 0}},
        {"id": "c3", "type": "animal_circulation", "startTime": 10, "endTime": 15, "params": {"activeAnimal": 2}},
        {"id": "c4", "type": "bar_chart", "startTime": 15, "endTime": 20, "params": {"labels": ["Rest", "Jump"], "values": [88, 140], "unit": "bpm", "yMax": 160, "yStep": 40}},
        {"id": "c5", "type": "misconception_buster", "startTime": 20, "endTime": 25, "params": {"items": [{"mistake": "Use thumb", "fix": "Use two fingers"}]}}
      ]
    })";
    const LoadResult bioRes = LoadCompiledTimelineFromString(bioJson);
    TEST_ASSERT(bioRes.ok);
    TEST_ASSERT(bioRes.timeline.scenes.size() == 5);
    TEST_ASSERT(bioRes.timeline.scenes[3].barChart.values[1] == 140.0);
}

void TestSecurityAndBoundsRejection() {
    using namespace studytomy;

    const std::string badType = R"({
      "schemaVersion": 1, "id": "bad", "title": "Bad",
      "totalDuration": 5.0,
      "scenes": [{"id": "s1", "type": "shell_exec", "startTime": 0, "endTime": 5}]
    })";
    TEST_ASSERT(!LoadCompiledTimelineFromString(badType).ok);

    const std::string badDur = R"({
      "schemaVersion": 1, "id": "bad", "title": "Bad",
      "totalDuration": 999.0,
      "scenes": [{"id": "s1", "type": "title_card", "startTime": 0, "endTime": 10}]
    })";
    TEST_ASSERT(!LoadCompiledTimelineFromString(badDur).ok);

    const std::string badVideo = R"({
      "schemaVersion": 1, "id": "bad", "title": "Bad",
      "video": {"width": 99999, "height": 1080, "fps": 30},
      "totalDuration": 5.0,
      "scenes": [{"id": "s1", "type": "title_card", "startTime": 0, "endTime": 5}]
    })";
    TEST_ASSERT(!LoadCompiledTimelineFromString(badVideo).ok);
}

} // namespace

int main() {
    TestBrandPalette();
    TestEasingFunctions();
    TestTimelineAndFrameClock();
    TestSecurityAndBoundsRejection();
    std::printf("All C++ engine unit tests passed.\n");
    return 0;
}
