#pragma once

#include "eoir/common/types.hpp"
#include "eoir/sensor/frame.hpp"

#include <vector>

namespace eoir {

class Detector {
public:
    virtual ~Detector() = default;
    virtual std::vector<Detection> detect(const Frame& frame) = 0;
};

}  // namespace eoir
