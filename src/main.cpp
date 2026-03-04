#include <iostream>

#include "eoir/common/types.hpp"

int main([[maybe_unused]] int argc, [[maybe_unused]] char* argv[]) {
    std::cout << "=== EO/IR Target Tracking System v1.0 ===" << std::endl;
    std::cout << "Simulated IR Sensor: " << eoir::kDefaultWidth << "x" << eoir::kDefaultHeight
              << std::endl;
    std::cout << "Pixel depth: 14-bit (" << eoir::kMaxPixelValue << " max)" << std::endl;
    std::cout << std::endl;
    std::cout << "Modules:" << std::endl;
    std::cout << "  [PENDING] Sensor Simulation" << std::endl;
    std::cout << "  [PENDING] Target Detection" << std::endl;
    std::cout << "  [PENDING] Multi-Target Tracking (Kalman Filter)" << std::endl;
    std::cout << "  [PENDING] Threat Classification" << std::endl;
    std::cout << "  [PENDING] Real-Time Display" << std::endl;

    return 0;
}
