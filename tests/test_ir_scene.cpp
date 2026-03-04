#include "eoir/sensor/ir_scene.hpp"
#include "eoir/sensor/sensor_model.hpp"

#include <cmath>

#include <gtest/gtest.h>

using namespace eoir;

TEST(FrameTest, Construction) {
    Frame frame(320, 240);
    EXPECT_EQ(frame.width, 320u);
    EXPECT_EQ(frame.height, 240u);
    EXPECT_EQ(frame.pixels.size(), 320u * 240u);
}

TEST(FrameTest, AtAccess) {
    Frame frame(10, 10);
    frame.at(5, 3) = 1000;
    EXPECT_EQ(frame.at(5, 3), 1000);
}

TEST(IRSceneTest, GenerateFrame) {
    IRScene::Config config;
    config.width = 64;
    config.height = 48;
    IRScene scene(config);

    Frame frame = scene.generate_frame();
    EXPECT_EQ(frame.width, 64u);
    EXPECT_EQ(frame.height, 48u);
    EXPECT_EQ(frame.id, 0u);

    Frame frame2 = scene.generate_frame();
    EXPECT_EQ(frame2.id, 1u);
}

TEST(IRSceneTest, TargetRaisesIntensity) {
    IRScene::Config config;
    config.width = 64;
    config.height = 48;
    config.background_mean = 2000.0;
    config.background_noise_sigma = 10.0;
    config.clutter_density = 0.0;

    IRScene scene(config);
    scene.add_target({
        {32.0, 24.0},  // position: center
        {0.0, 0.0},    // velocity: stationary
        5000.0,        // peak intensity
        3.0            // sigma
    });

    Frame frame = scene.generate_frame();
    PixelValue center = frame.at(24, 32);
    PixelValue corner = frame.at(0, 0);

    // Center should be significantly brighter than corner
    EXPECT_GT(center, corner + 2000);
}

TEST(IRSceneTest, TargetMoves) {
    IRScene::Config config;
    config.width = 100;
    config.height = 100;
    IRScene scene(config);
    scene.add_target({
        {50.0, 50.0},  // position
        {2.0, 1.0},    // velocity
        3000.0,        // intensity
        2.0            // sigma
    });

    scene.generate_frame();  // frame 0
    auto& target = scene.get_target(0);
    EXPECT_NEAR(target.position.x, 52.0, 0.1);
    EXPECT_NEAR(target.position.y, 51.0, 0.1);
}

TEST(IRSceneTest, TargetBounces) {
    IRScene::Config config;
    config.width = 100;
    config.height = 100;
    IRScene scene(config);
    scene.add_target({
        {98.0, 50.0},  // near right edge
        {5.0, 0.0},    // moving right
        3000.0,
        2.0
    });

    scene.generate_frame();
    auto& target = scene.get_target(0);
    // Should have bounced: velocity.x should be negative
    EXPECT_LT(target.velocity.x, 0.0);
}

TEST(SensorModelTest, Apply) {
    Frame frame(64, 48);
    for (auto& p : frame.pixels) p = 2000;

    SensorModel::Config config;
    config.fixed_pattern_noise_sigma = 10.0;
    SensorModel model(config, 64, 48);
    model.apply(frame);

    // Pixels should have been modified by noise
    bool any_different = false;
    for (auto p : frame.pixels) {
        if (p != 2000) {
            any_different = true;
            break;
        }
    }
    EXPECT_TRUE(any_different);
}
