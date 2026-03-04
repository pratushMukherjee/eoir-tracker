#pragma once

#include "eoir/classification/classifier.hpp"
#include "eoir/classification/threat_level.hpp"
#include "eoir/common/ring_buffer.hpp"
#include "eoir/common/types.hpp"
#include "eoir/detection/blob_detector.hpp"
#include "eoir/display/console_display.hpp"
#include "eoir/display/csv_logger.hpp"
#include "eoir/sensor/ir_scene.hpp"
#include "eoir/sensor/sensor_model.hpp"
#include "eoir/tracking/tracker.hpp"

#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace eoir {

class Pipeline {
public:
    struct Config {
        IRScene::Config scene;
        TrackerConfig tracker;
        BlobDetector::Config detector;
        uint32_t target_fps{30};
        bool use_ml_classifier{false};
        std::string csv_output;  // empty = no CSV logging
        std::vector<TargetParams> initial_targets;
    };

    explicit Pipeline(Config config);
    ~Pipeline();

    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    void start();
    void stop();
    bool is_running() const { return running_.load(); }

    uint64_t frames_processed() const { return frames_processed_.load(); }

private:
    Config config_;
    std::atomic<bool> running_{false};

    // Pipeline threads
    std::thread capture_thread_;
    std::thread processing_thread_;

    // Inter-stage buffer
    RingBuffer<Frame, 16> frame_buffer_;

    // Components
    std::unique_ptr<IRScene> scene_;
    std::unique_ptr<SensorModel> sensor_model_;
    std::unique_ptr<BlobDetector> detector_;
    std::unique_ptr<MultiTargetTracker> tracker_;
    std::unique_ptr<Classifier> classifier_;
    std::unique_ptr<ConsoleDisplay> display_;
    std::unique_ptr<CSVLogger> csv_logger_;

    // Thread entry points
    void capture_loop();
    void processing_loop();

    std::atomic<uint64_t> frames_processed_{0};
    std::atomic<double> current_fps_{0.0};
};

}  // namespace eoir
