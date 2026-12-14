#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace studytomy {

struct Rgba {
    std::uint8_t r{0};
    std::uint8_t g{0};
    std::uint8_t b{0};
    std::uint8_t a{255};

    constexpr bool operator==(const Rgba&) const = default;
};

struct Vec2 {
    float x{0.0f};
    float y{0.0f};
};

struct SafeArea {
    float left{0.0f};
    float top{0.0f};
    float right{0.0f};
    float bottom{0.0f};
    float width{0.0f};
    float height{0.0f};
};

inline SafeArea ComputeSafeArea(int width, int height, float marginRatio = 0.05f) {
    const float mx = static_cast<float>(width) * marginRatio;
    const float my = static_cast<float>(height) * marginRatio;
    return SafeArea{
        mx,
        my,
        static_cast<float>(width) - mx,
        static_cast<float>(height) - my,
        static_cast<float>(width) - 2.0f * mx,
        static_cast<float>(height) - 2.0f * my,
    };
}

struct VideoConfig {
    int width{1920};
    int height{1080};
    int fps{30};

    static constexpr int kMinWidth = 320;
    static constexpr int kMaxWidth = 3840;
    static constexpr int kMinHeight = 240;
    static constexpr int kMaxHeight = 2160;
    static constexpr int kMinFps = 1;
    static constexpr int kMaxFps = 60;
};

enum class EasingType {
    Linear,
    EaseIn,
    EaseOut,
    EaseInOut
};

enum class SceneType {
    TitleCard,
    AngleAnimation,
    NumberLine,
    FractionVisual,
    GraphPlot,
    PracticeQuestion,
    RecapCard,
    CirculatorySystem,
    BloodVessels,
    AnimalCirculation,
    PrecisionGeometry,
    BarChart,
    MisconceptionBuster
};

struct AngleParams {
    double fromDegrees{0.0};
    double toDegrees{90.0};
    bool showProtractor{true};
    bool showRightAngleSquare{true};
    std::string label;
    std::string hint;
};

struct NumberLineParams {
    double minValue{0.0};
    double maxValue{10.0};
    double step{1.0};
    double startValue{0.0};
    double jumpDelta{3.0};
    int jumpCount{2};
    std::string label;
    std::string hint;
};

struct FractionParams {
    int numerator{3};
    int denominator{4};
    int compareNumerator{0};
    int compareDenominator{0};
    bool showCircle{true};
    std::string label;
    std::string hint;
};

struct GraphParams {
    double minX{-5.0};
    double maxX{5.0};
    double minY{-5.0};
    double maxY{5.0};
    double slope{1.0};
    double intercept{1.0};
    double highlightX{2.0};
    std::string equationLabel{"y = x + 1"};
    std::string hint;
};

struct PracticeQuestionParams {
    std::string question;
    std::string hint;
    std::string answer;
    std::string explanation;
    double questionStart{0.0};
    double questionEnd{0.0};
    double thinkingStart{0.0};
    double thinkingEnd{0.0};
    double answerStart{0.0};
    double answerEnd{0.0};
    double visualAngleDegrees{65.0};
    bool showAngleDiagram{false};
};

struct TitleRecapParams {
    std::string heading;
    std::string subheading;
    std::vector<std::string> bullets;
    std::string badgeText;
};

struct CirculatoryParams {
    std::string mode{"overview"}; // "overview" | "heart_chambers" | "double_loop_pathway"
    double bpm{80.0};
    int highlightStep{0};
    std::string label;
    std::string hint;
};

struct BloodVesselsParams {
    int activeVessel{-1}; // -1 = all, 0 = artery, 1 = capillary, 2 = vein
    std::string label;
    std::string hint;
};

struct AnimalCirculationParams {
    int activeAnimal{-1}; // -1 = sequence all, 0 = fish, 1 = frog, 2 = bird
    std::string label;
    std::string hint;
};

struct BarChartParams {
    std::vector<std::string> labels;
    std::vector<double> values;
    std::string unit{"bpm"};
    double yMax{160.0};
    double yStep{40.0};
    std::string averageText;
    std::string conclusion;
    std::string hint;
};

struct MisconceptionItem {
    std::string mistake;
    std::string fix;
};

struct MisconceptionParams {
    std::vector<MisconceptionItem> items;
    std::string hint;
};

struct SceneSpec {
    bool circulationPack = false;
    std::vector<double> focusTimes;
    int focusAt(double time, int fallback) const {
        if (focusTimes.empty()) return fallback;
        int index = 0;
        for (double cue : focusTimes) if (time >= cue) ++index;
        return index;
    }
    std::string id;
    SceneType type{SceneType::TitleCard};
    double startTime{0.0};
    double endTime{0.0};
    EasingType easing{EasingType::EaseInOut};
    std::string title;
    std::string subtitle;
    std::string captionText;
    int zOrder{0};
    std::uint32_t seed{42};

    TitleRecapParams titleRecap;
    AngleParams angle;
    NumberLineParams numberLine;
    FractionParams fraction;
    GraphParams graph;
    PracticeQuestionParams practice;
    CirculatoryParams circulatory;
    BloodVesselsParams bloodVessels;
    AnimalCirculationParams animalCirculation;
    std::string geometryDir, geometryLabel, geometryFormula, geometryResult;
    int geometryViews{1};
    BarChartParams barChart;
    MisconceptionParams misconception;
};

struct CompiledTimeline {
    int schemaVersion{1};
    std::string id;
    std::string title;
    std::string subject;
    int year{5};
    std::string theme{"studytomy"};
    VideoConfig video;
    double totalDuration{0.0};
    std::vector<SceneSpec> scenes;

    static constexpr double kMaxDurationSeconds = 600.0;
    static constexpr std::size_t kMaxScenes = 60;
};

} // namespace studytomy
