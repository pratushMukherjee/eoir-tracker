#include "eoir/tracking/track.hpp"

namespace eoir {

Track::Track(uint32_t id, double init_x, double init_y, double dt, double process_noise,
             double meas_noise)
    : id_(id), kf_(dt, process_noise, meas_noise) {
    kf_.set_state(init_x, init_y, 0.0, 0.0);
}

void Track::predict() {
    kf_.predict();
    ++age_;
}

void Track::update(double meas_x, double meas_y, double intensity) {
    kf_.update(meas_x, meas_y);
    last_intensity_ = intensity;
    ++hits_;
    consecutive_misses_ = 0;

    if (status_ == TrackStatus::TENTATIVE && hits_ >= kConfirmThreshold) {
        status_ = TrackStatus::CONFIRMED;
    } else if (status_ == TrackStatus::COASTING) {
        status_ = TrackStatus::CONFIRMED;
    }
}

void Track::mark_missed() {
    ++consecutive_misses_;
    if (status_ == TrackStatus::CONFIRMED) {
        status_ = TrackStatus::COASTING;
    }
    if (consecutive_misses_ >= kDeleteThreshold) {
        status_ = TrackStatus::DELETED;
    }
}

bool Track::should_delete() const { return status_ == TrackStatus::DELETED; }

bool Track::is_confirmed() const { return status_ == TrackStatus::CONFIRMED; }

}  // namespace eoir
