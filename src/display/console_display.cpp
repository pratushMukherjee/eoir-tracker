#include "eoir/display/console_display.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>

namespace eoir {

ConsoleDisplay::ConsoleDisplay() : config_() {}
ConsoleDisplay::ConsoleDisplay(Config config) : config_(config) {}

void ConsoleDisplay::render(const std::vector<Track>& tracks,
                             const std::vector<ThreatLevel>& threats, uint64_t frame_id,
                             double fps) {
    std::lock_guard<std::mutex> lock(render_mutex_);

    // Build display grid
    uint32_t w = config_.display_width;
    uint32_t h = config_.display_height;
    std::vector<std::string> grid(h, std::string(w, '.'));
    std::vector<std::string> colors(h, std::string(w, ' '));

    // Place tracks on grid
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        if (tracks[i].status() == TrackStatus::DELETED) continue;

        int dx, dy;
        scale_to_display(tracks[i].position().x, tracks[i].position().y, dx, dy);

        if (dx >= 0 && dx < static_cast<int>(w) && dy >= 0 && dy < static_cast<int>(h)) {
            ThreatLevel level =
                (i < threats.size()) ? threats[i] : ThreatLevel::UNKNOWN;
            grid[static_cast<std::size_t>(dy)][static_cast<std::size_t>(dx)] =
                threat_char(level);
        }
    }

    // Render to string buffer first, then print all at once
    std::ostringstream oss;

    // Move cursor to home position
    oss << "\033[H";

    // Top border
    oss << "\033[36m+" << std::string(w, '-') << "+\033[0m\n";

    // Grid rows
    for (uint32_t r = 0; r < h; ++r) {
        oss << "\033[36m|\033[0m";
        for (uint32_t c = 0; c < w; ++c) {
            char ch = grid[r][c];
            if (ch != '.') {
                // Find which track is at this position
                ThreatLevel level = ThreatLevel::UNKNOWN;
                for (std::size_t i = 0; i < tracks.size(); ++i) {
                    int dx, dy;
                    scale_to_display(tracks[i].position().x, tracks[i].position().y, dx,
                                     dy);
                    if (dx == static_cast<int>(c) && dy == static_cast<int>(r)) {
                        level = (i < threats.size()) ? threats[i] : ThreatLevel::UNKNOWN;
                        break;
                    }
                }
                oss << threat_color(level) << ch << "\033[0m";
            } else {
                oss << "\033[90m.\033[0m";
            }
        }
        oss << "\033[36m|\033[0m\n";
    }

    // Bottom border
    oss << "\033[36m+" << std::string(w, '-') << "+\033[0m\n";

    // Status bar
    int threat_counts[5] = {0, 0, 0, 0, 0};
    for (const auto& t : threats) {
        threat_counts[static_cast<int>(t)]++;
    }

    oss << "\033[1mFrame: " << frame_id << " | FPS: " << static_cast<int>(fps)
        << " | Tracks: " << tracks.size() << " | Threats:";
    if (threat_counts[4] > 0)
        oss << " \033[91m" << threat_counts[4] << " CRIT\033[0m\033[1m";
    if (threat_counts[3] > 0)
        oss << " \033[31m" << threat_counts[3] << " HIGH\033[0m\033[1m";
    if (threat_counts[2] > 0)
        oss << " \033[33m" << threat_counts[2] << " MED\033[0m\033[1m";
    if (threat_counts[1] > 0)
        oss << " \033[32m" << threat_counts[1] << " LOW\033[0m\033[1m";
    oss << "\033[0m\n";

    // Track details
    for (std::size_t i = 0; i < tracks.size() && i < 5; ++i) {
        const auto& t = tracks[i];
        ThreatLevel level = (i < threats.size()) ? threats[i] : ThreatLevel::UNKNOWN;
        oss << "  T" << t.id() << ": (" << static_cast<int>(t.position().x) << ","
            << static_cast<int>(t.position().y) << ") spd="
            << static_cast<int>(t.speed()) << " " << threat_color(level)
            << threat_level_string(level) << "\033[0m\n";
    }

    // Clear remaining lines
    for (int i = 0; i < 3; ++i) {
        oss << "\033[K\n";
    }

    std::cout << oss.str() << std::flush;
}

void ConsoleDisplay::clear() { std::cout << "\033[2J\033[H" << std::flush; }

char ConsoleDisplay::threat_char(ThreatLevel level) const {
    switch (level) {
        case ThreatLevel::UNKNOWN: return '?';
        case ThreatLevel::LOW: return 'o';
        case ThreatLevel::MEDIUM: return 'O';
        case ThreatLevel::HIGH: return 'X';
        case ThreatLevel::CRITICAL: return '#';
    }
    return '?';
}

std::string ConsoleDisplay::threat_color(ThreatLevel level) const {
    switch (level) {
        case ThreatLevel::UNKNOWN: return "\033[37m";   // White
        case ThreatLevel::LOW: return "\033[32m";       // Green
        case ThreatLevel::MEDIUM: return "\033[33m";    // Yellow
        case ThreatLevel::HIGH: return "\033[31m";      // Red
        case ThreatLevel::CRITICAL: return "\033[91;1m"; // Bright red bold
    }
    return "\033[0m";
}

void ConsoleDisplay::scale_to_display(double scene_x, double scene_y, int& disp_x,
                                       int& disp_y) const {
    disp_x = static_cast<int>(scene_x * config_.display_width / config_.scene_width);
    disp_y = static_cast<int>(scene_y * config_.display_height / config_.scene_height);
    disp_x = std::clamp(disp_x, 0, static_cast<int>(config_.display_width - 1));
    disp_y = std::clamp(disp_y, 0, static_cast<int>(config_.display_height - 1));
}

}  // namespace eoir
