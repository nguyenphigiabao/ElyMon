// Weather in the air and on the ground (2026-12-22, docs/ENVIRONMENT_DESIGN.md). Every drop and flake has a fixed
// place in a tile that repeats over the world and falls by one shared drift per layer: nothing is spawned or kept,
// the count simply follows the weather, and particles of a biome left behind cannot linger.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"

namespace elymon {

using namespace elymon::math;

namespace {

// Stable random number for item `i`, property `salt`.
float H(int i, int salt) {
    std::uint32_t x = static_cast<std::uint32_t>(i) * 374761393u + static_cast<std::uint32_t>(salt) * 668265263u;
    x = (x ^ (x >> 13)) * 1274126177u;
    return static_cast<float>((x ^ (x >> 16)) & 0xFFFFFFu) / static_cast<float>(0x1000000u);
}

float Mod(float v, float m) { return v - m * std::floor(v / m); }

// The tile is a little larger than the view (in steps, so an ordinary zoom never changes it).
struct Tile {
    float x, y, w, h;
    explicit Tile(Rectangle view)
        : x(view.x - 120.0f), y(view.y - 120.0f), w(std::max(2300.0f, std::ceil((view.width + 240.0f) / 400.0f) * 400.0f)),
          h(std::max(1500.0f, std::ceil((view.height + 240.0f) / 400.0f) * 400.0f)) {}
    Vector2 At(float u, float v, Vector2 drift) const {
        return {x + Mod(u * w + drift.x - x, w), y + Mod(v * h + drift.y - y, h)};
    }
};

// Fades in one by one as the weather grows, so nothing pops.
float Share(int i, int count, float amount) {
    return Clamp(amount * static_cast<float>(count) - static_cast<float>(i), 0.0f, 1.0f);
}

enum Layer { kRainFar, kRainNear, kSnowFar, kSnowNear, kAsh, kDust };

}  // namespace

void WorldRenderer::UpdateWeather(float dt) {
    dt = std::min(dt, 0.1f);
    const float w = env_.weather.wind;
    wind_ = 1.0f + 1.5f * std::max(0.0f, w - 0.15f);
    const std::array<Vector2, 6> speed{Vector2{260.0f + 520.0f * w, 1350.0f}, Vector2{330.0f + 640.0f * w, 1750.0f},
                                       Vector2{20.0f + 420.0f * w * w, 70.0f + 60.0f * w}, Vector2{30.0f + 760.0f * w * w, 115.0f + 110.0f * w},
                                       Vector2{16.0f + 60.0f * w, 34.0f}, Vector2{9.0f + 14.0f * w, -5.0f}};
    // shortcut: the drift wraps at one million units, where the fields jump once (over ten minutes of rain)
    for (std::size_t i = 0; i < speed.size(); ++i) {
        weatherDrift_[i] = Add(weatherDrift_[i], Scale(speed[i], dt));
        if (std::fabs(weatherDrift_[i].x) > 1.0e6f || std::fabs(weatherDrift_[i].y) > 1.0e6f) weatherDrift_[i] = {0.0f, 0.0f};
    }
    fogDrift_ = Add(fogDrift_, Scale({14.0f + 90.0f * w, 5.0f}, dt));
}

void WorldRenderer::DrawWeatherGround(const World& world, float time) {
    const float rain = env_.weather.rain;
    if (rain < 0.02f || !vfxAtlas_.Ready()) return;
    const Tile tile(view_);
    const Terrain& t = world.GetTerrain();
    const int count = static_cast<int>(210.0f * Amount());
    const bool drops = gfx_.quality >= VfxQuality::High;
    constexpr float kLife = 0.42f;
    for (int i = 0; i < count; ++i) {
        const float a = Share(i, count, rain);
        if (a <= 0.0f) break;
        const float clock = time / kLife + H(i, 1);
        const int turn = static_cast<int>(std::fmod(std::floor(clock), 100000.0f));
        const float k = clock - std::floor(clock);
        const Vector2 p = tile.At(H(i * 7 + turn * 131, 2), H(i * 7 + turn * 131, 3), {0.0f, 0.0f});
        if (!CheckCollisionPointRec(p, view_)) continue;
        if (t.Valid() && t.Water(p) > 0.0f) continue;  // the ground shader opens rings on water
        const float fade = (1.0f - k) * a;
        DrawVfxSprite(VfxSprite::Ring, p, 5.0f + 15.0f * k, 0.0f, Color{226, 238, 250, static_cast<unsigned char>(105.0f * fade)});
        if (!drops) continue;
        for (int d = 0; d < 2; ++d) {
            const float ang = kTau * H(i + turn * 17, 4 + d);
            const Vector2 q = Add(p, Vector2{std::cos(ang) * 11.0f * k, std::sin(ang) * 7.0f * k - 15.0f * k * (1.0f - k)});
            DrawCircleV(q, 1.4f, Color{232, 242, 252, static_cast<unsigned char>(170.0f * fade)});
        }
    }
}

void WorldRenderer::DrawWeatherAir(float time) {
    if (!vfxAtlas_.Ready()) return;
    const WeatherLook& w = env_.weather;
    const Tile tile(view_);
    const Rectangle glow = vfxAtlas_.Source(VfxSprite::SoftGlow);
    const Texture2D& atlas = vfxAtlas_.Texture();
    auto streak = [&](Vector2 p, float length, float width, float degrees, Color c) {
        DrawTexturePro(atlas, glow, {p.x, p.y, length, width}, {length * 0.5f, width * 0.5f}, degrees, c);
    };

    // Rain: a far, thin layer and a near one that slides with the camera.
    if (w.rain > 0.01f) {
        for (int layer = 0; layer < 2; ++layer) {
            const bool near = layer == 1;
            const int count = static_cast<int>((near ? 190.0f : 330.0f) * Amount());
            Vector2 drift = weatherDrift_[near ? kRainNear : kRainFar];
            if (near) drift = Sub(drift, Scale(renderCamera_.target, 0.25f));
            const float vx = near ? 330.0f + 640.0f * w.wind : 260.0f + 520.0f * w.wind;
            const float tilt = std::atan2(near ? 1750.0f : 1350.0f, vx) * kRadToDeg;
            for (int i = 0; i < count; ++i) {
                const float a = Share(i, count, w.rain);
                if (a <= 0.0f) break;
                const float size = 0.7f + 0.6f * H(i, 11 + layer);
                const unsigned char alpha = static_cast<unsigned char>((near ? 190.0f : 150.0f) * a * (0.6f + 0.4f * H(i, 13)));
                streak(tile.At(H(i, 7 + layer), H(i, 9 + layer), drift), (near ? 104.0f : 66.0f) * size, near ? 6.0f : 4.2f, tilt,
                       Color{208, 226, 246, alpha});
            }
        }
    }

    // Snow: small far flakes, big crisp near ones; a blizzard adds long veils of driven snow.
    if (w.snow > 0.01f) {
        const int far = static_cast<int>(420.0f * Amount()), nearCount = static_cast<int>(130.0f * Amount());
        for (int i = 0; i < far; ++i) {
            const float a = Share(i, far, w.snow);
            if (a <= 0.0f) break;
            Vector2 p = tile.At(H(i, 21), H(i, 22), Scale(weatherDrift_[kSnowFar], 0.8f + 0.4f * std::floor(H(i, 23) * 3.0f) * 0.5f));
            p.x += std::sin(time * (0.7f + 0.8f * H(i, 24)) + H(i, 25) * kTau) * 16.0f;
            const float r = 7.0f + 8.0f * H(i, 26);
            // half of them in blue shade, or white flakes would vanish over white ground
            const Color c = H(i, 27) < 0.5f ? Color{255, 255, 255, 255} : Color{152, 184, 226, 255};
            DrawTexturePro(atlas, glow, {p.x, p.y, r, r}, {r * 0.5f, r * 0.5f}, 0.0f, gfx::WithAlpha(c, 0.92f * a));
        }
        const Vector2 slide = Sub(weatherDrift_[kSnowNear], Scale(renderCamera_.target, 0.18f));
        for (int i = 0; i < nearCount; ++i) {
            const float a = Share(i, nearCount, w.snow);
            if (a <= 0.0f) break;
            Vector2 p = tile.At(H(i, 31), H(i, 32), slide);
            p.x += std::sin(time * 1.1f + H(i, 33) * kTau) * 22.0f;
            const float r = 6.0f + 6.0f * H(i, 34);
            DrawTexturePro(atlas, glow, {p.x + 2.0f, p.y + 3.0f, r * 4.6f, r * 4.6f}, {r * 2.3f, r * 2.3f}, 0.0f, Color{84, 122, 178, static_cast<unsigned char>(120.0f * a)});
            DrawSprite(assets_->Get(snowflake_), p, r, time * 40.0f * (H(i, 35) - 0.5f) + 360.0f * H(i, 36),
                       gfx::WithAlpha(WHITE, 0.9f * a));
        }
        const float gale = Clamp((w.snow - 0.6f) / 0.4f, 0.0f, 1.0f) * w.wind;
        const int veils = static_cast<int>(16.0f * Amount());
        for (int i = 0; i < veils && gale > 0.02f; ++i) {
            const Vector2 p = tile.At(H(i, 41), H(i, 42), Scale(weatherDrift_[kSnowNear], 1.6f));
            const float len = 420.0f + 420.0f * H(i, 43);
            streak(p, len, 26.0f + 40.0f * H(i, 44), 12.0f + 5.0f * std::sin(time * 0.6f + static_cast<float>(i)),
                   Color{244, 249, 255, static_cast<unsigned char>(84.0f * gale)});
        }
    }

    // Ash: dark flakes tumbling down among a few that still glow.
    if (w.ash > 0.01f) {
        const int count = static_cast<int>(230.0f * Amount());
        for (int pass = 0; pass < 2; ++pass) {
            if (pass == 1) BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < count; ++i) {
                const float a = Share(i, count, w.ash);
                if (a <= 0.0f) break;
                const bool hot = H(i, 51) < 0.22f;
                if (hot != (pass == 1)) continue;
                Vector2 p = tile.At(H(i, 52), H(i, 53), Scale(weatherDrift_[kAsh], hot ? 1.0f : 2.0f));
                p.x += std::sin(time * 0.8f + H(i, 54) * kTau) * 26.0f;
                const float r = 2.2f + 2.6f * H(i, 55);
                if (hot) {
                    const float pulse = 0.6f + 0.4f * std::sin(time * 3.0f + H(i, 56) * kTau);
                    DrawTexturePro(atlas, glow, {p.x, p.y, r * 7.0f, r * 7.0f}, {r * 3.5f, r * 3.5f}, 0.0f, Color{255, 128, 48, static_cast<unsigned char>(150.0f * a * pulse)});
                } else {
                    const float flip = 0.45f + 0.55f * std::fabs(std::sin(time * 1.4f + H(i, 57) * kTau));
                    DrawEllipse(static_cast<int>(p.x), static_cast<int>(p.y), r, r * flip, Color{104, 96, 98, static_cast<unsigned char>(190.0f * a)});
                }
            }
            if (pass == 1) EndBlendMode();
        }
    }

    // Sunlit dust on clear days.
    const float dust = gfx_.particles ? w.dust * (1.0f - env_.night) : 0.0f;
    if (dust > 0.01f) {
        const int count = static_cast<int>(70.0f * Amount());
        const Color warm = gfx::Mix(Color{255, 250, 222, 255}, Color{255, 206, 128, 255}, env_.golden);
        BeginBlendMode(BLEND_ADDITIVE);
        for (int i = 0; i < count; ++i) {
            Vector2 p = tile.At(H(i, 61), H(i, 62), weatherDrift_[kDust]);
            p = Add(p, Vector2{std::sin(time * 0.5f + H(i, 63) * kTau) * 24.0f, std::cos(time * 0.4f + H(i, 64) * kTau) * 18.0f});
            const float shine = std::max(0.0f, std::sin(time * (0.6f + 0.7f * H(i, 65)) + H(i, 66) * kTau));
            const float r = 7.0f + 6.0f * H(i, 67);
            DrawTexturePro(atlas, glow, {p.x, p.y, r, r}, {r * 0.5f, r * 0.5f}, 0.0f, gfx::WithAlpha(warm, 0.60f * dust * shine));
        }
        EndBlendMode();
    }
}

}  // namespace elymon
