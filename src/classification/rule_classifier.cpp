#include "eoir/classification/rule_classifier.hpp"

namespace eoir {

RuleClassifier::RuleClassifier() : thresholds_() {}
RuleClassifier::RuleClassifier(Thresholds thresholds) : thresholds_(thresholds) {}

ThreatLevel RuleClassifier::classify(const Track& track) {
    if (track.age() < thresholds_.min_age) {
        return ThreatLevel::UNKNOWN;
    }

    double spd = track.speed();
    bool approaching = is_approaching(track);
    bool high_intensity = track.last_intensity() > thresholds_.high_intensity;

    if (spd > thresholds_.high_speed && approaching && high_intensity) {
        return ThreatLevel::CRITICAL;
    }
    if (spd > thresholds_.high_speed && approaching) {
        return ThreatLevel::HIGH;
    }
    if (spd > thresholds_.med_speed) {
        return ThreatLevel::MEDIUM;
    }
    if (spd > thresholds_.low_speed) {
        return ThreatLevel::LOW;
    }
    return ThreatLevel::LOW;
}

bool RuleClassifier::is_approaching(const Track& track) const {
    // Negative vy means moving upward (toward sensor in typical top-down view)
    return track.velocity().y < 0.0;
}

}  // namespace eoir
