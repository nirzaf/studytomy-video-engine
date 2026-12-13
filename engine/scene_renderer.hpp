#pragma once

#include "engine/core/types.hpp"
#include <string>

namespace studytomy {

struct RenderOptions {
    std::string outDir{"frames"};
    bool pipeRgba{false};
    std::string metricsPath;
    int overrideWidth{0};
    int overrideHeight{0};
    int overrideFps{0};
    std::string fontRegularPath;
    std::string fontBoldPath;
};

struct RenderSummary {
    bool ok{false};
    int frameCount{0};
    int width{0};
    int height{0};
    int fps{0};
    double totalElapsedMs{0.0};
    double medianFrameMs{0.0};
    double p95FrameMs{0.0};
    std::string error;
};

/// Renders every frame of a compiled timeline either to PNGs in outDir or raw RGBA to stdout.
RenderSummary RenderTimelineToFrames(const CompiledTimeline& timeline, const RenderOptions& opts);

/// Builds a standalone 90-degree branded angles demo timeline for single-arg CLI usage.
CompiledTimeline BuildStandaloneAnglesDemo(double durationSeconds);

} // namespace studytomy
