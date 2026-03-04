#pragma once

#include <string>

namespace eoir {

enum class ThreatLevel { UNKNOWN, LOW, MEDIUM, HIGH, CRITICAL };

inline const char* threat_level_string(ThreatLevel level) {
    switch (level) {
        case ThreatLevel::UNKNOWN: return "UNKNOWN";
        case ThreatLevel::LOW: return "LOW";
        case ThreatLevel::MEDIUM: return "MEDIUM";
        case ThreatLevel::HIGH: return "HIGH";
        case ThreatLevel::CRITICAL: return "CRITICAL";
    }
    return "?";
}

}  // namespace eoir
