#pragma once

#include "eoir/sensor/frame.hpp"

#include <random>
#include <vector>

namespace eoir {

struct TargetParams {
    Point2D position;
    Point2D velocity;       // pixels per frame
    double peak_intensity;  // thermal signature strength (added to background)
    double sigma;           // Gaussian spread (apparent size in pixels)
};

class IRScene {
public:
    struct Config {
        uint32_t width{kDefaultWidth};
        uint32_t height{kDefaultHeight};
        double background_mean{2000.0};
        double background_noise_sigma{50.0};
        double clutter_density{0.001};  // fraction of pixels with random clutter
    };

    explicit IRScene(const Config& config);

    void add_target(const TargetParams& target);
    Frame generate_frame();

    std::size_t target_count() const { return targets_.size(); }
    const TargetParams& get_target(std::size_t index) const { return targets_[index]; }

private:
    Config config_;
    uint64_t frame_counter_{0};
    std::vector<TargetParams> targets_;
    std::mt19937 rng_{42};

    void render_background(Frame& frame);
    void render_targets(Frame& frame);
    void add_clutter(Frame& frame);
    void update_target_positions();
};

}  // namespace eoir
