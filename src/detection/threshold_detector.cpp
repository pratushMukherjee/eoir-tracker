#include "eoir/detection/threshold_detector.hpp"

#include <cmath>

namespace eoir {

ThresholdDetector::ThresholdDetector() : config_() {}
ThresholdDetector::ThresholdDetector(Config config) : config_(std::move(config)) {}

std::vector<uint8_t> ThresholdDetector::threshold(const Frame& frame) const {
    std::vector<uint8_t> mask(frame.pixels.size(), 0);
    uint32_t ts = config_.tile_size;

    for (uint32_t tile_row = 0; tile_row < frame.height; tile_row += ts) {
        for (uint32_t tile_col = 0; tile_col < frame.width; tile_col += ts) {
            uint32_t row_end = std::min(tile_row + ts, frame.height);
            uint32_t col_end = std::min(tile_col + ts, frame.width);

            // Compute local mean
            double sum = 0.0;
            uint32_t count = 0;
            for (uint32_t r = tile_row; r < row_end; ++r) {
                for (uint32_t c = tile_col; c < col_end; ++c) {
                    sum += frame.at(r, c);
                    ++count;
                }
            }
            double mean = sum / count;

            // Compute local standard deviation
            double sq_sum = 0.0;
            for (uint32_t r = tile_row; r < row_end; ++r) {
                for (uint32_t c = tile_col; c < col_end; ++c) {
                    double diff = frame.at(r, c) - mean;
                    sq_sum += diff * diff;
                }
            }
            double sigma = std::sqrt(sq_sum / count);
            double thresh = mean + config_.k * sigma;

            // Apply threshold
            for (uint32_t r = tile_row; r < row_end; ++r) {
                for (uint32_t c = tile_col; c < col_end; ++c) {
                    if (frame.at(r, c) > thresh) {
                        mask[static_cast<std::size_t>(r) * frame.width + c] = 1;
                    }
                }
            }
        }
    }

    return mask;
}

}  // namespace eoir
