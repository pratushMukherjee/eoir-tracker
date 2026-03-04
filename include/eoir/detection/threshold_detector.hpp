#pragma once

#include "eoir/sensor/frame.hpp"

#include <cstdint>
#include <vector>

namespace eoir {

class ThresholdDetector {
public:
    struct Config {
        uint32_t tile_size{32};  // local statistics tile size
        double k{3.5};          // threshold = mean + k * sigma
    };

    ThresholdDetector();
    explicit ThresholdDetector(Config config);

    // Returns binary mask (1 = above threshold, 0 = below)
    std::vector<uint8_t> threshold(const Frame& frame) const;

private:
    Config config_;
};

}  // namespace eoir
