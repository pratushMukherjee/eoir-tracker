#include "eoir/tracking/hungarian.hpp"
#include "eoir/tracking/tracker.hpp"

#include <cmath>

#include <gtest/gtest.h>

using namespace eoir;

TEST(HungarianTest, SimpleAssignment) {
    // 3x3 cost matrix
    std::vector<std::vector<double>> cost = {
        {10, 5, 13},
        {3, 7, 15},
        {5, 12, 2}};

    auto assignment = hungarian_assignment(cost);

    ASSERT_EQ(assignment.size(), 3u);
    // Optimal: row0->col1(5), row1->col0(3), row2->col2(2) = total 10
    EXPECT_EQ(assignment[0], 1);
    EXPECT_EQ(assignment[1], 0);
    EXPECT_EQ(assignment[2], 2);
}

TEST(HungarianTest, RectangularMoreRows) {
    std::vector<std::vector<double>> cost = {
        {1, 2},
        {3, 4},
        {5, 6}};

    auto assignment = hungarian_assignment(cost);
    ASSERT_EQ(assignment.size(), 3u);
    // Two assignments, one unassigned
    int assigned = 0;
    for (auto a : assignment) {
        if (a >= 0) ++assigned;
    }
    EXPECT_EQ(assigned, 2);
}

TEST(TrackerTest, SingleTargetLifecycle) {
    TrackerConfig config;
    config.dt = 1.0;
    config.process_noise = 0.1;
    config.measurement_noise = 1.0;
    config.association_gate = 50.0;
    MultiTargetTracker tracker(config);

    Detection det;
    det.centroid = {100.0, 100.0};
    det.peak_intensity = 5000.0;
    det.area = 10.0;

    // Frame 1: initiate track
    auto& tracks = tracker.update({det});
    ASSERT_EQ(tracks.size(), 1u);
    EXPECT_EQ(tracks[0].status(), TrackStatus::TENTATIVE);
    EXPECT_EQ(tracks[0].id(), 1u);

    // Frames 2-3: confirm track
    tracker.update({det});
    tracker.update({det});
    ASSERT_EQ(tracker.tracks().size(), 1u);
    EXPECT_EQ(tracker.tracks()[0].status(), TrackStatus::CONFIRMED);

    // No detections: track should start coasting
    tracker.update({});
    EXPECT_EQ(tracker.tracks()[0].status(), TrackStatus::COASTING);

    // Detection returns: should re-confirm
    tracker.update({det});
    EXPECT_EQ(tracker.tracks()[0].status(), TrackStatus::CONFIRMED);
}

TEST(TrackerTest, TrackDeletion) {
    TrackerConfig config;
    config.dt = 1.0;
    MultiTargetTracker tracker(config);

    Detection det;
    det.centroid = {50.0, 50.0};
    det.peak_intensity = 5000.0;

    // Create and confirm a track
    for (int i = 0; i < 4; ++i) {
        tracker.update({det});
    }
    ASSERT_EQ(tracker.tracks().size(), 1u);

    // Miss for kDeleteThreshold frames -> should be deleted
    for (uint32_t i = 0; i < Track::kDeleteThreshold; ++i) {
        tracker.update({});
    }
    EXPECT_EQ(tracker.tracks().size(), 0u);  // Deleted and removed
}

TEST(TrackerTest, TwoTargets) {
    TrackerConfig config;
    config.dt = 1.0;
    config.association_gate = 20.0;
    MultiTargetTracker tracker(config);

    Detection det1, det2;
    det1.centroid = {50.0, 50.0};
    det1.peak_intensity = 5000.0;
    det2.centroid = {200.0, 200.0};
    det2.peak_intensity = 5000.0;

    // First frame: two new tracks
    tracker.update({det1, det2});
    EXPECT_EQ(tracker.tracks().size(), 2u);

    // Continue tracking both
    for (int i = 0; i < 5; ++i) {
        tracker.update({det1, det2});
    }
    EXPECT_EQ(tracker.tracks().size(), 2u);

    // Both should be confirmed
    for (const auto& track : tracker.tracks()) {
        EXPECT_EQ(track.status(), TrackStatus::CONFIRMED);
    }
}
