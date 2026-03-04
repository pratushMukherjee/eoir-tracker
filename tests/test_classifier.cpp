#include "eoir/classification/ml_classifier.hpp"
#include "eoir/classification/rule_classifier.hpp"

#include <gtest/gtest.h>

using namespace eoir;

// Helper to create a track with known properties
static Track make_track(double x, double y, double vx, double vy, double intensity,
                        int updates) {
    Track track(1, x, y, 1.0, 0.1, 1.0);
    for (int i = 0; i < updates; ++i) {
        track.predict();
        track.update(x + vx * (i + 1), y + vy * (i + 1), intensity);
    }
    return track;
}

TEST(RuleClassifierTest, SlowTarget) {
    RuleClassifier classifier;
    auto track = make_track(100, 100, 0.5, 0.0, 3000, 5);
    auto level = classifier.classify(track);
    EXPECT_EQ(level, ThreatLevel::LOW);
}

TEST(RuleClassifierTest, MediumSpeedTarget) {
    RuleClassifier classifier;
    auto track = make_track(100, 100, 5.0, 0.0, 3000, 5);
    auto level = classifier.classify(track);
    EXPECT_EQ(level, ThreatLevel::MEDIUM);
}

TEST(RuleClassifierTest, FastApproachingTarget) {
    RuleClassifier classifier;
    // Approaching = negative vy
    auto track = make_track(100, 200, 0.0, -10.0, 3000, 5);
    auto level = classifier.classify(track);
    EXPECT_EQ(level, ThreatLevel::HIGH);
}

TEST(RuleClassifierTest, CriticalTarget) {
    RuleClassifier classifier;
    // Fast + approaching + high intensity
    auto track = make_track(100, 200, 0.0, -10.0, 6000, 5);
    auto level = classifier.classify(track);
    EXPECT_EQ(level, ThreatLevel::CRITICAL);
}

TEST(RuleClassifierTest, YoungTrackUnknown) {
    RuleClassifier classifier;
    Track track(1, 100, 100, 1.0, 0.1, 1.0);
    track.predict();
    track.update(110.0, 90.0, 6000.0);
    auto level = classifier.classify(track);
    EXPECT_EQ(level, ThreatLevel::UNKNOWN);
}

TEST(MLClassifierTest, Constructs) {
    MLClassifier classifier;
    // Should not throw
    auto track = make_track(100, 100, 0.5, 0.0, 3000, 5);
    auto level = classifier.classify(track);
    // Just verify it returns a valid level
    EXPECT_GE(static_cast<int>(level), 0);
    EXPECT_LE(static_cast<int>(level), 4);
}

TEST(MLClassifierTest, HighThreat) {
    MLClassifier classifier;
    // Fast approaching with high intensity
    auto track = make_track(100, 200, 0.0, -10.0, 6000, 10);
    auto level = classifier.classify(track);
    // Should classify as HIGH or CRITICAL
    EXPECT_GE(static_cast<int>(level), static_cast<int>(ThreatLevel::HIGH));
}
