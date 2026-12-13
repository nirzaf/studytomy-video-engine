#include "engine/core/json_loader.hpp"
#include "engine/scene_renderer.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace {

void PrintUsage(const char* prog) {
    std::fprintf(
        stderr,
        "Usage:\n"
        "  %s --timeline <compiled_timeline.json> [--out-dir <frames_dir> | --pipe-rgba] "
        "[--metrics-file <json>] [--width W] [--height H] [--fps FPS] [--font PATH] [--font-bold PATH]\n"
        "  %s <duration_seconds>   (renders standalone 90-deg angles demo into ./frames)\n",
        prog, prog
    );
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        PrintUsage(argv[0]);
        return 1;
    }

    const std::string firstArg = argv[1];
    if (firstArg == "--help" || firstArg == "-h") {
        PrintUsage(argv[0]);
        return 0;
    }

    studytomy::CompiledTimeline timeline;
    studytomy::RenderOptions opts;

    if (firstArg.rfind("--", 0) != 0) {
        const double duration = std::atof(argv[1]);
        if (!std::isfinite(duration) || duration <= 0.0 || duration > 600.0) {
            std::fprintf(stderr, "Duration must be > 0 and <= 600 seconds.\n");
            return 1;
        }
        if (std::filesystem::exists("frames")) {
            std::fprintf(stderr, "Run inside a fresh job directory without frames/.\n");
            return 1;
        }
        timeline = studytomy::BuildStandaloneAnglesDemo(duration);
        opts.outDir = "frames";
    } else {
        std::string timelinePath;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            auto needVal = [&](const char* flag) -> const char* {
                if (i + 1 >= argc) {
                    std::fprintf(stderr, "Missing value for %s\n", flag);
                    return nullptr;
                }
                return argv[++i];
            };

            if (arg == "--timeline") {
                const char* v = needVal("--timeline");
                if (!v) return 1;
                timelinePath = v;
            } else if (arg == "--out-dir") {
                const char* v = needVal("--out-dir");
                if (!v) return 1;
                opts.outDir = v;
            } else if (arg == "--pipe-rgba") {
                opts.pipeRgba = true;
            } else if (arg == "--metrics-file") {
                const char* v = needVal("--metrics-file");
                if (!v) return 1;
                opts.metricsPath = v;
            } else if (arg == "--width") {
                const char* v = needVal("--width");
                if (!v) return 1;
                opts.overrideWidth = std::atoi(v);
            } else if (arg == "--height") {
                const char* v = needVal("--height");
                if (!v) return 1;
                opts.overrideHeight = std::atoi(v);
            } else if (arg == "--fps") {
                const char* v = needVal("--fps");
                if (!v) return 1;
                opts.overrideFps = std::atoi(v);
            } else if (arg == "--font") {
                const char* v = needVal("--font");
                if (!v) return 1;
                opts.fontRegularPath = v;
            } else if (arg == "--font-bold") {
                const char* v = needVal("--font-bold");
                if (!v) return 1;
                opts.fontBoldPath = v;
            } else {
                std::fprintf(stderr, "Unknown argument: %s\n", arg.c_str());
                PrintUsage(argv[0]);
                return 1;
            }
        }

        if (timelinePath.empty()) {
            std::fprintf(stderr, "--timeline is required.\n");
            return 1;
        }

        const studytomy::LoadResult loaded = studytomy::LoadCompiledTimelineFromFile(timelinePath);
        if (!loaded.ok) {
            std::fprintf(stderr, "Timeline validation failed: %s\n", loaded.error.c_str());
            return 1;
        }
        timeline = loaded.timeline;
    }

    const studytomy::RenderSummary summary = studytomy::RenderTimelineToFrames(timeline, opts);
    if (!summary.ok) {
        std::fprintf(stderr, "Render failed: %s\n", summary.error.c_str());
        return 1;
    }

    char jsonBuf[512];
    std::snprintf(
        jsonBuf,
        sizeof(jsonBuf),
        "{\"ok\":true,\"frames\":%d,\"width\":%d,\"height\":%d,\"fps\":%d,"
        "\"total_ms\":%.2f,\"median_frame_ms\":%.2f,\"p95_frame_ms\":%.2f}\n",
        summary.frameCount,
        summary.width,
        summary.height,
        summary.fps,
        summary.totalElapsedMs,
        summary.medianFrameMs,
        summary.p95FrameMs
    );

    if (!opts.metricsPath.empty()) {
        std::FILE* mf = std::fopen(opts.metricsPath.c_str(), "w");
        if (mf != nullptr) {
            std::fputs(jsonBuf, mf);
            std::fclose(mf);
        }
    }

    if (opts.pipeRgba) {
        std::fputs(jsonBuf, stderr);
    } else {
        std::fputs(jsonBuf, stdout);
    }
    return 0;
}
