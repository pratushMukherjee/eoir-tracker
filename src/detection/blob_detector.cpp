#include "eoir/detection/blob_detector.hpp"

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <unordered_map>

namespace eoir {

BlobDetector::BlobDetector() : config_(), threshold_detector_() {}

BlobDetector::BlobDetector(Config config)
    : config_(std::move(config)), threshold_detector_(config_.threshold_config) {}

std::vector<Detection> BlobDetector::detect(const Frame& frame) {
    auto mask = threshold_detector_.threshold(frame);
    return extract_blobs(mask, frame);
}

std::vector<Detection> BlobDetector::extract_blobs(const std::vector<uint8_t>& mask,
                                                    const Frame& frame) const {
    uint32_t w = frame.width;
    uint32_t h = frame.height;
    std::vector<int32_t> labels(mask.size(), 0);
    std::vector<int32_t> parent;  // Union-Find parent array
    parent.push_back(0);          // label 0 = background
    int32_t next_label = 1;

    // Union-Find helpers
    auto find = [&parent](int32_t x) -> int32_t {
        while (parent[static_cast<std::size_t>(x)] != x) {
            parent[static_cast<std::size_t>(x)] =
                parent[static_cast<std::size_t>(parent[static_cast<std::size_t>(x)])];
            x = parent[static_cast<std::size_t>(x)];
        }
        return x;
    };

    auto unite = [&parent, &find](int32_t a, int32_t b) {
        a = find(a);
        b = find(b);
        if (a != b) {
            if (a > b) std::swap(a, b);
            parent[static_cast<std::size_t>(b)] = a;
        }
    };

    // First pass: assign temporary labels
    for (uint32_t r = 0; r < h; ++r) {
        for (uint32_t c = 0; c < w; ++c) {
            std::size_t idx = static_cast<std::size_t>(r) * w + c;
            if (mask[idx] == 0) continue;

            int32_t left = (c > 0) ? labels[idx - 1] : 0;
            int32_t above = (r > 0) ? labels[idx - w] : 0;

            if (left == 0 && above == 0) {
                parent.push_back(next_label);
                labels[idx] = next_label++;
            } else if (left != 0 && above == 0) {
                labels[idx] = left;
            } else if (left == 0 && above != 0) {
                labels[idx] = above;
            } else {
                labels[idx] = std::min(left, above);
                if (left != above) {
                    unite(left, above);
                }
            }
        }
    }

    // Second pass: resolve labels
    for (auto& label : labels) {
        if (label > 0) {
            label = find(label);
        }
    }

    // Accumulate blob statistics
    struct BlobStats {
        double sum_x{0};
        double sum_y{0};
        double sum_intensity{0};
        double peak_intensity{0};
        uint32_t area{0};
        uint32_t min_x{UINT32_MAX}, min_y{UINT32_MAX};
        uint32_t max_x{0}, max_y{0};
    };

    std::unordered_map<int32_t, BlobStats> blobs;
    for (uint32_t r = 0; r < h; ++r) {
        for (uint32_t c = 0; c < w; ++c) {
            std::size_t idx = static_cast<std::size_t>(r) * w + c;
            int32_t label = labels[idx];
            if (label == 0) continue;

            auto& blob = blobs[label];
            double intensity = frame.at(r, c);
            blob.sum_x += c * intensity;  // intensity-weighted centroid
            blob.sum_y += r * intensity;
            blob.sum_intensity += intensity;
            blob.peak_intensity = std::max(blob.peak_intensity, intensity);
            blob.area++;
            blob.min_x = std::min(blob.min_x, c);
            blob.min_y = std::min(blob.min_y, r);
            blob.max_x = std::max(blob.max_x, c);
            blob.max_y = std::max(blob.max_y, r);
        }
    }

    // Convert to detections, filter by size
    std::vector<Detection> detections;
    for (const auto& [label, blob] : blobs) {
        if (blob.area < config_.min_area || blob.area > config_.max_area) continue;

        Detection det;
        det.centroid.x = blob.sum_x / blob.sum_intensity;
        det.centroid.y = blob.sum_y / blob.sum_intensity;
        det.peak_intensity = blob.peak_intensity;
        det.area = static_cast<double>(blob.area);
        det.bbox.x = blob.min_x;
        det.bbox.y = blob.min_y;
        det.bbox.width = blob.max_x - blob.min_x + 1;
        det.bbox.height = blob.max_y - blob.min_y + 1;
        detections.push_back(det);
    }

    return detections;
}

}  // namespace eoir
