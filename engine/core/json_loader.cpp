#include "engine/core/json_loader.hpp"

#include <cmath>
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <sstream>

namespace studytomy {

namespace {

bool IsFiniteNumber(const nlohmann::json& j) {
    return j.is_number() && std::isfinite(j.get<double>());
}

bool ValidateStringField(const nlohmann::json& obj, const char* key, std::string& out, bool required = false) {
    if (!obj.contains(key)) {
        return !required;
    }
    if (!obj.at(key).is_string()) {
        return false;
    }
    out = obj.at(key).get<std::string>();
    return true;
}

bool ValidateNumberField(const nlohmann::json& obj, const char* key, double& out, bool required = false) {
    if (!obj.contains(key)) {
        return !required;
    }
    if (!IsFiniteNumber(obj.at(key))) {
        return false;
    }
    out = obj.at(key).get<double>();
    return true;
}

bool ValidateIntField(const nlohmann::json& obj, const char* key, int& out, bool required = false) {
    if (!obj.contains(key)) {
        return !required;
    }
    if (!obj.at(key).is_number_integer()) {
        return false;
    }
    out = obj.at(key).get<int>();
    return true;
}

} // namespace

bool ParseSceneType(const std::string& value, SceneType& out) {
    if (value == "title_card") {
        out = SceneType::TitleCard;
        return true;
    }
    if (value == "angle_animation") {
        out = SceneType::AngleAnimation;
        return true;
    }
    if (value == "number_line") {
        out = SceneType::NumberLine;
        return true;
    }
    if (value == "fraction_visual") {
        out = SceneType::FractionVisual;
        return true;
    }
    if (value == "graph_plot") {
        out = SceneType::GraphPlot;
        return true;
    }
    if (value == "practice_question") {
        out = SceneType::PracticeQuestion;
        return true;
    }
    if (value == "recap_card") {
        out = SceneType::RecapCard;
        return true;
    }
    if (value == "circulatory_system") {
        out = SceneType::CirculatorySystem;
        return true;
    }
    if (value == "blood_vessels") {
        out = SceneType::BloodVessels;
        return true;
    }
    if (value == "animal_circulation") {
        out = SceneType::AnimalCirculation;
        return true;
    }
    if (value == "precision_geometry") {
        out = SceneType::PrecisionGeometry;
        return true;
    }
    if (value == "bar_chart") {
        out = SceneType::BarChart;
        return true;
    }
    if (value == "misconception_buster") {
        out = SceneType::MisconceptionBuster;
        return true;
    }
    return false;
}

bool ParseEasingType(const std::string& value, EasingType& out) {
    if (value == "linear") {
        out = EasingType::Linear;
        return true;
    }
    if (value == "easeIn") {
        out = EasingType::EaseIn;
        return true;
    }
    if (value == "easeOut") {
        out = EasingType::EaseOut;
        return true;
    }
    if (value == "easeInOut") {
        out = EasingType::EaseInOut;
        return true;
    }
    return false;
}

LoadResult LoadCompiledTimelineFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        return LoadResult{false, {}, "Cannot open timeline file: " + path};
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    auto result = LoadCompiledTimelineFromString(ss.str());
    for (auto& scene : result.timeline.scenes) {
        if (scene.type == SceneType::PrecisionGeometry) {
            scene.geometryDir = (std::filesystem::path(path).parent_path() / "geometry" / scene.id).string();
        }
    }
    return result;
}

LoadResult LoadCompiledTimelineFromString(const std::string& jsonText) {
    nlohmann::json root;
    try {
        root = nlohmann::json::parse(jsonText);
    } catch (const std::exception& ex) {
        return LoadResult{false, {}, std::string("Invalid JSON: ") + ex.what()};
    }

    if (!root.is_object()) {
        return LoadResult{false, {}, "Timeline root must be a JSON object."};
    }

    CompiledTimeline tl;
    if (!ValidateIntField(root, "schemaVersion", tl.schemaVersion, true) || tl.schemaVersion != 1) {
        return LoadResult{false, {}, "Unsupported or missing schemaVersion (expected 1)."};
    }
    if (!ValidateStringField(root, "id", tl.id, true) || tl.id.empty()) {
        return LoadResult{false, {}, "Missing or empty timeline id."};
    }
    if (!ValidateStringField(root, "title", tl.title, true) || tl.title.empty()) {
        return LoadResult{false, {}, "Missing or empty timeline title."};
    }
    if (!ValidateStringField(root, "subject", tl.subject, false)) {
        return LoadResult{false, {}, "Invalid subject string."};
    }
    if (!ValidateIntField(root, "year", tl.year, false)) {
        return LoadResult{false, {}, "Invalid year integer."};
    }
    if (!ValidateStringField(root, "theme", tl.theme, false)) {
        return LoadResult{false, {}, "Invalid theme string."};
    }
    if (!ValidateNumberField(root, "totalDuration", tl.totalDuration, true)) {
        return LoadResult{false, {}, "Missing or invalid totalDuration."};
    }
    if (tl.totalDuration <= 0.0 || tl.totalDuration > CompiledTimeline::kMaxDurationSeconds) {
        return LoadResult{false, {}, "totalDuration out of bounds (0, 600]."};
    }

    if (root.contains("video")) {
        const auto& v = root.at("video");
        if (!v.is_object()) {
            return LoadResult{false, {}, "video field must be an object."};
        }
        if (!ValidateIntField(v, "width", tl.video.width, false) ||
            !ValidateIntField(v, "height", tl.video.height, false) ||
            !ValidateIntField(v, "fps", tl.video.fps, false)) {
            return LoadResult{false, {}, "Invalid video settings types."};
        }
    }

    if (tl.video.width < VideoConfig::kMinWidth || tl.video.width > VideoConfig::kMaxWidth ||
        tl.video.height < VideoConfig::kMinHeight || tl.video.height > VideoConfig::kMaxHeight ||
        tl.video.fps < VideoConfig::kMinFps || tl.video.fps > VideoConfig::kMaxFps) {
        return LoadResult{false, {}, "Video dimensions or fps exceed allowed limits."};
    }

    if (!root.contains("scenes") || !root.at("scenes").is_array()) {
        return LoadResult{false, {}, "Missing scenes array."};
    }
    const auto& scenesJson = root.at("scenes");
    if (scenesJson.empty() || scenesJson.size() > CompiledTimeline::kMaxScenes) {
        return LoadResult{false, {}, "Scene count must be between 1 and 60."};
    }

    for (const auto& sj : scenesJson) {
        if (!sj.is_object()) {
            return LoadResult{false, {}, "Each scene entry must be an object."};
        }
        SceneSpec scene;
        if (!ValidateStringField(sj, "id", scene.id, true) || scene.id.empty()) {
            return LoadResult{false, {}, "Scene missing id."};
        }
        std::string typeStr;
        if (!ValidateStringField(sj, "type", typeStr, true) || !ParseSceneType(typeStr, scene.type)) {
            return LoadResult{false, {}, "Unknown or missing scene type: " + typeStr};
        }
        if (!ValidateNumberField(sj, "startTime", scene.startTime, true) ||
            !ValidateNumberField(sj, "endTime", scene.endTime, true)) {
            return LoadResult{false, {}, "Scene missing startTime or endTime."};
        }
        if (scene.startTime < 0.0 || scene.endTime <= scene.startTime || scene.endTime > tl.totalDuration + 0.05) {
            return LoadResult{false, {}, "Invalid scene time bounds in scene: " + scene.id};
        }
        std::string easingStr = "easeInOut";
        if (!ValidateStringField(sj, "easing", easingStr, false) || !ParseEasingType(easingStr, scene.easing)) {
            return LoadResult{false, {}, "Unknown easing in scene: " + scene.id};
        }
        ValidateStringField(sj, "title", scene.title, false);
        ValidateStringField(sj, "subtitle", scene.subtitle, false);
        ValidateStringField(sj, "captionText", scene.captionText, false);
        ValidateIntField(sj, "zOrder", scene.zOrder, false);
        if (sj.contains("seed") && sj.at("seed").is_number_unsigned()) {
            scene.seed = sj.at("seed").get<std::uint32_t>();
        }

        const auto params = sj.contains("params") && sj.at("params").is_object()
            ? sj.at("params")
            : nlohmann::json::object();

        scene.circulationPack = params.value("circulationPack", false);
        if (params.contains("focusTimes") && params["focusTimes"].is_array()) {
            for (const auto& cue : params["focusTimes"]) {
                if (IsFiniteNumber(cue)) scene.focusTimes.push_back(cue.get<double>());
            }
        }
        switch (scene.type) {
            case SceneType::TitleCard:
            case SceneType::RecapCard: {
                ValidateStringField(params, "heading", scene.titleRecap.heading, false);
                ValidateStringField(params, "subheading", scene.titleRecap.subheading, false);
                ValidateStringField(params, "badgeText", scene.titleRecap.badgeText, false);
                if (params.contains("bullets") && params.at("bullets").is_array()) {
                    for (const auto& b : params.at("bullets")) {
                        if (!b.is_string()) {
                            return LoadResult{false, {}, "Recap bullet must be a string."};
                        }
                        scene.titleRecap.bullets.push_back(b.get<std::string>());
                    }
                }
                break;
            }
            case SceneType::AngleAnimation: {
                if (!ValidateNumberField(params, "from", scene.angle.fromDegrees, false) ||
                    !ValidateNumberField(params, "to", scene.angle.toDegrees, false)) {
                    return LoadResult{false, {}, "Invalid angle bounds in scene: " + scene.id};
                }
                if (scene.angle.fromDegrees < 0.0 || scene.angle.fromDegrees > 360.0 ||
                    scene.angle.toDegrees < 0.0 || scene.angle.toDegrees > 360.0) {
                    return LoadResult{false, {}, "Angle degrees must be in [0, 360]."};
                }
                if (params.contains("showProtractor") && params.at("showProtractor").is_boolean()) {
                    scene.angle.showProtractor = params.at("showProtractor").get<bool>();
                }
                if (params.contains("showRightAngleSquare") && params.at("showRightAngleSquare").is_boolean()) {
                    scene.angle.showRightAngleSquare = params.at("showRightAngleSquare").get<bool>();
                }
                ValidateStringField(params, "label", scene.angle.label, false);
                ValidateStringField(params, "hint", scene.angle.hint, false);
                break;
            }
            case SceneType::NumberLine: {
                ValidateNumberField(params, "min", scene.numberLine.minValue, false);
                ValidateNumberField(params, "max", scene.numberLine.maxValue, false);
                ValidateNumberField(params, "step", scene.numberLine.step, false);
                ValidateNumberField(params, "start", scene.numberLine.startValue, false);
                ValidateNumberField(params, "jumpDelta", scene.numberLine.jumpDelta, false);
                ValidateIntField(params, "jumpCount", scene.numberLine.jumpCount, false);
                ValidateStringField(params, "label", scene.numberLine.label, false);
                ValidateStringField(params, "hint", scene.numberLine.hint, false);
                if (scene.numberLine.maxValue <= scene.numberLine.minValue || scene.numberLine.step <= 0.0) {
                    return LoadResult{false, {}, "Invalid number line range in scene: " + scene.id};
                }
                if (scene.numberLine.jumpCount < 0 || scene.numberLine.jumpCount > 20) {
                    return LoadResult{false, {}, "jumpCount out of bounds in scene: " + scene.id};
                }
                break;
            }
            case SceneType::FractionVisual: {
                ValidateIntField(params, "numerator", scene.fraction.numerator, false);
                ValidateIntField(params, "denominator", scene.fraction.denominator, false);
                ValidateIntField(params, "compareNumerator", scene.fraction.compareNumerator, false);
                ValidateIntField(params, "compareDenominator", scene.fraction.compareDenominator, false);
                if (params.contains("showCircle") && params.at("showCircle").is_boolean()) {
                    scene.fraction.showCircle = params.at("showCircle").get<bool>();
                }
                ValidateStringField(params, "label", scene.fraction.label, false);
                ValidateStringField(params, "hint", scene.fraction.hint, false);
                if (scene.fraction.denominator <= 0 || scene.fraction.denominator > 24 ||
                    scene.fraction.numerator < 0 || scene.fraction.numerator > scene.fraction.denominator) {
                    return LoadResult{false, {}, "Invalid fraction values in scene: " + scene.id};
                }
                break;
            }
            case SceneType::GraphPlot: {
                ValidateNumberField(params, "minX", scene.graph.minX, false);
                ValidateNumberField(params, "maxX", scene.graph.maxX, false);
                ValidateNumberField(params, "minY", scene.graph.minY, false);
                ValidateNumberField(params, "maxY", scene.graph.maxY, false);
                ValidateNumberField(params, "slope", scene.graph.slope, false);
                ValidateNumberField(params, "intercept", scene.graph.intercept, false);
                ValidateNumberField(params, "highlightX", scene.graph.highlightX, false);
                ValidateStringField(params, "equationLabel", scene.graph.equationLabel, false);
                ValidateStringField(params, "hint", scene.graph.hint, false);
                if (scene.graph.maxX <= scene.graph.minX || scene.graph.maxY <= scene.graph.minY) {
                    return LoadResult{false, {}, "Invalid graph axis bounds in scene: " + scene.id};
                }
                break;
            }
            case SceneType::PracticeQuestion: {
                ValidateStringField(params, "question", scene.practice.question, true);
                ValidateStringField(params, "hint", scene.practice.hint, false);
                ValidateStringField(params, "answer", scene.practice.answer, true);
                ValidateStringField(params, "explanation", scene.practice.explanation, false);
                ValidateNumberField(params, "questionStart", scene.practice.questionStart, false);
                ValidateNumberField(params, "questionEnd", scene.practice.questionEnd, false);
                ValidateNumberField(params, "thinkingStart", scene.practice.thinkingStart, false);
                ValidateNumberField(params, "thinkingEnd", scene.practice.thinkingEnd, false);
                ValidateNumberField(params, "answerStart", scene.practice.answerStart, false);
                ValidateNumberField(params, "answerEnd", scene.practice.answerEnd, false);
                ValidateNumberField(params, "visualAngleDegrees", scene.practice.visualAngleDegrees, false);
                if (params.contains("showAngleDiagram") && params.at("showAngleDiagram").is_boolean()) {
                    scene.practice.showAngleDiagram = params.at("showAngleDiagram").get<bool>();
                }
                break;
            }
            case SceneType::CirculatorySystem: {
                ValidateStringField(params, "mode", scene.circulatory.mode, false);
                if (scene.circulatory.mode != "overview" &&
                    scene.circulatory.mode != "heart_chambers" &&
                    scene.circulatory.mode != "double_loop_pathway") {
                    return LoadResult{false, {}, "Invalid circulatory_system mode in scene: " + scene.id};
                }
                if (!ValidateNumberField(params, "bpm", scene.circulatory.bpm, false) ||
                    scene.circulatory.bpm < 30.0 || scene.circulatory.bpm > 220.0) {
                    return LoadResult{false, {}, "Invalid bpm in scene: " + scene.id};
                }
                ValidateIntField(params, "highlightStep", scene.circulatory.highlightStep, false);
                ValidateStringField(params, "label", scene.circulatory.label, false);
                ValidateStringField(params, "hint", scene.circulatory.hint, false);
                break;
            }
            case SceneType::BloodVessels: {
                ValidateIntField(params, "activeVessel", scene.bloodVessels.activeVessel, false);
                ValidateStringField(params, "label", scene.bloodVessels.label, false);
                ValidateStringField(params, "hint", scene.bloodVessels.hint, false);
                break;
            }
            case SceneType::AnimalCirculation: {
                ValidateIntField(params, "activeAnimal", scene.animalCirculation.activeAnimal, false);
                ValidateStringField(params, "label", scene.animalCirculation.label, false);
                ValidateStringField(params, "hint", scene.animalCirculation.hint, false);
                break;
            }
            case SceneType::PrecisionGeometry: {
                if (scene.id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos ||
                    !ValidateIntField(params, "views", scene.geometryViews, true) ||
                    scene.geometryViews < 1 || scene.geometryViews > 120 ||
                    !ValidateStringField(params, "label", scene.geometryLabel, true) ||
                    !ValidateStringField(params, "formula", scene.geometryFormula, true) ||
                    !ValidateStringField(params, "result", scene.geometryResult, true)) {
                    return LoadResult{false, {}, "Invalid precision geometry: " + scene.id};
                }
                break;
            }
            case SceneType::BarChart: {
                if (!params.contains("labels") || !params.at("labels").is_array() ||
                    !params.contains("values") || !params.at("values").is_array()) {
                    return LoadResult{false, {}, "bar_chart requires labels and values arrays in scene: " + scene.id};
                }
                for (const auto& l : params.at("labels")) {
                    if (!l.is_string()) {
                        return LoadResult{false, {}, "bar_chart label must be string."};
                    }
                    scene.barChart.labels.push_back(l.get<std::string>());
                }
                for (const auto& v : params.at("values")) {
                    if (!IsFiniteNumber(v) || v.get<double>() < 0.0) {
                        return LoadResult{false, {}, "bar_chart value must be non-negative finite number."};
                    }
                    scene.barChart.values.push_back(v.get<double>());
                }
                if (scene.barChart.labels.empty() ||
                    scene.barChart.labels.size() != scene.barChart.values.size() ||
                    scene.barChart.labels.size() > 10) {
                    return LoadResult{false, {}, "bar_chart labels/values size mismatch or out of range [1,10]."};
                }
                ValidateStringField(params, "unit", scene.barChart.unit, false);
                ValidateNumberField(params, "yMax", scene.barChart.yMax, false);
                ValidateNumberField(params, "yStep", scene.barChart.yStep, false);
                ValidateStringField(params, "averageText", scene.barChart.averageText, false);
                ValidateStringField(params, "conclusion", scene.barChart.conclusion, false);
                ValidateStringField(params, "hint", scene.barChart.hint, false);
                if (scene.barChart.yMax <= 0.0 || scene.barChart.yStep <= 0.0) {
                    return LoadResult{false, {}, "bar_chart yMax and yStep must be > 0."};
                }
                break;
            }
            case SceneType::MisconceptionBuster: {
                if (!params.contains("items") || !params.at("items").is_array() || params.at("items").empty()) {
                    return LoadResult{false, {}, "misconception_buster requires non-empty items array."};
                }
                for (const auto& it : params.at("items")) {
                    if (!it.is_object()) {
                        return LoadResult{false, {}, "misconception item must be object."};
                    }
                    MisconceptionItem item;
                    if (!ValidateStringField(it, "mistake", item.mistake, true) ||
                        !ValidateStringField(it, "fix", item.fix, true)) {
                        return LoadResult{false, {}, "misconception item requires mistake and fix strings."};
                    }
                    scene.misconception.items.push_back(std::move(item));
                }
                ValidateStringField(params, "hint", scene.misconception.hint, false);
                break;
            }
        }

        tl.scenes.push_back(std::move(scene));
    }

    return LoadResult{true, std::move(tl), ""};
}

} // namespace studytomy
