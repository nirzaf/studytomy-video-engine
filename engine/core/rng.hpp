#pragma once

#include <cstdint>
#include <random>

namespace studytomy {

/// Deterministic seeded PRNG wrapper for reproducible simulations.
class DeterministicRng {
public:
    explicit DeterministicRng(std::uint32_t seed = 42) : engine_(seed) {}

    float NextFloat(float minVal = 0.0f, float maxVal = 1.0f) {
        std::uniform_real_distribution<float> dist(minVal, maxVal);
        return dist(engine_);
    }

    int NextInt(int minVal, int maxVal) {
        std::uniform_int_distribution<int> dist(minVal, maxVal);
        return dist(engine_);
    }

private:
    std::mt19937 engine_;
};

} // namespace studytomy
