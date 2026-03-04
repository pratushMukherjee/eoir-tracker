#include "eoir/detection/blob_detector.hpp"
#include "eoir/sensor/ir_scene.hpp"

#include <cmath>

#include <gtest/gtest.h>

using namespace eoir;

TEST(ThresholdDetectorTest, UniformFrame) {
    Frame frame(64, 48);
    for (auto& p : frame.pixels) p = 2000;

    ThresholdDetector detector;
    auto mask = detector.threshold(frame);

    // Uniform frame should have no threshold crossings
    int count = 0;
    for (auto v : mask) count += v;
    EXPECT_EQ(count, 0);
}

TEST(ThresholdDetectorTest, BrightSpot) {
    Frame frame(64, 48);
    for (auto& p : frame.pixels) p = 2000;

    // Add a bright spot
    for (int r = 20; r < 25; ++r) {
        for (int c = 30; c < 35; ++c) {
            frame.at(static_cast<uint32_t>(r), static_cast<uint32_t>(c)) = 8000;
        }
    }

    ThresholdDetector::Config config;
    config.tile_size = 32;
    config.k = 3.0;
    ThresholdDetector detector(config);
    auto mask = detector.threshold(frame);

    // Should detect the bright spot
    EXPECT_EQ(mask[20 * 64 + 30], 1);
    EXPECT_EQ(mask[0], 0);  // Background should be 0
}

TEST(BlobDetectorTest, SingleTarget) {
    IRScene::Config scene_config;
    scene_config.width = 64;
    scene_config.height = 48;
    scene_config.background_mean = 2000.0;
    scene_config.background_noise_sigma = 10.0;
    scene_config.clutter_density = 0.0;

    IRScene scene(scene_config);
    scene.add_target({
        {32.0, 24.0},  // center
        {0.0, 0.0},    // stationary
        6000.0,        // strong signal
        3.0            // sigma
    });

    Frame frame = scene.generate_frame();

    BlobDetector::Config det_config;
    det_config.min_area = 3;
    det_config.max_area = 200;
    det_config.threshold_config.k = 3.0;
    BlobDetector detector(det_config);

    auto detections = detector.detect(frame);

    ASSERT_GE(detections.size(), 1u);

    // Find the detection closest to the true target position
    double min_dist = 1e9;
    for (const auto& det : detections) {
        double dx = det.centroid.x - 32.0;
        double dy = det.centroid.y - 24.0;
        double dist = std::sqrt(dx * dx + dy * dy);
        min_dist = std::min(min_dist, dist);
    }

    // Centroid should be within 2 pixels of true position
    EXPECT_LT(min_dist, 2.0);
}

TEST(BlobDetectorTest, MultipleTargets) {
    IRScene::Config scene_config;
    scene_config.width = 128;
    scene_config.height = 96;
    scene_config.background_mean = 2000.0;
    scene_config.background_noise_sigma = 10.0;
    scene_config.clutter_density = 0.0;

    IRScene scene(scene_config);
    scene.add_target({{30.0, 30.0}, {0, 0}, 6000.0, 3.0});
    scene.add_target({{90.0, 60.0}, {0, 0}, 6000.0, 3.0});

    Frame frame = scene.generate_frame();

    BlobDetector::Config det_config;
    det_config.threshold_config.k = 3.0;
    BlobDetector detector(det_config);

    auto detections = detector.detect(frame);
    EXPECT_GE(detections.size(), 2u);
}

TEST(BlobDetectorTest, NoTargets) {
    Frame frame(64, 48);
    for (auto& p : frame.pixels) p = 2000;

    BlobDetector detector;
    auto detections = detector.detect(frame);
    EXPECT_EQ(detections.size(), 0u);
}
