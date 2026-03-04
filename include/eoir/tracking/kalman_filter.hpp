#pragma once

#include "eoir/common/matrix.hpp"

namespace eoir {

// Linear Kalman Filter with constant-velocity model.
// State vector: [x, y, vx, vy] (position + velocity)
// Measurement: [x, y] (position only)
class KalmanFilter {
public:
    KalmanFilter(double dt, double process_noise, double measurement_noise);

    void predict();
    void update(double meas_x, double meas_y);

    double x() const { return x_(0, 0); }
    double y() const { return x_(1, 0); }
    double vx() const { return x_(2, 0); }
    double vy() const { return x_(3, 0); }
    double speed() const;

    void set_state(double x, double y, double vx, double vy);

    const Matrix& state() const { return x_; }
    const Matrix& covariance() const { return P_; }

private:
    Matrix x_;  // State vector (4x1)
    Matrix P_;  // State covariance (4x4)
    Matrix F_;  // State transition matrix (4x4)
    Matrix H_;  // Measurement matrix (2x4)
    Matrix Q_;  // Process noise covariance (4x4)
    Matrix R_;  // Measurement noise covariance (2x2)
};

}  // namespace eoir
