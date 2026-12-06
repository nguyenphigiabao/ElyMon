// Phase 4G Inferno Highlands drawing: Cindermaw (volcanic salamander), the Infernal Dragon, the Inferno Altar
// arena, lava pools, coals and meteors, and the fire / molten-rock art laid over each red telegraph.
// Reads state only (WorldRenderer members). Fire = flat flame tones + a little additive light, no ink;
// obsidian = the baked SVG parts (cel shading + ink) lit from inside by glows that follow p.core.
#include <algorithm>
#include <array>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/BossArt.h"
#include "gfx/Palette.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "systems/BossSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kLava{255, 122, 31, 255};
constexpr Color kLavaRed{216, 51, 28, 255};
constexpr Color kEmber{255, 194, 58, 255};
constexpr Color kHot{255, 241, 184, 255};
constexpr Color kGold{255, 180, 36, 255};
constexpr Color kScorch{40, 22, 20, 255};
constexpr Color kAsh{70, 58, 60, 255};

float Hash(float n) {
    const float s = std::sin(n * 127.1f) * 43758.5453f;
    return s - std::floor(s);
}
float PopOut(float t) {
    const float u = Clamp(t, 0.0f, 1.0f) - 1.0f;
    return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}
float Smooth01(float x) {
    x = Clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
Color Tinted(Color c, float alpha) {
    c.a = static_cast<unsigned char>(Clamp(static_cast<float>(c.a) * alpha, 0.0f, 255.0f));
    return c;
}
Color Mix(Color a, Color b, float t) {
    t = Clamp(t, 0.0f, 1.0f);
    return Color{static_cast<unsigned char>(a.r + (b.r - a.r) * t), static_cast<unsigned char>(a.g + (b.g - a.g) * t),
                 static_cast<unsigned char>(a.b + (b.b - a.b) * t), static_cast<unsigned char>(a.a + (b.a - a.a) * t)};
}

struct Look {
    Color tint = WHITE;
    float alpha = 1.0f;
    float scale = 1.0f;
    Vector2 jitter{0.0f, 0.0f};
    bool dying = false;
};
Look BodyLook(const Boss& b, const Unit& u, float time) {
    Look k;
    if (u.status.Has(StatusType::Petrify)) k.tint = Color{176, 172, 164, 255};
    else if (u.status.Has(StatusType::Freeze)) k.tint = Color{176, 214, 255, 255};
    if (b.state == BossState::Dying) {  // the cracks cool, the rock goes grey
        const float t = Clamp(b.stateTime / std::max(0.1f, b.stateLength), 0.0f, 1.0f);
        const unsigned char v = static_cast<unsigned char>(255.0f - 110.0f * t);
        k.tint = Color{v, v, v, 255};
        k.alpha = Clamp((1.0f - t) / 0.22f, 0.0f, 1.0f);
        k.scale = 1.0f - 0.06f * t;
        k.dying = true;
    }
    const float s = b.pose.shake * 4.0f;
    k.jitter = {std::sin(time * 71.0f) * s, std::cos(time * 83.0f) * s};
    return k;
}

// Soft additive light (the caller opens BLEND_ADDITIVE).
void Glow(const Sprite& glow, Vector2 at, float radius, Color color, float alpha) {
    if (alpha <= 0.004f || radius <= 0.5f) return;
    DrawSprite(glow, at, radius, 0.0f, gfx::WithAlpha(color, Clamp(alpha, 0.0f, 1.0f)));
}

// A zig-zag glowing crack drawn from `from` along `angle` (ground cracks under telegraphs).
void GlowCrack(Vector2 from, float angle, float length, float width, float seed, Color color, float alpha) {
    if (alpha <= 0.01f || length <= 2.0f) return;
    Vector2 prev = from;
    const Vector2 f = FromAngle(angle), n{-f.y, f.x};
    for (int i = 1; i <= 4; ++i) {
        const float t = static_cast<float>(i) / 4.0f;
        const float off = (Hash(seed + static_cast<float>(i) * 3.1f) - 0.5f) * length * 0.28f * (i < 4 ? 1.0f : 0.4f);
        const Vector2 q = Add(Add(from, Scale(f, length * t)), Scale(n, off));
        DrawLineEx(prev, q, width * (1.15f - 0.5f * t), gfx::WithAlpha(color, alpha));
        prev = q;
    }
}
}  // namespace

bool IsInfernoLook(StrikeLook look) {
    switch (look) {
        case StrikeLook::MoltenBite:
        case StrikeLook::CoalImpact:
        case StrikeLook::MagmaLane:
        case StrikeLook::LavaErupt:
        case StrikeLook::HeatWave:
        case StrikeLook::DragonClaw:
        case StrikeLook::FireBreath:
        case StrikeLook::TailSweep:
        case StrikeLook::WingGust:
        case StrikeLook::Meteor:
        case StrikeLook::LavaFlood:
        case StrikeLook::SkyCrash: return true;
        default: return false;
    }
}

void WorldRenderer::InitInfernoArt(const AssetManager& assets) {
    auto find = [&](const char* set, const char* part) {
        const std::string id = BossSpriteId(set, part);
        return assets.Has(id) ? assets.Find(id) : kInvalidSprite;
    };
    cinder_ = {find("cindermaw", "body"), find("cindermaw", "spikes"), find("cindermaw", "head"),
               find("cindermaw", "leg"),  find("cindermaw", "tail"),   find("cindermaw", "tail_tip")};
    infernal_ = {find("infernal_dragon", "body"), find("infernal_dragon", "spines"), find("infernal_dragon", "core"),
                 find("infernal_dragon", "plate"), find("infernal_dragon", "neck"), find("infernal_dragon", "head"),
                 find("infernal_dragon", "wing"), find("infernal_dragon", "leg"), find("infernal_dragon", "tail"),
                 find("infernal_dragon", "tail_tip")};
    infernoAltar_ = find("inferno", "shrine");
    infernoLava_ = find("inferno", "lava_pool");
    infernoCoal_ = find("inferno", "coal");
    infernoMeteor_ = find("inferno", "meteor");
    infernoRock_ = find("inferno", "magma_rock");
    infernoCrack_ = find("inferno", "crack");
}

// ---------------------------------------------------------------------------------------------
// Ground: the arena of basalt outcrops, lava pools, the fissure the dragon climbs out of.
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawInfernoArena(Vector2 home, float r, float grow, float time) {
    DrawRing(home, r - 9.0f, r + 9.0f, 0.0f, 360.0f, 120, gfx::WithAlpha(Color{60, 20, 18, 255}, 0.5f * grow));
    BeginBlendMode(BLEND_ADDITIVE);
    DrawRing(home, r - 3.0f, r + 3.0f, 0.0f, 360.0f, 120, gfx::WithAlpha(kLava, (0.32f + 0.14f * std::sin(time * 2.1f)) * grow));
    EndBlendMode();
    const int n = 40;
    for (int i = 0; i < n; ++i) {
        const float fi = static_cast<float>(i);
        const Vector2 p = Add(home, Scale(FromAngle(kTau * fi / static_cast<float>(n)), r + (Hash(fi * 3.7f) - 0.5f) * 40.0f));
        if (!CheckCollisionCircleRec(p, 90.0f, view_)) continue;
        const float k = PopOut(grow * 1.8f - 0.8f * Hash(fi));
        if (k <= 0.02f) continue;
        if (i % 4 == 1) {  // a small bubbling lava vent between the rocks
            const float pulse = 0.5f + 0.5f * std::sin(time * 2.6f + fi * 1.7f);
            DrawSprite(assets_->Get(infernoLava_), p, (18.0f + 8.0f * Hash(fi * 2.1f)) * k, fi * 40.0f + time * 4.0f, WHITE);
            BeginBlendMode(BLEND_ADDITIVE);
            Glow(assets_->Get(softGlow_), p, 46.0f * k, kLava, (0.14f + 0.1f * pulse) * grow);
            EndBlendMode();
            continue;
        }
        const float size = (40.0f + 26.0f * Hash(fi * 1.3f)) * k;
        DrawShadow({p.x + 6.0f, p.y + 6.0f}, size * 0.7f, 0.3f * grow);
        DrawSpriteEx(assets_->Get(infernoRock_), p, size, (Hash(fi * 4.1f) - 0.5f) * 10.0f, WHITE, 1.0f, 1.0f, Hash(fi * 5.1f) > 0.5f);
        BeginBlendMode(BLEND_ADDITIVE);
        Glow(assets_->Get(softGlow_), {p.x, p.y - size * 0.5f}, size * 0.5f, kLava,
             (0.06f + 0.05f * std::sin(time * 1.7f + fi)) * grow);
        EndBlendMode();
    }
}

void WorldRenderer::DrawInfernoPatch(const BossPatch& p, float k, float fade, float time) {
    // Molten slick: the crust turns slowly, the middle breathes, bubbles swell and pop.
    const float breathe = 1.0f + 0.035f * std::sin(time * 2.2f + p.rotation * 3.0f);
    DrawSprite(assets_->Get(infernoLava_), p.position, p.radius * 1.12f * k * breathe, p.rotation * kRadToDeg + time * 3.0f,
               Tinted(WHITE, 0.95f * fade));
    BeginBlendMode(BLEND_ADDITIVE);
    Glow(assets_->Get(softGlow_), p.position, p.radius * 1.4f, kLava, (0.16f + 0.06f * std::sin(time * 3.1f + p.rotation)) * fade);
    Glow(assets_->Get(softGlow_), p.position, p.radius * 0.6f, kEmber, (0.12f + 0.05f * std::sin(time * 4.3f + p.rotation)) * fade);
    EndBlendMode();
    for (int i = 0; i < 3; ++i) {  // a bubble swells, glows hot and pops
        const float fi = static_cast<float>(i);
        const float t = std::fmod(time * 0.8f + fi * 0.37f + p.rotation, 1.0f);
        const Vector2 q = Add(p.position, Scale(FromAngle(p.rotation * 2.0f + fi * 2.3f), p.radius * (0.2f + 0.45f * Hash(fi + p.rotation))));
        const float r = 4.0f + 9.0f * t;
        if (t < 0.85f) {
            gfx::FillCircleOutlined(q, r * k, 2.0f, gfx::WithAlpha(kEmber, 0.85f * fade), gfx::WithAlpha(kLavaRed, 0.9f * fade));
            DrawCircleV({q.x - r * 0.3f, q.y - r * 0.3f}, r * 0.3f * k, gfx::WithAlpha(kHot, 0.8f * fade));
        } else {
            DrawRing(q, r * 1.1f, r * 1.4f, 0.0f, 360.0f, 16, gfx::WithAlpha(kEmber, (1.0f - t) * 4.0f * fade));
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Telegraph art (drawn over the red warning, always inside its shape) and what stays after the hit.
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawInfernoWarning(const BossStrike& s, float t, float in, float time) {
    const Sprite& glow = assets_->Get(softGlow_);
    switch (s.look) {
        case StrikeLook::CoalImpact: {  // a glowing target mark: the coal's shadow tightening on it
            DrawCircleV(s.position, s.radius * (0.25f + 0.45f * t), gfx::WithAlpha(kScorch, 0.35f * in));
            BeginBlendMode(BLEND_ADDITIVE);
            Glow(glow, s.position, s.radius * (0.4f + 0.4f * t), kLava, 0.25f * t * in);
            EndBlendMode();
            break;
        }
        case StrikeLook::LavaErupt:
        case StrikeLook::LavaFlood: {  // the ground splits: glowing cracks reach out, lava shows through
            if (s.look == StrikeLook::LavaFlood && s.shape == StrikeShape::Cone) break;  // the quarter warnings
            const float reach = s.radius * (0.25f + 0.65f * Smooth01(t * 1.2f));
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < 6; ++i) {
                const float a = s.seed + kTau * static_cast<float>(i) / 6.0f + 0.3f * Hash(static_cast<float>(i) + s.seed);
                GlowCrack(s.position, a, reach, 7.0f, s.seed + static_cast<float>(i), kLava, 0.55f * in);
                GlowCrack(s.position, a, reach * 0.9f, 2.5f, s.seed + static_cast<float>(i), kEmber, 0.6f * in);
            }
            Glow(glow, s.position, s.radius * (0.3f + 0.5f * t), kLava, (0.2f + 0.3f * t) * in);
            EndBlendMode();
            if (t > 0.55f) {  // lava rising in the middle
                DrawSprite(assets_->Get(infernoLava_), s.position, s.radius * 0.6f * Smooth01((t - 0.55f) / 0.45f),
                           s.seed * 57.0f, Tinted(WHITE, in));
            }
            break;
        }
        case StrikeLook::MagmaLane: {  // a molten seam opens down the lane it will charge along
            const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
            Vector2 prev = s.position;
            const int seg = std::max(4, static_cast<int>(s.length * t / 70.0f));
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 1; i <= seg; ++i) {
                const float x = s.length * t * static_cast<float>(i) / static_cast<float>(seg);
                const Vector2 q = Add(Add(s.position, Scale(f, x)), Scale(n, std::sin(x * 0.045f + s.seed) * s.half * 0.18f));
                DrawLineEx(prev, q, 9.0f, gfx::WithAlpha(kLava, 0.45f * in));
                DrawLineEx(prev, q, 3.0f, gfx::WithAlpha(kHot, 0.55f * in));
                prev = q;
            }
            Glow(glow, prev, 40.0f, kEmber, 0.5f * in);
            EndBlendMode();
            break;
        }
        case StrikeLook::HeatWave: {  // the air shimmers: wavy heat lines rising inside the zone
            BeginBlendMode(BLEND_ADDITIVE);
            const float inner = s.shape == StrikeShape::Ring ? s.inner : 0.0f;
            const int n = 14;
            for (int i = 0; i < n; ++i) {
                const float fi = static_cast<float>(i);
                const float a = kTau * fi / static_cast<float>(n) + s.seed;
                const float rr = inner + (s.radius - inner) * (0.25f + 0.55f * Hash(fi + s.seed));
                const Vector2 c = Add(s.position, Scale(FromAngle(a), rr));
                const float rise = std::fmod(time * 1.4f + Hash(fi * 2.3f), 1.0f);
                const Vector2 q{c.x + std::sin(time * 6.0f + fi) * 6.0f, c.y - 30.0f * rise};
                DrawLineEx(q, {q.x + std::sin(time * 6.0f + fi + 1.0f) * 6.0f, q.y - 18.0f}, 4.0f,
                           gfx::WithAlpha(kEmber, 0.35f * std::sin(kPi * rise) * in));
            }
            EndBlendMode();
            break;
        }
        case StrikeLook::FireBreath: {  // the cone fills with heat from the jaws outwards
            if (s.quiet) break;
            const float a0 = (s.angle - s.spread * 0.5f) * kRadToDeg, a1 = (s.angle + s.spread * 0.5f) * kRadToDeg;
            BeginBlendMode(BLEND_ADDITIVE);
            DrawRing(s.position, s.inner, s.inner + (s.radius - s.inner) * t, a0, a1, 48, gfx::WithAlpha(kLava, 0.12f * in));
            Glow(glow, Add(s.position, Scale(FromAngle(s.angle), s.inner)), 60.0f + 40.0f * t, kEmber, 0.5f * t * in);
            EndBlendMode();
            break;
        }
        case StrikeLook::DragonClaw:
        case StrikeLook::MoltenBite: {  // claw / fang marks glowing where it will rake
            const int n = s.look == StrikeLook::DragonClaw ? 3 : 2;
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < n; ++i) {
                const float a = s.angle + s.spread * 0.6f * ((static_cast<float>(i) + 0.5f) / static_cast<float>(n) - 0.5f);
                const Vector2 p0 = Add(s.position, Scale(FromAngle(a), s.radius * 0.35f));
                const Vector2 p1 = Add(s.position, Scale(FromAngle(a + 0.12f), s.radius * (0.35f + 0.55f * t)));
                DrawLineEx(p0, p1, 8.0f, gfx::WithAlpha(kLava, 0.35f * in));
            }
            EndBlendMode();
            break;
        }
        case StrikeLook::TailSweep:
        case StrikeLook::WingGust: {  // motion arcs swinging across the cone
            const float a0 = (s.angle - s.spread * 0.5f) * kRadToDeg;
            const float span = s.spread * kRadToDeg;
            for (int i = 0; i < 3; ++i) {
                const float rr = s.radius * (0.45f + 0.18f * static_cast<float>(i));
                const float sweep = span * Clamp(t * 1.3f - 0.1f * static_cast<float>(i), 0.0f, 1.0f);
                DrawRing(s.position, rr - 5.0f, rr, a0, a0 + sweep, 40,
                         gfx::WithAlpha(s.look == StrikeLook::TailSweep ? Color{255, 230, 200, 255} : kEmber, 0.45f * in));
            }
            break;
        }
        case StrikeLook::Meteor:
        case StrikeLook::SkyCrash: {  // the shadow of what falls, darkening and closing in, with a glow above it
            if (s.shape == StrikeShape::Ring) break;
            const float k = Smooth01(t);
            DrawCircleV(s.position, s.radius * (0.3f + 0.6f * k), gfx::WithAlpha(Color{20, 8, 8, 255}, (0.15f + 0.3f * k) * in));
            BeginBlendMode(BLEND_ADDITIVE);
            Glow(glow, s.position, s.radius * (1.0f - 0.4f * k), kLava, 0.18f * k * in);
            for (int i = 0; i < 6; ++i) {
                const float a = s.seed + kTau * static_cast<float>(i) / 6.0f;
                GlowCrack(Add(s.position, Scale(FromAngle(a), s.radius * 0.2f)), a, s.radius * 0.7f * k, 4.0f, s.seed + static_cast<float>(i),
                          kLava, 0.4f * k * in);
            }
            EndBlendMode();
            break;
        }
        default: break;
    }
}

void WorldRenderer::DrawInfernoAfter(const BossStrike& s, float k, float age, float time) {
    const float fade = Clamp((s.linger - age) / 0.35f, 0.0f, 1.0f);
    const Sprite& glow = assets_->Get(softGlow_);
    switch (s.look) {
        case StrikeLook::CoalImpact: {  // burning fragments scattered round a scorch mark
            DrawCircleV(s.position, s.radius * 0.7f * k, gfx::WithAlpha(kScorch, 0.4f * fade));
            for (int i = 0; i < 4; ++i) {
                const float fi = static_cast<float>(i);
                const Vector2 q = Add(s.position, Scale(FromAngle(s.seed + fi * 1.7f), s.radius * (0.2f + 0.5f * Hash(fi + s.seed)) * k));
                DrawSprite(assets_->Get(infernoCoal_), q, (26.0f + 16.0f * Hash(fi * 3.0f + s.seed)) * k, fi * 70.0f, Tinted(WHITE, fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            Glow(glow, s.position, s.radius * 0.9f, kLava, 0.3f * fade);
            EndBlendMode();
            break;
        }
        case StrikeLook::LavaErupt:
        case StrikeLook::SkyCrash:
        case StrikeLook::Meteor: {  // the split ground / crater, still glowing
            const bool rock = s.look == StrikeLook::Meteor;
            const float size = s.radius * (s.look == StrikeLook::SkyCrash ? 1.3f : 0.95f);
            DrawSprite(assets_->Get(infernoCrack_), s.position, size * k, s.seed * 57.0f, Tinted(WHITE, fade));
            if (rock) {  // the meteor half buried in its crater
                DrawShadow({s.position.x + 6.0f, s.position.y + 8.0f}, s.radius * 0.42f, 0.35f * fade);
                DrawSprite(assets_->Get(infernoMeteor_), s.position, s.radius * 0.95f * k, s.seed * 90.0f, Tinted(WHITE, fade));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            Glow(glow, s.position, size * 1.1f, kLava, (0.3f + 0.1f * std::sin(time * 9.0f)) * fade);
            Glow(glow, s.position, size * 0.45f, kHot, 0.25f * fade);
            EndBlendMode();
            break;
        }
        case StrikeLook::DragonClaw:
        case StrikeLook::MoltenBite: {  // gouges burnt into the ground
            const int n = s.look == StrikeLook::DragonClaw ? 3 : 2;
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < n; ++i) {
                const float a = s.angle + s.spread * 0.6f * ((static_cast<float>(i) + 0.5f) / static_cast<float>(n) - 0.5f);
                const Vector2 p0 = Add(s.position, Scale(FromAngle(a), s.radius * 0.35f));
                const Vector2 p1 = Add(s.position, Scale(FromAngle(a + 0.12f), s.radius * 0.92f * k));
                DrawLineEx(p0, p1, 10.0f, gfx::WithAlpha(kLava, 0.55f * fade));
                DrawLineEx(p0, p1, 3.5f, gfx::WithAlpha(kHot, 0.7f * fade));
            }
            EndBlendMode();
            break;
        }
        case StrikeLook::FireBreath: {  // the cone still glowing from the fire that passed through it
            const float a0 = (s.angle - s.spread * 0.5f) * kRadToDeg, a1 = (s.angle + s.spread * 0.5f) * kRadToDeg;
            BeginBlendMode(BLEND_ADDITIVE);
            DrawRing(s.position, s.inner, s.radius, a0, a1, 40, gfx::WithAlpha(kLava, 0.12f * fade));
            EndBlendMode();
            break;
        }
        case StrikeLook::TailSweep:
        case StrikeLook::WingGust: {  // a scorched arc
            const float a0 = (s.angle - s.spread * 0.5f) * kRadToDeg, a1 = (s.angle + s.spread * 0.5f) * kRadToDeg;
            DrawRing(s.position, s.radius * 0.55f, s.radius * 0.95f * k, a0, a1, 48, gfx::WithAlpha(kAsh, 0.25f * fade));
            break;
        }
        default: break;
    }
}

// ---------------------------------------------------------------------------------------------
// Flying pieces: Cindermaw's coals (lobbed in an arc) and meteors (falling out of the sky at a slant).
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawInfernoShot(const BossShot& s, float time) {
    const Sprite& glow = assets_->Get(softGlow_);
    const float t = Clamp(s.age / std::max(0.01f, s.life), 0.0f, 1.0f);
    if (s.look == BossShot::Look::Coal) {
        const float height = std::sin(kPi * t) * 230.0f;
        const float grow = 1.0f + 0.35f * std::sin(kPi * t);
        DrawShadow({s.position.x + 5.0f, s.position.y + 7.0f}, s.radius * 1.3f, 0.15f + 0.2f * t);
        const Vector2 q{s.position.x, s.position.y - height};
        BeginBlendMode(BLEND_ADDITIVE);
        const Vector2 v = Sub(s.to, s.from);
        const float a = std::atan2(v.y - std::cos(kPi * t) * 700.0f, v.x);
        for (int i = 1; i <= 4; ++i) {  // a short trail of embers behind it
            const Vector2 e = Sub(q, Scale(FromAngle(a), 14.0f * static_cast<float>(i)));
            Glow(glow, e, s.radius * (1.3f - 0.22f * static_cast<float>(i)), i < 2 ? kEmber : kLava, 0.5f - 0.1f * static_cast<float>(i));
        }
        Glow(glow, q, s.radius * 2.6f, kLava, 0.4f);
        EndBlendMode();
        // the coal itself fills ~0.3 of the sprite radius: scale it up to read at about its hit radius
        DrawSprite(assets_->Get(infernoCoal_), q, s.radius * 3.4f * grow, s.spin * s.age * kRadToDeg, WHITE);
        return;
    }
    // Meteor: a molten boulder trailing fire (big while high, nearer the eye), its shadow growing on the target.
    const Vector2 v = Sub(s.to, s.from);
    const float len = std::max(1.0f, Length(v));
    const Vector2 f = Scale(v, 1.0f / len);
    const float deg = std::atan2(f.y, f.x) * kRadToDeg;
    const float size = s.radius * (1.45f - 0.3f * t);  // visible radius of the rock
    DrawCircleV(s.to, s.radius * (0.6f + 1.4f * t), gfx::WithAlpha(Color{20, 8, 8, 255}, 0.15f + 0.3f * t));
    for (int i = 7; i >= 1; --i) {  // the fire trail: opaque flame colours (it must read over lava and fire too)
        const float fi = static_cast<float>(i);
        const Vector2 e = Sub(s.position, Scale(f, size * 0.85f * fi));
        const float flick = 1.0f + 0.15f * std::sin(time * 30.0f + fi * 2.0f);
        DrawSpriteEx(glow, e, size * (2.4f - 0.24f * fi) * flick, deg,
                     gfx::WithAlpha(i < 3 ? kEmber : i < 5 ? kLava : kLavaRed, 0.85f - 0.09f * fi), 1.6f, 0.9f);
    }
    BeginBlendMode(BLEND_ADDITIVE);
    Glow(glow, s.position, size * 3.2f, kLava, 0.45f);
    EndBlendMode();
    DrawSprite(assets_->Get(infernoMeteor_), s.position, size * 2.3f, s.spin * s.age * kRadToDeg, WHITE);
    BeginBlendMode(BLEND_ADDITIVE);
    Glow(glow, Add(s.position, Scale(f, size * 0.4f)), size * 1.3f, kHot, 0.35f);
    EndBlendMode();
}

// ---------------------------------------------------------------------------------------------
// Cindermaw: a long low salamander in volcanic armour. Legs sprawl and row, the body and tail swing like a
// lizard's, the cracks breathe with p.core, the maw glows with p.breath. Half sunk in its magma bed when asleep.
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawCindermaw(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    Look look = BodyLook(b, u, time);
    const float sink = Clamp(p.sink, 0.0f, 1.0f);
    const float R = d.artRadius * look.scale * (1.0f - 0.04f * p.crouch) * (1.0f - 0.12f * sink);
    const float unit = R / 120.0f;
    const float sway = 0.07f * std::sin(p.walk * 2.0f) * p.moving;  // the lizard wiggle
    const float facing = u.facing + p.lean + sway;
    const float deg = facing * kRadToDeg;
    const Vector2 o = Add(u.position, look.jitter);
    auto at = [&](float x, float y) { return Add(o, Rotate({x * unit, y * unit}, facing)); };
    const Color tint = Tinted(Mix(look.tint, Color{255, 170, 120, 255}, 0.35f * sink), look.alpha);
    const Sprite& glow = assets_->Get(softGlow_);
    const float core = look.dying ? p.core * (1.0f - Clamp(b.stateTime / 1.5f, 0.0f, 1.0f)) : p.core;

    if (sink > 0.02f) {  // its magma bed
        DrawSprite(assets_->Get(infernoLava_), u.position, R * (1.15f + 0.25f * sink), time * 2.0f, Tinted(WHITE, look.alpha));
        BeginBlendMode(BLEND_ADDITIVE);
        Glow(glow, u.position, R * 1.6f, kLava, 0.2f * sink * look.alpha);
        EndBlendMode();
    } else {
        DrawShadow({u.position.x + 12.0f, u.position.y + 18.0f}, R * 1.25f, 0.42f * look.alpha);
    }

    // Legs: diagonal pairs row forward together.
    const Sprite& leg = assets_->Get(cinder_.leg);
    const float legs[4][2] = {{46.0f, -50.0f}, {46.0f, 50.0f}, {-64.0f, -54.0f}, {-64.0f, 54.0f}};
    for (int i = 0; i < 4; ++i) {
        const bool right = legs[i][1] > 0.0f;
        const float phase = (i == 0 || i == 3) ? 0.0f : kPi;
        const float stride = std::sin(p.walk * 2.0f + phase) * 0.5f * p.moving;
        const float splay = (i < 2 ? -0.15f : 0.25f) + 0.25f * p.crouch;  // front legs reach forward, hind legs back
        const float rot = (stride + splay) * (right ? -1.0f : 1.0f);
        DrawSpriteEx(leg, at(legs[i][0], legs[i][1] * (1.0f - 0.1f * sink)), R * (1.0f - 0.2f * sink), deg + rot * kRadToDeg, tint, 1.0f,
                     1.0f - 0.3f * sink, right);
    }

    // Tail: three plated segments and the volcanic club, swinging in a travelling wave.
    Vector2 joint = at(-104.0f, 0.0f);
    float ang = facing;
    const float scales[3] = {1.0f, 0.82f, 0.66f};
    for (int i = 0; i < 3; ++i) {
        const float fi = static_cast<float>(i);
        ang = facing + p.tail * (0.4f + 0.3f * fi) + (0.16f * std::sin(time * 1.6f - fi * 0.9f) + 0.3f * std::sin(p.walk * 2.0f - fi * 0.8f) * p.moving);
        DrawSpriteEx(assets_->Get(cinder_.tail), joint, R, ang * kRadToDeg, tint, scales[i], scales[i]);
        joint = Add(joint, Rotate({-106.0f * unit * scales[i], 0.0f}, ang));
    }
    const float clubAngle = ang + 0.5f * p.tail;
    DrawSpriteEx(assets_->Get(cinder_.tailTip), joint, R, clubAngle * kRadToDeg, tint, 0.8f, 0.8f);
    const Vector2 vent = Add(joint, Rotate({-46.0f * unit * 0.8f, 0.0f}, clubAngle));

    // Body and spikes.
    const float breathe = 1.0f + 0.014f * std::sin(time * 1.5f);
    DrawSpriteEx(assets_->Get(cinder_.body), o, R, deg, tint, 1.0f - 0.03f * p.crouch, breathe);
    DrawSpriteEx(assets_->Get(cinder_.spikes), o, R, deg, tint, 1.0f + 0.04f * p.roar, (1.0f + 0.05f * p.roar) * breathe);

    // Head.
    const float headAngle = facing + p.head;
    const Vector2 neck = at(80.0f + p.headReach * 120.0f, 0.0f);
    auto onHead = [&](float x, float y) { return Add(neck, Rotate({(x + 4.0f) * unit, y * unit}, headAngle)); };
    const float jaw = 1.0f + 0.05f * p.breath + 0.04f * p.roar;
    DrawSpriteEx(assets_->Get(cinder_.head), neck, R, headAngle * kRadToDeg, tint, jaw, jaw);

    // Light from inside: the cracks breathe, the maw and eyes burn, the club vent smoulders.
    BeginBlendMode(BLEND_ADDITIVE);
    const float hot = (0.1f + 0.28f * core) * look.alpha;
    const float cracks[6][2] = {{40.0f, -30.0f}, {40.0f, 30.0f}, {-15.0f, -36.0f}, {-15.0f, 36.0f}, {-70.0f, -22.0f}, {-70.0f, 22.0f}};
    for (int i = 0; i < 6; ++i) {
        const float flick = 0.75f + 0.25f * std::sin(time * (3.0f + static_cast<float>(i)) + static_cast<float>(i) * 1.7f);
        Glow(glow, at(cracks[i][0], cracks[i][1]), R * 0.32f, kLava, hot * flick);
    }
    Glow(glow, o, R * 1.1f, kLavaRed, 0.08f * core * look.alpha);
    Glow(glow, onHead(100.0f, 0.0f), R * (0.12f + 0.35f * p.breath), kLava, (0.25f + 0.6f * p.breath) * look.alpha);
    Glow(glow, onHead(100.0f, 0.0f), R * (0.06f + 0.16f * p.breath), kHot, (0.2f + 0.6f * p.breath) * look.alpha);
    for (float sd : {-1.0f, 1.0f}) Glow(glow, onHead(58.0f, 22.0f * sd), R * 0.09f, kEmber, (0.5f + 0.4f * core) * look.alpha);
    Glow(glow, vent, R * 0.22f, kLava, (0.25f + 0.2f * std::sin(time * 4.0f)) * look.alpha);
    if (sink > 0.02f) Glow(glow, o, R * 0.9f, kLava, 0.18f * sink * look.alpha);  // lava still running off its back
    if (u.hitFlash > 0.0f) {
        const Color f = gfx::WithAlpha(Color{150, 110, 90, 255}, 0.7f * u.hitFlash * look.alpha);
        DrawSpriteEx(assets_->Get(cinder_.body), o, R, deg, f, 1.0f, breathe);
        DrawSpriteEx(assets_->Get(cinder_.head), neck, R, headAngle * kRadToDeg, f, jaw, jaw);
    }
    EndBlendMode();
    if (b.state == BossState::Stagger) {  // OVERHEATED: white-hot rings pulsing on its back
        for (int i = 0; i < 2; ++i) {
            const float k = std::fmod(time * 1.1f + 0.5f * static_cast<float>(i), 1.0f);
            const float r = R * (0.9f - 0.5f * k);
            DrawRing(o, r - 4.0f, r, 0.0f, 360.0f, 56, gfx::WithAlpha(kHot, 0.75f * k));
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Infernal Dragon: obsidian and magma, fire wings, the molten core behind two chest plates that swing open when
// it is spent (CORE EXPOSED). Wings, head and neck, body and tail move on their own pose channels.
// ---------------------------------------------------------------------------------------------
void WorldRenderer::DrawInfernalDragon(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    Look look = BodyLook(b, u, time);
    const float sink = Clamp(p.sink, 0.0f, 1.0f);
    const float alt = Clamp(b.altitude, 0.0f, 1.0f);
    const float R = d.artRadius * look.scale * (1.0f + 0.12f * alt) * (1.0f - 0.03f * p.crouch) * (1.0f - 0.3f * sink);
    const float unit = R / 120.0f;
    const float facing = u.facing + p.lean;
    const float deg = facing * kRadToDeg;
    const float lift = alt * 170.0f + (alt > 0.05f ? std::sin(p.wing) * 10.0f * alt : 0.0f);
    const Vector2 o = Add(u.position, Add(look.jitter, {0.0f, -lift}));
    auto at = [&](float x, float y) { return Add(o, Rotate({x * unit, y * unit}, facing)); };
    const float bodyAlpha = look.alpha * (1.0f - 0.85f * Smooth01((sink - 0.4f) / 0.6f));
    const Color tint = Tinted(Mix(look.tint, Color{255, 150, 100, 255}, 0.5f * sink), bodyAlpha);
    const Sprite& glow = assets_->Get(softGlow_);
    const float core = look.dying ? p.core * (1.0f - Clamp(b.stateTime / 2.0f, 0.0f, 1.0f)) : p.core;
    const bool rage = b.phase >= 3;

    // The fissure it climbs out of (summoning) under the altar.
    if (sink > 0.02f || (b.state == BossState::Emerge && b.stateTime < 3.0f)) {
        const float open = b.state == BossState::Emerge ? Smooth01(b.stateTime / 0.6f) * (1.0f - Smooth01((b.stateTime - 2.6f) / 0.6f)) : sink;
        DrawSpriteEx(assets_->Get(infernoCrack_), u.position, d.artRadius * 1.5f, -20.0f, Tinted(WHITE, open), 1.0f, 0.5f + 0.6f * open);
        BeginBlendMode(BLEND_ADDITIVE);
        Glow(glow, u.position, d.artRadius * 1.8f, kLava, 0.3f * open);
        EndBlendMode();
    }

    // Shadow on the ground: smaller and fainter the higher it flies, wider with the wings spread.
    const float shadowR = R * (1.35f + 0.9f * Clamp(p.wingSpread, 0.0f, 1.2f)) * (1.0f - 0.3f * alt);
    DrawShadow({u.position.x + 14.0f, u.position.y + 22.0f}, shadowR, (0.45f - 0.18f * alt) * bodyAlpha);

    // Legs: forelegs rear up (armLift > 0, nearer the camera) or slam down (< 0); tucked in the air.
    const Sprite& leg = assets_->Get(infernal_.leg);
    const float legs[4][2] = {{48.0f, -70.0f}, {48.0f, 70.0f}, {-62.0f, -76.0f}, {-62.0f, 76.0f}};
    const float tuck = 1.0f - 0.3f * alt;
    for (int i = 0; i < 4; ++i) {
        const bool right = legs[i][1] > 0.0f;
        const float raise = i < 2 ? p.armLift[right ? 1 : 0] : 0.0f;
        const float swing = std::sin(p.walk * 1.6f + ((i == 0 || i == 3) ? 0.0f : kPi)) * 22.0f * p.moving * (1.0f - alt);
        const Vector2 r = Rotate({(legs[i][0] + swing + 30.0f * raise) * unit * tuck, legs[i][1] * (1.0f + 0.1f * raise) * unit * tuck}, facing);
        const float size = R * (1.0f - 0.15f * alt) * (1.0f + 0.25f * std::max(0.0f, raise));
        DrawSpriteEx(leg, Add(o, r), size, deg + (right ? 12.0f : -12.0f), tint, 1.0f, 1.0f, right);
    }

    // Tail: three segments and the stone mace, each one swinging a little later than the one before.
    Vector2 joint = at(-110.0f, 0.0f);
    float ang = facing;
    const float scales[3] = {1.0f, 0.84f, 0.68f};
    for (int i = 0; i < 3; ++i) {
        const float fi = static_cast<float>(i);
        ang = facing + p.tail * (0.4f + 0.3f * fi) + 0.14f * std::sin(time * 1.5f - fi * 0.9f) * (1.0f - 0.5f * alt);
        DrawSpriteEx(assets_->Get(infernal_.tail), joint, R, ang * kRadToDeg, tint, scales[i], scales[i]);
        joint = Add(joint, Rotate({-108.0f * unit * scales[i], 0.0f}, ang));
    }
    const float maceAngle = ang + 0.5f * p.tail;
    DrawSpriteEx(assets_->Get(infernal_.tailTip), joint, R, maceAngle * kRadToDeg, tint, 0.85f, 0.85f);

    // Wings: folded along the flanks on the ground, spread wide and beating in the air; the trailing edges burn.
    const Sprite& wing = assets_->Get(infernal_.wing);
    const float beat = std::sin(p.wing);
    const float spread = Clamp(p.wingSpread, -0.4f, 1.2f);
    const float flapping = Clamp(spread * 1.6f - 0.6f, 0.0f, 1.0f) * (alt > 0.05f || b.state == BossState::Windup ? 1.0f : 0.25f);
    struct WingPose { Vector2 base; float angle, chord, span; bool mirror; };
    std::array<WingPose, 2> wings{};
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        const float off = Lerp(-1.35f, -0.1f, spread) + 0.22f * beat * flapping;
        const float span = Lerp(0.66f, 1.0f, Clamp(spread, 0.0f, 1.0f)) * (1.0f - 0.22f * (0.5f + 0.5f * beat) * flapping);
        const float chord = Lerp(0.78f, 1.0f, Clamp(spread, 0.0f, 1.0f));
        wings[static_cast<std::size_t>(i)] = {at(18.0f, side * 60.0f), i == 0 ? facing + off : facing - off, chord, span, side > 0.0f};
        const WingPose& w = wings[static_cast<std::size_t>(i)];
        DrawSpriteEx(wing, w.base, R, w.angle * kRadToDeg, tint, w.chord, w.span, w.mirror);
    }

    // Body, spines, the molten core and the chest plates over it.
    const float breathe = 1.0f + 0.012f * std::sin(time * 1.3f);
    DrawSpriteEx(assets_->Get(infernal_.body), o, R, deg, tint, 1.0f - 0.03f * p.crouch, breathe);
    DrawSpriteEx(assets_->Get(infernal_.spines), o, R, deg, tint, 1.0f + 0.03f * p.roar, (1.0f + 0.03f * p.roar) * breathe);
    const Vector2 coreAt = at(26.0f, 0.0f);
    const float open = Clamp(p.vent, 0.0f, 1.0f);
    const float coreScale = (1.0f + 0.06f * std::sin(time * (b.exposed > 0.0f ? 10.0f : 3.0f))) * (0.85f + 0.4f * open);
    DrawSpriteEx(assets_->Get(infernal_.core), coreAt, R, deg + time * 20.0f, tint, coreScale, coreScale);
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        const Vector2 pa = at(26.0f - 6.0f * open, side * 34.0f * open);
        DrawSpriteEx(assets_->Get(infernal_.plate), pa, R, deg + side * 38.0f * open, tint, 1.0f, 1.0f - 0.2f * open, side > 0.0f);
    }

    // Neck and head.
    const float neckAngle = facing + p.head * 0.55f;
    const Vector2 base = at(70.0f, 0.0f);
    const float neckLen = 1.0f + p.headReach;
    DrawSpriteEx(assets_->Get(infernal_.neck), base, R, neckAngle * kRadToDeg, tint, neckLen, 1.0f);
    const Vector2 neck = Add(base, Rotate({120.0f * unit * neckLen, 0.0f}, neckAngle));
    const float headAngle = facing + p.head;
    auto onHead = [&](float x, float y) { return Add(neck, Rotate({(x + 6.0f) * unit, y * unit}, headAngle)); };
    const float jaw = 1.0f + 0.04f * p.breath + 0.03f * p.roar;
    DrawSpriteEx(assets_->Get(infernal_.head), neck, R, headAngle * kRadToDeg, tint, jaw, jaw);

    // Light: the core, the veins, the burning wing edges, gold-flame eyes, fire in the throat.
    BeginBlendMode(BLEND_ADDITIVE);
    const float ga = bodyAlpha;
    Glow(glow, coreAt, R * (0.32f + 0.22f * core + 0.35f * open), kLava, (0.22f + 0.35f * core + 0.3f * open) * ga);
    Glow(glow, coreAt, R * (0.14f + 0.2f * open), kHot, (0.2f + 0.3f * core + 0.4f * open) * ga);
    const float veins[6][2] = {{8.0f, -46.0f}, {8.0f, 46.0f}, {-40.0f, -28.0f}, {-40.0f, 28.0f}, {-90.0f, -20.0f}, {-90.0f, 20.0f}};
    for (int i = 0; i < 6; ++i) {
        const float flick = 0.7f + 0.3f * std::sin(time * (2.5f + 0.7f * static_cast<float>(i)) + static_cast<float>(i));
        Glow(glow, at(veins[i][0], veins[i][1]), R * 0.26f, kLava, (0.06f + 0.18f * core) * flick * ga);
    }
    // the burning trailing edge of each wing (points along the authored edge, through the same transform)
    const float edge[4][2] = {{-42.0f, -250.0f}, {-102.0f, -222.0f}, {-138.0f, -163.0f}, {-120.0f, -80.0f}};
    for (const WingPose& w : wings) {
        for (int j = 0; j < 4; ++j) {
            const float y = edge[j][1] * w.span * (w.mirror ? -1.0f : 1.0f);
            const Vector2 q = Add(w.base, Rotate({edge[j][0] * w.chord * unit, y * unit}, w.angle));
            const float flick = 0.7f + 0.3f * std::sin(time * 7.0f + static_cast<float>(j) * 1.9f);
            Glow(glow, q, R * (0.28f + 0.1f * Clamp(spread, 0.0f, 1.0f)), kLava, (0.16f + 0.14f * core) * flick * ga);
        }
    }
    const Color eyes = rage ? kHot : kGold;
    for (float sd : {-1.0f, 1.0f}) Glow(glow, onHead(66.0f, 21.0f * sd), R * 0.12f, eyes, (0.55f + 0.35f * core) * ga);
    Glow(glow, onHead(134.0f, 0.0f), R * (0.12f + 0.3f * p.breath), kLava, (0.15f + 0.65f * p.breath) * ga);
    Glow(glow, onHead(134.0f, 0.0f), R * (0.05f + 0.14f * p.breath), kHot, 0.6f * p.breath * ga);
    if (u.hitFlash > 0.0f) {
        const Color f = gfx::WithAlpha(Color{150, 110, 90, 255}, 0.7f * u.hitFlash * ga);
        DrawSpriteEx(assets_->Get(infernal_.body), o, R, deg, f, 1.0f, breathe);
        DrawSpriteEx(assets_->Get(infernal_.head), neck, R, headAngle * kRadToDeg, f, jaw, jaw);
    }
    EndBlendMode();
    if (b.exposed > 0.0f) {  // "hit me now": rings close on the core
        for (int i = 0; i < 2; ++i) {
            const float k = std::fmod(time * 0.9f + 0.5f * static_cast<float>(i), 1.0f);
            const float r = R * (0.75f - 0.5f * k);
            DrawRing(coreAt, r - 5.0f, r, 0.0f, 360.0f, 56, gfx::WithAlpha(kHot, 0.85f * k));
        }
    }
}

}  // namespace elymon
