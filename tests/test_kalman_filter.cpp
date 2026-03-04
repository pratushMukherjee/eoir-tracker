#include "eoir/tracking/kalman_filter.hpp"

#include <cmath>

#include <gtest/gtest.h>

using eoir::KalmanFilter;

TEST(KalmanFilterTest, PredictLinearMotion) {
    KalmanFilter kf(1.0, 0.1, 1.0);  // dt=1s
    kf.set_state(0.0, 0.0, 1.0, 0.5);  // moving right and down

    kf.predict();
    EXPECT_NEAR(kf.x(), 1.0, 0.01);
    EXPECT_NEAR(kf.y(), 0.5, 0.01);

    kf.predict();
    EXPECT_NEAR(kf.x(), 2.0, 0.01);
    EXPECT_NEAR(kf.y(), 1.0, 0.01);
}

TEST(KalmanFilterTest, UpdateConverges) {
    KalmanFilter kf(1.0, 0.1, 1.0);
    kf.set_state(0.0, 0.0, 0.0, 0.0);

    // Feed noisy measurements of object at (100, 50)
    for (int i = 0; i < 20; ++i) {
        kf.predict();
        kf.update(100.0, 50.0);
    }

    EXPECT_NEAR(kf.x(), 100.0, 1.0);
    EXPECT_NEAR(kf.y(), 50.0, 1.0);
}

TEST(KalmanFilterTest, TrackLinearTrajectory) {
    KalmanFilter kf(1.0, 0.1, 2.0);
    kf.set_state(0.0, 0.0, 0.0, 0.0);

    // Object moving at constant velocity (2, 1) pixels/frame
    for (int i = 1; i <= 20; ++i) {
        kf.predict();
        kf.update(2.0 * i, 1.0 * i);
    }

    // Should have converged to correct velocity
    EXPECT_NEAR(kf.vx(), 2.0, 0.5);
    EXPECT_NEAR(kf.vy(), 1.0, 0.5);
    EXPECT_NEAR(kf.x(), 40.0, 2.0);
    EXPECT_NEAR(kf.y(), 20.0, 2.0);
}

TEST(KalmanFilterTest, CovarianceShrinks) {
    KalmanFilter kf(1.0, 0.1, 1.0);
    kf.set_state(0.0, 0.0, 0.0, 0.0);

    double initial_cov = kf.covariance()(0, 0);

    for (int i = 0; i < 10; ++i) {
        kf.predict();
        kf.update(100.0, 50.0);
    }

    double final_cov = kf.covariance()(0, 0);
    EXPECT_LT(final_cov, initial_cov);
}

TEST(KalmanFilterTest, Speed) {
    KalmanFilter kf(1.0, 0.1, 1.0);
    kf.set_state(0.0, 0.0, 3.0, 4.0);
    EXPECT_NEAR(kf.speed(), 5.0, 0.01);
}
