#include "eoir/pipeline/pipeline.hpp"
#include "eoir/sensor/ir_scene.hpp"

#include <chrono>
#include <csignal>
#include <iostream>
#include <random>
#include <string>
#include <thread>

static std::atomic<bool> g_running{true};

static void signal_handler(int) { g_running.store(false); }

static void print_usage(const char* program) {
    std::cout << "Usage: " << program << " [options]\n"
              << "Options:\n"
              << "  --targets N    Number of targets (default: 3)\n"
              << "  --fps N        Target frame rate (default: 30)\n"
              << "  --duration N   Run duration in seconds (default: 30)\n"
              << "  --ml           Use ML classifier instead of rule-based\n"
              << "  --csv FILE     Write track data to CSV file\n"
              << "  --help         Show this help\n";
}

int main(int argc, char* argv[]) {
    int num_targets = 3;
    int fps = 30;
    int duration = 30;
    bool use_ml = false;
    std::string csv_file;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else if (arg == "--targets" && i + 1 < argc) {
            num_targets = std::stoi(argv[++i]);
        } else if (arg == "--fps" && i + 1 < argc) {
            fps = std::stoi(argv[++i]);
        } else if (arg == "--duration" && i + 1 < argc) {
            duration = std::stoi(argv[++i]);
        } else if (arg == "--ml") {
            use_ml = true;
        } else if (arg == "--csv" && i + 1 < argc) {
            csv_file = argv[++i];
        }
    }

    std::cout << "=== EO/IR Target Tracking System v1.0 ===" << std::endl;
    std::cout << "Targets: " << num_targets << " | FPS: " << fps
              << " | Duration: " << duration << "s" << std::endl;
    std::cout << "Classifier: " << (use_ml ? "Neural Network" : "Rule-Based") << std::endl;
    std::cout << "Press Ctrl+C to stop early.\n" << std::endl;

    std::signal(SIGINT, signal_handler);

    // Configure pipeline
    eoir::Pipeline::Config config;
    config.scene.width = 320;
    config.scene.height = 240;
    config.scene.background_mean = 2000.0;
    config.scene.background_noise_sigma = 50.0;
    config.scene.clutter_density = 0.0005;
    config.target_fps = static_cast<uint32_t>(fps);
    config.use_ml_classifier = use_ml;
    config.csv_output = csv_file;

    config.tracker.dt = 1.0 / fps;
    config.tracker.process_noise = 1.0;
    config.tracker.measurement_noise = 2.0;
    config.tracker.association_gate = 30.0;

    config.detector.threshold_config.k = 3.5;
    config.detector.threshold_config.tile_size = 32;
    config.detector.min_area = 3;
    config.detector.max_area = 200;

    // Generate targets with varied behaviors
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> pos_x(40.0, 280.0);
    std::uniform_real_distribution<double> pos_y(30.0, 210.0);
    std::uniform_real_distribution<double> vel(-4.0, 4.0);
    std::uniform_real_distribution<double> intensity(4000.0, 8000.0);
    std::uniform_real_distribution<double> sigma(2.5, 4.5);

    for (int i = 0; i < num_targets; ++i) {
        config.initial_targets.push_back({
            {pos_x(rng), pos_y(rng)},
            {vel(rng), vel(rng)},
            intensity(rng),
            sigma(rng)
        });
    }

    std::cout << "Starting pipeline..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(1));

    eoir::Pipeline pipeline(config);
    pipeline.start();

    auto start_time = std::chrono::steady_clock::now();
    while (g_running.load()) {
        auto elapsed = std::chrono::steady_clock::now() - start_time;
        if (std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() >= duration) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    pipeline.stop();

    std::cout << "\n\n=== Session Complete ===" << std::endl;
    std::cout << "Frames processed: " << pipeline.frames_processed() << std::endl;

    if (!csv_file.empty()) {
        std::cout << "Track data saved to: " << csv_file << std::endl;
    }

    return 0;
}
