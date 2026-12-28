#include "systems/EnvironmentSystem.h"

#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

#include "core/GameFiles.h"
#include "core/MathUtils.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr const char* kWeatherIds[kWeatherCount] = {"clear", "light_rain", "rain", "heavy_rain", "thunderstorm",
                                                    "snow",  "blizzard",   "fog",  "ashfall",    "heat_haze"};
constexpr const char* kBiomeKeys[kBiomes] = {"verdant", "tundra", "shadow", "dunes", "coast", "inferno"};

// Night light. Bright enough to play in: about half of the daylight, blue-violet.
constexpr Vector3 kNight{0.43f, 0.50f, 0.80f};
constexpr float kDarkest = 0.42f;  // no mix of night and storm goes below this brightness

Vector3 Mix(Vector3 a, Vector3 b, float t) { return {Lerp(a.x, b.x, t), Lerp(a.y, b.y, t), Lerp(a.z, b.z, t)}; }
float Smooth(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
float Luma(Vector3 c) { return c.x * 0.30f + c.y * 0.55f + c.z * 0.15f; }

// Rain and snow build up through their stages; the rest are single-stage weathers.
int Family(Weather w) {
    if (w >= Weather::LightRain && w <= Weather::Thunderstorm) return 1;
    if (w == Weather::Snow || w == Weather::Blizzard) return 2;
    return 0;
}
int Rung(Weather w) {
    switch (w) {
        case Weather::Clear: return 0;
        case Weather::HeavyRain:
        case Weather::Blizzard: return 2;
        case Weather::Thunderstorm: return 3;
        default: return 1;
    }
}
Weather AtRung(int family, int rung) {
    if (rung <= 0) return Weather::Clear;
    if (family == 1) return rung == 1 ? Weather::Rain : rung == 2 ? Weather::HeavyRain : Weather::Thunderstorm;
    return rung == 1 ? Weather::Snow : Weather::Blizzard;
}

// Each ingredient of `WeatherLook`, so they can be blended without naming them everywhere.
constexpr float WeatherLook::*kParts[] = {&WeatherLook::rain, &WeatherLook::snow, &WeatherLook::fog,
                                          &WeatherLook::ash,  &WeatherLook::heat, &WeatherLook::wind,
                                          &WeatherLook::gloom, &WeatherLook::storm, &WeatherLook::dust};

}  // namespace

const char* WeatherId(Weather w) { return w < Weather::Count ? kWeatherIds[static_cast<int>(w)] : "none"; }

Weather WeatherFromId(const std::string& id) {
    for (int i = 0; i < kWeatherCount; ++i) {
        if (id == kWeatherIds[i]) return static_cast<Weather>(i);
    }
    return Weather::Count;
}

WeatherLook LookOf(Weather w) {
    WeatherLook l;
    l.wind = 0.15f;
    switch (w) {
        case Weather::Clear: l.dust = 1.0f; break;
        case Weather::LightRain: l.rain = 0.35f; l.fog = 0.45f; l.wind = 0.25f; l.gloom = 0.30f; break;
        case Weather::Rain: l.rain = 0.60f; l.fog = 0.10f; l.wind = 0.35f; l.gloom = 0.45f; break;
        case Weather::HeavyRain: l.rain = 0.88f; l.fog = 0.18f; l.wind = 0.60f; l.gloom = 0.70f; break;
        case Weather::Thunderstorm: l.rain = 1.0f; l.fog = 0.18f; l.wind = 0.85f; l.gloom = 0.95f; l.storm = 1.0f; break;
        case Weather::Snow: l.snow = 0.50f; l.wind = 0.25f; l.gloom = 0.28f; break;
        case Weather::Blizzard: l.snow = 1.0f; l.fog = 0.60f; l.wind = 1.0f; l.gloom = 0.60f; break;
        case Weather::Fog: l.fog = 1.0f; l.wind = 0.08f; l.gloom = 0.12f; break;
        case Weather::Ashfall: l.ash = 1.0f; l.heat = 0.35f; l.fog = 0.18f; l.wind = 0.30f; l.gloom = 0.20f; break;
        case Weather::HeatHaze: l.heat = 1.0f; l.dust = 0.6f; break;
        default: break;
    }
    return l;
}

EnvironmentConfig::EnvironmentConfig() {
    auto set = [&](Biome b, Weather w, float v) { chance[static_cast<std::size_t>(b)][static_cast<std::size_t>(w)] = v; };
    set(Biome::VerdantForest, Weather::Clear, 4.0f);
    set(Biome::VerdantForest, Weather::Rain, 3.0f);
    set(Biome::VerdantForest, Weather::Fog, 1.2f);
    set(Biome::FrozenTundra, Weather::Snow, 4.0f);
    set(Biome::FrozenTundra, Weather::Blizzard, 2.0f);
    set(Biome::FrozenTundra, Weather::Fog, 1.0f);
    set(Biome::ShadowWoods, Weather::Fog, 3.0f);
    set(Biome::ShadowWoods, Weather::LightRain, 2.0f);
    set(Biome::GoldenDunes, Weather::Clear, 3.0f);
    set(Biome::GoldenDunes, Weather::HeatHaze, 3.0f);
    set(Biome::AzureCoast, Weather::Rain, 3.0f);
    set(Biome::AzureCoast, Weather::HeavyRain, 1.0f);
    set(Biome::AzureCoast, Weather::Thunderstorm, 2.0f);
    set(Biome::InfernoHighlands, Weather::Ashfall, 3.0f);
    set(Biome::InfernoHighlands, Weather::HeatHaze, 2.0f);
}

bool LoadEnvironmentConfig(const std::string& path, EnvironmentConfig& c) {
    std::string text;
    if (!files::ReadText(path, text)) return false;
    const nlohmann::json j = nlohmann::json::parse(text, nullptr, false, true);
    if (!j.is_object()) return false;
    auto num = [](const nlohmann::json& o, const char* key, float& out, float lo, float hi) {
        if (const auto it = o.find(key); it != o.end() && it->is_number()) out = Clamp(it->get<float>(), lo, hi);
    };
    auto block = [&](const char* key) { return j.contains(key) && j[key].is_object() ? j[key] : nlohmann::json::object(); };
    const nlohmann::json day = block("dayNight"), weather = block("weather"), fog = block("fog"), post = block("post");
    num(day, "sunriseSeconds", c.sunrise, 1.0f, 3600.0f);
    num(day, "daySeconds", c.day, 1.0f, 3600.0f);
    num(day, "sunsetSeconds", c.sunset, 1.0f, 3600.0f);
    num(day, "nightSeconds", c.night, 1.0f, 3600.0f);
    num(weather, "spellMin", c.spellMin, 5.0f, 3600.0f);
    num(weather, "spellMax", c.spellMax, c.spellMin, 3600.0f);
    num(weather, "gapMin", c.gapMin, 0.0f, 3600.0f);
    num(weather, "gapMax", c.gapMax, c.gapMin, 3600.0f);
    num(weather, "stepMin", c.stepMin, 5.0f, 600.0f);
    num(weather, "stepMax", c.stepMax, c.stepMin, 600.0f);
    num(weather, "rampSeconds", c.ramp, 1.0f, 300.0f);
    num(weather, "thunderMin", c.thunderMin, 5.0f, 600.0f);  // never a strobe
    num(weather, "thunderMax", c.thunderMax, c.thunderMin, 600.0f);
    num(weather, "nightFogBoost", c.nightFogBoost, 0.0f, 20.0f);
    const nlohmann::json chances = weather.contains("chances") ? weather["chances"] : nlohmann::json::object();
    for (int b = 0; b < kBiomes; ++b) {
        const std::size_t i = static_cast<std::size_t>(b);
        if (chances.contains(kBiomeKeys[b]) && chances[kBiomeKeys[b]].is_object()) {
            c.chance[i].fill(0.0f);
            for (const auto& [id, value] : chances[kBiomeKeys[b]].items()) {
                const Weather w = WeatherFromId(id);
                if (w != Weather::Count && value.is_number()) c.chance[i][static_cast<std::size_t>(w)] = std::max(0.0f, value.get<float>());
            }
        }
        if (fog.contains(kBiomeKeys[b]) && fog[kBiomeKeys[b]].is_object()) {
            const nlohmann::json& f = fog[kBiomeKeys[b]];
            num(f, "density", c.fogDensity[i], 0.0f, 0.6f);
            if (f.contains("color") && f["color"].is_array() && f["color"].size() == 3) {
                auto part = [&](int k) {
                    return static_cast<unsigned char>(f["color"][static_cast<std::size_t>(k)].is_number()
                                                          ? Clamp(f["color"][static_cast<std::size_t>(k)].get<float>(), 0.0f, 255.0f)
                                                          : 200.0f);
                };
                c.fogColor[i] = Color{part(0), part(1), part(2), 255};
            }
        }
    }
    num(post, "bloomIntensity", c.bloomIntensity, 0.0f, 2.0f);
    num(post, "bloomRadius", c.bloomRadius, 0.25f, 3.0f);
    num(post, "bloomThreshold", c.bloomThreshold, 0.0f, 0.95f);
    num(post, "vignette", c.vignette, 0.0f, 0.5f);
    return true;
}

Weather EnvironmentSystem::StepToward(Weather from, Weather to) {
    if (from == to) return to;
    const int ff = Family(from), ft = Family(to), rf = Rung(from), rt = Rung(to);
    if (ff != 0 && ff == ft) {
        if (std::abs(rf - rt) <= 1) return to;
        return AtRung(ff, rf + (rt > rf ? 1 : -1));
    }
    if (rf > 1) return AtRung(ff, rf - 1);        // a storm dies down first
    return rt > 1 ? AtRung(ft, 1) : to;           // and builds up from its first stage
}

void EnvironmentSystem::Reset(std::uint32_t seed) {
    rng_.seed(seed);
    state_ = EnvironmentState{};
    state_.clock = cfg_.sunrise;  // the run starts as the day does
    thunder_.clear();
    bolt_ = cfg_.thunderMin;
    settle_ = true;
    for (int b = 0; b < kBiomes; ++b) {
        Sky& s = skies_[static_cast<std::size_t>(b)];
        s = Sky{};
        // Somewhere in the middle of things, except the forest where every run begins: fair.
        s.now = s.goal = b == static_cast<int>(Biome::VerdantForest) ? Weather::Clear : StepToward(Weather::Clear, Pick(b));
        s.left = Range(cfg_.gapMin, cfg_.spellMin);
    }
}

Weather EnvironmentSystem::Pick(int biome) {
    auto chance = cfg_.chance[static_cast<std::size_t>(biome)];
    if (state_.phase == DayPhase::Night || state_.phase == DayPhase::Sunrise) {
        chance[static_cast<std::size_t>(Weather::Fog)] *= cfg_.nightFogBoost;
    }
    float total = 0.0f;
    for (float v : chance) total += v;
    if (total <= 0.0f) return Weather::Clear;
    float r = Range(0.0f, total);
    for (int w = 0; w < kWeatherCount; ++w) {
        r -= chance[static_cast<std::size_t>(w)];
        if (r < 0.0f) return static_cast<Weather>(w);
    }
    return Weather::Clear;
}

void EnvironmentSystem::Advance(int biome) {
    Sky& s = skies_[static_cast<std::size_t>(biome)];
    if (s.now == s.goal) s.goal = s.now == Weather::Clear ? Pick(biome) : Weather::Clear;  // spell, then a gap of clear air
    s.now = StepToward(s.now, s.goal);
    s.left = s.now != s.goal             ? Range(cfg_.stepMin, cfg_.stepMax)
             : s.now == Weather::Clear   ? Range(cfg_.gapMin, cfg_.gapMax)
                                         : Range(cfg_.spellMin, cfg_.spellMax);
}

Vector3 EnvironmentSystem::AmbientAt(float clock, const EnvironmentConfig& c) {
    constexpr Vector3 day{1.0f, 1.0f, 1.0f};
    // Colour stops over a phase, eased between neighbours.
    auto stops = [](float u, const std::array<std::pair<float, Vector3>, 4>& k) {
        for (std::size_t i = 1; i < k.size(); ++i) {
            if (u <= k[i].first) return Mix(k[i - 1].second, k[i].second, Smooth((u - k[i - 1].first) / (k[i].first - k[i - 1].first)));
        }
        return k.back().second;
    };
    float t = std::fmod(std::max(0.0f, clock), c.DayLength());
    if (t < c.sunrise) {
        return stops(t / c.sunrise, {{{0.0f, kNight}, {0.38f, {0.68f, 0.68f, 0.86f}}, {0.72f, {1.02f, 0.88f, 0.72f}}, {1.0f, day}}});
    }
    t -= c.sunrise;
    if (t < c.day) return day;
    t -= c.day;
    if (t < c.sunset) {
        return stops(t / c.sunset, {{{0.0f, day}, {0.40f, {1.05f, 0.85f, 0.62f}}, {0.70f, {0.88f, 0.62f, 0.64f}}, {1.0f, kNight}}});
    }
    return kNight;
}

void EnvironmentSystem::UpdateLight(bool dayNight) {
    EnvironmentState& s = state_;
    const float t = s.clock;
    const float a = cfg_.sunrise, b = a + cfg_.day, c = b + cfg_.sunset;
    s.phase = !dayNight ? DayPhase::Day : t < a ? DayPhase::Sunrise : t < b ? DayPhase::Day : t < c ? DayPhase::Sunset : DayPhase::Night;
    s.night = 0.0f;
    s.golden = 0.0f;
    s.sun = {0.12f, 0.16f};
    s.shadow = 1.0f;
    Vector3 light{1.0f, 1.0f, 1.0f};
    if (dayNight) {
        light = AmbientAt(t, cfg_);
        // Shadows swing with the sun: long to the left at sunrise, long to the right at sunset; the moon walks back.
        if (s.phase == DayPhase::Sunrise) {
            const float u = t / a;
            s.night = 1.0f - Smooth(u / 0.75f);
            s.golden = std::sin(kPi * Clamp((u - 0.3f) / 0.7f, 0.0f, 1.0f));
            s.sun = {Lerp(-0.50f, 0.12f, Smooth(u)), 0.16f};
            s.shadow = Lerp(0.45f, 1.0f, Smooth(u));
        } else if (s.phase == DayPhase::Sunset) {
            const float u = (t - b) / cfg_.sunset;
            s.night = Smooth((u - 0.35f) / 0.65f);
            s.golden = std::sin(kPi * Clamp(u / 0.85f, 0.0f, 1.0f));
            s.sun = {Lerp(0.12f, 0.55f, Smooth(u)), 0.16f};
            s.shadow = Lerp(1.0f, 0.45f, Smooth(u));
        } else if (s.phase == DayPhase::Night) {
            s.night = 1.0f;
            s.sun = {Lerp(0.55f, -0.50f, Smooth((t - c) / cfg_.night)), 0.16f};
            s.shadow = 0.45f;
        }
    }
    const float gloom = s.weather.gloom;
    light = {light.x * Lerp(1.0f, 0.70f, gloom), light.y * Lerp(1.0f, 0.77f, gloom), light.z * Lerp(1.0f, 0.88f, gloom)};
    if (const float l = Luma(light); l < kDarkest) {
        const float k = kDarkest / l;
        light = {light.x * k, light.y * k, light.z * k};
    }
    s.ambient = light;
    s.shadow *= 1.0f - 0.55f * gloom;
    s.golden *= 1.0f - 0.8f * gloom;
}

void EnvironmentSystem::Update(float dt, const std::array<float, kBiomes>& biome, bool dayNight, bool weather) {
    EnvironmentState& s = state_;
    s.clock = std::fmod(s.clock + dt, cfg_.DayLength());
    for (int b = 0; b < kBiomes; ++b) {
        Sky& sky = skies_[static_cast<std::size_t>(b)];
        if (forced_ != Weather::Count) {
            sky.now = sky.goal = forced_;
        } else if (held_ != Weather::Count && b == heldBiome_) {
            sky.now = sky.goal = held_;
            sky.left = 5.0f;  // then it dies down
        } else if ((sky.left -= dt) <= 0.0f) {
            Advance(b);
        }
        const WeatherLook goal = LookOf(sky.now);
        for (auto part : kParts) sky.look.*part = settle_ ? goal.*part : Approach(sky.look.*part, goal.*part, dt / cfg_.ramp);
    }

    held_ = Weather::Count;

    // The air here: every biome's weather, by how much of that biome is here.
    WeatherLook here;
    if (weather) {
        for (auto part : kParts) {
            for (std::size_t b = 0; b < skies_.size(); ++b) here.*part += skies_[b].look.*part * biome[b];
        }
    } else {
        here = WeatherLook{};
        here.wind = 0.15f;
    }
    for (auto part : kParts) s.weather.*part = settle_ ? here.*part : Lerp(s.weather.*part, here.*part, ExpSmoothing(1.6f, dt));
    const WeatherLook& w = s.weather;

    // Ground: soaks in about half a minute, dries in a little over one.
    const float wetGoal = Clamp(w.rain * 1.25f, 0.0f, 1.0f), snowGoal = w.snow;
    s.wet = settle_ ? wetGoal : Approach(s.wet, wetGoal, dt * (wetGoal > s.wet ? 1.0f / 30.0f : 1.0f / 75.0f));
    s.snowCover = settle_ ? snowGoal : Approach(s.snowCover, snowGoal, dt * (snowGoal > s.snowCover ? 1.0f / 40.0f : 1.0f / 75.0f));

    // Lightning: one soft pulse at a time; the thunder arrives later, fainter the longer it took.
    s.flash = std::max(0.0f, s.flash - dt * 3.2f);
    if (w.storm > 0.5f) {
        if ((bolt_ -= dt) <= 0.0f) {
            bolt_ = Range(cfg_.thunderMin, cfg_.thunderMax);
            const float delay = Range(0.5f, 3.0f);
            s.flash = Lerp(1.0f, 0.5f, delay / 3.0f);
            thunder_.push_back({delay, Lerp(1.0f, 0.5f, delay / 3.0f)});
        }
    }
    for (Vector2& t : thunder_) t.x -= dt;

    // Fog colour and density of the place.
    Vector4 fog{0.0f, 0.0f, 0.0f, 0.0f};
    for (std::size_t b = 0; b < cfg_.fogColor.size(); ++b) {
        const Color c = cfg_.fogColor[b];
        fog.x += c.r / 255.0f * biome[b];
        fog.y += c.g / 255.0f * biome[b];
        fog.z += c.b / 255.0f * biome[b];
        fog.w += cfg_.fogDensity[b] * biome[b];
    }
    fog.w *= w.fog;
    s.fog = fog;
    UpdateLight(dayNight);
    settle_ = false;
}

float EnvironmentSystem::TakeThunder() {
    float loud = 0.0f;
    thunder_.erase(std::remove_if(thunder_.begin(), thunder_.end(), [&](Vector2 t) {
        if (t.x > 0.0f) return false;
        loud = std::max(loud, t.y);
        return true;
    }), thunder_.end());
    return loud;
}

}  // namespace elymon
