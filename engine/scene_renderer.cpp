#include "engine/scene_renderer.hpp"
#include "engine/animation/timeline.hpp"
#include "engine/components/biology/animal_circulation_scene.hpp"
#include "engine/components/biology/blood_vessels_scene.hpp"
#include "engine/components/biology/circulatory_scene.hpp"
#include "engine/components/common/misconception_scene.hpp"
#include "engine/components/common/practice_question.hpp"
#include "engine/components/common/title_scene.hpp"
#include "engine/components/mathematics/angle_scene.hpp"
#include "engine/components/mathematics/bar_chart_scene.hpp"
#include "engine/components/mathematics/fraction_scene.hpp"
#include "engine/components/mathematics/graph_scene.hpp"
#include "engine/components/mathematics/number_line.hpp"
#include "engine/core/brand_theme.hpp"
#include "engine/typography/text_block.hpp"
#include "raylib.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace studytomy {

namespace {

void DrawSceneFrame(
    const CompiledTimeline& timeline,
    const ActiveSceneFrame& active,
    const FontSet& fonts,
    int width,
    int height
) {
    switch (active.scene->type) {
        case SceneType::TitleCard:
        case SceneType::RecapCard:
            RenderTitleOrRecapScene(timeline, active, fonts, width, height);
            break;
        case SceneType::AngleAnimation:
            RenderAngleScene(timeline, active, fonts, width, height);
            break;
        case SceneType::NumberLine:
            RenderNumberLineScene(timeline, active, fonts, width, height);
            break;
        case SceneType::FractionVisual:
            RenderFractionScene(timeline, active, fonts, width, height);
            break;
        case SceneType::GraphPlot:
            RenderGraphScene(timeline, active, fonts, width, height);
            break;
        case SceneType::PracticeQuestion:
            RenderPracticeQuestionScene(timeline, active, fonts, width, height);
            break;
        case SceneType::CirculatorySystem:
            RenderCirculatoryScene(timeline, active, fonts, width, height);
            break;
        case SceneType::BloodVessels:
            RenderBloodVesselsScene(timeline, active, fonts, width, height);
            break;
        case SceneType::AnimalCirculation:
            RenderAnimalCirculationScene(timeline, active, fonts, width, height);
            break;
        case SceneType::BarChart:
            RenderBarChartScene(timeline, active, fonts, width, height);
            break;
        case SceneType::MisconceptionBuster:
            RenderMisconceptionScene(timeline, active, fonts, width, height);
            break;
    }
}

double Percentile(std::vector<double> sorted, double p) {
    if (sorted.empty()) {
        return 0.0;
    }
    std::sort(sorted.begin(), sorted.end());
    const double idx = p * static_cast<double>(sorted.size() - 1);
    const auto lo = static_cast<std::size_t>(idx);
    const auto hi = std::min(lo + 1, sorted.size() - 1);
    const double frac = idx - static_cast<double>(lo);
    return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

} // namespace

CompiledTimeline BuildStandaloneAnglesDemo(double durationSeconds) {
    CompiledTimeline tl;
    tl.schemaVersion = 1;
    tl.id = "angles-demo";
    tl.title = "Understanding Angles";
    tl.subject = "Mathematics";
    tl.year = 5;
    tl.theme = "studytomy";
    tl.video = VideoConfig{1920, 1080, 30};
    tl.totalDuration = durationSeconds;

    SceneSpec angle;
    angle.id = "right-angle-demo";
    angle.type = SceneType::AngleAnimation;
    angle.startTime = 0.0;
    angle.endTime = durationSeconds;
    angle.easing = EasingType::EaseInOut;
    angle.title = "Understanding Angles";
    angle.angle.fromDegrees = 0.0;
    angle.angle.toDegrees = 90.0;
    angle.angle.showProtractor = true;
    angle.angle.showRightAngleSquare = true;
    angle.angle.label = "An angle measures a turn. A quarter turn equals 90 degrees.";
    angle.angle.hint = "Watch the orange ray turn from 0° to a 90° right angle.";
    tl.scenes.push_back(angle);
    return tl;
}

RenderSummary RenderTimelineToFrames(const CompiledTimeline& timeline, const RenderOptions& opts) {
    RenderSummary summary;
    const int width = opts.overrideWidth > 0 ? opts.overrideWidth : timeline.video.width;
    const int height = opts.overrideHeight > 0 ? opts.overrideHeight : timeline.video.height;
    const int fps = opts.overrideFps > 0 ? opts.overrideFps : timeline.video.fps;

    if (width < VideoConfig::kMinWidth || width > VideoConfig::kMaxWidth ||
        height < VideoConfig::kMinHeight || height > VideoConfig::kMaxHeight ||
        fps < VideoConfig::kMinFps || fps > VideoConfig::kMaxFps) {
        summary.error = "Invalid render dimensions or fps.";
        return summary;
    }

    if (!opts.pipeRgba) {
        std::error_code ec;
        std::filesystem::create_directories(opts.outDir, ec);
        if (ec) {
            summary.error = "Failed to create output directory: " + opts.outDir + " (" + ec.message() + ")";
            return summary;
        }
    } else {
#ifdef _WIN32
        _setmode(_fileno(stdout), _O_BINARY);
#endif
    }

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(640, 360, "Studytomy Renderer");
    if (!IsWindowReady()) {
        summary.error = "Failed to initialize raylib OpenGL context/window.";
        return summary;
    }

    RenderTexture2D target = LoadRenderTexture(width, height);
    if (target.id == 0) {
        CloseWindow();
        summary.error = "Failed to allocate RenderTexture2D.";
        return summary;
    }

    FontSet fonts = LoadEngineFonts(opts.fontRegularPath, opts.fontBoldPath, 72);
    const TimelineEvaluator evaluator(timeline);
    const int frameCount = TimelineEvaluator::TotalFrames(timeline.totalDuration, fps);
    const std::size_t rawFrameBytes = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4U;

    std::vector<double> frameTimesMs;
    frameTimesMs.reserve(static_cast<std::size_t>(frameCount));
    const auto renderStart = std::chrono::steady_clock::now();

    for (int frameIdx = 0; frameIdx < frameCount; ++frameIdx) {
        const auto fStart = std::chrono::steady_clock::now();
        const double t = TimelineEvaluator::FrameTime(frameIdx, fps);
        const auto active = evaluator.EvaluateAt(t);

        BeginTextureMode(target);
        if (active.has_value()) {
            DrawSceneFrame(timeline, *active, fonts, width, height);
        } else {
            ClearBackground(Color{brand::WARM_WHITE.r, brand::WARM_WHITE.g, brand::WARM_WHITE.b, 255});
        }
        EndTextureMode();

        Image img = LoadImageFromTexture(target.texture);
        if (img.data == nullptr) {
            UnloadEngineFonts(fonts);
            UnloadRenderTexture(target);
            CloseWindow();
            summary.error = "LoadImageFromTexture returned null at frame " + std::to_string(frameIdx);
            return summary;
        }

        if (opts.pipeRgba) {
            if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            }
            const std::size_t written = std::fwrite(img.data, 1, rawFrameBytes, stdout);
            UnloadImage(img);
            if (written != rawFrameBytes) {
                UnloadEngineFonts(fonts);
                UnloadRenderTexture(target);
                CloseWindow();
                summary.error = "Failed writing raw RGBA bytes to stdout at frame " + std::to_string(frameIdx);
                return summary;
            }
        } else {
            ImageFlipVertical(&img);
            char filename[512];
            std::snprintf(filename, sizeof(filename), "%s/frame_%06d.png", opts.outDir.c_str(), frameIdx);
            const bool saved = ExportImage(img, filename);
            UnloadImage(img);

            if (!saved) {
                UnloadEngineFonts(fonts);
                UnloadRenderTexture(target);
                CloseWindow();
                summary.error = std::string("ExportImage failed for ") + filename;
                return summary;
            }
        }

        const auto fEnd = std::chrono::steady_clock::now();
        frameTimesMs.push_back(std::chrono::duration<double, std::milli>(fEnd - fStart).count());
    }

    if (opts.pipeRgba) {
        std::fflush(stdout);
    }

    const auto renderEnd = std::chrono::steady_clock::now();
    UnloadEngineFonts(fonts);
    UnloadRenderTexture(target);
    CloseWindow();

    summary.ok = true;
    summary.frameCount = frameCount;
    summary.width = width;
    summary.height = height;
    summary.fps = fps;
    summary.totalElapsedMs = std::chrono::duration<double, std::milli>(renderEnd - renderStart).count();
    summary.medianFrameMs = Percentile(frameTimesMs, 0.50);
    summary.p95FrameMs = Percentile(frameTimesMs, 0.95);
    return summary;
}

} // namespace studytomy
