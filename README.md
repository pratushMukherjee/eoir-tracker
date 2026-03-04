# EO/IR Target Tracking System

A real-time multi-threaded electro-optical/infrared (EO/IR) target detection, tracking, and classification system built in **C++17** with zero external dependencies (custom linear algebra, image processing, and machine learning implementations).

## Architecture

```
IR Scene Generator ──> Detector ──> Multi-Target Tracker ──> Display/Logger
   (capture thread)    (detect thread)    (track thread)       (display thread)
         └── RingBuffer ──┘── RingBuffer ──┘
```

**4-thread pipeline** with lock-free SPSC ring buffers between stages. Frame-drop policy ensures real-time performance under load.

### Core Components

| Module | Description |
|--------|-------------|
| **Sensor Simulation** | Generates synthetic 14-bit IR frames with Gaussian thermal targets, background noise, PSF blur, and fixed-pattern noise |
| **Detection** | Adaptive local thresholding (mean + k·σ) followed by connected-component labeling with intensity-weighted centroid extraction |
| **Tracking** | Linear Kalman filter (constant-velocity model) with Hungarian algorithm for optimal detection-to-track assignment |
| **Classification** | Dual classifiers: rule-based decision tree and single-hidden-layer neural network |
| **Display** | Real-time ANSI terminal visualization with threat-colored track markers |

### Key Technical Features

- **Custom Matrix class** — Gauss-Jordan inverse, no Eigen dependency
- **Lock-free ring buffer** — atomic-based SPSC, avoids priority inversion
- **Hungarian algorithm** — O(n³) optimal assignment for detection-to-track association
- **M-of-N track confirmation** — TENTATIVE→CONFIRMED→COASTING→DELETED lifecycle
- **Frame-drop policy** — real-time embedded systems best practice
- **Neural network classifier** — forward pass with ReLU activation, hand-crafted weights

## Building

### Prerequisites

**MSYS2 + MinGW** (Windows):
```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

**Linux**:
```bash
sudo apt install g++ cmake ninja-build
```

### Build

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=ON
cmake --build build
```

### Run Tests

```bash
ctest --test-dir build --output-on-failure
```

## Usage

```bash
./build/eoir-tracker [options]

Options:
  --targets N    Number of simulated targets (default: 3)
  --fps N        Target frame rate (default: 30)
  --duration N   Run duration in seconds (default: 30)
  --ml           Use neural network classifier (default: rule-based)
  --csv FILE     Export track data to CSV file
  --help         Show usage information
```

### Examples

```bash
# Basic run with 3 targets for 30 seconds
./build/eoir-tracker

# 5 targets at 60 FPS with ML classifier and CSV export
./build/eoir-tracker --targets 5 --fps 60 --ml --csv tracks.csv

# Quick demo
./build/eoir-tracker --targets 2 --duration 10
```

## Console Display

The system renders a real-time top-down view in the terminal:

```
+--------------------------------------------------------------------------------+
|...............................................................................|
|..............o.................................................................|
|...............................................................................|
|......................................X.........................................|
|...............................................................................|
|...............................................................................|
|.................................................................O.............|
+--------------------------------------------------------------------------------+
Frame: 234 | FPS: 30 | Tracks: 3 | Threats: 1 HIGH 1 MED 1 LOW
  T1: (120,45) spd=2 LOW
  T2: (190,85) spd=9 HIGH
  T3: (280,160) spd=5 MEDIUM
```

Track markers: `o` LOW (green), `O` MEDIUM (yellow), `X` HIGH (red), `#` CRITICAL (bright red)

## Project Structure

```
eoir-tracker/
├── include/eoir/
│   ├── common/          Matrix, RingBuffer, ThreadPool, Logger, Types
│   ├── sensor/          Frame, IRScene, SensorModel
│   ├── detection/       ThresholdDetector, BlobDetector
│   ├── tracking/        KalmanFilter, Hungarian, Track, MultiTargetTracker
│   ├── classification/  RuleClassifier, MLClassifier, ThreatLevel
│   ├── display/         ConsoleDisplay, CSVLogger
│   └── pipeline/        Pipeline (orchestrator)
├── src/                 Implementation files + main.cpp
├── tests/               Google Test suite (9 test binaries)
├── cmake/               CompilerWarnings, StaticAnalysis modules
└── .github/workflows/   CI/CD (Ubuntu + Windows, Debug + Release)
```

## Test Suite

| Test | Coverage |
|------|----------|
| `test_matrix` | Matrix ops, inverse, singular detection |
| `test_ring_buffer` | FIFO, capacity, wrap-around, multi-threaded stress |
| `test_thread_pool` | Submit, concurrency, thread count |
| `test_ir_scene` | Frame generation, target rendering, motion, bounce |
| `test_detector` | Threshold, blob detection, centroid accuracy |
| `test_kalman_filter` | Prediction, convergence, covariance reduction |
| `test_tracker` | Track lifecycle, deletion, multi-target |
| `test_classifier` | Rule-based threat levels, ML classifier |
| `test_pipeline` | Integration: start/stop, frame processing |

## Design Decisions

1. **No external dependencies** — Custom `Matrix` class and image processing demonstrate fundamental understanding rather than API familiarity
2. **Lock-free SPSC ring buffer** — Deterministic timing on the hot path, critical for real-time embedded systems
3. **Frame-drop policy** — When the detector falls behind, frames are dropped rather than queued (standard practice in real-time sensor processing)
4. **Hungarian assignment** — O(n³) optimal assignment vs greedy nearest-neighbor ensures correct track continuity
5. **Track lifecycle state machine** — M-of-N confirmation prevents false tracks from noise spikes
6. **Dual classifiers** — Demonstrates both traditional rule-based and ML approaches to threat assessment

## CI/CD

GitHub Actions runs on every push:
- **Build matrix**: Ubuntu + Windows × Debug + Release
- **Automated testing**: All 9 test suites via CTest
- **Static analysis**: clang-tidy and cppcheck (when enabled)

## License

This project is for educational and portfolio purposes.
