#include "eoir/common/matrix.hpp"

#include <algorithm>
#include <cmath>

namespace eoir {

Matrix::Matrix(std::size_t rows, std::size_t cols)
    : rows_(rows), cols_(cols), data_(rows * cols, 0.0) {}

Matrix::Matrix(std::size_t rows, std::size_t cols, std::initializer_list<double> values)
    : rows_(rows), cols_(cols), data_(values) {
    if (data_.size() != rows * cols) {
        throw std::invalid_argument("Matrix initializer size mismatch");
    }
}

Matrix Matrix::identity(std::size_t n) {
    Matrix m(n, n);
    for (std::size_t i = 0; i < n; ++i) {
        m(i, i) = 1.0;
    }
    return m;
}

Matrix Matrix::zeros(std::size_t rows, std::size_t cols) { return Matrix(rows, cols); }

double& Matrix::operator()(std::size_t r, std::size_t c) { return data_[r * cols_ + c]; }

double Matrix::operator()(std::size_t r, std::size_t c) const { return data_[r * cols_ + c]; }

Matrix Matrix::operator+(const Matrix& rhs) const {
    if (rows_ != rhs.rows_ || cols_ != rhs.cols_) {
        throw std::invalid_argument("Matrix dimension mismatch for addition");
    }
    Matrix result(rows_, cols_);
    for (std::size_t i = 0; i < data_.size(); ++i) {
        result.data_[i] = data_[i] + rhs.data_[i];
    }
    return result;
}

Matrix Matrix::operator-(const Matrix& rhs) const {
    if (rows_ != rhs.rows_ || cols_ != rhs.cols_) {
        throw std::invalid_argument("Matrix dimension mismatch for subtraction");
    }
    Matrix result(rows_, cols_);
    for (std::size_t i = 0; i < data_.size(); ++i) {
        result.data_[i] = data_[i] - rhs.data_[i];
    }
    return result;
}

Matrix Matrix::operator*(const Matrix& rhs) const {
    if (cols_ != rhs.rows_) {
        throw std::invalid_argument("Matrix dimension mismatch for multiplication");
    }
    Matrix result(rows_, rhs.cols_);
    for (std::size_t i = 0; i < rows_; ++i) {
        for (std::size_t k = 0; k < cols_; ++k) {
            double a_ik = data_[i * cols_ + k];
            for (std::size_t j = 0; j < rhs.cols_; ++j) {
                result.data_[i * rhs.cols_ + j] += a_ik * rhs.data_[k * rhs.cols_ + j];
            }
        }
    }
    return result;
}

Matrix Matrix::operator*(double scalar) const {
    Matrix result(rows_, cols_);
    for (std::size_t i = 0; i < data_.size(); ++i) {
        result.data_[i] = data_[i] * scalar;
    }
    return result;
}

Matrix Matrix::transpose() const {
    Matrix result(cols_, rows_);
    for (std::size_t i = 0; i < rows_; ++i) {
        for (std::size_t j = 0; j < cols_; ++j) {
            result.data_[j * rows_ + i] = data_[i * cols_ + j];
        }
    }
    return result;
}

Matrix Matrix::inverse() const {
    if (rows_ != cols_) {
        throw std::invalid_argument("Cannot invert non-square matrix");
    }
    std::size_t n = rows_;

    // Augmented matrix [A | I]
    std::vector<double> aug(n * 2 * n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            aug[i * 2 * n + j] = data_[i * n + j];
        }
        aug[i * 2 * n + n + i] = 1.0;
    }

    // Gauss-Jordan elimination with partial pivoting
    for (std::size_t col = 0; col < n; ++col) {
        // Find pivot
        std::size_t max_row = col;
        double max_val = std::abs(aug[col * 2 * n + col]);
        for (std::size_t row = col + 1; row < n; ++row) {
            double val = std::abs(aug[row * 2 * n + col]);
            if (val > max_val) {
                max_val = val;
                max_row = row;
            }
        }

        if (max_val < 1e-12) {
            throw std::runtime_error("Matrix is singular, cannot invert");
        }

        // Swap rows
        if (max_row != col) {
            for (std::size_t j = 0; j < 2 * n; ++j) {
                std::swap(aug[col * 2 * n + j], aug[max_row * 2 * n + j]);
            }
        }

        // Scale pivot row
        double pivot = aug[col * 2 * n + col];
        for (std::size_t j = 0; j < 2 * n; ++j) {
            aug[col * 2 * n + j] /= pivot;
        }

        // Eliminate column
        for (std::size_t row = 0; row < n; ++row) {
            if (row == col) continue;
            double factor = aug[row * 2 * n + col];
            for (std::size_t j = 0; j < 2 * n; ++j) {
                aug[row * 2 * n + j] -= factor * aug[col * 2 * n + j];
            }
        }
    }

    // Extract inverse
    Matrix result(n, n);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            result.data_[i * n + j] = aug[i * 2 * n + n + j];
        }
    }
    return result;
}

}  // namespace eoir
