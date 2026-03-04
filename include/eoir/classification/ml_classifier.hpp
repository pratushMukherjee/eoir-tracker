#pragma once

#include "eoir/classification/classifier.hpp"
#include "eoir/common/matrix.hpp"

namespace eoir {

// Single-hidden-layer neural network for threat classification.
// Input features: [speed, acceleration_mag, intensity, age_normalized]
// Output: 5 classes (UNKNOWN, LOW, MEDIUM, HIGH, CRITICAL)
class MLClassifier : public Classifier {
public:
    MLClassifier();

    ThreatLevel classify(const Track& track) override;

private:
    Matrix w1_;  // Input -> hidden (4x8)
    Matrix b1_;  // Hidden bias (8x1)
    Matrix w2_;  // Hidden -> output (8x5)
    Matrix b2_;  // Output bias (5x1)

    Matrix extract_features(const Track& track) const;
    static Matrix relu(const Matrix& x);
    static std::size_t argmax(const Matrix& x);

    void initialize_weights();
};

}  // namespace eoir
