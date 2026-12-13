#include "engine/animation/timeline.hpp"
#include <algorithm>
#include <cmath>

namespace studytomy {

TimelineEvaluator::TimelineEvaluator(const CompiledTimeline& timeline)
    : timeline_(timeline) {}

double TimelineEvaluator::FrameTime(int frameIndex, int fps) {
    if (fps <= 0 || frameIndex <= 0) {
        return 0.0;
    }
    return static_cast<double>(frameIndex) / static_cast<double>(fps);
}

int TimelineEvaluator::TotalFrames(double durationSeconds, int fps) {
    if (durationSeconds <= 0.0 || fps <= 0) {
        return 1;
    }
    return std::max(1, static_cast<int>(std::ceil(durationSeconds * static_cast<double>(fps))));
}

std::optional<ActiveSceneFrame> TimelineEvaluator::EvaluateAt(double timeSeconds, double fadeSeconds) const {
    if (timeline_.scenes.empty()) {
        return std::nullopt;
    }

    const SceneSpec* best = nullptr;
    std::size_t bestIndex = 0;

    for (std::size_t i = 0; i < timeline_.scenes.size(); ++i) {
        const SceneSpec& s = timeline_.scenes[i];
        const bool isLast = (i + 1 == timeline_.scenes.size());
        const bool inRange = isLast
            ? (timeSeconds >= s.startTime && timeSeconds <= s.endTime + 1e-6)
            : (timeSeconds >= s.startTime && timeSeconds < s.endTime);
        if (inRange) {
            if (!best || s.zOrder >= best->zOrder) {
                best = &s;
                bestIndex = i;
            }
        }
    }

    if (!best) {
        // Fallback to last scene if time slightly overshoots due to frame rounding
        best = &timeline_.scenes.back();
        bestIndex = timeline_.scenes.size() - 1;
    }

    const double dur = std::max(1e-6, best->endTime - best->startTime);
    const double local = std::clamp(timeSeconds - best->startTime, 0.0, dur);
    const float progress = static_cast<float>(std::clamp(local / dur, 0.0, 1.0));

    float fade = 1.0f;
    if (fadeSeconds > 0.0 && dur > 2.0 * fadeSeconds) {
        if (local < fadeSeconds) {
            fade = static_cast<float>(local / fadeSeconds);
        } else if (dur - local < fadeSeconds) {
            fade = static_cast<float>((dur - local) / fadeSeconds);
        }
        fade = std::clamp(fade, 0.0f, 1.0f);
    }

    return ActiveSceneFrame{best, bestIndex, local, dur, progress, fade};
}

} // namespace studytomy
