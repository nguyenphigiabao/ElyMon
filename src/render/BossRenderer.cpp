// Phase 4G drawing of the biome bosses: shrine, arena, telegraphs, bodies, flying pieces. Reads state only.
// Member functions of WorldRenderer, kept in their own file for readability.
#include <algorithm>
#include <cmath>
#include <string>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/BossArt.h"
#include "gfx/Palette.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "systems/BossSystem.h"
#include "ui/UI.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kWarn{240, 82, 58, 255};
constexpr Color kWarnLight{255, 190, 120, 255};
constexpr Color kSpiritGlow{150, 255, 120, 255};
constexpr Color kAmberGlow{255, 190, 80, 255};

float Hash(float n) {
    const float s = std::sin(n * 127.1f) * 43758.5453f;
    return s - std::floor(s);
}

float PopOut(float t) {  // 0..1, slight overshoot
    const float u = Clamp(t, 0.0f, 1.0f) - 1.0f;
    return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}

Color Tinted(Color c, float alpha) {
    c.a = static_cast<unsigned char>(Clamp(static_cast<float>(c.a) * alpha, 0.0f, 255.0f));
    return c;
}

// Shared body look: tint by hard crowd control, how far the body is faded / sunk.
struct BossBody {
    Color tint = WHITE;
    float alpha = 1.0f;
    float scale = 1.0f;
    Vector2 jitter{0.0f, 0.0f};
};

BossBody BodyLook(const Boss& b, const Unit& u, float time) {
    BossBody k;
    if (u.status.Has(StatusType::Petrify)) k.tint = Color{176, 172, 164, 255};
    else if (u.status.Has(StatusType::Freeze)) k.tint = Color{176, 214, 255, 255};
    if (b.state == BossState::Dying) {
        const float t = Clamp(b.stateTime / std::max(0.1f, b.stateLength), 0.0f, 1.0f);
        const unsigned char v = static_cast<unsigned char>(255.0f - 110.0f * t);
        k.tint = Color{v, v, v, 255};
        k.alpha = Clamp((1.0f - t) / 0.22f, 0.0f, 1.0f);
        k.scale = 1.0f - 0.06f * t;
    }
    const float s = b.pose.shake * 4.0f;
    k.jitter = {std::sin(time * 71.0f) * s, std::cos(time * 83.0f) * s};
    return k;
}
}  // namespace

void WorldRenderer::InitBossArt(const AssetManager& assets) {
    auto find = [&](const char* set, const char* part) {
        const std::string id = BossSpriteId(set, part);
        return assets.Has(id) ? assets.Find(id) : kInvalidSprite;
    };
    boar_ = {find("brambleback", "body"), find("brambleback", "mane"), find("brambleback", "head"),
             find("brambleback", "ear"),  find("brambleback", "hoof"), find("brambleback", "tail")};
    treant_ = {find("ancient_treant", "body"),   find("ancient_treant", "core"), find("ancient_treant", "pad"),
               find("ancient_treant", "arm"),    find("ancient_treant", "fist"), find("ancient_treant", "head"),
               find("ancient_treant", "antler"), find("ancient_treant", "root"), find("ancient_treant", "node"),
               find("ancient_treant", "node_broken")};
    bossBramble_ = find("verdant", "bramble");
    bossSpike_ = find("verdant", "root_spike");
    bossLog_ = find("verdant", "log");
    bossLeaf_ = find("verdant", "leaf_blade");
    bossShrine_ = find("verdant", "shrine");
}

// A root breaking out of the ground (drawn upright, never rotated). k = 0 hidden .. 1 fully out.
void WorldRenderer::DrawRootSpike(Vector2 at, float size, float k, float seed, float alpha) {
    if (k <= 0.02f || alpha <= 0.01f) return;
    const Sprite& s = assets_->Get(bossSpike_);
    const float lean = (Hash(seed) - 0.5f) * 14.0f;
    DrawShadow({at.x + 4.0f, at.y + 4.0f}, size * 0.55f, 0.3f * alpha);
    DrawSpriteEx(s, at, size, lean, Tinted(WHITE, alpha), 0.7f + 0.3f * k, k, false);
}

// Ground layer: shrine, arena ring, bramble patches and every attack telegraph.
void WorldRenderer::DrawBossGround(const GameSession& session, const World& world, float time) {
    const BossSystem& bosses = session.Bosses();
    if (!bosses.Enabled()) return;
    const Terrain& terrain = world.GetTerrain();
    // Shrines: where a Main Boss is called. They belong to their biome and fade with it.
    const auto& defs = bosses.Database()->Bosses();
    for (std::size_t i = 0; i < defs.size(); ++i) {
        Vector2 at;
        if (defs[i].tier != BossTier::Main || !bosses.Shrine(world, defs[i].biome, at)) continue;
        if (!CheckCollisionCircleRec(at, 260.0f, view_)) continue;
        bool awake = false;
        for (const Boss& b : bosses.Bosses()) awake = awake || b.def == static_cast<int>(i);
        const float fade = Clamp(terrain.BiomeWeight(at, defs[i].biome) * 1.4f - 0.2f, 0.0f, 1.0f);
        if (fade <= 0.02f) continue;
        DrawShadow({at.x + 8.0f, at.y + 14.0f}, 190.0f, 0.3f * fade);
        DrawSprite(assets_->Get(bossShrine_), at, 160.0f, 0.0f, Tinted(awake ? Color{170, 170, 160, 255} : WHITE, fade));
        if (!awake) {
            const float pulse = 0.5f + 0.5f * std::sin(time * 1.8f);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), at, 120.0f + 14.0f * pulse, 0.0f,
                       gfx::WithAlpha(kSpiritGlow, (0.16f + 0.16f * pulse) * fade));
            EndBlendMode();
        }
    }

    // Arena: a ring of roots closes around a Main Boss fight.
    for (const Boss& b : bosses.Bosses()) {
        const BossDef* d = bosses.DefOf(b);
        if (d == nullptr || d->tier != BossTier::Main) continue;
        float grow = 1.0f;
        if (b.state == BossState::Emerge) grow = Clamp(b.stateTime / 1.6f, 0.0f, 1.0f);
        if (b.state == BossState::Dying) grow = Clamp((b.stateLength - b.stateTime) / 1.2f, 0.0f, 1.0f);
        const float r = bosses.ArenaRadius();
        DrawRing(b.home, r - 7.0f, r + 7.0f, 0.0f, 360.0f, 120, gfx::WithAlpha(Color{66, 48, 34, 255}, 0.45f * grow));
        DrawRing(b.home, r - 2.5f, r + 2.5f, 0.0f, 360.0f, 120,
                 gfx::WithAlpha(kSpiritGlow, (0.35f + 0.12f * std::sin(time * 2.4f)) * grow));
        const int n = 84;
        for (int i = 0; i < n; ++i) {
            const float fi = static_cast<float>(i);
            const Vector2 p = Add(b.home, Scale(FromAngle(kTau * fi / static_cast<float>(n)), r + (Hash(fi * 3.7f) - 0.5f) * 34.0f));
            if (!CheckCollisionCircleRec(p, 70.0f, view_) || terrain.Free(p) < 4.0f) continue;
            const float k = PopOut(grow * 1.8f - 0.8f * Hash(fi));
            DrawRootSpike(p, 44.0f + 22.0f * Hash(fi * 1.3f), k, fi, 1.0f);
        }
    }

    // Brambles left by a charge.
    for (const BossPatch& p : bosses.Patches()) {
        if (!CheckCollisionCircleRec(p.position, p.radius * 1.4f, view_)) continue;
        const float k = PopOut(p.age / 0.25f);
        const float fade = Clamp((p.life - p.age) / 0.7f, 0.0f, 1.0f);
        DrawShadow(p.position, p.radius * 1.15f * k, 0.5f * fade);
        DrawSprite(assets_->Get(bossBramble_), p.position, p.radius * 1.22f * k * (0.9f + 0.1f * fade), p.rotation * kRadToDeg,
                   Tinted(WHITE, fade));
    }

    for (const BossStrike& s : bosses.Strikes()) DrawBossStrike(s, time);
}

void WorldRenderer::DrawBossStrike(const BossStrike& s, float time) {
    const float reach = std::max(s.radius, s.length) + 120.0f;
    if (!s.live || !CheckCollisionCircleRec(s.position, reach, view_)) return;
    if (!s.fired) {
        if (s.quiet) return;
        const float t = Clamp(1.0f - s.delay / std::max(0.01f, s.delayTotal), 0.0f, 1.0f);
        const float pulse = 0.78f + 0.22f * std::sin(time * 20.0f);
        float in = Clamp((s.delayTotal - s.delay) / 0.15f, 0.0f, 1.0f);
        // Of several rings in a row, the next one to fire is the brightest.
        const float order = s.shape == StrikeShape::Ring ? 1.0f - 0.6f * Clamp((s.delay - 0.6f) / 0.9f, 0.0f, 1.0f) : 1.0f;
        in *= order;
        const float edge = (0.55f + 0.4f * t) * pulse * in;
        switch (s.shape) {
            case StrikeShape::Circle: {
                DrawCircleV(s.position, s.radius, gfx::WithAlpha(kWarn, (0.14f + 0.08f * t) * in));
                DrawCircleV(s.position, s.radius * t, gfx::WithAlpha(kWarn, 0.24f * in));
                DrawRing(s.position, s.radius - 5.0f, s.radius, 0.0f, 360.0f, 64, gfx::WithAlpha(kWarn, edge));
                DrawRing(s.position, s.radius - 8.0f, s.radius - 5.0f, 0.0f, 360.0f, 64, gfx::WithAlpha(kWarnLight, edge * 0.6f));
                if (s.look == StrikeLook::RootSpike || s.look == StrikeLook::Grasp) {  // soil heaves where roots come up
                    for (int i = 0; i < 6; ++i) {
                        const float a = s.seed + kTau * static_cast<float>(i) / 6.0f;
                        const Vector2 q = Add(s.position, Scale(FromAngle(a), s.radius * 0.55f));
                        DrawLineEx(s.position, Add(q, {0.0f, 3.0f * std::sin(time * 30.0f + a)}), 3.0f + 3.0f * t,
                                   gfx::WithAlpha(Color{62, 44, 30, 255}, 0.55f * t * in));
                    }
                }
                break;
            }
            case StrikeShape::Cone: {
                const float a0 = (s.angle - s.spread * 0.5f) * kRadToDeg, a1 = (s.angle + s.spread * 0.5f) * kRadToDeg;
                DrawRing(s.position, s.inner, s.radius, a0, a1, 48, gfx::WithAlpha(kWarn, (0.14f + 0.08f * t) * in));
                DrawRing(s.position, s.inner, s.inner + (s.radius - s.inner) * t, a0, a1, 48, gfx::WithAlpha(kWarn, 0.24f * in));
                DrawRing(s.position, s.radius - 5.0f, s.radius, a0, a1, 48, gfx::WithAlpha(kWarn, edge));
                for (float a : {s.angle - s.spread * 0.5f, s.angle + s.spread * 0.5f}) {
                    DrawLineEx(Add(s.position, Scale(FromAngle(a), s.inner)), Add(s.position, Scale(FromAngle(a), s.radius)), 4.0f,
                               gfx::WithAlpha(kWarn, edge));
                }
                break;
            }
            case StrikeShape::Ring: {
                DrawRing(s.position, s.inner, s.radius, 0.0f, 360.0f, 96, gfx::WithAlpha(kWarn, (0.14f + 0.08f * t) * in));
                DrawRing(s.position, s.inner, s.inner + (s.radius - s.inner) * t, 0.0f, 360.0f, 96, gfx::WithAlpha(kWarn, 0.2f * in));
                DrawRing(s.position, s.radius - 4.0f, s.radius, 0.0f, 360.0f, 96, gfx::WithAlpha(kWarn, edge));
                DrawRing(s.position, s.inner, s.inner + 4.0f, 0.0f, 360.0f, 96, gfx::WithAlpha(kWarn, edge));
                break;
            }
            case StrikeShape::Lane: {
                const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
                const float deg = s.angle * kRadToDeg;
                DrawRectanglePro({s.position.x, s.position.y, s.length, s.half * 2.0f}, {0.0f, s.half}, deg,
                                 gfx::WithAlpha(kWarn, (0.14f + 0.08f * t) * in));
                DrawRectanglePro({s.position.x, s.position.y, s.length * t, s.half * 2.0f}, {0.0f, s.half}, deg,
                                 gfx::WithAlpha(kWarn, 0.2f * in));
                for (float side : {-1.0f, 1.0f}) {
                    const Vector2 a = Add(s.position, Scale(n, s.half * side));
                    DrawLineEx(a, Add(a, Scale(f, s.length)), 5.0f, gfx::WithAlpha(kWarn, edge));
                }
                const Vector2 end = Add(s.position, Scale(f, s.length));
                DrawLineEx(Add(end, Scale(n, s.half)), Sub(end, Scale(n, s.half)), 5.0f, gfx::WithAlpha(kWarn, edge));
                // Chevrons run towards the far end.
                for (float x = std::fmod(time * 260.0f, 130.0f); x < s.length - 40.0f; x += 130.0f) {
                    const Vector2 tip = Add(s.position, Scale(f, x + 40.0f));
                    const float a = 0.5f * in * Clamp(x / 120.0f, 0.0f, 1.0f);
                    for (float side : {-1.0f, 1.0f}) {
                        DrawLineEx(tip, Add(Sub(tip, Scale(f, 34.0f)), Scale(n, s.half * 0.42f * side)), 8.0f, gfx::WithAlpha(kWarnLight, a));
                    }
                }
                break;
            }
        }
        return;
    }
    // Roots standing after the hit.
    if (s.linger <= 0.0f) return;
    const float age = -s.delay;
    const float k = PopOut(age / 0.14f) * Clamp((s.linger - age) / 0.22f, 0.0f, 1.0f);
    if (s.look == StrikeLook::RootSpike) {
        for (int i = 0; i < 4; ++i) {  // far ones first, the big one in front
            const float a = s.seed * 6.0f + kTau * static_cast<float>(i) / 4.0f;
            const Vector2 q = Add(s.position, {std::cos(a) * s.radius * 0.55f, std::sin(a) * s.radius * 0.36f - s.radius * 0.12f});
            DrawRootSpike(q, s.radius * 0.62f, k, s.seed + static_cast<float>(i), 1.0f);
        }
        DrawRootSpike({s.position.x, s.position.y + s.radius * 0.22f}, s.radius * 0.98f, k, s.seed + 9.0f, 1.0f);
    } else if (s.look == StrikeLook::Grasp) {
        for (int i = 0; i < 9; ++i) {
            const float a = -kPi * 0.5f + kTau * static_cast<float>((i * 2) % 9) / 9.0f;
            const Vector2 q = Add(s.position, {std::cos(a) * s.radius * 0.78f, std::sin(a) * s.radius * 0.6f});
            DrawRootSpike(q, s.radius * 0.62f, k, s.seed + static_cast<float>(i), 1.0f);
        }
    } else if (s.look == StrikeLook::RootRing) {
        const float mid = (s.radius + s.inner) * 0.5f;
        const int n = std::max(8, static_cast<int>(mid * kTau / 92.0f));
        for (int i = 0; i < n; ++i) {
            const float fi = static_cast<float>(i);
            const float at = mid + (Hash(fi + s.seed) - 0.5f) * (s.radius - s.inner) * 0.5f;
            const Vector2 q = Add(s.position, Scale(FromAngle(kTau * fi / static_cast<float>(n)), at));
            if (CheckCollisionCircleRec(q, 90.0f, view_)) DrawRootSpike(q, 62.0f + 20.0f * Hash(fi), k, fi + s.seed, 1.0f);
        }
    }
}

void WorldRenderer::DrawBosses(const GameSession& session, float time) {
    const BossSystem& bosses = session.Bosses();
    for (const Boss& b : bosses.Bosses()) {
        const BossDef* d = bosses.DefOf(b);
        const Unit* u = session.Units().Get(b.unit);
        if (d == nullptr || u == nullptr) continue;
        if (view_.width > 0.0f && !CheckCollisionCircleRec(u->position, d->artRadius * 3.0f, view_)) continue;
        if (d->id == "ancient_treant") DrawTreant(b, *d, *u, session, time);
        else DrawBrambleback(b, *d, *u, time);
        if (u->alive) DrawStatusVisuals(u->status, u->position, u->radius, time, u->iceChillVisual > 0.0f);
    }
}

void WorldRenderer::DrawBrambleback(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    const BossBody look = BodyLook(b, u, time);
    const float R = d.artRadius * look.scale * (1.0f - 0.04f * p.crouch);
    const float unit = R / 120.0f;  // one SVG unit
    const float facing = u.facing + p.lean + 0.035f * std::sin(p.walk * 2.0f) * p.moving;
    const float deg = facing * kRadToDeg;
    const Vector2 o = Add(u.position, look.jitter);
    const float bob = std::fabs(std::sin(p.walk * 2.0f)) * 5.0f * p.moving;
    auto at = [&](float x, float y) {
        const Vector2 r = Rotate({x * unit, y * unit}, facing);
        return Vector2{o.x + r.x, o.y + r.y - bob};
    };
    const Color tint = Tinted(look.tint, look.alpha);
    DrawShadow({u.position.x + 10.0f, u.position.y + 16.0f}, R * 1.42f, 0.36f * look.alpha);
    DrawShadow(Add(u.position, Add(Scale(FromAngle(facing), R * 0.75f), {8.0f, 14.0f})), R * 0.85f, 0.28f * look.alpha);

    // Hooves trot in diagonal pairs.
    const Sprite& hoof = assets_->Get(boar_.hoof);
    const float feet[4][2] = {{34.0f, -70.0f}, {34.0f, 70.0f}, {-92.0f, -76.0f}, {-92.0f, 76.0f}};
    for (int i = 0; i < 4; ++i) {
        const float swing = std::sin(p.walk * 2.0f + ((i == 0 || i == 3) ? 0.0f : kPi)) * 26.0f * p.moving;
        const Vector2 r = Rotate({(feet[i][0] + swing) * unit, feet[i][1] * unit}, facing);
        DrawSpriteEx(hoof, Add(o, r), R, deg, tint, 1.0f, 1.0f, feet[i][1] > 0.0f);
    }
    const float wag = std::sin(time * (2.4f + 5.0f * p.moving)) * 14.0f;
    DrawSprite(assets_->Get(boar_.tail), at(-150.0f, 0.0f), R, deg + wag, tint);
    const float breathe = 1.0f + 0.012f * std::sin(time * 2.2f);
    const float squashX = 1.0f - 0.03f * p.crouch, squashY = (1.0f + 0.05f * p.crouch) * breathe;
    DrawSpriteEx(assets_->Get(boar_.body), at(0.0f, 0.0f), R, deg, tint, squashX, squashY);
    const float headAngle = facing + p.head;
    const float headDeg = headAngle * kRadToDeg;
    const Vector2 neck = at(44.0f + p.headReach * 120.0f - 10.0f * p.crouch, 0.0f);
    auto onHead = [&](float x, float y) { return Add(neck, Rotate({(x - 14.0f) * unit, y * unit}, headAngle)); };
    DrawSprite(assets_->Get(boar_.head), neck, R, headDeg, tint);
    const float flick = std::sin(time * 3.1f) * 5.0f + 10.0f * p.roar;
    DrawSpriteEx(assets_->Get(boar_.ear), onHead(26.0f, -46.0f), R, headDeg - 128.0f + flick, tint, 1.0f, 1.0f, false);
    DrawSpriteEx(assets_->Get(boar_.ear), onHead(26.0f, 46.0f), R, headDeg + 128.0f - flick, tint, 1.0f, 1.0f, true);
    // The thorn collar lies over the neck and frames the head.
    const float bristle = 1.0f + 0.05f * p.roar + 0.02f * std::sin(time * 34.0f) * p.shake + (b.enraged ? 0.03f : 0.0f);
    DrawSpriteEx(assets_->Get(boar_.mane), at(0.0f, 0.0f), R, deg + 1.2f * std::sin(time * 1.7f), tint, bristle, bristle * breathe);

    BeginBlendMode(BLEND_ADDITIVE);
    const Color glow = b.enraged ? Color{220, 255, 90, 255} : kSpiritGlow;
    DrawSprite(assets_->Get(softGlow_), at(-40.0f, 0.0f), R * 0.9f, 0.0f, gfx::WithAlpha(glow, 0.2f * p.core * look.alpha));
    for (float s : {-1.0f, 1.0f}) {
        DrawSprite(assets_->Get(softGlow_), onHead(84.0f, 25.0f * s), R * 0.14f, 0.0f, gfx::WithAlpha(glow, (0.45f + 0.35f * p.core) * look.alpha));
    }
    if (u.hitFlash > 0.0f) {
        const Color f = gfx::WithAlpha(Color{120, 120, 110, 255}, 0.75f * u.hitFlash * look.alpha);
        DrawSpriteEx(assets_->Get(boar_.body), at(0.0f, 0.0f), R, deg, f, squashX, squashY);
        DrawSprite(assets_->Get(boar_.head), neck, R, headDeg, f);
    }
    EndBlendMode();

    if (b.state == BossState::Stagger) {  // dazed: leaves and stars circle the head
        for (int i = 0; i < 5; ++i) {
            const float a = time * 4.0f + kTau * static_cast<float>(i) / 5.0f;
            const Vector2 q = Add(onHead(70.0f, 0.0f), {std::cos(a) * R * 0.55f, std::sin(a) * R * 0.22f - R * 0.55f});
            gfx::FillCircleOutlined(q, 8.0f, 2.5f, i % 2 == 0 ? Color{255, 222, 110, 255} : Color{170, 232, 96, 255}, palette::kInk);
        }
    }
}

void WorldRenderer::DrawTreant(const Boss& b, const BossDef& d, const Unit& u, const GameSession& session, float time) {
    const BossPose& p = b.pose;
    BossBody look = BodyLook(b, u, time);
    if (b.state == BossState::Emerge) {
        look.alpha = Clamp(b.stateTime / 0.35f, 0.0f, 1.0f);
        look.scale = 0.35f + 0.65f * PopOut(b.stateTime / 1.5f);
    }
    const float R = d.artRadius * look.scale * (1.0f - 0.03f * p.crouch);
    const float unit = R / 120.0f;
    const float facing = u.facing + p.lean + 0.03f * std::sin(p.walk * 1.5f) * p.moving;
    const float deg = facing * kRadToDeg;
    const Vector2 o = Add(u.position, look.jitter);
    auto at = [&](float x, float y) { return Add(o, Rotate({x * unit, y * unit}, facing)); };
    const Color tint = Tinted(look.tint, look.alpha);
    DrawShadow({u.position.x + 16.0f, u.position.y + 24.0f}, R * 1.55f, 0.4f * look.alpha);

    // Root legs creep one after another.
    const float legs[6] = {0.87f, 1.75f, 2.7f, -0.87f, -1.75f, -2.7f};
    for (int i = 0; i < 6; ++i) {
        const float ph = p.walk * 2.4f + static_cast<float>(i) * 2.1f;
        const float a = legs[i] + 0.16f * std::sin(ph) * p.moving + 0.03f * std::sin(time * 1.3f + static_cast<float>(i));
        const float stretch = 0.92f + 0.12f * std::cos(ph) * p.moving;
        const Vector2 from = at(std::cos(a) * 62.0f, std::sin(a) * 62.0f);
        DrawSpriteEx(assets_->Get(treant_.root), from, R, (facing + a) * kRadToDeg, tint, stretch, 1.0f, legs[i] > 0.0f);
    }

    // Arms: shoulder -> fist (RestFist in VerdantBosses.cpp). A lifted fist is drawn bigger, its shadow further away.
    for (int i = 0; i < 2; ++i) {
        const std::size_t k = static_cast<std::size_t>(i);
        const float side = i == 0 ? -1.0f : 1.0f;
        const Vector2 shoulder{4.0f, side * 112.0f};
        const Vector2 rest = Sub(Vector2{96.0f, side * 154.0f}, shoulder);
        const float ang = std::atan2(rest.y, rest.x) + p.armAngle[k];
        const float len = Length(rest) * std::max(0.3f, 1.0f + p.armReach[k]);
        const float lift = p.armLift[k];
        const float grow = 1.0f + 0.2f * lift;
        const Vector2 end = Add(shoulder, Scale(FromAngle(ang), len));
        const Vector2 fist = at(end.x, end.y);
        const Vector2 raised{fist.x, fist.y - 46.0f * lift};
        DrawShadow({fist.x + 10.0f + 22.0f * lift, fist.y + 16.0f + 30.0f * lift}, R * 0.46f * grow, 0.34f * look.alpha);
        const Vector2 s = at(shoulder.x, shoulder.y);
        const Vector2 along = Sub(raised, s);
        const float armDeg = std::atan2(along.y, along.x) * kRadToDeg;
        DrawSpriteEx(assets_->Get(treant_.arm), s, R, armDeg, tint, Length(along) / (126.0f * unit), 0.95f + 0.1f * lift, side > 0.0f);
        DrawSpriteEx(assets_->Get(treant_.fist), raised, R, armDeg, tint, grow, grow, side > 0.0f);
    }

    const float breathe = 1.0f + 0.012f * std::sin(time * 1.5f);
    DrawSpriteEx(assets_->Get(treant_.body), o, R, deg, tint, 1.0f, breathe);
    // Heartwood spiral: brighter with rage, blazing while exposed.
    const float coreScale = 1.0f + 0.06f * std::sin(time * (b.exposed > 0.0f ? 9.0f : 3.0f)) + (b.exposed > 0.0f ? 0.4f : 0.0f);
    DrawSpriteEx(assets_->Get(treant_.core), at(-6.0f, 0.0f), R, deg, tint, coreScale, coreScale);
    const float sway = 2.0f * std::sin(time * 1.2f) + 5.0f * p.roar;
    DrawSpriteEx(assets_->Get(treant_.pad), at(-6.0f, -104.0f), R, deg - sway, tint, 1.0f, 1.0f, false);
    DrawSpriteEx(assets_->Get(treant_.pad), at(-6.0f, 104.0f), R, deg + sway, tint, 1.0f, 1.0f, true);

    // Resin nodes: the weak points.
    for (std::size_t i = 0; i < b.nodes.size(); ++i) {
        const Unit* n = session.Units().Get(b.nodes[i]);
        const bool up = n != nullptr && n->alive && b.state != BossState::Dying;
        const Vector2 q = Add(o, Scale(Rotate(BossSystem::NodeOffset(static_cast<int>(i)), facing), R));
        const float pulse = up ? 1.0f + 0.05f * std::sin(time * 4.0f + static_cast<float>(i) * 2.0f) : 1.0f;
        DrawSpriteEx(assets_->Get(up ? treant_.node : treant_.nodeBroken), q, R, deg, tint, pulse, pulse);
        if (up) {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), q, R * 0.34f * pulse, 0.0f, gfx::WithAlpha(kAmberGlow, (0.3f + 0.5f * n->hitFlash) * look.alpha));
            EndBlendMode();
        }
    }

    // Skull mask with its antlers.
    const float headAngle = facing + p.head;
    const float headDeg = headAngle * kRadToDeg;
    const Vector2 neck = at(62.0f + p.headReach * 120.0f, 0.0f);
    auto onHead = [&](float x, float y) { return Add(neck, Rotate({(x + 10.0f) * unit, y * unit}, headAngle)); };
    const float antlerSway = 1.2f * std::sin(time * 1.1f) + 4.0f * p.roar;
    DrawSpriteEx(assets_->Get(treant_.antler), onHead(-8.0f, -34.0f), R, headDeg - antlerSway, tint, 1.0f, 1.0f, false);
    DrawSpriteEx(assets_->Get(treant_.antler), onHead(-8.0f, 34.0f), R, headDeg + antlerSway, tint, 1.0f, 1.0f, true);
    DrawSprite(assets_->Get(treant_.head), neck, R, headDeg, tint);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), at(-6.0f, 0.0f), R * (0.42f + 0.3f * p.core), 0.0f,
               gfx::WithAlpha(kSpiritGlow, (0.22f + 0.34f * p.core) * look.alpha));
    const Color eyes = b.phase >= 3 ? Color{230, 255, 90, 255} : kSpiritGlow;
    for (float s : {-1.0f, 1.0f}) {
        DrawSprite(assets_->Get(softGlow_), onHead(34.0f, 26.0f * s), R * 0.16f, 0.0f, gfx::WithAlpha(eyes, (0.4f + 0.4f * p.core) * look.alpha));
    }
    if (u.hitFlash > 0.0f) {
        const Color f = gfx::WithAlpha(Color{110, 110, 96, 255}, 0.7f * u.hitFlash * look.alpha);
        DrawSpriteEx(assets_->Get(treant_.body), o, R, deg, f, 1.0f, breathe);
        DrawSprite(assets_->Get(treant_.head), neck, R, headDeg, f);
    }
    EndBlendMode();
    if (b.exposed > 0.0f) {  // "hit me now": rings close on the heart
        const Vector2 c = at(-6.0f, 0.0f);
        for (int i = 0; i < 2; ++i) {
            const float t = std::fmod(time * 0.9f + 0.5f * static_cast<float>(i), 1.0f);
            const float r = R * (0.9f - 0.6f * t);
            DrawRing(c, r - 4.0f, r, 0.0f, 360.0f, 56, gfx::WithAlpha(Color{214, 255, 140, 255}, 0.75f * t));
        }
    }
}

void WorldRenderer::DrawBossShots(const GameSession& session, float time) {
    for (const BossShot& s : session.Bosses().Shots()) {
        if (s.age < 0.0f || !CheckCollisionCircleRec(s.position, 260.0f, view_)) continue;
        if (s.look == BossShot::Look::Log) {
            const float t = Clamp(s.age / s.life, 0.0f, 1.0f);
            const float height = std::sin(kPi * t) * 190.0f;
            const float grow = 1.0f + 0.35f * std::sin(kPi * t);
            DrawShadow({s.position.x + 6.0f, s.position.y + 8.0f}, 70.0f, 0.2f + 0.15f * t);
            DrawSprite(assets_->Get(bossLog_), {s.position.x, s.position.y - height}, 78.0f * grow, s.spin * s.age * kRadToDeg, WHITE);
            continue;
        }
        const float a = std::atan2(s.velocity.y, s.velocity.x);
        const Vector2 f = FromAngle(a), n{-f.y, f.x};
        const float out = Clamp((s.life - s.age) / 0.2f, 0.0f, 1.0f);
        DrawShadow({s.position.x + 4.0f, s.position.y + 12.0f}, s.radius * 1.1f, 0.22f * out);
        if (s.look == BossShot::Look::Leaf) {
            DrawLineEx(Sub(s.position, Scale(f, s.radius * 3.2f)), s.position, s.radius * 0.5f,
                       gfx::WithAlpha(Color{190, 255, 130, 255}, 0.28f * out));
            DrawSpriteEx(assets_->Get(bossLeaf_), s.position, s.radius * 2.5f, a * kRadToDeg, Tinted(WHITE, out), 1.0f,
                         0.8f + 0.2f * std::sin(time * 22.0f + s.spin));
        } else {  // thorn quill: inked spike with a green tip
            const Vector2 tip = Add(s.position, Scale(f, s.radius * 1.9f)), back = Sub(s.position, Scale(f, s.radius * 1.4f));
            const float w = s.radius * 0.62f;
            gfx::FillTriangle(Add(tip, Scale(f, 5.0f)), Add(back, Scale(n, w + 3.0f)), Sub(back, Scale(n, w + 3.0f)), Tinted(palette::kInk, out));
            gfx::FillTriangle(tip, Add(back, Scale(n, w)), Sub(back, Scale(n, w)), Tinted(Color{150, 106, 62, 255}, out));
            gfx::FillTriangle(tip, Add(s.position, Scale(n, s.radius * 0.3f)), Sub(s.position, Scale(n, s.radius * 0.3f)), Tinted(Color{206, 240, 120, 255}, out));
            DrawLineEx(Sub(back, Scale(f, s.radius * 1.6f)), back, 3.0f, gfx::WithAlpha(Color{220, 255, 170, 255}, 0.35f * out));
        }
    }
}

// Small bars over the living weak points (the boss itself has its bar on the HUD).
void WorldRenderer::DrawBossBars(const GameSession& session, const Font* font) {
    for (const Boss& b : session.Bosses().Bosses()) {
        const BossDef* d = session.Bosses().DefOf(b);
        if (d == nullptr || b.state == BossState::Dying || b.state == BossState::Emerge) continue;
        for (int id : b.nodes) {
            const Unit* n = session.Units().Get(id);
            if (n == nullptr || !n->alive) continue;
            const Vector2 c{n->position.x, n->position.y - n->radius - 14.0f};
            DrawRectangleRounded({c.x - 34.0f, c.y - 5.0f, 68.0f, 10.0f}, 1.0f, 8, Color{24, 18, 12, 220});
            DrawRectangleRounded({c.x - 32.0f, c.y - 3.0f, std::max(1.0f, 64.0f * n->hp / n->maxHp), 6.0f}, 1.0f, 8, Color{255, 190, 80, 255});
        }
        const Unit* u = session.Units().Get(b.unit);
        if (u != nullptr && font != nullptr && b.state == BossState::Stagger) {
            ui::DrawTextCentered(*font, d->nodes > 0 ? "EXPOSED!" : "DAZED!", {u->position.x, u->position.y - d->artRadius * 1.5f}, 34.0f,
                                 Color{255, 226, 120, 255}, ui::theme::kOutline, 3.0f);
        }
    }
}

}  // namespace elymon
