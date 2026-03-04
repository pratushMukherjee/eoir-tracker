#include "eoir/tracking/kalman_filter.hpp"

#include <cmath>

namespace eoir {

KalmanFilter::KalmanFilter(double dt, double process_noise, double measurement_noise)
    : x_(4, 1),
      P_(Matrix::identity(4) * 1000.0),  // High initial uncertainty
      F_(4, 4,
         {1, 0, dt, 0,
          0, 1, 0, dt,
          0, 0, 1, 0,
          0, 0, 0, 1}),
      H_(2, 4,
         {1, 0, 0, 0,
          0, 1, 0, 0}),
      Q_(4, 4),
      R_(2, 2,
         {measurement_noise, 0,
          0, measurement_noise}) {
    // Discrete white noise model for process noise
    double dt2 = dt * dt;
    double dt3 = dt2 * dt;
    double dt4 = dt3 * dt;
    double q = process_noise;

    Q_ = Matrix(4, 4,
        {dt4 / 4 * q, 0,            dt3 / 2 * q, 0,
         0,            dt4 / 4 * q, 0,            dt3 / 2 * q,
         dt3 / 2 * q, 0,            dt2 * q,     0,
         0,            dt3 / 2 * q, 0,            dt2 * q});
}

void KalmanFilter::predict() {
    // x = F * x
    x_ = F_ * x_;
    // P = F * P * F^T + Q
    P_ = F_ * P_ * F_.transpose() + Q_;
}

void KalmanFilter::update(double meas_x, double meas_y) {
    // Measurement vector
    Matrix z(2, 1, {meas_x, meas_y});

    // Innovation: y = z - H * x
    Matrix y = z - H_ * x_;

    // Innovation covariance: S = H * P * H^T + R
    Matrix S = H_ * P_ * H_.transpose() + R_;

    // Kalman gain: K = P * H^T * S^-1
    Matrix K = P_ * H_.transpose() * S.inverse();

    // State update: x = x + K * y
    x_ = x_ + K * y;

    // Covariance update: P = (I - K * H) * P
    Matrix I = Matrix::identity(4);
    P_ = (I - K * H_) * P_;
}

double KalmanFilter::speed() const {
    return std::sqrt(vx() * vx() + vy() * vy());
}

void KalmanFilter::set_state(double px, double py, double pvx, double pvy) {
    x_(0, 0) = px;
    x_(1, 0) = py;
    x_(2, 0) = pvx;
    x_(3, 0) = pvy;
}

}  // namespace eoir
