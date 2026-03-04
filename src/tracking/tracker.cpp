#include "eoir/tracking/tracker.hpp"

#include "eoir/tracking/hungarian.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace eoir {

MultiTargetTracker::MultiTargetTracker() : config_() {}
MultiTargetTracker::MultiTargetTracker(TrackerConfig config) : config_(config) {}

const std::vector<Track>& MultiTargetTracker::update(
    const std::vector<Detection>& detections) {
    // Step 1: Predict all existing tracks forward
    for (auto& track : tracks_) {
        track.predict();
    }

    // Step 2: Associate detections to tracks and update
    associate_and_update(detections);

    // Step 3: Remove deleted tracks
    remove_deleted_tracks();

    return tracks_;
}

void MultiTargetTracker::associate_and_update(const std::vector<Detection>& detections) {
    if (tracks_.empty() && detections.empty()) return;

    if (tracks_.empty()) {
        // No existing tracks -- initiate new tracks from all detections
        for (const auto& det : detections) {
            tracks_.emplace_back(next_track_id_++, det.centroid.x, det.centroid.y,
                                 config_.dt, config_.process_noise,
                                 config_.measurement_noise);
            tracks_.back().update(det.centroid.x, det.centroid.y, det.peak_intensity);
        }
        return;
    }

    if (detections.empty()) {
        // No detections -- mark all tracks as missed
        for (auto& track : tracks_) {
            track.mark_missed();
        }
        return;
    }

    // Build cost matrix (tracks x detections)
    std::size_t n_tracks = tracks_.size();
    std::size_t n_dets = detections.size();
    std::vector<std::vector<double>> cost(n_tracks, std::vector<double>(n_dets));

    for (std::size_t i = 0; i < n_tracks; ++i) {
        Point2D pred = tracks_[i].position();
        for (std::size_t j = 0; j < n_dets; ++j) {
            cost[i][j] = pred.distance_to(detections[j].centroid);
        }
    }

    // Run Hungarian algorithm
    auto assignment = hungarian_assignment(cost);

    // Track which detections are assigned
    std::vector<bool> det_assigned(n_dets, false);

    // Update assigned tracks, mark unassigned as missed
    for (std::size_t i = 0; i < n_tracks; ++i) {
        int det_idx = assignment[i];
        if (det_idx >= 0 && static_cast<std::size_t>(det_idx) < n_dets &&
            cost[i][static_cast<std::size_t>(det_idx)] < config_.association_gate) {
            // Valid assignment within gate
            const auto& det = detections[static_cast<std::size_t>(det_idx)];
            tracks_[i].update(det.centroid.x, det.centroid.y, det.peak_intensity);
            det_assigned[static_cast<std::size_t>(det_idx)] = true;
        } else {
            tracks_[i].mark_missed();
        }
    }

    // Initiate new tracks from unassigned detections
    for (std::size_t j = 0; j < n_dets; ++j) {
        if (!det_assigned[j]) {
            tracks_.emplace_back(next_track_id_++, detections[j].centroid.x,
                                 detections[j].centroid.y, config_.dt,
                                 config_.process_noise, config_.measurement_noise);
            tracks_.back().update(detections[j].centroid.x, detections[j].centroid.y,
                                  detections[j].peak_intensity);
        }
    }
}

void MultiTargetTracker::remove_deleted_tracks() {
    tracks_.erase(std::remove_if(tracks_.begin(), tracks_.end(),
                                 [](const Track& t) { return t.should_delete(); }),
                  tracks_.end());
}

}  // namespace eoir
