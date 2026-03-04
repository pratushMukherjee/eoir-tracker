# EO/IR Target Tracking System - Implementation Plan

## Context
Build a C++ portfolio project targeting the **Lockheed Martin Software Engineering Intern** position at Missiles and Fire Control (Orlando, FL). The project demonstrates proficiency in C++17, real-time multi-threaded processing, image/signal processing, Kalman filter tracking, machine learning, and CI/CD -- hitting nearly every desired skill in the job posting.

**No external libraries** (no OpenCV, no Eigen) -- custom implementations show deep understanding.

## Prerequisites
Install MSYS2 + MinGW toolchain:
```
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```
Add `C:\msys64\ucrt64\bin` to PATH.

---

## Architecture Overview

A **4-thread pipeline** processing simulated infrared sensor data:

```
IR Scene Generator --> Detector --> Multi-Target Tracker --> Display/Logger
   (capture thread)    (detect thread)    (track thread)       (display thread)
         |--- RingBuffer --->|--- RingBuffer --->|
```

- **Lock-free SPSC ring buffers** between stages (no mutexes on hot path)
- **Frame drop policy** when detector falls behind (real-time systems practice)
- **Kalman filter** with constant-velocity model for tracking
- **Hungarian algorithm** for optimal detection-to-track assignment
- **Dual classifiers**: rule-based + simple neural network

---

## Project Structure
```
eoir-tracker/
├── CMakeLists.txt
├── README.md
├── .gitignore, .clang-format
├── .github/workflows/ci.yml
├── cmake/
│   ├── CompilerWarnings.cmake
│   └── StaticAnalysis.cmake
├── include/eoir/
│   ├── common/        (types.hpp, ring_buffer.hpp, thread_pool.hpp, logger.hpp, matrix.hpp)
│   ├── sensor/        (frame.hpp, ir_scene.hpp, sensor_model.hpp)
│   ├── pipeline/      (pipeline.hpp, stage.hpp)
│   ├── detection/     (detector.hpp, threshold_detector.hpp, blob_detector.hpp)
│   ├── tracking/      (kalman_filter.hpp, track.hpp, tracker.hpp, hungarian.hpp)
│   ├── classification/(classifier.hpp, rule_classifier.hpp, ml_classifier.hpp, threat_level.hpp)
│   └── display/       (console_display.hpp, csv_logger.hpp)
├── src/               (mirrors include structure + main.cpp)
└── tests/             (Google Test: one test file per module)
```

---

## Implementation Phases (each committed to GitHub)

### Phase 1: Project Skeleton
- Directory structure, CMakeLists.txt, .gitignore, .clang-format
- `types.hpp` with shared types (`PixelValue`, `Point2D`, `BoundingBox`, `Timestamp`, `Detection`)
- Minimal `main.cpp` printing version info
- GitHub Actions CI workflow (Ubuntu + Windows matrix, Debug + Release)
- **Commit & push**

### Phase 2: Core Infrastructure
- `Matrix` class (multiply, transpose, inverse via Gauss-Jordan) + tests
- `RingBuffer<T,N>` lock-free SPSC template + multi-threaded stress test
- `ThreadPool` + `Logger` (thread-safe singleton) + tests
- **Commit & push**

### Phase 3: Sensor Simulation
- `Frame` struct (row-major pixel data with move semantics)
- `IRScene` class (background noise + Gaussian thermal target blobs + sensor noise)
- `SensorModel` (PSF blur, fixed-pattern noise)
- Tests verifying frame generation and target rendering
- **Commit & push**

### Phase 4: Detection
- `ThresholdDetector` (adaptive local mean + k*sigma)
- `BlobDetector` (connected-component labeling, centroid/area/intensity extraction)
- Tests with synthetic frames containing known blobs
- **Commit & push**

### Phase 5: Tracking
- `KalmanFilter` (4-state constant-velocity model, predict/update)
- `Hungarian` algorithm (O(n^3) optimal assignment)
- `Track` class (lifecycle: TENTATIVE->CONFIRMED->COASTING->DELETED)
- `MultiTargetTracker` (predict all, assign, update, initiate, prune)
- Tests for Kalman convergence, assignment correctness, track lifecycle
- **Commit & push**

### Phase 6: Classification
- `RuleClassifier` (speed + heading + intensity decision tree)
- `MLClassifier` (single-hidden-layer neural net with pre-baked weights, ReLU + softmax)
- Tests verifying both classifiers agree on clear-cut cases
- **Commit & push**

### Phase 7: Pipeline Integration
- `Pipeline` class wiring all stages with ring buffers + dedicated threads
- `ConsoleDisplay` (ANSI escape code rendering with threat-colored track markers)
- `CSVLogger` (per-frame track data output)
- Integration test (run 50 frames, verify no deadlocks/crashes)
- **Commit & push**

### Phase 8: Polish
- Command-line argument parsing (target count, FPS, duration, classifier type)
- Comprehensive README (build instructions, architecture diagram, usage, design rationale)
- Static analysis pass (clang-tidy + cppcheck), format all code
- Performance instrumentation and documented throughput numbers
- **Commit & push**

---

## Key Technical Highlights (Interview Talking Points)
1. **Custom Matrix class** -- no Eigen dependency, shows linear algebra understanding
2. **Lock-free ring buffer** -- avoids priority inversion, deterministic latency
3. **Frame drop policy** -- real-time embedded systems best practice
4. **Hungarian algorithm** -- optimal O(n^3) assignment vs greedy nearest-neighbor
5. **M-of-N track confirmation** -- prevents false tracks from noise spikes
6. **Dual classifiers** -- demonstrates both traditional and ML approaches

## Verification
1. `cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON && cmake --build build`
2. `ctest --test-dir build --output-on-failure` -- all unit tests pass
3. `./build/eoir-tracker --targets 3 --fps 30 --duration 10` -- real-time console visualization
4. GitHub Actions CI passes on both Ubuntu and Windows
5. `cppcheck` and `clang-tidy` report zero warnings

## plan.md
A `plan.md` file will be saved in the project root folder summarizing this plan.
