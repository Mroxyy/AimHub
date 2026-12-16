#pragma once

#include <string>
#include <unordered_map>

// Basit anahtar=değer konfigürasyon dosyası (aimhub.ini).
class Config {
public:
    Config();

    bool load(const std::string& path);
    bool save(const std::string& path) const;

    int getInt(const std::string& key, int fallback = 0) const;
    float getFloat(const std::string& key, float fallback = 0.f) const;
    bool getBool(const std::string& key, bool fallback = false) const;
    std::string getString(const std::string& key, const std::string& fallback = "") const;

    void setInt(const std::string& key, int value);
    void setFloat(const std::string& key, float value);
    void setBool(const std::string& key, bool value);
    void setString(const std::string& key, const std::string& value);

private:
    static std::string normalize(std::string key);
    std::unordered_map<std::string, std::string> values_;
};
