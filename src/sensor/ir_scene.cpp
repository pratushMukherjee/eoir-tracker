#include "eoir/sensor/ir_scene.hpp"

#include <algorithm>
#include <cmath>
#include <chrono>

namespace eoir {

IRScene::IRScene(const Config& config) : config_(config) {}

void IRScene::add_target(const TargetParams& target) { targets_.push_back(target); }

Frame IRScene::generate_frame() {
    Frame frame(config_.width, config_.height);
    frame.id = frame_counter_++;
    frame.timestamp = std::chrono::steady_clock::now();

    render_background(frame);
    render_targets(frame);
    add_clutter(frame);
    update_target_positions();

    return frame;
}

void IRScene::render_background(Frame& frame) {
    std::normal_distribution<double> noise(config_.background_mean,
                                           config_.background_noise_sigma);
    for (auto& pixel : frame.pixels) {
        double val = noise(rng_);
        val = std::clamp(val, 0.0, static_cast<double>(kMaxPixelValue));
        pixel = static_cast<PixelValue>(val);
    }
}

void IRScene::render_targets(Frame& frame) {
    for (const auto& target : targets_) {
        // Render Gaussian thermal blob centered at target position
        int cx = static_cast<int>(target.position.x);
        int cy = static_cast<int>(target.position.y);
        int radius = static_cast<int>(target.sigma * 3.0);  // 3-sigma cutoff

        int row_start = std::max(0, cy - radius);
        int row_end = std::min(static_cast<int>(frame.height), cy + radius + 1);
        int col_start = std::max(0, cx - radius);
        int col_end = std::min(static_cast<int>(frame.width), cx + radius + 1);

        double two_sigma_sq = 2.0 * target.sigma * target.sigma;

        for (int row = row_start; row < row_end; ++row) {
            for (int col = col_start; col < col_end; ++col) {
                double dx = col - target.position.x;
                double dy = row - target.position.y;
                double intensity = target.peak_intensity *
                                   std::exp(-(dx * dx + dy * dy) / two_sigma_sq);

                double current = frame.at(static_cast<uint32_t>(row),
                                          static_cast<uint32_t>(col));
                double new_val = current + intensity;
                new_val = std::min(new_val, static_cast<double>(kMaxPixelValue));
                frame.at(static_cast<uint32_t>(row), static_cast<uint32_t>(col)) =
                    static_cast<PixelValue>(new_val);
            }
        }
    }
}

void IRScene::add_clutter(Frame& frame) {
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::uniform_int_distribution<int> intensity_dist(
        static_cast<int>(config_.background_mean),
        static_cast<int>(config_.background_mean * 2.0));

    for (auto& pixel : frame.pixels) {
        if (prob(rng_) < config_.clutter_density) {
            pixel = static_cast<PixelValue>(
                std::min(intensity_dist(rng_), static_cast<int>(kMaxPixelValue)));
        }
    }
}

void IRScene::update_target_positions() {
    for (auto& target : targets_) {
        target.position.x += target.velocity.x;
        target.position.y += target.velocity.y;

        // Bounce off edges
        if (target.position.x < 0 ||
            target.position.x >= static_cast<double>(config_.width)) {
            target.velocity.x = -target.velocity.x;
            target.position.x = std::clamp(target.position.x, 0.0,
                                           static_cast<double>(config_.width - 1));
        }
        if (target.position.y < 0 ||
            target.position.y >= static_cast<double>(config_.height)) {
            target.velocity.y = -target.velocity.y;
            target.position.y = std::clamp(target.position.y, 0.0,
                                           static_cast<double>(config_.height - 1));
        }
    }
}

}  // namespace eoir
