#include "eoir/classification/ml_classifier.hpp"

#include <algorithm>
#include <cmath>

namespace eoir {

MLClassifier::MLClassifier() : w1_(4, 8), b1_(8, 1), w2_(8, 5), b2_(5, 1) {
    initialize_weights();
}

void MLClassifier::initialize_weights() {
    // Hand-crafted weights that approximate the rule-based classifier.
    // This demonstrates the ML pipeline without requiring training data.
    // In production, these would be learned from labeled data.

    // Layer 1: Extract meaningful features
    // Neurons: speed_high, speed_med, approaching, high_intensity,
    //          speed_low, not_approaching, combined_threat, age_check
    w1_ = Matrix(4, 8, {
        // speed -> neurons
        2.0,  1.0,  0.0,  0.0,  0.5,  0.0,  1.5,  0.0,
        // acceleration (unused placeholder)
        0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.5,  0.0,
        // intensity -> neurons
        0.0,  0.0,  0.0,  2.0,  0.0,  0.0,  1.0,  0.0,
        // age -> neurons
        0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  2.0
    });

    b1_ = Matrix(8, 1, {-1.5, -0.8, -0.5, -1.0, -0.2, 0.0, -2.0, -0.5});

    // Layer 2: Map to threat levels
    // Output order: UNKNOWN, LOW, MEDIUM, HIGH, CRITICAL
    w2_ = Matrix(8, 5, {
        // speed_high
        -1.0,  -1.0,   0.5,   2.0,   2.0,
        // speed_med
        -0.5,   0.0,   2.0,   0.5,   0.0,
        // approaching
         0.0,  -0.5,   0.0,   1.0,   1.5,
        // high_intensity
         0.0,  -0.5,   0.0,   0.5,   2.0,
        // speed_low
         0.0,   2.0,   0.5,  -0.5,  -1.0,
        // not_approaching
         0.5,   1.0,   0.5,  -1.0,  -1.0,
        // combined_threat
        -1.0,  -1.0,   0.0,   1.0,   2.0,
        // age_check
        -2.0,   0.0,   0.0,   0.0,   0.0
    });

    b2_ = Matrix(5, 1, {1.0, 0.5, -0.5, -1.0, -2.0});
}

Matrix MLClassifier::extract_features(const Track& track) const {
    // Normalize features to roughly [0, 1] range
    double speed_norm = std::min(track.speed() / 10.0, 1.0);
    double accel_norm = 0.0;  // Simplified: no acceleration tracking
    double intensity_norm = std::min(track.last_intensity() / 8000.0, 1.0);
    double age_norm = std::min(static_cast<double>(track.age()) / 10.0, 1.0);

    return Matrix(4, 1, {speed_norm, accel_norm, intensity_norm, age_norm});
}

Matrix MLClassifier::relu(const Matrix& x) {
    Matrix result(x.rows(), x.cols());
    for (std::size_t i = 0; i < x.rows(); ++i) {
        for (std::size_t j = 0; j < x.cols(); ++j) {
            result(i, j) = std::max(0.0, x(i, j));
        }
    }
    return result;
}

std::size_t MLClassifier::argmax(const Matrix& x) {
    std::size_t max_idx = 0;
    double max_val = x(0, 0);
    for (std::size_t i = 1; i < x.rows(); ++i) {
        if (x(i, 0) > max_val) {
            max_val = x(i, 0);
            max_idx = i;
        }
    }
    return max_idx;
}

ThreatLevel MLClassifier::classify(const Track& track) {
    Matrix features = extract_features(track);

    // Forward pass
    Matrix hidden = relu(w1_.transpose() * features + b1_);
    Matrix output = w2_.transpose() * hidden + b2_;

    std::size_t class_idx = argmax(output);

    static constexpr ThreatLevel levels[] = {ThreatLevel::UNKNOWN, ThreatLevel::LOW,
                                              ThreatLevel::MEDIUM, ThreatLevel::HIGH,
                                              ThreatLevel::CRITICAL};
    return levels[class_idx];
}

}  // namespace eoir
