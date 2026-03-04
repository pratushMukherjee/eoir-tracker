#pragma once

#include "eoir/common/types.hpp"
#include "eoir/tracking/track.hpp"

#include <vector>

namespace eoir {

struct TrackerConfig {
    double dt{0.033};              // ~30 fps
    double process_noise{1.0};
    double measurement_noise{2.0};
    double association_gate{50.0};  // max distance for assignment
};

class MultiTargetTracker {
public:
    MultiTargetTracker();
    explicit MultiTargetTracker(TrackerConfig config);

    const std::vector<Track>& update(const std::vector<Detection>& detections);
    const std::vector<Track>& tracks() const { return tracks_; }

private:
    TrackerConfig config_;
    std::vector<Track> tracks_;
    uint32_t next_track_id_{1};

    void associate_and_update(const std::vector<Detection>& detections);
    void remove_deleted_tracks();
};

}  // namespace eoir
