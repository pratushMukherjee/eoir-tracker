#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace eoir {

// 14-bit IR sensor pixel (0-16383)
using PixelValue = uint16_t;
using Timestamp = std::chrono::steady_clock::time_point;

struct Point2D {
    double x{0.0};
    double y{0.0};

    double distance_to(const Point2D& other) const;
};

struct BoundingBox {
    uint32_t x{0};
    uint32_t y{0};
    uint32_t width{0};
    uint32_t height{0};
};

struct Detection {
    Point2D centroid;
    double peak_intensity{0.0};
    double area{0.0};
    BoundingBox bbox;
};

// Frame dimensions (simulated 320x240 IR sensor)
constexpr uint32_t kDefaultWidth = 320;
constexpr uint32_t kDefaultHeight = 240;
constexpr PixelValue kMaxPixelValue = 16383;

}  // namespace eoir
