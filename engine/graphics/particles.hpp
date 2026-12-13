#pragma once

#include "engine/core/types.hpp"
#include "raylib.h"
#include <vector>

namespace studytomy {

struct Particle {
    float x{0.0f};
    float y{0.0f};
    float vx{0.0f};
    float vy{0.0f};
    float radius{4.0f};
    Rgba color{};
};

/// Seeded deterministic particle system for subtle scientific/visual accents.
class ParticleSystem {
public:
    ParticleSystem(std::uint32_t seed, int count, Rectangle bounds, Rgba primaryColor, Rgba secondaryColor);
    void DrawAtTime(float timeSeconds) const;

private:
    Rectangle bounds_{};
    std::vector<Particle> particles_;
};

} // namespace studytomy
