#pragma once

#include "eoir/common/types.hpp"

#include <cstdint>
#include <vector>

namespace eoir {

struct Frame {
    uint64_t id{0};
    Timestamp timestamp{};
    uint32_t width{0};
    uint32_t height{0};
    std::vector<PixelValue> pixels;  // Row-major

    Frame() = default;
    Frame(uint32_t w, uint32_t h);

    PixelValue& at(uint32_t row, uint32_t col);
    PixelValue at(uint32_t row, uint32_t col) const;

    Frame(Frame&&) = default;
    Frame& operator=(Frame&&) = default;
    Frame(const Frame&) = default;
    Frame& operator=(const Frame&) = default;
};

}  // namespace eoir
