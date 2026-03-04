#pragma once

#include "eoir/classification/threat_level.hpp"
#include "eoir/tracking/track.hpp"

#include <fstream>
#include <string>
#include <vector>

namespace eoir {

class CSVLogger {
public:
    explicit CSVLogger(const std::string& filename);
    ~CSVLogger();

    void log_frame(uint64_t frame_id, const std::vector<Track>& tracks,
                   const std::vector<ThreatLevel>& threats);

private:
    std::ofstream file_;
};

}  // namespace eoir
