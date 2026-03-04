#include "eoir/pipeline/pipeline.hpp"

#include <chrono>
#include <thread>

#include <gtest/gtest.h>

using namespace eoir;

TEST(PipelineTest, StartStop) {
    Pipeline::Config config;
    config.scene.width = 64;
    config.scene.height = 48;
    config.target_fps = 60;

    Pipeline pipeline(config);
    pipeline.start();
    EXPECT_TRUE(pipeline.is_running());

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    pipeline.stop();

    EXPECT_FALSE(pipeline.is_running());
    EXPECT_GT(pipeline.frames_processed(), 0u);
}

TEST(PipelineTest, ProcessesFrames) {
    Pipeline::Config config;
    config.scene.width = 64;
    config.scene.height = 48;
    config.scene.background_mean = 2000.0;
    config.scene.background_noise_sigma = 10.0;
    config.target_fps = 100;

    Pipeline pipeline(config);
    pipeline.start();

    // Wait for some frames to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    pipeline.stop();

    // Should have processed a reasonable number of frames
    EXPECT_GT(pipeline.frames_processed(), 5u);
}
