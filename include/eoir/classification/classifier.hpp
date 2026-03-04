#pragma once

#include "eoir/classification/threat_level.hpp"
#include "eoir/tracking/track.hpp"

namespace eoir {

class Classifier {
public:
    virtual ~Classifier() = default;
    virtual ThreatLevel classify(const Track& track) = 0;
};

}  // namespace eoir
