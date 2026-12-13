#include "engine/graphics/particles.hpp"
#include "engine/core/rng.hpp"
#include "engine/graphics/primitives.hpp"
#include "raylib.h"
#include <cmath>

namespace studytomy {

ParticleSystem::ParticleSystem(
    std::uint32_t seed,
    int count,
    Rectangle bounds,
    Rgba primaryColor,
    Rgba secondaryColor
)
    : bounds_(bounds) {
    DeterministicRng rng(seed);
    particles_.reserve(static_cast<std::size_t>(std::max(0, count)));
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.x = rng.NextFloat(bounds.x, bounds.x + bounds.width);
        p.y = rng.NextFloat(bounds.y, bounds.y + bounds.height);
        p.vx = rng.NextFloat(-18.0f, 18.0f);
        p.vy = rng.NextFloat(-12.0f, 12.0f);
        p.radius = rng.NextFloat(2.5f, 5.5f);
        p.color = (i % 2 == 0) ? primaryColor : secondaryColor;
        particles_.push_back(p);
    }
}

void ParticleSystem::DrawAtTime(float timeSeconds) const {
    for (const auto& p : particles_) {
        float px = p.x + p.vx * timeSeconds;
        float py = p.y + p.vy * timeSeconds;
        if (bounds_.width > 1.0f) {
            px = bounds_.x + std::fmod(std::fmod(px - bounds_.x, bounds_.width) + bounds_.width, bounds_.width);
        }
        if (bounds_.height > 1.0f) {
            py = bounds_.y + std::fmod(std::fmod(py - bounds_.y, bounds_.height) + bounds_.height, bounds_.height);
        }
        DrawCircleV(Vector2{px, py}, p.radius, ToRaylibColor(p.color));
    }
}

} // namespace studytomy
