#pragma once

#include <algorithm>
#include <cmath>
#include "engine/core/types.hpp"

namespace studytomy::anim {

inline float Clamp01(float t) {
    return std::clamp(t, 0.0f, 1.0f);
}

inline float Linear(float t) {
    return Clamp01(t);
}

inline float EaseIn(float t) {
    const float c = Clamp01(t);
    return c * c * c;
}

inline float EaseOut(float t) {
    const float c = Clamp01(t);
    const float inv = 1.0f - c;
    return 1.0f - inv * inv * inv;
}

inline float EaseInOut(float t) {
    const float c = Clamp01(t);
    if (c < 0.5f) {
        return 4.0f * c * c * c;
    }
    const float f = -2.0f * c + 2.0f;
    return 1.0f - (f * f * f) * 0.5f;
}

inline float Smoothstep(float t) {
    const float c = Clamp01(t);
    return c * c * (3.0f - 2.0f * c);
}

inline float ApplyEasing(EasingType easing, float t) {
    switch (easing) {
        case EasingType::Linear:
            return Linear(t);
        case EasingType::EaseIn:
            return EaseIn(t);
        case EasingType::EaseOut:
            return EaseOut(t);
        case EasingType::EaseInOut:
        default:
            return EaseInOut(t);
    }
}

inline float Lerp(float a, float b, float t) {
    return a + (b - a) * Clamp01(t);
}

} // namespace studytomy::anim
