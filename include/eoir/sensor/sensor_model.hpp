#pragma once

#include "eoir/sensor/frame.hpp"

#include <random>
#include <vector>

namespace eoir {

class SensorModel {
public:
    struct Config {
        double fixed_pattern_noise_sigma{20.0};  // per-pixel offset noise
        bool apply_blur{true};                   // simulate optical PSF
    };

    SensorModel(const Config& config, uint32_t width, uint32_t height);

    void apply(Frame& frame);

private:
    Config config_;
    uint32_t width_;
    uint32_t height_;
    std::vector<double> fixed_pattern_noise_;
    std::mt19937 rng_{123};

    void apply_blur(Frame& frame);
    void apply_fixed_pattern_noise(Frame& frame);
    void apply_shot_noise(Frame& frame);
};

}  // namespace eoir
