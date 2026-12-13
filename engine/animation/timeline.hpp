#pragma once

#include "engine/core/types.hpp"
#include <optional>
#include <vector>

namespace studytomy {

struct ActiveSceneFrame {
    const SceneSpec* scene{nullptr};
    std::size_t sceneIndex{0};
    double localTime{0.0};
    double duration{0.0};
    float normalizedProgress{0.0f};
    float fadeAlpha{1.0f};
};

class TimelineEvaluator {
public:
    explicit TimelineEvaluator(const CompiledTimeline& timeline);

    /// Fixed deterministic frame clock: time = frameIndex / fps.
    static double FrameTime(int frameIndex, int fps);

    /// Total frames for the compiled timeline duration and fps.
    static int TotalFrames(double durationSeconds, int fps);

    /// Evaluates active scene at timeSeconds (returns nullopt if outside timeline).
    std::optional<ActiveSceneFrame> EvaluateAt(double timeSeconds, double fadeSeconds = 0.25) const;

    const CompiledTimeline& Timeline() const { return timeline_; }

private:
    const CompiledTimeline& timeline_;
};

} // namespace studytomy
