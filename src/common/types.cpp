#include "eoir/common/types.hpp"

#include <cmath>

namespace eoir {

double Point2D::distance_to(const Point2D& other) const {
    double dx = x - other.x;
    double dy = y - other.y;
    return std::sqrt(dx * dx + dy * dy);
}

}  // namespace eoir
