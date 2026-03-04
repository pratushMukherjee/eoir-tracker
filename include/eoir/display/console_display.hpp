#pragma once

#include "eoir/classification/threat_level.hpp"
#include "eoir/common/types.hpp"
#include "eoir/tracking/track.hpp"

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace eoir {

class ConsoleDisplay {
public:
    struct Config {
        uint32_t display_width{80};
        uint32_t display_height{20};
        uint32_t scene_width{kDefaultWidth};
        uint32_t scene_height{kDefaultHeight};
    };

    ConsoleDisplay();
    explicit ConsoleDisplay(Config config);

    void render(const std::vector<Track>& tracks,
                const std::vector<ThreatLevel>& threats, uint64_t frame_id, double fps);
    void clear();

private:
    Config config_;
    std::mutex render_mutex_;

    char threat_char(ThreatLevel level) const;
    std::string threat_color(ThreatLevel level) const;
    void scale_to_display(double scene_x, double scene_y, int& disp_x, int& disp_y) const;
};

}  // namespace eoir
