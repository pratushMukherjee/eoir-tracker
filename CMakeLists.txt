cmake_minimum_required(VERSION 3.16)
project(eoir-tracker
    VERSION 1.0.0
    LANGUAGES CXX
    DESCRIPTION "EO/IR Target Tracking System"
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Custom modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(StaticAnalysis)

# Main library (all modules as a static library for easy testing)
add_library(eoir_core STATIC
    src/common/types.cpp
    src/common/matrix.cpp
    src/common/thread_pool.cpp
    src/common/logger.cpp
    src/sensor/frame.cpp
    src/sensor/ir_scene.cpp
    src/sensor/sensor_model.cpp
    src/detection/threshold_detector.cpp
    src/detection/blob_detector.cpp
    src/tracking/kalman_filter.cpp
    src/tracking/hungarian.cpp
    src/tracking/track.cpp
    src/tracking/tracker.cpp
    src/classification/rule_classifier.cpp
    src/classification/ml_classifier.cpp
    src/display/console_display.cpp
    src/display/csv_logger.cpp
    src/pipeline/pipeline.cpp
)

target_include_directories(eoir_core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# Threading support
find_package(Threads REQUIRED)
target_link_libraries(eoir_core PUBLIC Threads::Threads)

# Main executable
add_executable(eoir-tracker src/main.cpp)
target_link_libraries(eoir-tracker PRIVATE eoir_core)

# Testing
option(BUILD_TESTS "Build unit tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
