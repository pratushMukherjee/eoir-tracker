#pragma once

#include "eoir/common/types.hpp"
#include "eoir/tracking/kalman_filter.hpp"

#include <cstdint>

namespace eoir {

enum class TrackStatus { TENTATIVE, CONFIRMED, COASTING, DELETED };

class Track {
public:
    Track(uint32_t id, double init_x, double init_y, double dt, double process_noise,
          double meas_noise);

    void predict();
    void update(double meas_x, double meas_y, double intensity);
    void mark_missed();
    bool should_delete() const;
    bool is_confirmed() const;

    uint32_t id() const { return id_; }
    TrackStatus status() const { return status_; }
    Point2D position() const { return {kf_.x(), kf_.y()}; }
    Point2D velocity() const { return {kf_.vx(), kf_.vy()}; }
    double speed() const { return kf_.speed(); }
    double last_intensity() const { return last_intensity_; }
    uint32_t age() const { return age_; }
    uint32_t consecutive_misses() const { return consecutive_misses_; }

    static constexpr uint32_t kConfirmThreshold = 3;
    static constexpr uint32_t kDeleteThreshold = 5;

private:
    uint32_t id_;
    KalmanFilter kf_;
    TrackStatus status_{TrackStatus::TENTATIVE};
    uint32_t age_{0};
    uint32_t hits_{0};
    uint32_t consecutive_misses_{0};
    double last_intensity_{0.0};
};

}  // namespace eoir
