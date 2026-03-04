#pragma once

#include "eoir/common/types.hpp"
#include "eoir/detection/detector.hpp"
#include "eoir/detection/threshold_detector.hpp"

#include <vector>

namespace eoir {

class BlobDetector : public Detector {
public:
    struct Config {
        uint32_t min_area{3};     // minimum blob size in pixels
        uint32_t max_area{500};   // maximum blob size in pixels
        ThresholdDetector::Config threshold_config;
    };

    BlobDetector();
    explicit BlobDetector(Config config);

    std::vector<Detection> detect(const Frame& frame) override;

private:
    Config config_;
    ThresholdDetector threshold_detector_;

    // Connected-component labeling (two-pass algorithm)
    std::vector<Detection> extract_blobs(const std::vector<uint8_t>& mask,
                                         const Frame& frame) const;
};

}  // namespace eoir
