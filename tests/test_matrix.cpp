#include "eoir/common/matrix.hpp"

#include <cmath>

#include <gtest/gtest.h>

using eoir::Matrix;

TEST(MatrixTest, Identity) {
    auto I = Matrix::identity(3);
    EXPECT_DOUBLE_EQ(I(0, 0), 1.0);
    EXPECT_DOUBLE_EQ(I(1, 1), 1.0);
    EXPECT_DOUBLE_EQ(I(2, 2), 1.0);
    EXPECT_DOUBLE_EQ(I(0, 1), 0.0);
}

TEST(MatrixTest, Multiply) {
    Matrix A(2, 3, {1, 2, 3, 4, 5, 6});
    Matrix B(3, 2, {7, 8, 9, 10, 11, 12});
    Matrix C = A * B;

    EXPECT_EQ(C.rows(), 2u);
    EXPECT_EQ(C.cols(), 2u);
    EXPECT_DOUBLE_EQ(C(0, 0), 58.0);   // 1*7 + 2*9 + 3*11
    EXPECT_DOUBLE_EQ(C(0, 1), 64.0);   // 1*8 + 2*10 + 3*12
    EXPECT_DOUBLE_EQ(C(1, 0), 139.0);  // 4*7 + 5*9 + 6*11
    EXPECT_DOUBLE_EQ(C(1, 1), 154.0);  // 4*8 + 5*10 + 6*12
}

TEST(MatrixTest, Transpose) {
    Matrix A(2, 3, {1, 2, 3, 4, 5, 6});
    Matrix At = A.transpose();

    EXPECT_EQ(At.rows(), 3u);
    EXPECT_EQ(At.cols(), 2u);
    EXPECT_DOUBLE_EQ(At(0, 0), 1.0);
    EXPECT_DOUBLE_EQ(At(1, 0), 2.0);
    EXPECT_DOUBLE_EQ(At(0, 1), 4.0);
}

TEST(MatrixTest, Inverse2x2) {
    Matrix A(2, 2, {4, 7, 2, 6});
    Matrix Ainv = A.inverse();
    Matrix I = A * Ainv;

    for (std::size_t i = 0; i < 2; ++i) {
        for (std::size_t j = 0; j < 2; ++j) {
            EXPECT_NEAR(I(i, j), (i == j) ? 1.0 : 0.0, 1e-10);
        }
    }
}

TEST(MatrixTest, Inverse4x4) {
    // Kalman-sized matrix
    Matrix A(4, 4, {2, 1, 0, 0, 1, 3, 1, 0, 0, 1, 4, 1, 0, 0, 1, 5});
    Matrix Ainv = A.inverse();
    Matrix I = A * Ainv;

    for (std::size_t i = 0; i < 4; ++i) {
        for (std::size_t j = 0; j < 4; ++j) {
            EXPECT_NEAR(I(i, j), (i == j) ? 1.0 : 0.0, 1e-10);
        }
    }
}

TEST(MatrixTest, SingularThrows) {
    Matrix A(2, 2, {1, 2, 2, 4});
    EXPECT_THROW(A.inverse(), std::runtime_error);
}

TEST(MatrixTest, AddSubtract) {
    Matrix A(2, 2, {1, 2, 3, 4});
    Matrix B(2, 2, {5, 6, 7, 8});
    Matrix C = A + B;
    Matrix D = A - B;

    EXPECT_DOUBLE_EQ(C(0, 0), 6.0);
    EXPECT_DOUBLE_EQ(D(0, 0), -4.0);
}

TEST(MatrixTest, ScalarMultiply) {
    Matrix A(2, 2, {1, 2, 3, 4});
    Matrix B = A * 2.5;

    EXPECT_DOUBLE_EQ(B(0, 0), 2.5);
    EXPECT_DOUBLE_EQ(B(1, 1), 10.0);
}

TEST(MatrixTest, IdentityMultiply) {
    Matrix A(3, 3, {1, 2, 3, 4, 5, 6, 7, 8, 9});
    auto I = Matrix::identity(3);
    Matrix B = A * I;

    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            EXPECT_DOUBLE_EQ(B(i, j), A(i, j));
        }
    }
}
