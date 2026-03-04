#include "eoir/sensor/frame.hpp"

#include <stdexcept>

namespace eoir {

Frame::Frame(uint32_t w, uint32_t h)
    : width(w), height(h), pixels(static_cast<std::size_t>(w) * h, 0) {}

PixelValue& Frame::at(uint32_t row, uint32_t col) {
    return pixels[static_cast<std::size_t>(row) * width + col];
}

PixelValue Frame::at(uint32_t row, uint32_t col) const {
    return pixels[static_cast<std::size_t>(row) * width + col];
}

}  // namespace eoir
