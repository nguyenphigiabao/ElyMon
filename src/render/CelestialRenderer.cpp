// Celestial Crystal System drawing (2026-12-13): the biome crystals on the ground and the Celestials, crystal
// humanoids drawn upright (front view) like the Thorn Colossus. Member functions of WorldRenderer; reads state only.
#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "systems/BossSystem.h"
#include "systems/CelestialSystem.h"
#include "systems/CelestialVfx.h"
#include "ui/UI.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr const char* kBiomeKey[6] = {"verdant", "glacial", "shadow", "solar", "tidal", "magma"};
constexpr const char* kTierKey[3] = {"small", "large", "ancient"};
// Crystal art: draw radius (the SVG is authored at 30), and where its heart glows (SVG units above the ground).
constexpr float kCrystalRadius[3] = {36.0f, 30.0f, 32.0f};  // Small about the player, Large twice that, Ancient a landmark
constexpr float kCrystalHeart[3] = {70.0f, 150.0f, 230.0f};
constexpr float kCrystalGlow[3] = {44.0f, 62.0f, 118.0f};
// Torn ground left behind (2026-12-14): where the crystal stood, and where its Celestial climbed out.
constexpr float kCraterSize[3] = {58.0f, 82.0f, 120.0f};
constexpr float kRiseSize[3] = {62.0f, 92.0f, 120.0f};

float Hash(float n) {
    const float s = std::sin(n * 127.1f) * 43758.5453f;
    return s - std::floor(s);
}

Color Dim(Color c, float alpha) {
    c.a = static_cast<unsigned char>(Clamp(static_cast<float>(c.a) * alpha, 0.0f, 255.0f));
    return c;
}

int BiomeIndex(Biome b) { return std::clamp(static_cast<int>(b), 0, 5); }
}  // namespace

void WorldRenderer::InitCelestialArt(const AssetManager& assets) {
    auto find = [&](const std::string& id) { return assets.Has(id) ? assets.Find(id) : kInvalidSprite; };
    for (int b = 0; b < 6; ++b) {
        for (int t = 0; t < 3; ++t) {
            crystalArt_[static_cast<std::size_t>(b * 3 + t)] = find(std::string("celestial/crystal/") + kBiomeKey[b] + "_" + kTierKey[t]);
        }
        crystalShard_[static_cast<std::size_t>(b)] = find(std::string("celestial/shard/") + kBiomeKey[b]);
        for (int h = 0; h < 2; ++h) {
            const std::string set = std::string("celestial/") + kBiomeKey[b] + (h != 0 ? "_h/" : "_s/");
            celestial_[static_cast<std::size_t>(b * 2 + h)] = {find(set + "body"), find(set + "head"), find(set + "arm"),
                                                               find(set + "leg"),  find(set + "crown"), find(set + "core")};
        }
    }
}

// One crystal. state: 0 dormant, 1 charging (k = 0..1 of the charge), 2 broken (a Celestial rose from it),
// 3 spent (the roll failed: its light is gone).
void WorldRenderer::DrawCrystal(Biome biome, int tier, Vector2 at, int state, float k, float seed, float time) {
    tier = std::clamp(tier, 0, 2);
    const int bi = BiomeIndex(biome);
    const Sprite& art = assets_->Get(crystalArt_[static_cast<std::size_t>(bi * 3 + tier)]);
    const celestialvfx::Tint tint = celestialvfx::Of(biome);
    const float r = kCrystalRadius[tier];
    const float unit = r / 30.0f / 4.0f;  // world units per SVG unit
    const Vector2 heart{at.x, at.y - kCrystalHeart[tier] * unit};
    if (state == 2) {  // broken open: no crystal is left, only the torn ground (settled)
        DrawTornGround(at, kCraterSize[tier], biome, 99.0f, seed, 0.0f, true);
        return;
    }
    DrawShadow({at.x + 6.0f, at.y + 4.0f}, art.worldWidth * (r / 30.0f) * 0.42f, 0.28f);
    Vector2 p = at;
    Color body = WHITE;
    float glow = 0.35f + 0.12f * std::sin(time * 1.8f + seed);
    if (state == 1) {  // gathering light: it trembles harder and burns brighter until the roll resolves
        const float s = 1.0f + 4.0f * k;
        p.x += std::sin(time * 63.0f + seed) * s;
        p.y += std::cos(time * 71.0f + seed) * s * 0.4f;
        glow = 0.5f + 0.5f * k;
    } else if (state == 3) {
        body = Color{150, 150, 160, 255};
        glow = 0.0f;
    }
    DrawSprite(art, p, r, 0.0f, body);
    if (glow <= 0.0f) return;
    BeginBlendMode(BLEND_ADDITIVE);
    const Vector2 hp{heart.x + (p.x - at.x), heart.y + (p.y - at.y)};
    DrawSprite(assets_->Get(softGlow_), hp, kCrystalGlow[tier] * (0.8f + 0.5f * glow), 0.0f, Dim(tint.glow, 0.35f * glow));
    DrawSprite(assets_->Get(softGlow_), hp, kCrystalGlow[tier] * 0.35f, 0.0f, Dim(WHITE, 0.25f * glow));
    // A glint now and then runs up the tallest shard.
    const float g = std::fmod(time * 0.35f + seed * 0.37f, 1.0f);
    if (g < 0.12f && state == 0) {
        const float u = g / 0.12f;
        const Vector2 q{hp.x, hp.y - kCrystalHeart[tier] * unit * (u - 0.3f)};
        DrawSprite(assets_->Get(softGlow_), q, 14.0f + 10.0f * static_cast<float>(tier), 0.0f, Dim(WHITE, 0.6f * std::sin(kPi * u)));
    }
    EndBlendMode();
}

void WorldRenderer::DrawCrystals(const GameSession& session, float time) {
    const CelestialSystem& cs = session.Celestials();
    const float charge = std::max(0.05f, cs.Rules().chargeSeconds);
    for (const Crystal& c : cs.Crystals()) {
        if (!CheckCollisionCircleRec(c.position, 420.0f, view_)) continue;
        int state = 0;
        float k = 0.0f;
        switch (c.state) {
            case Crystal::State::Dormant: state = 0; break;
            case Crystal::State::Charging:
                state = 1;
                k = Clamp(1.0f - c.timer / charge, 0.0f, 1.0f);
                break;
            case Crystal::State::Awakened:
            case Crystal::State::Defeated: continue;  // torn ground, drawn under the bodies (DrawCrystalGround)
            case Crystal::State::Spent: state = 3; break;
        }
        DrawCrystal(c.biome, c.tier, c.position, state, k, c.seed, time);
    }
}

void WorldRenderer::DrawCrystalGround(const GameSession& session, float time) {
    (void)time;
    for (const Crystal& c : session.Celestials().Crystals()) {
        if (c.state != Crystal::State::Awakened && c.state != Crystal::State::Defeated) continue;
        if (!CheckCollisionCircleRec(c.position, 520.0f, view_)) continue;
        const int tier = std::clamp(c.tier, 0, 2);
        const float age = c.state == Crystal::State::Awakened ? c.timer : 99.0f;  // the timer restarts on defeat
        DrawTornGround(c.position, kCraterSize[tier], c.biome, age, c.seed, 0.0f, true);
        if (c.rise.x != 0.0f || c.rise.y != 0.0f) {
            DrawTornGround(c.rise, kRiseSize[tier], c.biome, age, c.seed + 7.3f,
                           celestialvfx::kRiseSeconds[tier] * celestialvfx::kBreachAt, false);
        }
    }
}

void WorldRenderer::DrawTornGround(Vector2 at, float size, Biome biome, float age, float seed, float breach, bool crater) {
    const float grow = breach > 0.0f ? Clamp(age / breach, 0.0f, 1.0f) : 1.0f;
    const float open = Clamp((age - breach) / 0.12f, 0.0f, 1.0f);
    const celestialvfx::Tint col = celestialvfx::Of(biome);
    const Vector2 mid{0.5f, 0.5f};
    auto spot = [&](float i, float spread) {
        const float a = kTau * Hash(seed + i * 1.7f);
        const float d = size * spread * std::sqrt(Hash(seed + i * 2.9f));
        return Vector2{at.x + std::cos(a) * d, at.y + std::sin(a) * d * 0.8f};
    };
    // 1. Churned soil, uneven at the edges.
    for (int i = 0; i < 5; ++i) {
        const float fi = static_cast<float>(i);
        DrawVfxSprite(VfxSprite::Dust, spot(fi, 0.4f), size * (0.8f + 0.35f * Hash(seed + fi * 3.1f)) * open,
                      360.0f * Hash(seed + fi * 4.3f), Color{128, 100, 72, static_cast<unsigned char>(170.0f * open)}, mid);
    }
    // 2. Jagged cracks running out from the middle (they spread while it is still underground).
    for (int i = 0; i < 5; ++i) {
        const float fi = static_cast<float>(i) + 10.0f;
        const float k = Clamp(grow * 1.4f - 0.1f * static_cast<float>(i), 0.0f, 1.0f);
        if (k <= 0.0f) continue;
        const float a = kTau * (static_cast<float>(i) + 0.7f * Hash(seed + fi)) / 5.0f;
        const float length = size * (1.1f + 0.6f * Hash(seed + fi * 5.1f)) * k;
        DrawVfxSprite(VfxSprite::SeismicCrack, at, length * 0.5f, a * kRadToDeg, Color{196, 176, 156, static_cast<unsigned char>(235.0f * k)},
                      {0.03f, 0.5f});
    }
    if (open <= 0.0f) return;
    // 3. The hole it broke out of: dark, uneven, no clean edge.
    for (int i = 0; i < 3; ++i) {
        const float fi = static_cast<float>(i) + 30.0f;
        DrawVfxSprite(VfxSprite::Dust, spot(fi, 0.12f), size * (crater ? 0.6f : 0.7f) * (0.8f + 0.4f * Hash(seed + fi)) * open,
                      360.0f * Hash(seed + fi * 2.7f), Color{44, 32, 24, static_cast<unsigned char>(210.0f * open)}, mid);
    }
    // 4. Earth and stone heaped unevenly round the rim, stones and clods scattered further out.
    for (int i = 0; i < 6; ++i) {
        const float fi = static_cast<float>(i) + 20.0f;
        const float a = kTau * (static_cast<float>(i) + 0.6f * Hash(seed + fi)) / 6.0f;
        const float d = size * (0.5f + 0.2f * Hash(seed + fi * 3.9f));
        const Vector2 q{at.x + std::cos(a) * d, at.y + std::sin(a) * d * 0.85f};
        DrawVfxSprite(VfxSprite::Rubble, q, size * (0.7f + 0.35f * Hash(seed + fi * 1.3f)), 360.0f * Hash(seed + fi * 2.2f),
                      Color{214, 204, 192, static_cast<unsigned char>(255.0f * open)}, mid);
    }
    for (int i = 0; i < 10; ++i) {
        const float fi = static_cast<float>(i) + 40.0f;
        DrawVfxSprite(VfxSprite::Debris, spot(fi, 1.25f), 8.0f + 8.0f * Hash(seed + fi * 3.3f), 360.0f * Hash(seed + fi * 1.9f),
                      i % 3 == 0 ? Color{150, 142, 130, static_cast<unsigned char>(255.0f * open)}
                                 : Color{112, 86, 62, static_cast<unsigned char>(255.0f * open)}, mid);
    }
    // 5. The last of its power fading out of the hole.
    const float glow = 0.08f + 0.4f * std::exp(-std::max(0.0f, age - breach) / 4.0f);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), at, size * 0.4f, 0.0f, Dim(col.glow, glow * open));
    EndBlendMode();
}

// A Celestial standing upright: crown behind, legs, body, arms, head, core. Feet on the ground a little below
// the unit centre, so the collision circle covers the legs and the lower body.
void WorldRenderer::DrawCelestialBody(Biome biome, bool heavy, Vector2 position, float facing, float r, const BossPose& p,
                                      float altitude, Color tint, float alpha, float time, bool fromGround) {
    const CelestialSprites& s = celestial_[static_cast<std::size_t>(BiomeIndex(biome) * 2 + (heavy ? 1 : 0))];
    const celestialvfx::Tint col = celestialvfx::Of(biome);
    const float unit = r / 120.0f;
    const float sink = Clamp(p.sink, 0.0f, 1.0f);
    const float walk = Clamp(p.moving, 0.0f, 1.0f);
    const float bob = std::fabs(std::sin(p.walk)) * walk * 4.0f;
    const float breathe = std::sin(time * 1.9f) * 2.0f * (1.0f - walk);
    const float crouch = p.crouch;
    // Climbing out of the ground: the whole body sits lower and is clipped at the ground line (no squash).
    const float scaleY = fromGround ? 1.0f : std::max(0.1f, 1.0f - 0.55f * sink);
    const float rise = sink * (fromGround ? (heavy ? 400.0f : 370.0f) : 150.0f) - Clamp(altitude, 0.0f, 1.0f) * 140.0f;
    const Vector2 face = FromAngle(facing);
    const float swayX = p.lean * 30.0f + std::sin(p.walk) * 3.0f * walk;
    const float swayDeg = p.lean * kRadToDeg * 0.4f;
    const float jx = std::sin(time * 71.0f) * p.shake * 4.0f, jy = std::cos(time * 83.0f) * p.shake * 4.0f;
    tint = Dim(tint, alpha * (fromGround ? 1.0f : 1.0f - 0.55f * sink));
    const bool clip = fromGround && sink > 0.001f && haveCamera_;
    if (clip) {
        const float ground = GetWorldToScreen2D({position.x, position.y + 46.0f * unit}, renderCamera_).y;
        BeginScissorMode(0, 0, GetScreenWidth(), std::max(0, static_cast<int>(ground)));
    }
    // Layout in SVG units (120 = r), y measured from the unit centre; the feet stand at +42.
    const float hipY = (heavy ? -62.0f : -68.0f) + 18.0f * crouch + bob;
    const float bodyY = hipY - (heavy ? 50.0f : 40.0f) + breathe;
    const float hipX = heavy ? 36.0f : 20.0f;
    const float shoulderX = heavy ? 96.0f : 56.0f;
    const float shoulderY = bodyY - (heavy ? 78.0f : 70.0f);
    const float neckY = bodyY - (heavy ? 100.0f : 88.0f) - 6.0f * p.roar;
    auto at = [&](float x, float y) {
        return Vector2{position.x + jx + x * unit, position.y + jy + (y * scaleY + rise) * unit};
    };
    auto part = [&](SpriteHandle h, Vector2 q, float turn, float sx, float sy, bool mirror) {
        if (mirror) DrawSpriteEx(assets_->Get(h), q, r, turn + 180.0f, tint, sx, sy, true);  // horizontal flip
        else DrawSpriteEx(assets_->Get(h), q, r, turn, tint, sx, sy, false);
    };
    DrawShadow({position.x + 6.0f, position.y + 42.0f * unit + 4.0f}, r * (heavy ? 0.95f : 0.7f) * (1.0f - 0.35f * Clamp(altitude, 0.0f, 1.0f)),
               0.34f * alpha * (1.0f - sink));
    // Crown of crystals behind the shoulders (the glow of the element sits behind it).
    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), at(swayX, bodyY - 60.0f), r * (0.9f + 0.4f * p.core), 0.0f, Dim(col.glow, (0.12f + 0.16f * p.core) * alpha));
    EndBlendMode();
    part(s.crown, at(swayX * 0.8f, bodyY - (heavy ? 80.0f : 74.0f)), swayDeg, 1.0f + 0.05f * p.roar, scaleY, false);
    // Legs swing from the hips as it walks.
    for (float side : {-1.0f, 1.0f}) {
        const float swing = std::sin(p.walk + (side > 0.0f ? kPi : 0.0f)) * 16.0f * walk;
        const float spread = side * (4.0f + 10.0f * crouch);
        part(s.leg, at(side * hipX, hipY), swing + spread, 1.0f, scaleY * (1.0f - 0.18f * crouch), side < 0.0f);
    }
    part(s.body, at(swayX, bodyY), swayDeg, 1.0f, scaleY * (1.0f - 0.06f * crouch), false);
    // Arms: lift from hanging to overhead, swing out, and reach towards where they face.
    for (float side : {-1.0f, 1.0f}) {
        const std::size_t i = side < 0.0f ? 0 : 1;
        const float lift = Clamp(p.armLift[i], -0.25f, 1.25f);
        float turn = -side * (10.0f + 145.0f * lift + p.armAngle[i] * 30.0f) + swayDeg;
        float stretch = 1.0f;
        const Vector2 shoulder = at(swayX + side * shoulderX, shoulderY + 10.0f * crouch);
        const float reach = Clamp(p.armReach[i], 0.0f, 1.0f);
        if (reach > 0.01f) {
            const Vector2 aim = Add(position, Scale(face, r * 1.6f));
            const Vector2 to = Sub(aim, shoulder);
            float want = std::atan2(to.y, to.x) * kRadToDeg - 90.0f;
            want = turn + std::remainder(want - turn, 360.0f);
            turn = Lerp(turn, want, reach);
            stretch = 1.0f + 0.15f * reach;
        }
        part(s.arm, shoulder, turn, 1.0f, stretch * scaleY, side < 0.0f);
    }
    // Head at the neck, turned a little towards where it faces.
    part(s.head, at(swayX * 1.15f + face.x * 6.0f, neckY + face.y * 3.0f), swayDeg + face.x * 5.0f, 1.0f + 0.04f * p.roar, scaleY, false);
    // The core in the chest: brighter when it gathers power, flickering as it breaks.
    const Vector2 core = at(swayX, bodyY - 44.0f);
    const float pulse = 1.0f + 0.08f * std::sin(time * (3.0f + 6.0f * p.core));
    DrawSpriteEx(assets_->Get(s.core), core, r, 0.0f, tint, pulse * (heavy ? 1.1f : 1.0f), pulse * scaleY * (heavy ? 1.1f : 1.0f), false);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), core, r * (0.22f + 0.28f * p.core) * pulse, 0.0f, Dim(col.glow, (0.3f + 0.45f * p.core) * alpha));
    DrawSprite(assets_->Get(softGlow_), core, r * 0.1f * pulse, 0.0f, Dim(WHITE, (0.25f + 0.4f * p.core) * alpha));
    EndBlendMode();
    if (clip) EndScissorMode();
}

void WorldRenderer::DrawCelestial(const Boss& b, const BossDef& d, const Unit& u, float time) {
    Color tint = WHITE;
    float alpha = 1.0f;
    float scale = 1.0f;
    if (u.status.Has(StatusType::Petrify)) tint = Color{176, 172, 164, 255};
    else if (u.status.Has(StatusType::Freeze)) tint = Color{176, 214, 255, 255};
    if (b.state == BossState::Dying) {
        const float t = Clamp(b.stateTime / std::max(0.1f, b.stateLength), 0.0f, 1.0f);
        const unsigned char v = static_cast<unsigned char>(255.0f - 90.0f * t);
        tint = Color{v, v, v, 255};
        alpha = Clamp((b.stateLength - 0.2f - b.stateTime) / 0.15f, 0.0f, 1.0f);  // gone when it bursts
        scale = 1.0f - 0.05f * t;
    }
    if (u.hitFlash > 0.1f) tint = Color{230, 245, 255, 255};
    if (d.Elite()) {  // an Elite carries a halo of its element
        const celestialvfx::Tint col = celestialvfx::Of(d.biome);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), {u.position.x, u.position.y - d.artRadius * 1.1f}, d.artRadius * (2.0f + 0.15f * std::sin(time * 2.0f)), 0.0f,
                   Dim(col.glow, 0.16f * alpha * (1.0f - Clamp(b.pose.sink, 0.0f, 1.0f))));
        EndBlendMode();
    }
    DrawCelestialBody(d.biome, d.build == 'h', u.position, u.facing, d.artRadius * scale, b.pose, b.altitude, tint, alpha, time,
                      b.state == BossState::Emerge);
}

void WorldRenderer::DrawCelestialShot(const BossShot& s, Biome biome, float time) {
    const float a = std::atan2(s.velocity.y, s.velocity.x);
    const float out = Clamp((s.life - s.age) / 0.2f, 0.0f, 1.0f) * Clamp(s.age / 0.06f, 0.0f, 1.0f);
    const celestialvfx::Tint col = celestialvfx::Of(biome);
    DrawShadow({s.position.x + 4.0f, s.position.y + 14.0f}, s.radius * 0.9f, 0.2f * out);
    BeginBlendMode(BLEND_ADDITIVE);
    const Vector2 f = FromAngle(a);
    DrawLineEx(Sub(s.position, Scale(f, s.radius * 3.5f)), s.position, s.radius * 0.6f, Dim(col.glow, 0.3f * out));
    DrawSprite(assets_->Get(softGlow_), s.position, s.radius * 2.4f, 0.0f, Dim(col.glow, 0.35f * out));
    EndBlendMode();
    // The shard flies point first (the art points up), with a slow spin round its long axis.
    const float squash = 0.75f + 0.25f * std::sin(time * 18.0f + s.spin);
    DrawSpriteEx(assets_->Get(crystalShard_[static_cast<std::size_t>(BiomeIndex(biome))]), s.position, s.radius * 0.9f,
                 a * kRadToDeg + 90.0f, Dim(WHITE, out), squash, 1.0f, false);
}

void WorldRenderer::DrawCelestialBar(const Boss& b, const BossDef& d, const Unit& u, const Font* font) {
    if (d.Elite() || !u.alive || b.state == BossState::Dying || b.state == BossState::Emerge) return;
    const float top = u.position.y - d.artRadius * (d.build == 'h' ? 2.55f : 2.4f);
    const Vector2 c{u.position.x, top};
    const float w = d.build == 'h' ? 120.0f : 96.0f;
    const celestialvfx::Tint col = celestialvfx::Of(d.biome);
    DrawRectangleRounded({c.x - w * 0.5f - 2.0f, c.y - 6.0f, w + 4.0f, 12.0f}, 1.0f, 8, Color{18, 16, 28, 220});
    DrawRectangleRounded({c.x - w * 0.5f, c.y - 4.0f, std::max(2.0f, w * u.hp / std::max(1.0f, u.maxHp)), 8.0f}, 1.0f, 8, col.light);
    if (u.status.Has(StatusType::Shield)) {
        DrawRectangleRoundedLinesEx({c.x - w * 0.5f - 2.0f, c.y - 6.0f, w + 4.0f, 12.0f}, 1.0f, 8, 2.0f, Color{230, 236, 250, 230});
    }
    if (font != nullptr) {
        ui::DrawTextCentered(*font, "Lv " + std::to_string(b.level) + "  " + d.name, {c.x, c.y - 18.0f}, 20.0f,
                             Color{236, 240, 255, 255}, ui::theme::kOutline, 2.0f);
    }
}

void WorldRenderer::PreviewCrystal(Biome biome, int tier, Vector2 at, int state, float time) {
    DrawCrystal(biome, tier, at, state, state == 1 ? 0.6f : 0.0f, static_cast<float>(tier) * 3.1f + static_cast<float>(biome), time);
}

void WorldRenderer::PreviewCelestial(Biome biome, bool heavy, Vector2 at, float radius, float time, float walk) {
    BossPose p;
    p.moving = walk;
    p.walk = time * 6.0f;
    p.core = 0.5f;
    p.armLift = {0.1f, 0.1f};
    p.armAngle = {0.15f, 0.15f};
    DrawCelestialBody(biome, heavy, at, kPi * 0.5f, radius, p, 0.0f, WHITE, 1.0f, time);
}

}  // namespace elymon
