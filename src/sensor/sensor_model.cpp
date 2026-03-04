#include "eoir/sensor/sensor_model.hpp"

#include <algorithm>
#include <cmath>

namespace eoir {

SensorModel::SensorModel(const Config& config, uint32_t width, uint32_t height)
    : config_(config), width_(width), height_(height) {
    // Generate fixed-pattern noise (persistent per-pixel offsets)
    std::normal_distribution<double> fpn(0.0, config_.fixed_pattern_noise_sigma);
    fixed_pattern_noise_.resize(static_cast<std::size_t>(width) * height);
    for (auto& val : fixed_pattern_noise_) {
        val = fpn(rng_);
    }
}

void SensorModel::apply(Frame& frame) {
    if (config_.apply_blur) {
        apply_blur(frame);
    }
    apply_fixed_pattern_noise(frame);
    apply_shot_noise(frame);
}

void SensorModel::apply_blur(Frame& frame) {
    // 3x3 Gaussian kernel (simulates optical point-spread function)
    static constexpr double kernel[3][3] = {
        {1.0 / 16, 2.0 / 16, 1.0 / 16},
        {2.0 / 16, 4.0 / 16, 2.0 / 16},
        {1.0 / 16, 2.0 / 16, 1.0 / 16}};

    std::vector<PixelValue> blurred(frame.pixels.size());

    for (uint32_t row = 1; row < frame.height - 1; ++row) {
        for (uint32_t col = 1; col < frame.width - 1; ++col) {
            double sum = 0.0;
            for (int kr = -1; kr <= 1; ++kr) {
                for (int kc = -1; kc <= 1; ++kc) {
                    auto r = static_cast<uint32_t>(static_cast<int>(row) + kr);
                    auto c = static_cast<uint32_t>(static_cast<int>(col) + kc);
                    sum += frame.at(r, c) * kernel[kr + 1][kc + 1];
                }
            }
            sum = std::clamp(sum, 0.0, static_cast<double>(kMaxPixelValue));
            blurred[static_cast<std::size_t>(row) * frame.width + col] =
                static_cast<PixelValue>(sum);
        }
    }

    // Copy border pixels unchanged
    for (uint32_t col = 0; col < frame.width; ++col) {
        blurred[col] = frame.at(0, col);
        blurred[static_cast<std::size_t>(frame.height - 1) * frame.width + col] =
            frame.at(frame.height - 1, col);
    }
    for (uint32_t row = 0; row < frame.height; ++row) {
        blurred[static_cast<std::size_t>(row) * frame.width] = frame.at(row, 0);
        blurred[static_cast<std::size_t>(row) * frame.width + frame.width - 1] =
            frame.at(row, frame.width - 1);
    }

    frame.pixels = std::move(blurred);
}

void SensorModel::apply_fixed_pattern_noise(Frame& frame) {
    for (std::size_t i = 0; i < frame.pixels.size(); ++i) {
        double val = frame.pixels[i] + fixed_pattern_noise_[i];
        val = std::clamp(val, 0.0, static_cast<double>(kMaxPixelValue));
        frame.pixels[i] = static_cast<PixelValue>(val);
    }
}

void SensorModel::apply_shot_noise(Frame& frame) {
    // Shot noise: variance proportional to signal level
    for (auto& pixel : frame.pixels) {
        double sigma = std::sqrt(static_cast<double>(pixel)) * 0.1;
        std::normal_distribution<double> noise(0.0, std::max(sigma, 1.0));
        double val = pixel + noise(rng_);
        val = std::clamp(val, 0.0, static_cast<double>(kMaxPixelValue));
        pixel = static_cast<PixelValue>(val);
    }
}

}  // namespace eoir
