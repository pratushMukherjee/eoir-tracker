#include "eoir/display/csv_logger.hpp"

namespace eoir {

CSVLogger::CSVLogger(const std::string& filename) : file_(filename) {
    file_ << "frame_id,track_id,x,y,vx,vy,speed,intensity,threat_level,status\n";
}

CSVLogger::~CSVLogger() {
    if (file_.is_open()) {
        file_.close();
    }
}

void CSVLogger::log_frame(uint64_t frame_id, const std::vector<Track>& tracks,
                           const std::vector<ThreatLevel>& threats) {
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const auto& t = tracks[i];
        ThreatLevel level = (i < threats.size()) ? threats[i] : ThreatLevel::UNKNOWN;

        const char* status_str = "?";
        switch (t.status()) {
            case TrackStatus::TENTATIVE: status_str = "TENTATIVE"; break;
            case TrackStatus::CONFIRMED: status_str = "CONFIRMED"; break;
            case TrackStatus::COASTING: status_str = "COASTING"; break;
            case TrackStatus::DELETED: status_str = "DELETED"; break;
        }

        file_ << frame_id << "," << t.id() << "," << t.position().x << ","
              << t.position().y << "," << t.velocity().x << "," << t.velocity().y << ","
              << t.speed() << "," << t.last_intensity() << ","
              << threat_level_string(level) << "," << status_str << "\n";
    }
}

}  // namespace eoir
