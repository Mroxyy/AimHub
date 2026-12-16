#include "Config.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <sstream>

namespace {

std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

}  // namespace

std::string Config::normalize(std::string key) {
    std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return trim(key);
}

Config::Config() {
    // Varsayılanlar; aimhub.ini yoksa bunlar kullanılır.
    values_["window_width"] = "1280";
    values_["window_height"] = "720";
    values_["fullscreen"] = "false";
    values_["language"] = "tr";

    values_["duration"] = "45";
    values_["countdown"] = "3";
    values_["sensitivity"] = "0.0022";
    values_["fov"] = "90";
    values_["sens_x"] = "1.0";
    values_["sens_y"] = "1.0";
    values_["invert_y"] = "false";

    values_["target_size"] = "22";
    values_["grid_targets"] = "3";
    values_["spot_delay"] = "0.12";
    values_["tracking_speed"] = "1.0";
    values_["strafe_speed"] = "260";
    values_["strafe_targets"] = "3";
    values_["precision_size"] = "11";
    values_["switch_size"] = "20";
    values_["flick_size"] = "18";
    values_["flick_life"] = "1.4";
    values_["flick_distance"] = "0.42";

    values_["crosshair_gap"] = "6";
    values_["crosshair_len"] = "10";
    values_["crosshair_thickness"] = "2";
    values_["crosshair_color"] = "0,255,170";
    values_["crosshair_dot"] = "true";
    values_["crosshair_ring"] = "true";
    values_["crosshair_outline"] = "false";
    values_["crosshair_style"] = "0";
    values_["crosshair_pulse"] = "false";
    values_["hitmarker"] = "true";
    values_["hitmarker_size"] = "12";
    values_["hit_sound"] = "true";
    values_["hit_sound_freq"] = "880";

    values_["color_target"] = "248,105,105";
    values_["color_secondary"] = "255,183,77";
    values_["color_precision"] = "167,139,250";
    values_["color_tracking"] = "79,227,193";
    values_["color_hit"] = "79,227,193";
    values_["color_world"] = "42,49,60";

    values_["show_grid"] = "true";
    values_["show_stars"] = "true";
    values_["show_vignette"] = "true";
    values_["show_scanlines"] = "false";
    values_["show_fps"] = "true";
    values_["show_trail"] = "true";
    values_["world_brightness"] = "1.0";

    values_["reflex_count"] = "4";
    values_["reflex_life"] = "0.9";
    values_["evolve_speed"] = "1.5";
    values_["orbit_radius"] = "9";
    values_["orbit_speed"] = "0.6";

    values_["show_props"] = "true";

    values_["best_gridshot"] = "0";
    values_["best_spotshot"] = "0";
    values_["best_tracking"] = "0";
    values_["best_strafing"] = "0";
    values_["best_precision"] = "0";
    values_["best_switch"] = "0";
    values_["best_flick"] = "0";
    values_["best_reflex"] = "0";
    values_["best_evolve"] = "0";
    values_["best_orbit"] = "0";
}

bool Config::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        const auto comment = line.find('#');
        if (comment != std::string::npos) {
            line.erase(comment);
        }
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = normalize(line.substr(0, eq));
        const std::string value = trim(line.substr(eq + 1));
        if (!key.empty()) {
            values_[key] = value;
        }
    }
    return true;
}

bool Config::save(const std::string& path) const {
    std::ofstream file(path);
    if (!file.is_open()) {
        return false;
    }
    file << "# aimhub ayarlari\n";
    file << "# Degistirip kaydettikten sonra programi yeniden baslat.\n\n";

    std::map<std::string, std::string> sorted(values_.begin(), values_.end());
    for (const auto& entry : sorted) {
        file << entry.first << "=" << entry.second << "\n";
    }
    return file.good();
}

int Config::getInt(const std::string& key, int fallback) const {
    const auto it = values_.find(normalize(key));
    if (it == values_.end()) {
        return fallback;
    }
    try {
        return std::stoi(it->second);
    } catch (...) {
        return fallback;
    }
}

float Config::getFloat(const std::string& key, float fallback) const {
    const auto it = values_.find(normalize(key));
    if (it == values_.end()) {
        return fallback;
    }
    try {
        return std::stof(it->second);
    } catch (...) {
        return fallback;
    }
}

bool Config::getBool(const std::string& key, bool fallback) const {
    const auto it = values_.find(normalize(key));
    if (it == values_.end()) {
        return fallback;
    }
    const std::string v = normalize(it->second);
    if (v == "true" || v == "1" || v == "yes" || v == "on") {
        return true;
    }
    if (v == "false" || v == "0" || v == "no" || v == "off") {
        return false;
    }
    return fallback;
}

std::string Config::getString(const std::string& key, const std::string& fallback) const {
    const auto it = values_.find(normalize(key));
    return it == values_.end() ? fallback : it->second;
}

void Config::setInt(const std::string& key, int value) {
    values_[normalize(key)] = std::to_string(value);
}

void Config::setFloat(const std::string& key, float value) {
    std::ostringstream oss;
    oss << value;
    values_[normalize(key)] = oss.str();
}

void Config::setBool(const std::string& key, bool value) {
    values_[normalize(key)] = value ? "true" : "false";
}

void Config::setString(const std::string& key, const std::string& value) {
    values_[normalize(key)] = value;
}
