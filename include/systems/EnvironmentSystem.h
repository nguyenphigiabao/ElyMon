#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "raylib.h"
#include "world/Biome.h"

namespace elymon {

// Day & night and weather (2026-12-22, docs/ENVIRONMENT_DESIGN.md). Presentation only: nothing here is read by
// gameplay, and nothing is written to the save. Both clocks run on world time (Pause stops them) and neither knows
// about the biome rotation: every biome has its own weather, and what is seen is their blend at the camera, so
// walking over a border and a Biome Shift both cross-fade by themselves.
enum class Weather : std::uint8_t { Clear, LightRain, Rain, HeavyRain, Thunderstorm, Snow, Blizzard, Fog, Ashfall, HeatHaze, Count };
constexpr int kWeatherCount = static_cast<int>(Weather::Count);
constexpr int kBiomes = static_cast<int>(Biome::Count);
const char* WeatherId(Weather w);            // "heavy_rain" (data, dev flags)
Weather WeatherFromId(const std::string& id);  // Count when unknown

enum class DayPhase : std::uint8_t { Sunrise, Day, Sunset, Night };

// How much of each ingredient is in the air, 0..1.
struct WeatherLook {
    float rain = 0.0f, snow = 0.0f, fog = 0.0f, ash = 0.0f, heat = 0.0f;
    float wind = 0.0f, gloom = 0.0f, storm = 0.0f, dust = 0.0f;
};
WeatherLook LookOf(Weather w);

// data/environment.json (every key optional).
struct EnvironmentConfig {
    float sunrise = 120.0f, day = 360.0f, sunset = 120.0f, night = 300.0f;  // seconds
    float spellMin = 120.0f, spellMax = 240.0f;   // a spell of weather
    float gapMin = 60.0f, gapMax = 120.0f;        // clear air between two spells
    float stepMin = 35.0f, stepMax = 50.0f;       // building up / dying down (Rain before Heavy Rain...)
    float ramp = 20.0f;                           // seconds for an ingredient to go from 0 to 1
    float thunderMin = 9.0f, thunderMax = 22.0f;  // between two lightning flashes
    float nightFogBoost = 2.5f;                   // Fog is this much likelier at night and sunrise
    std::array<std::array<float, kWeatherCount>, kBiomes> chance{};
    std::array<float, kBiomes> fogDensity{0.34f, 0.40f, 0.44f, 0.24f, 0.32f, 0.28f};
    std::array<Color, kBiomes> fogColor{Color{206, 224, 214, 255}, Color{226, 238, 250, 255}, Color{132, 116, 172, 255},
                                        Color{240, 216, 172, 255}, Color{206, 228, 238, 255}, Color{128, 92, 84, 255}};
    float bloomIntensity = 0.85f, bloomRadius = 1.0f, bloomThreshold = 0.55f;
    float vignette = 0.20f;
    EnvironmentConfig();
    float DayLength() const { return sunrise + day + sunset + night; }
};
bool LoadEnvironmentConfig(const std::string& path, EnvironmentConfig& config);

// What the renderers and the ambient sounds read.
struct EnvironmentState {
    float clock = 0.0f;                    // seconds into the cycle (0 = sunrise begins)
    DayPhase phase = DayPhase::Day;
    float night = 0.0f;                    // 0 full day .. 1 full night
    Vector3 ambient{1.0f, 1.0f, 1.0f};     // light on everything (day and weather together)
    Vector2 sun{0.12f, 0.16f};             // where shadows fall, in radii of the thing casting them
    float shadow = 1.0f;                   // strength of the shadows
    float golden = 0.0f;                   // 0..1 warm light of sunrise / sunset
    WeatherLook weather;
    float wet = 0.0f, snowCover = 0.0f;    // the ground, slower than the weather
    float flash = 0.0f;                    // lightning, one soft pulse
    Vector4 fog{0.8f, 0.86f, 0.84f, 0.0f}; // colour, density
};

class EnvironmentSystem {
public:
    void SetConfig(const EnvironmentConfig& config) { cfg_ = config; }
    const EnvironmentConfig& Config() const { return cfg_; }
    void Reset(std::uint32_t seed);  // a new run: early morning, fair weather in the Verdant Forest
    // `biome`: weight of each biome at the camera (sums to 1).
    void Update(float dt, const std::array<float, kBiomes>& biome, bool dayNight, bool weather);
    const EnvironmentState& State() const { return state_; }
    Weather WeatherOf(Biome biome) const { return skies_[static_cast<std::size_t>(biome)].now; }
    // World Events (Elemental Storm): the sky of `biome` stays at `weather` during the next Update, however it stood; the
    // other biomes and the day go on. Not called any more: the sky clears step by step as after any spell.
    void Hold(Biome biome, Weather weather) { held_ = weather; heldBiome_ = static_cast<int>(biome); }
    // Thunder due this frame: loudness 0..1 (0 = none). It follows its flash by the time sound needs.
    float TakeThunder();

    // Dev flags / tests.
    void DevSetClock(float seconds) { state_.clock = seconds; settle_ = true; }
    void DevForceWeather(Weather w) { forced_ = w; settle_ = true; }

    // One step from `from` towards `to` that never skips a stage (Clear -> Rain -> Heavy Rain -> Thunderstorm).
    static Weather StepToward(Weather from, Weather to);
    static Vector3 AmbientAt(float clock, const EnvironmentConfig& cfg);

private:
    struct Sky {
        Weather now = Weather::Clear, goal = Weather::Clear;
        float left = 0.0f;
        WeatherLook look;
    };
    float Range(float lo, float hi) { return lo + (hi - lo) * std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_); }
    Weather Pick(int biome);
    void Advance(int biome);
    void UpdateLight(bool dayNight);

    EnvironmentConfig cfg_;
    EnvironmentState state_;
    std::array<Sky, kBiomes> skies_{};
    std::mt19937 rng_{20261222u};
    Weather forced_ = Weather::Count;
    Weather held_ = Weather::Count;
    int heldBiome_ = 0;
    bool settle_ = true;            // next update jumps to its targets instead of easing (new run, teleport of the clock)
    float bolt_ = 8.0f;             // seconds to the next flash
    std::vector<Vector2> thunder_;  // x seconds until it is heard, y loudness
};

}  // namespace elymon
