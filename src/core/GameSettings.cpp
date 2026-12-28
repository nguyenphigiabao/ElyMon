#include "core/GameSettings.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

#include "raylib.h"

namespace elymon {

using json = nlohmann::json;

const char* VfxQualityName(VfxQuality quality) {
    switch (quality) {
        case VfxQuality::Low: return "Low";
        case VfxQuality::Medium: return "Medium";
        case VfxQuality::High: return "High";
        case VfxQuality::Ultra: return "Ultra";
    }
    return "High";
}

const char* AntiAliasingName(AntiAliasing mode) {
    switch (mode) {
        case AntiAliasing::Off: return "Off";
        case AntiAliasing::Fxaa: return "FXAA";
        case AntiAliasing::Msaa: return "MSAA 4x";
    }
    return "MSAA 4x";
}

namespace {
template <typename T>
void ReadValue(const json& j, const char* key, T& out) {
    if (!j.contains(key)) return;
    try {
        out = j.at(key).get<T>();
    } catch (const json::exception&) {
        // wrong type: keep the current value
    }
}
}  // namespace

bool LoadSettings(const std::filesystem::path& path, GameSettings& s) {
    std::ifstream file(path);
    if (!file) return false;
    json j;
    try {
        file >> j;
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "SETTINGS: '%s' is not valid JSON (%s), using defaults", path.string().c_str(), e.what());
        return false;
    }
    if (!j.is_object()) return false;
    ReadValue(j, "unlockFps", s.unlockFps);
    ReadValue(j, "showFps", s.showFps);
    ReadValue(j, "fullscreen", s.fullscreen);
    ReadValue(j, "uiScale", s.uiScale);
    ReadValue(j, "castWithIndicator", s.castWithIndicator);
    ReadValue(j, "discordPresence", s.discordPresence);
    int quality = static_cast<int>(s.vfxQuality);
    ReadValue(j, "vfxQuality", quality);
    s.vfxQuality = static_cast<VfxQuality>(std::clamp(quality, 0, 3));
    int aa = static_cast<int>(s.antiAliasing);
    ReadValue(j, "antiAliasing", aa);
    s.antiAliasing = static_cast<AntiAliasing>(std::clamp(aa, 0, 2));
    int graphics = static_cast<int>(s.graphics.quality);
    ReadValue(j, "graphicsQuality", graphics);
    s.graphics.quality = static_cast<VfxQuality>(std::clamp(graphics, 0, 3));
    ReadValue(j, "dynamicLighting", s.graphics.lighting);
    ReadValue(j, "bloom", s.graphics.bloom);
    ReadValue(j, "shadows", s.graphics.shadows);
    ReadValue(j, "fogEffects", s.graphics.fog);
    ReadValue(j, "weatherEffects", s.graphics.weather);
    ReadValue(j, "environmentParticles", s.graphics.particles);
    ReadValue(j, "postProcessing", s.graphics.post);
    ReadValue(j, "dayNight", s.graphics.dayNight);
    ReadValue(j, "screenShake", s.screenShake);
    ReadValue(j, "shakeIntensity", s.shakeIntensity);
    ReadValue(j, "masterVolume", s.masterVolume);
    ReadValue(j, "sfxVolume", s.sfxVolume);
    ReadValue(j, "musicVolume", s.musicVolume);
    if (j.contains("keyBinds") && j["keyBinds"].is_object()) {
        s.keyBinds.clear();
        for (const auto& [key, value] : j["keyBinds"].items()) {
            if (!value.is_array()) continue;
            std::vector<int> codes;
            for (const json& c : value) {
                if (c.is_number_integer()) codes.push_back(c.get<int>());
            }
            s.keyBinds.push_back({key, std::move(codes)});
        }
    }
    s.uiScale = std::clamp(s.uiScale, 0.8f, 1.3f);
    s.shakeIntensity = std::clamp(s.shakeIntensity, 0.0f, 1.0f);
    s.masterVolume = std::clamp(s.masterVolume, 0.0f, 1.0f);
    s.sfxVolume = std::clamp(s.sfxVolume, 0.0f, 1.0f);
    s.musicVolume = std::clamp(s.musicVolume, 0.0f, 1.0f);
    TraceLog(LOG_INFO, "SETTINGS: Loaded '%s'", path.string().c_str());
    return true;
}

bool SaveSettings(const std::filesystem::path& path, const GameSettings& s) {
    json j;
    j["version"] = 1;
    j["unlockFps"] = s.unlockFps;
    j["showFps"] = s.showFps;
    j["fullscreen"] = s.fullscreen;
    j["uiScale"] = s.uiScale;
    j["castWithIndicator"] = s.castWithIndicator;
    j["discordPresence"] = s.discordPresence;
    j["antiAliasing"] = static_cast<int>(s.antiAliasing);
    j["vfxQuality"] = static_cast<int>(s.vfxQuality);
    j["graphicsQuality"] = static_cast<int>(s.graphics.quality);
    j["dynamicLighting"] = s.graphics.lighting;
    j["bloom"] = s.graphics.bloom;
    j["shadows"] = s.graphics.shadows;
    j["fogEffects"] = s.graphics.fog;
    j["weatherEffects"] = s.graphics.weather;
    j["environmentParticles"] = s.graphics.particles;
    j["postProcessing"] = s.graphics.post;
    j["dayNight"] = s.graphics.dayNight;
    j["screenShake"] = s.screenShake;
    j["shakeIntensity"] = s.shakeIntensity;
    j["masterVolume"] = s.masterVolume;
    j["sfxVolume"] = s.sfxVolume;
    j["musicVolume"] = s.musicVolume;
    j["keyBinds"] = json::object();
    for (const auto& [key, codes] : s.keyBinds) j["keyBinds"][key] = codes;
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    // Write to a temporary file first so a crash never leaves a half-written settings file.
    std::filesystem::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream file(tmp, std::ios::trunc);
        if (!file) {
            TraceLog(LOG_WARNING, "SETTINGS: Could not write '%s'", tmp.string().c_str());
            return false;
        }
        file << j.dump(2) << '\n';
        file.close();  // a full disk shows up here at the latest
        if (!file) {
            TraceLog(LOG_WARNING, "SETTINGS: Could not write '%s'", tmp.string().c_str());
            return false;
        }
    }
    std::filesystem::rename(tmp, path, ec);  // replaces the old file; if that fails, the old one stays
    if (ec) TraceLog(LOG_WARNING, "SETTINGS: Could not replace '%s' (%s)", path.string().c_str(), ec.message().c_str());
    return !ec;
}

}  // namespace elymon
