#include "eoir/pipeline/pipeline.hpp"

#include "eoir/classification/ml_classifier.hpp"
#include "eoir/classification/rule_classifier.hpp"

#include <chrono>
#include <thread>

namespace eoir {

Pipeline::Pipeline(Config config) : config_(std::move(config)) {
    scene_ = std::make_unique<IRScene>(config_.scene);
    for (const auto& target : config_.initial_targets) {
        scene_->add_target(target);
    }
    sensor_model_ = std::make_unique<SensorModel>(
        SensorModel::Config{}, config_.scene.width, config_.scene.height);
    detector_ = std::make_unique<BlobDetector>(config_.detector);
    tracker_ = std::make_unique<MultiTargetTracker>(config_.tracker);

    if (config_.use_ml_classifier) {
        classifier_ = std::make_unique<MLClassifier>();
    } else {
        classifier_ = std::make_unique<RuleClassifier>();
    }

    ConsoleDisplay::Config display_config;
    display_config.scene_width = config_.scene.width;
    display_config.scene_height = config_.scene.height;
    display_ = std::make_unique<ConsoleDisplay>(display_config);

    if (!config_.csv_output.empty()) {
        csv_logger_ = std::make_unique<CSVLogger>(config_.csv_output);
    }
}

Pipeline::~Pipeline() { stop(); }

void Pipeline::start() {
    if (running_.load()) return;
    running_.store(true);

    display_->clear();

    capture_thread_ = std::thread(&Pipeline::capture_loop, this);
    processing_thread_ = std::thread(&Pipeline::processing_loop, this);
}

void Pipeline::stop() {
    running_.store(false);
    if (capture_thread_.joinable()) capture_thread_.join();
    if (processing_thread_.joinable()) processing_thread_.join();
}

void Pipeline::capture_loop() {
    auto frame_duration = std::chrono::microseconds(1000000 / config_.target_fps);

    while (running_.load()) {
        auto start = std::chrono::steady_clock::now();

        Frame frame = scene_->generate_frame();
        sensor_model_->apply(frame);

        // Try to push; drop frame if buffer is full (real-time behavior)
        frame_buffer_.try_push(std::move(frame));

        auto elapsed = std::chrono::steady_clock::now() - start;
        auto sleep_time = frame_duration - elapsed;
        if (sleep_time > std::chrono::microseconds(0)) {
            std::this_thread::sleep_for(sleep_time);
        }
    }
}

void Pipeline::processing_loop() {
    auto last_fps_time = std::chrono::steady_clock::now();
    uint64_t fps_frame_count = 0;

    while (running_.load()) {
        auto frame_opt = frame_buffer_.try_pop();
        if (!frame_opt.has_value()) {
            std::this_thread::yield();
            continue;
        }

        Frame& frame = *frame_opt;

        // Detect
        auto detections = detector_->detect(frame);

        // Track
        const auto& tracks = tracker_->update(detections);

        // Classify
        std::vector<ThreatLevel> threats;
        threats.reserve(tracks.size());
        for (const auto& track : tracks) {
            threats.push_back(classifier_->classify(track));
        }

        // Update FPS counter
        ++fps_frame_count;
        auto now = std::chrono::steady_clock::now();
        auto fps_elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(now - last_fps_time);
        if (fps_elapsed.count() >= 500) {
            current_fps_.store(fps_frame_count * 1000.0 / fps_elapsed.count());
            fps_frame_count = 0;
            last_fps_time = now;
        }

        // Display
        display_->render(tracks, threats, frame.id, current_fps_.load());

        // CSV logging
        if (csv_logger_) {
            csv_logger_->log_frame(frame.id, tracks, threats);
        }

        frames_processed_.fetch_add(1);
    }
}

}  // namespace eoir
