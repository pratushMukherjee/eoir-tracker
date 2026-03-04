#pragma once

#include "eoir/classification/classifier.hpp"

namespace eoir {

class RuleClassifier : public Classifier {
public:
    struct Thresholds {
        double high_speed{8.0};
        double med_speed{4.0};
        double low_speed{1.0};
        double high_intensity{4000.0};
        uint32_t min_age{3};
    };

    RuleClassifier();
    explicit RuleClassifier(Thresholds thresholds);

    ThreatLevel classify(const Track& track) override;

private:
    Thresholds thresholds_;
    bool is_approaching(const Track& track) const;
};

}  // namespace eoir
