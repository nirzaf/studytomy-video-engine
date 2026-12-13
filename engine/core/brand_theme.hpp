#pragma once

#include "engine/core/types.hpp"
#include <algorithm>
#include <cmath>

namespace studytomy::brand {

// Core Studytomy Video Color System
inline constexpr Rgba BRAND_NAVY{0, 48, 75, 255};        // #00304B: Titles, diagrams, dark scenes & end cards, primary text
inline constexpr Rgba WARM_WHITE{255, 247, 238, 255};   // #FFF7EE: Main lesson background, softer than pure white
inline constexpr Rgba BRAND_ORANGE{244, 127, 32, 255};  // #F47F20: Arrows, key steps, animated reveals
inline constexpr Rgba BRAND_RED{213, 41, 40, 255};      // #D52928: Misconceptions, warnings, before/after contrasts
inline constexpr Rgba PALE_BLUE{228, 239, 245, 255};    // #E4EFF5: Worked-example cards and diagram panels
inline constexpr Rgba SOFT_PEACH{255, 228, 207, 255};   // #FFE4CF: Hint cards and highlighted examples
inline constexpr Rgba PURE_WHITE{255, 255, 255, 255};   // #FFFFFF: Captions on navy and original logo details

// Secondary fill & logo gradient endpoints (reserved for illustrations and highlights)
inline constexpr Rgba NAVY_SECONDARY{0, 49, 72, 255};   // #003148: Secondary navy fill (pills/badges on navy cards)
inline constexpr Rgba NAVY_GRADIENT_START{0, 48, 73, 255}; // #003049: Start of Navy -> Red logo gradient

inline constexpr Rgba WithAlpha(Rgba c, std::uint8_t alpha) {
    return Rgba{c.r, c.g, c.b, alpha};
}

inline Rgba LerpRgba(Rgba a, Rgba b, float t) {
    const float clamped = std::clamp(t, 0.0f, 1.0f);
    const auto lerpByte = [clamped](std::uint8_t ca, std::uint8_t cb) -> std::uint8_t {
        const float v = static_cast<float>(ca) + (static_cast<float>(cb) - static_cast<float>(ca)) * clamped;
        return static_cast<std::uint8_t>(std::clamp(std::lround(v), 0L, 255L));
    };
    return Rgba{lerpByte(a.r, b.r), lerpByte(a.g, b.g), lerpByte(a.b, b.b), lerpByte(a.a, b.a)};
}

// Convenience gradient helpers (use only for illustrations & highlights)
inline Rgba SampleNavyToRed(float t) {
    return LerpRgba(NAVY_GRADIENT_START, BRAND_RED, t);
}

inline Rgba SampleOrangeToRed(float t) {
    return LerpRgba(BRAND_ORANGE, BRAND_RED, t);
}

} // namespace studytomy::brand
