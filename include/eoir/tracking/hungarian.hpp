#pragma once

#include <cstddef>
#include <vector>

namespace eoir {

// Hungarian (Munkres) algorithm for optimal assignment.
// Given an NxM cost matrix, finds the minimum-cost assignment.
// Returns assignment[i] = column assigned to row i, or -1 if unassigned.
std::vector<int> hungarian_assignment(const std::vector<std::vector<double>>& cost_matrix);

}  // namespace eoir
