#pragma once
#include "Config.h"
#include <string>

// Centralized UI localization. Unknown language values safely fall back to Turkish.
inline bool isEnglish(const Config& cfg) { return cfg.getString("language", "tr") == "en"; }
inline const char* tr(const Config& cfg, const char* turkish, const char* english) {
    return isEnglish(cfg) ? english : turkish;
}
inline std::string trFormat(const Config& cfg, const char* turkish, const char* english) {
    return tr(cfg, turkish, english);
}
