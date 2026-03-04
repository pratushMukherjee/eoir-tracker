#include "eoir/tracking/hungarian.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace eoir {

std::vector<int> hungarian_assignment(const std::vector<std::vector<double>>& cost_matrix) {
    if (cost_matrix.empty()) return {};

    std::size_t n_rows = cost_matrix.size();
    std::size_t n_cols = cost_matrix[0].size();
    std::size_t n = std::max(n_rows, n_cols);

    // Pad to square matrix
    std::vector<std::vector<double>> cost(n, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n_rows; ++i) {
        for (std::size_t j = 0; j < n_cols; ++j) {
            cost[i][j] = cost_matrix[i][j];
        }
    }

    // u[i], v[j] - potentials
    std::vector<double> u(n + 1, 0.0), v(n + 1, 0.0);
    // p[j] = row assigned to column j, way[j] = used in path
    std::vector<int> p(n + 1, 0), way(n + 1, 0);

    for (std::size_t i = 1; i <= n; ++i) {
        p[0] = static_cast<int>(i);
        int j0 = 0;
        std::vector<double> minv(n + 1, std::numeric_limits<double>::max());
        std::vector<bool> used(n + 1, false);

        do {
            used[static_cast<std::size_t>(j0)] = true;
            int i0 = p[static_cast<std::size_t>(j0)];
            double delta = std::numeric_limits<double>::max();
            int j1 = -1;

            for (std::size_t j = 1; j <= n; ++j) {
                if (!used[j]) {
                    double cur = cost[static_cast<std::size_t>(i0 - 1)][j - 1] -
                                 u[static_cast<std::size_t>(i0)] - v[j];
                    if (cur < minv[j]) {
                        minv[j] = cur;
                        way[j] = j0;
                    }
                    if (minv[j] < delta) {
                        delta = minv[j];
                        j1 = static_cast<int>(j);
                    }
                }
            }

            for (std::size_t j = 0; j <= n; ++j) {
                if (used[j]) {
                    u[static_cast<std::size_t>(p[j])] += delta;
                    v[j] -= delta;
                } else {
                    minv[j] -= delta;
                }
            }

            j0 = j1;
        } while (p[static_cast<std::size_t>(j0)] != 0);

        do {
            int j1 = way[static_cast<std::size_t>(j0)];
            p[static_cast<std::size_t>(j0)] = p[static_cast<std::size_t>(j1)];
            j0 = j1;
        } while (j0 != 0);
    }

    // Extract assignment: row -> column
    std::vector<int> assignment(n_rows, -1);
    for (std::size_t j = 1; j <= n; ++j) {
        int row = p[j] - 1;
        if (row >= 0 && static_cast<std::size_t>(row) < n_rows && (j - 1) < n_cols) {
            assignment[static_cast<std::size_t>(row)] = static_cast<int>(j - 1);
        }
    }

    return assignment;
}

}  // namespace eoir
