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
constexpr Color kFrostGlow{150, 228, 255, 255};
constexpr Color kFrostCrack{120, 180, 230, 255};
constexpr Color kSporeGlow{196, 120, 255, 255};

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
    scorpion_ = {find("sandscar_scorpion", "body"), find("sandscar_scorpion", "leg"),
                 find("sandscar_scorpion", "claw"), find("sandscar_scorpion", "tail")};
    colossus_ = {find("thorn_colossus", "body"), find("thorn_colossus", "arm"), find("thorn_colossus", "foot"),
                 find("thorn_colossus", "mask"), find("thorn_colossus", "cactus"), find("thorn_colossus", "core")};
    dunesWake_ = find("dunes", "sand_wake");
    dunesAltar_ = find("dunes", "shrine");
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
    wolf_ = {find("rimefang", "body"), find("rimefang", "crest"), find("rimefang", "mane"), find("rimefang", "head"),
             find("rimefang", "ear"),  find("rimefang", "hoof"),  find("rimefang", "tail")};
    dragon_ = {find("frostwing_dragon", "body"), find("frostwing_dragon", "crest"), find("frostwing_dragon", "core"),
               find("frostwing_dragon", "neck"), find("frostwing_dragon", "head"),  find("frostwing_dragon", "wing"),
               find("frostwing_dragon", "tail"), find("frostwing_dragon", "tail_tip"), find("frostwing_dragon", "leg")};
    bossIceSpike_ = find("tundra", "ice_spike");
    bossFrost_ = find("tundra", "frost_patch");
    bossSnowball_ = find("tundra", "snowball");
    bossIcicle_ = find("tundra", "icicle");
    bossAltar_ = find("tundra", "shrine");
    dusk_ = {find("duskweaver", "body"), find("duskweaver", "crest"), find("duskweaver", "mane"), find("duskweaver", "head"),
             find("duskweaver", "ear"),  find("duskweaver", "hoof"),  find("duskweaver", "tail")};
    king_ = {find("mycelium_king", "cap"),  find("mycelium_king", "crown"),   find("mycelium_king", "gills"),
             find("mycelium_king", "face"), find("mycelium_king", "tendril"), find("mycelium_king", "base")};
    bossNest_ = find("shadow", "nest");
    bossNestBroken_ = find("shadow", "nest_broken");
    bossSporeling_ = find("shadow", "sporeling");
    bossPod_ = find("shadow", "spore_pod");
    bossShroom_ = find("shadow", "mushroom");
    bossFungalRing_ = find("shadow", "shrine");
    bossGloom_ = find("shadow", "gloom");
    bossCloud_ = find("shadow", "spore_cloud");
    bossWeb_ = find("shadow", "web");
}

// An ice spike bursting out of the ground (upright, never rotated). k = 0 hidden .. 1 fully out.
void WorldRenderer::DrawIceSpike(Vector2 at, float size, float k, float seed, float alpha) {
    if (k <= 0.02f || alpha <= 0.01f) return;
    const Sprite& s = assets_->Get(bossIceSpike_);
    const float lean = (Hash(seed) - 0.5f) * 16.0f;
    DrawShadow({at.x + 4.0f, at.y + 4.0f}, size * 0.5f, 0.25f * alpha);
    DrawSpriteEx(s, at, size, lean, Tinted(WHITE, alpha), 0.7f + 0.3f * k, k, Hash(seed * 1.7f) > 0.5f);
}

// A lumpy heap of snow, long along `facing`. Lumps merge into one shape: one ink pass under every lump, then
// the shaded fill, the lit top-left of each lump and a few glints. wobble = how much the lumps heave.
void WorldRenderer::DrawSnowHeap(Vector2 at, float facing, float size, float wobble, float time, float alpha) {
    if (size <= 2.0f || alpha <= 0.01f) return;
    constexpr float kLumps[8][3] = {{0.62f, 0.0f, 0.36f},  {0.3f, -0.34f, 0.4f}, {0.3f, 0.34f, 0.4f},   {0.0f, 0.0f, 0.56f},
                                    {-0.3f, -0.3f, 0.44f}, {-0.3f, 0.3f, 0.44f}, {-0.62f, 0.0f, 0.38f}, {0.05f, 0.0f, 0.42f}};
    Vector2 c[8];
    float r[8];
    for (int i = 0; i < 8; ++i) {
        const float fi = static_cast<float>(i);
        c[i] = Add(at, Rotate({kLumps[i][0] * size, kLumps[i][1] * size}, facing));
        r[i] = kLumps[i][2] * size * (1.0f + 0.07f * wobble * std::sin(time * 19.0f + fi * 1.9f));
    }
    DrawShadow({at.x + 6.0f, at.y + 10.0f}, size * 0.95f, 0.3f * alpha);
    const Color ink = gfx::WithAlpha(Color{27, 44, 74, 255}, alpha);
    for (int i = 0; i < 8; ++i) DrawCircleV(c[i], r[i] + 3.5f, ink);
    for (int i = 0; i < 8; ++i) DrawCircleV(c[i], r[i], gfx::WithAlpha(Color{190, 210, 234, 255}, alpha));
    for (int i = 0; i < 8; ++i) DrawCircleV({c[i].x - r[i] * 0.14f, c[i].y - r[i] * 0.16f}, r[i] * 0.82f, gfx::WithAlpha(Color{236, 244, 252, 255}, alpha));
    for (int i = 0; i < 8; i += 2) {
        DrawCircleV({c[i].x - r[i] * 0.36f, c[i].y - r[i] * 0.4f}, r[i] * 0.22f, gfx::WithAlpha(WHITE, 0.9f * alpha));
    }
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
        const bool ice = defs[i].biome == Biome::FrozenTundra;
        const bool dunes = defs[i].biome == Biome::GoldenDunes;
        const bool shadow = defs[i].biome == Biome::ShadowWoods;
        DrawShadow({at.x + 8.0f, at.y + 14.0f}, 190.0f, 0.3f * fade);
        DrawSprite(assets_->Get(dunes ? dunesAltar_ : ice ? bossAltar_ : shadow ? bossFungalRing_ : bossShrine_), at, 160.0f, 0.0f,
                   Tinted(awake ? Color{170, 170, 160, 255} : WHITE, fade));
        if (!awake) {
            const float pulse = 0.5f + 0.5f * std::sin(time * 1.8f);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), at, 120.0f + 14.0f * pulse, 0.0f,
                       gfx::WithAlpha(dunes ? kAmberGlow : ice ? kFrostGlow : shadow ? kSporeGlow : kSpiritGlow, (0.16f + 0.16f * pulse) * fade));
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
        const bool ice = d->biome == Biome::FrozenTundra;  // a ring of ice spikes instead of roots
        const bool dunes = d->biome == Biome::GoldenDunes;
        const bool shadow = d->biome == Biome::ShadowWoods;  // a ring of glowing mushrooms
        const Color rim = ice ? Color{40, 72, 112, 255} : shadow ? Color{48, 30, 78, 255} : Color{66, 48, 34, 255};
        DrawRing(b.home, r - 7.0f, r + 7.0f, 0.0f, 360.0f, 120, gfx::WithAlpha(rim, 0.45f * grow));
        DrawRing(b.home, r - 2.5f, r + 2.5f, 0.0f, 360.0f, 120,
                 gfx::WithAlpha(dunes ? kAmberGlow : ice ? kFrostGlow : shadow ? kSporeGlow : kSpiritGlow, (0.35f + 0.12f * std::sin(time * 2.4f)) * grow));
        const int n = dunes ? 44 : 84;
        for (int i = 0; i < n; ++i) {
            const float fi = static_cast<float>(i);
            const Vector2 p = Add(b.home, Scale(FromAngle(kTau * fi / static_cast<float>(n)), r + (Hash(fi * 3.7f) - 0.5f) * 34.0f));
            if (!CheckCollisionCircleRec(p, 70.0f, view_) || terrain.Free(p) < 4.0f) continue;
            const float k = PopOut(grow * 1.8f - 0.8f * Hash(fi));
            if (dunes) DrawSpriteEx(assets_->Get(colossus_.cactus), p, 42 + 22 * Hash(fi), 8 * std::sin(fi), WHITE, k, k);
            else if (ice) DrawIceSpike(p, 40.0f + 22.0f * Hash(fi * 1.3f), k, fi, 1.0f);
            else if (shadow) DrawGlowShroom(p, 96.0f + 60.0f * Hash(fi * 1.3f), k, fi, 1.0f, time);
            else DrawRootSpike(p, 44.0f + 22.0f * Hash(fi * 1.3f), k, fi, 1.0f);
        }
    }

    // Brambles left by a charge.
    for (const BossPatch& p : bosses.Patches()) {
        if (!CheckCollisionCircleRec(p.position, p.radius * 1.4f, view_)) continue;
        const float k = PopOut(p.age / 0.25f);
        const float fade = Clamp((p.life - p.age) / 0.7f, 0.0f, 1.0f);
        if (p.look == BossPatch::Look::Gloom) {  // a pool of shadow on the ground
            DrawSprite(assets_->Get(bossGloom_), p.position, p.radius * 1.2f * k, p.rotation * kRadToDeg + time * 6.0f, Tinted(WHITE, 0.85f * fade));
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), p.position, p.radius * 0.7f, 0.0f,
                       gfx::WithAlpha(kSporeGlow, (0.05f + 0.04f * std::sin(time * 2.0f + p.rotation)) * fade));
            EndBlendMode();
            continue;
        }
        if (p.look == BossPatch::Look::Spores) {  // a drifting cloud of toxic spores
            const float breath = 1.0f + 0.05f * std::sin(time * 2.2f + p.rotation);
            DrawSprite(assets_->Get(bossCloud_), p.position, p.radius * 1.2f * k * breath, p.rotation * kRadToDeg + time * 9.0f,
                       Tinted(WHITE, 0.7f * fade));
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 0; i < 4; ++i) {  // glowing motes drifting up through it
                const float fi = static_cast<float>(i);
                const float t = std::fmod(time * 0.5f + fi * 0.25f + p.rotation, 1.0f);
                const Vector2 q{p.position.x + std::cos(fi * 2.4f + p.rotation) * p.radius * 0.6f, p.position.y + p.radius * (0.4f - 0.9f * t)};
                DrawSprite(assets_->Get(softGlow_), q, 16.0f, 0.0f, gfx::WithAlpha(Color{200, 255, 140, 255}, 0.5f * std::sin(kPi * t) * fade));
            }
            EndBlendMode();
            continue;
        }
        if (p.look == BossPatch::Look::Frost) {  // a flat slick of ice, glinting
            DrawSprite(assets_->Get(bossFrost_), p.position, p.radius * 1.1f * k, p.rotation * kRadToDeg, Tinted(WHITE, 0.78f * fade));
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), p.position, p.radius * 0.8f, 0.0f,
                       gfx::WithAlpha(kFrostGlow, (0.08f + 0.05f * std::sin(time * 3.0f + p.rotation)) * fade));
            EndBlendMode();
            continue;
        }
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
        if (s.look == StrikeLook::Vein) {  // a vein of light crawls under the ground to where the King will burst out
            const float t = Clamp(1.0f - s.delay / std::max(0.01f, s.delayTotal), 0.0f, 1.0f);
            const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
            const int seg = std::max(6, static_cast<int>(s.length * t / 50.0f));
            Vector2 prev = s.position;
            BeginBlendMode(BLEND_ADDITIVE);
            for (int i = 1; i <= seg; ++i) {
                const float k = static_cast<float>(i) / static_cast<float>(seg);
                const float x = s.length * t * k;
                const Vector2 q = Add(Add(s.position, Scale(f, x)), Scale(n, std::sin(x * 0.03f + s.seed) * 22.0f));
                DrawLineEx(prev, q, 7.0f, gfx::WithAlpha(kSporeGlow, 0.5f));
                DrawLineEx(prev, q, 2.5f, gfx::WithAlpha(Color{250, 230, 255, 255}, 0.6f));
                prev = q;
            }
            DrawSprite(assets_->Get(softGlow_), prev, 40.0f, 0.0f, gfx::WithAlpha(kSporeGlow, 0.6f));
            EndBlendMode();
            return;
        }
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
                if (s.look == StrikeLook::IcePillar || s.look == StrikeLook::Hail || s.look == StrikeLook::Crash ||
                    s.look == StrikeLook::Erupt) {  // frost cracks spread
                    for (int i = 0; i < 7; ++i) {
                        const float a = s.seed + kTau * static_cast<float>(i) / 7.0f;
                        const Vector2 q = Add(s.position, Scale(FromAngle(a), s.radius * (0.45f + 0.4f * t)));
                        DrawLineEx(s.position, q, 2.0f + 2.5f * t, gfx::WithAlpha(kFrostCrack, 0.6f * t * in));
                    }
                }
                if (s.look == StrikeLook::ShadowRise || s.look == StrikeLook::Pounce) {  // the shadow pools where it will strike
                    DrawSprite(assets_->Get(bossGloom_), s.position, s.radius * 1.1f * (0.4f + 0.6f * t), time * 30.0f,
                               Tinted(WHITE, 0.55f * in));
                }
                if (s.look == StrikeLook::SporePop || s.look == StrikeLook::Sprout || s.look == StrikeLook::FungalRing) {
                    // hyphae spread through the soil, glowing
                    BeginBlendMode(BLEND_ADDITIVE);
                    for (int i = 0; i < 8; ++i) {
                        const float a = s.seed + kTau * static_cast<float>(i) / 8.0f;
                        const Vector2 m = Add(s.position, Scale(FromAngle(a + 0.25f), s.radius * 0.45f * t));
                        const Vector2 q = Add(s.position, Scale(FromAngle(a), s.radius * 0.92f * t));
                        DrawLineEx(s.position, m, 3.0f, gfx::WithAlpha(kSporeGlow, 0.5f * in));
                        DrawLineEx(m, q, 2.5f, gfx::WithAlpha(kSporeGlow, 0.4f * in));
                    }
                    EndBlendMode();
                    if (s.look == StrikeLook::FungalRing) {  // mushrooms push up round the rim
                        const int n = std::max(10, static_cast<int>(s.radius * kTau / 80.0f));
                        for (int i = 0; i < n; ++i) {
                            const float fi = static_cast<float>(i);
                            const Vector2 q = Add(s.position, Scale(FromAngle(kTau * fi / static_cast<float>(n) + s.seed), s.radius - 10.0f));
                            DrawGlowShroom(q, 70.0f + 30.0f * Hash(fi + s.seed), 0.5f * t * in, fi + s.seed, 1.0f, time);
                        }
                    }
                }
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
    if (s.look == StrikeLook::ThornBloom) {
        for (int i = 0; i < 6; ++i) {
            const float a = i * kTau / 6 + s.seed;
            const Vector2 base = Add(s.position, Scale(FromAngle(a), s.radius * 0.53f));
            DrawSpriteEx(assets_->Get(colossus_.cactus), base, s.radius * 0.94f, std::sin(a) * 19, WHITE, 0.85f, k);
        }
        return;
    }
    if (s.look == StrikeLook::SandLane || s.look == StrikeLook::AmberRing ||
        s.look == StrikeLook::SandBreak || s.look == StrikeLook::SolarHammer) {
        const float fade = Clamp((s.linger - age) / s.linger, 0, 1);
        for (int i = 0; i < 14; ++i) {
            const float t = (i + 0.5f) / 14;
            float a = s.seed + kTau * t;
            float distance = s.radius * (0.18f + 0.45f * Hash(i + s.seed));
            Vector2 at = s.position;
            if (s.shape == StrikeShape::Lane) {
                a = s.angle;
                at = Add(at, Rotate({s.length * t, (Hash(i + s.seed) - 0.5f) * s.half * 1.5f}, a));
                distance = s.length * 0.12f;
            } else {
                if (s.shape == StrikeShape::Cone) a = s.angle + (t - 0.5f) * s.spread;
                if (s.shape == StrikeShape::Ring) distance = s.inner;
                at = Add(at, Scale(FromAngle(a), distance));
                distance = s.shape == StrikeShape::Ring ? s.radius - s.inner : s.radius * 0.32f;
            }
            const Vector2 mid = Add(at, Rotate({distance * 0.55f, 9 * std::sin(i * 2.0f)}, a));
            const Vector2 end = Add(at, Scale(FromAngle(a), distance * k));
            if (s.shape == StrikeShape::Lane) {
                // Wind curls over the crest: two tapering strokes with an exposed slip face below.
                Vector2 prev = at;
                for (int j = 1; j <= 6; ++j) {
                    const float f = j / 6.0f;
                    const float bend = std::sin(f * kPi) * (14 + 9 * std::sin(s.seed + i));
                    const Vector2 tip = Add(at, Rotate({distance * f, -bend * k}, a));
                    DrawLineEx(prev, tip, (3 + 8 * std::sin(f * kPi)) * k,
                               gfx::WithAlpha(Color{246, 211, 145, 255}, fade));
                    prev = tip;
                }
                continue;
            }
            DrawLineEx(at, mid, 6 * k, gfx::WithAlpha(Color{112, 71, 43, 255}, fade));
            DrawLineEx(mid, end, 3.5f * k, gfx::WithAlpha(kAmberGlow, fade));
        }
        return;
    }
    if (s.look == StrikeLook::Erupt) {  // the crater it burst out of: a blue-grey hollow and chips of broken crust
        const float fade = Clamp((s.linger - age) / 0.4f, 0.0f, 1.0f);
        DrawCircleV(s.position, s.radius * 0.9f * k, gfx::WithAlpha(Color{120, 150, 190, 255}, 0.3f * fade));
        const Color ink = gfx::WithAlpha(Color{27, 44, 74, 255}, fade);
        for (int i = 0; i < 9; ++i) {
            const float fi = static_cast<float>(i);
            const float a = s.seed + kTau * fi / 9.0f + 0.3f * Hash(fi);
            const Vector2 q = Add(s.position, Scale(FromAngle(a), s.radius * (0.95f + 0.22f * Hash(fi * 2.3f + s.seed)) * k));
            gfx::FillCircleOutlined(q, 5.0f + 4.0f * Hash(fi * 1.7f), 2.0f, gfx::WithAlpha(Color{214, 232, 248, 255}, fade), gfx::WithAlpha(ink, 0.6f * fade));
        }
        return;
    }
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
    } else if (s.look == StrikeLook::IcePillar) {
        for (int i = 0; i < 3; ++i) {
            const float a = s.seed * 6.0f + kTau * static_cast<float>(i) / 3.0f;
            const Vector2 q = Add(s.position, {std::cos(a) * s.radius * 0.5f, std::sin(a) * s.radius * 0.34f - s.radius * 0.12f});
            DrawIceSpike(q, s.radius * 0.6f, k, s.seed + static_cast<float>(i), 1.0f);
        }
        DrawIceSpike({s.position.x, s.position.y + s.radius * 0.2f}, s.radius * 1.05f, k, s.seed + 9.0f, 1.0f);
    } else if (s.look == StrikeLook::Hail) {  // the icicle stuck in the ground, shards around it
        DrawIceSpike({s.position.x - s.radius * 0.3f, s.position.y}, s.radius * 0.42f, k, s.seed + 1.0f, 1.0f);
        DrawIceSpike({s.position.x + s.radius * 0.32f, s.position.y + s.radius * 0.1f}, s.radius * 0.36f, k, s.seed + 2.0f, 1.0f);
        DrawIceSpike({s.position.x, s.position.y + s.radius * 0.18f}, s.radius * 0.75f, k, s.seed + 3.0f, 1.0f);
    } else if (s.look == StrikeLook::FrostRing) {
        const float mid = (s.radius + s.inner) * 0.5f;
        const int n = std::max(8, static_cast<int>(mid * kTau / 100.0f));
        for (int i = 0; i < n; ++i) {
            const float fi = static_cast<float>(i);
            const float at = mid + (Hash(fi + s.seed) - 0.5f) * (s.radius - s.inner) * 0.5f;
            const Vector2 q = Add(s.position, Scale(FromAngle(kTau * fi / static_cast<float>(n)), at));
            if (CheckCollisionCircleRec(q, 90.0f, view_)) DrawIceSpike(q, 52.0f + 22.0f * Hash(fi), k, fi + s.seed, 1.0f);
        }
    } else if (s.look == StrikeLook::FungalRing) {
        const int n = std::max(10, static_cast<int>(s.radius * kTau / 80.0f));
        for (int i = 0; i < n; ++i) {
            const float fi = static_cast<float>(i);
            const Vector2 q = Add(s.position, Scale(FromAngle(kTau * fi / static_cast<float>(n) + s.seed), s.radius - 10.0f));
            if (CheckCollisionCircleRec(q, 90.0f, view_)) DrawGlowShroom(q, 110.0f + 50.0f * Hash(fi + s.seed), k, fi + s.seed, 1.0f, time);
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
        if (d->biome == Biome::ShadowWoods) DrawShadowExtras(b, *d, session, time);
        if (view_.width > 0.0f && !CheckCollisionCircleRec(u->position, d->artRadius * 3.0f, view_)) continue;
        if (d->id == "ancient_treant") DrawTreant(b, *d, *u, session, time);
        else if (d->id == "duskweaver") DrawDuskweaver(b, *d, *u, session, time);
        else if (d->id == "mycelium_king") DrawMyceliumKing(b, *d, *u, session, time);
        else if (d->id == "rimefang") DrawRimefang(b, *d, *u, time);
        else if (d->id == "frostwing_dragon") DrawFrostwing(b, *d, *u, time);
        else if (d->biome == Biome::GoldenDunes) DrawDunesBoss(b, *d, *u, time);
        else DrawBrambleback(b, *d, *u, time);
        if (u->alive) DrawStatusVisuals(u->status, u->position, u->radius, time, u->iceChillVisual > 0.0f);
    }
}

void WorldRenderer::DrawDunesBoss(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossBody look = BodyLook(b, u, time);
    const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0, 1);
    const float rise = b.state == BossState::Emerge ? PopOut(t) : 1.0f;
    const float fall = b.state == BossState::Dying ? t : 0.0f;
    const float r = d.artRadius * look.scale;
    const float unit = r / 120;
    const float charge = b.state == BossState::Windup ? std::sin(t * kPi * 0.5f) : 0;
    const float strike = b.state == BossState::Recover && b.move != "roar" ? std::exp(-b.stateTime * 9) : 0;
    const float pace = b.pose.walk;
    const float walk = Clamp(Length(u.velocity) / d.speed, 0, 1);
    Color tint = Tinted(look.tint, look.alpha);
    if (u.hitFlash > 0.1f) tint = Tinted({255, 193, 160, 255}, look.alpha);
    const bool giant = d.tier == BossTier::Main;
    const float angle = giant ? 0.0f : u.facing;
    const float deg = angle * kRadToDeg;
    const float lift = giant ? (1 - rise) * 95 + fall * 64 - 4 * walk * std::fabs(std::sin(pace)) : 0;
    auto at = [&](float x, float y) {
        return Add(Add(u.position, {look.jitter.x, look.jitter.y + lift * unit}), Rotate({x * unit, y * unit}, angle));
    };
    auto part = [&](SpriteHandle handle, float x, float y, float turn, float sx, float sy, bool mirror = false) {
        DrawSpriteEx(assets_->Get(handle), at(x, y), r, deg + turn, tint, sx, sy, mirror);
    };
    DrawShadow(Add(u.position, {7, 15}), r * (giant ? 1.53f : 1.3f), 0.36f * look.alpha * rise);
    if (!giant) {
        if (b.burrowed) {
            const float ripple = std::sin(time * 12);
            part(dunesWake_, 0, 0, ripple * 2, 1 + ripple * 0.035f, 1 - ripple * 0.07f);
            return;
        }
        for (float side : {-1.f, 1.f}) {
            for (int i = 0; i < 4; ++i) {
                const float swing = std::sin(pace * 2 + i * 1.6f + side) * walk;
                part(scorpion_.leg, -76 + i * 35, side * 40, side * (55 - 19 * i + swing * 15), 1, 1, side < 0);
            }
            const float pinch = b.move == "pincer" ? charge * 22 - strike * 30 : charge * 7;
            part(scorpion_.claw, 43, side * 48, side * (23 + pinch + 3 * std::sin(time * 2.3f)), 1, 1, side < 0);
        }
        part(scorpion_.body, 0, 0, 0, 1, 1 + 0.016f * std::sin(time * 2.7f));
        part(scorpion_.tail, -74, -4, std::sin(time * 2.2f) * 6 - charge * 20 + 24 * fall, 1, 1);
        return;
    }
    const float scaleY = std::max(0.1f, rise * (1 - fall * 0.42f));
    const float rock = std::sin(pace) * walk * 3 + std::sin(time * 1.4f) * 1.2f;
    const float breathe = std::sin(time * 1.7f) * 2.5f;
    const float split = b.exposed > 0 ? 9.f : 0.f;
    const float flare = b.move == "roar" && b.state == BossState::Recover ? std::sin(t * kPi) : 0.f;
    for (float side : {-1.f, 1.f}) {
        part(colossus_.foot, side * 49, (67 + side * rock * 2) * scaleY, side * 8, 1, scaleY);
        part(colossus_.cactus, side * 68, -69 * scaleY, side * (18 + rock), 0.89f, scaleY);
        part(colossus_.cactus, side * 34, -82 * scaleY, side * 9, 0.53f, 0.72f * scaleY);
    }
    part(colossus_.body, rock, (-11 + breathe) * scaleY, rock, 1, scaleY);
    for (float side : {-1.f, 1.f}) {
        const bool swingBoth = b.move != "sun_hammer" || side == (std::cos(u.facing) < 0 ? -1.f : 1.f);
        const float raise = swingBoth ? charge * 48 - strike * 18 : 0.f;
        part(colossus_.arm, side * (92 + split + fall * 28), (-58 + breathe + fall * 24) * scaleY,
             -side * (15 + raise + rock * side + flare * 42), 1, scaleY);
    }
    part(colossus_.mask, rock * 1.3f, (-90 + breathe + charge * 6) * scaleY, rock * 1.2f, 1, scaleY);
    const float pulse = 1 + 0.06f * std::sin(time * (b.exposed > 0 ? 8 : 3)) + split * 0.02f;
    part(colossus_.core, rock, (-22 + breathe) * scaleY, 0, pulse, pulse * scaleY);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), at(rock, (-26 + breathe) * scaleY), r * pulse * 0.42f, 0,
               gfx::WithAlpha(kAmberGlow, (0.22f + charge * 0.22f + split * 0.04f) * look.alpha));
    EndBlendMode();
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

void WorldRenderer::DrawRimefang(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    BossBody look = BodyLook(b, u, time);
    if (b.burrowed) {
        // Under the snow: a mound runs over the ground, the ice crest on its back cutting through it like a fin.
        // Before it bursts out the mound swells and heaves.
        const float heave = b.state == BossState::Act && b.step == 1 ? Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f) : 0.0f;
        const float size = d.artRadius * (0.9f + 0.28f * heave);
        DrawSnowHeap(u.position, u.facing, size, 0.6f + 1.6f * heave, time, look.alpha);
        const float unit = d.artRadius / 120.0f;
        const float sway = 0.05f * std::sin(time * 9.0f) + 0.08f * heave * std::sin(time * 31.0f);
        const Vector2 fin = Add(Add(u.position, Rotate({45.0f * unit, 0.0f}, u.facing + sway)), {0.0f, -size * 0.16f});
        const float grow = 0.85f + 0.1f * heave;
        DrawSpriteEx(assets_->Get(wolf_.crest), fin, d.artRadius * grow, (u.facing + sway) * kRadToDeg, Tinted(look.tint, look.alpha), grow, grow);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), {u.position.x, u.position.y - size * 0.16f}, size * (0.55f + 0.3f * heave), 0.0f,
                   gfx::WithAlpha(kFrostGlow, (0.18f + 0.25f * heave) * look.alpha));
        EndBlendMode();
        return;
    }
    // Digging in: it sinks into a growing heap of snow.
    const bool digging = b.state == BossState::Windup && b.move == "burrow";
    const float sink = digging ? Clamp((b.stateTime / std::max(0.01f, b.stateLength) - 0.45f) / 0.55f, 0.0f, 1.0f) : 0.0f;
    look.alpha *= 1.0f - 0.85f * sink;
    const float R = d.artRadius * look.scale * (1.0f - 0.05f * p.crouch);
    const float unit = R / 120.0f;
    const float facing = u.facing + p.lean + 0.03f * std::sin(p.walk * 2.4f) * p.moving;
    const float deg = facing * kRadToDeg;
    const Vector2 o = Add(u.position, look.jitter);
    const float bob = std::fabs(std::sin(p.walk * 2.4f)) * 6.0f * p.moving;
    auto at = [&](float x, float y) {
        const Vector2 r = Rotate({x * unit, y * unit}, facing);
        return Vector2{o.x + r.x, o.y + r.y - bob};
    };
    const Color tint = Tinted(look.tint, look.alpha);
    DrawShadow({u.position.x + 10.0f, u.position.y + 16.0f}, R * 1.35f, 0.34f * look.alpha);
    DrawShadow(Add(u.position, Add(Scale(FromAngle(facing), R * 0.7f), {8.0f, 14.0f})), R * 0.8f, 0.26f * look.alpha);

    // Paws: a bounding gallop, front pair and hind pair together.
    const Sprite& paw = assets_->Get(wolf_.paw);
    const float feet[4][2] = {{30.0f, -54.0f}, {30.0f, 54.0f}, {-112.0f, -58.0f}, {-112.0f, 58.0f}};
    for (int i = 0; i < 4; ++i) {
        const float ph = p.walk * 2.4f + (i < 2 ? 0.0f : kPi) + (feet[i][1] > 0.0f ? 0.4f : 0.0f);
        const float swing = std::sin(ph) * 30.0f * p.moving - 10.0f * p.crouch * (i < 2 ? -1.0f : 1.0f);
        const Vector2 r = Rotate({(feet[i][0] + swing) * unit, feet[i][1] * unit * (1.0f + 0.1f * p.crouch)}, facing);
        DrawSpriteEx(paw, Add(o, r), R, deg, tint, 1.0f, 1.0f, feet[i][1] > 0.0f);
    }
    // Bushy tail with its crystal tip: wags, streams out behind a lunge, droops when dazed.
    DrawSprite(assets_->Get(wolf_.tail), at(-146.0f, 0.0f), R, deg + p.tail * kRadToDeg, tint);
    const float breathe = 1.0f + 0.014f * std::sin(time * 2.6f);
    const float squashX = 1.0f - 0.04f * p.crouch, squashY = (1.0f + 0.05f * p.crouch) * breathe;
    DrawSpriteEx(assets_->Get(wolf_.body), at(0.0f, 0.0f), R, deg, tint, squashX, squashY);
    const float bristle = 1.0f + 0.05f * p.roar + 0.025f * std::sin(time * 34.0f) * p.shake + (b.enraged ? 0.04f : 0.0f);
    DrawSpriteEx(assets_->Get(wolf_.crest), at(0.0f, 0.0f), R, deg, tint, bristle, bristle * breathe);

    const float headAngle = facing + p.head;
    const float headDeg = headAngle * kRadToDeg;
    const Vector2 neck = at(46.0f + p.headReach * 120.0f - 12.0f * p.crouch, 0.0f);
    auto onHead = [&](float x, float y) { return Add(neck, Rotate({(x - 8.0f) * unit, y * unit}, headAngle)); };
    DrawSpriteEx(assets_->Get(wolf_.mane), at(34.0f, 0.0f), R, deg + 0.6f * p.head * kRadToDeg, tint, 1.0f + 0.04f * p.roar, 1.0f + 0.04f * p.roar);
    const float snap = 1.0f + 0.06f * p.breath;  // jaws thrust forward on a bite
    DrawSpriteEx(assets_->Get(wolf_.head), neck, R, headDeg, tint, snap, 1.0f);
    const float flick = std::sin(time * 2.7f) * 5.0f - 14.0f * p.roar + (b.state == BossState::Windup ? -12.0f : 0.0f);
    DrawSpriteEx(assets_->Get(wolf_.ear), onHead(8.0f, -36.0f), R, headDeg - 152.0f - flick, tint, 1.0f, 1.0f, false);
    DrawSpriteEx(assets_->Get(wolf_.ear), onHead(8.0f, 36.0f), R, headDeg + 152.0f + flick, tint, 1.0f, 1.0f, true);

    BeginBlendMode(BLEND_ADDITIVE);
    const Color glow = b.enraged ? Color{190, 245, 255, 255} : kFrostGlow;
    DrawSprite(assets_->Get(softGlow_), at(-40.0f, 0.0f), R * 1.0f, 0.0f, gfx::WithAlpha(glow, 0.16f * p.core * look.alpha));
    for (float s : {-1.0f, 1.0f}) {
        DrawSprite(assets_->Get(softGlow_), onHead(64.0f, 22.0f * s), R * 0.14f, 0.0f, gfx::WithAlpha(glow, (0.45f + 0.4f * p.core) * look.alpha));
        DrawSprite(assets_->Get(softGlow_), at(-88.0f, 38.0f * s), R * 0.2f, 0.0f, gfx::WithAlpha(glow, 0.25f * p.core * look.alpha));
    }
    if (u.hitFlash > 0.0f) {
        const Color f = gfx::WithAlpha(Color{120, 130, 140, 255}, 0.75f * u.hitFlash * look.alpha);
        DrawSpriteEx(assets_->Get(wolf_.body), at(0.0f, 0.0f), R, deg, f, squashX, squashY);
        DrawSpriteEx(assets_->Get(wolf_.head), neck, R, headDeg, f, snap, 1.0f);
    }
    EndBlendMode();

    if (sink > 0.0f) DrawSnowHeap(u.position, u.facing, d.artRadius * (0.45f + 0.45f * sink), 0.8f, time, sink > 0.05f ? 1.0f : sink * 20.0f);
    if (b.state == BossState::Stagger && b.move == "burrow") {  // stuck in the snow up to the hips
        DrawSnowHeap(at(-84.0f, 0.0f), facing, R * 0.66f, 0.5f, time, look.alpha);
    }
    if (b.state == BossState::Stagger) {  // dazed: snowflakes circle the head
        for (int i = 0; i < 5; ++i) {
            const float a = time * 4.0f + kTau * static_cast<float>(i) / 5.0f;
            const Vector2 q = Add(onHead(60.0f, 0.0f), {std::cos(a) * R * 0.55f, std::sin(a) * R * 0.22f - R * 0.55f});
            gfx::FillCircleOutlined(q, 8.0f, 2.5f, i % 2 == 0 ? Color{255, 255, 255, 255} : Color{150, 220, 255, 255}, Color{27, 44, 74, 255});
        }
    }
}

void WorldRenderer::DrawFrostwing(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    BossBody look = BodyLook(b, u, time);
    if (b.state == BossState::Emerge) look.alpha = Clamp(b.stateTime / 0.4f, 0.0f, 1.0f);
    const float alt = Clamp(b.altitude, 0.0f, 1.0f);
    const float R = d.artRadius * look.scale * (1.0f + 0.12f * alt) * (1.0f - 0.03f * p.crouch);
    const float unit = R / 120.0f;
    const float facing = u.facing + p.lean;
    const float deg = facing * kRadToDeg;
    const float lift = alt * 170.0f + (alt > 0.05f ? std::sin(p.wing) * 10.0f * alt : 0.0f);
    const Vector2 o = Add(u.position, Add(look.jitter, {0.0f, -lift}));
    auto at = [&](float x, float y) { return Add(o, Rotate({x * unit, y * unit}, facing)); };
    const Color tint = Tinted(look.tint, look.alpha);

    // Shadow on the ground: smaller and fainter the higher it flies, wider with the wings spread.
    const float shadowR = R * (1.35f + 0.9f * p.wingSpread) * (1.0f - 0.3f * alt);
    DrawShadow({u.position.x + 14.0f, u.position.y + 22.0f}, shadowR, (0.42f - 0.18f * alt) * look.alpha);

    // Legs: tucked under the body in the air.
    const Sprite& leg = assets_->Get(dragon_.leg);
    const float legs[4][2] = {{46.0f, -66.0f}, {46.0f, 66.0f}, {-58.0f, -72.0f}, {-58.0f, 72.0f}};
    const float tuck = 1.0f - 0.3f * alt;
    for (int i = 0; i < 4; ++i) {
        const float swing = std::sin(p.walk * 1.6f + ((i == 0 || i == 3) ? 0.0f : kPi)) * 22.0f * p.moving * (1.0f - alt);
        const Vector2 r = Rotate({(legs[i][0] + swing) * unit * tuck, legs[i][1] * unit * tuck}, facing);
        DrawSpriteEx(leg, Add(o, r), R * (1.0f - 0.15f * alt), deg + (legs[i][1] > 0.0f ? 12.0f : -12.0f), tint, 1.0f, 1.0f, legs[i][1] > 0.0f);
    }

    // Tail: three segments and the crystal blade, each one swinging a little later than the one before.
    Vector2 joint = at(-104.0f, 0.0f);
    float ang = facing;
    const float scales[3] = {1.0f, 0.82f, 0.66f};
    for (int i = 0; i < 3; ++i) {
        const float fi = static_cast<float>(i);
        ang = facing + p.tail * (0.4f + 0.3f * fi) + 0.14f * std::sin(time * 1.7f - fi * 0.9f) * (1.0f - 0.5f * alt);
        DrawSpriteEx(assets_->Get(dragon_.tail), joint, R, ang * kRadToDeg, tint, scales[i], scales[i]);
        joint = Add(joint, Rotate({-108.0f * unit * scales[i], 0.0f}, ang));
    }
    DrawSpriteEx(assets_->Get(dragon_.tailTip), joint, R, (ang + 0.5f * p.tail) * kRadToDeg, tint, 0.85f, 0.85f);

    // Wings: folded back along the flanks on the ground, spread wide in the air, beating.
    const Sprite& wing = assets_->Get(dragon_.wing);
    const float beat = std::sin(p.wing);
    const float flapping = Clamp(p.wingSpread * 1.6f - 0.6f, 0.0f, 1.0f) * (alt > 0.05f || b.state == BossState::Windup ? 1.0f : 0.25f);
    for (int i = 0; i < 2; ++i) {
        const float side = i == 0 ? -1.0f : 1.0f;
        float off = Lerp(-1.3f, -0.1f, p.wingSpread) + 0.22f * beat * flapping;
        const float span = Lerp(0.72f, 1.0f, p.wingSpread) * (1.0f - 0.22f * (0.5f + 0.5f * beat) * flapping);
        const float chord = Lerp(0.8f, 1.0f, p.wingSpread);
        DrawSpriteEx(wing, at(16.0f, side * 56.0f), R, (i == 0 ? facing + off : facing - off) * kRadToDeg, tint, chord, span, side > 0.0f);
    }

    const float breathe = 1.0f + 0.012f * std::sin(time * 1.4f);
    DrawSpriteEx(assets_->Get(dragon_.body), o, R, deg, tint, 1.0f - 0.03f * p.crouch, breathe);
    DrawSpriteEx(assets_->Get(dragon_.crest), o, R, deg, tint, 1.0f + 0.03f * p.roar, (1.0f + 0.03f * p.roar) * breathe);
    // Crystal heart between the shoulders: the weak point, blazing when the dragon is grounded.
    const float open = b.exposed > 0.0f ? 1.0f : 0.0f;
    const float coreScale = 1.35f + 0.08f * std::sin(time * (open > 0.0f ? 9.0f : 3.0f)) + 0.45f * open;
    DrawSpriteEx(assets_->Get(dragon_.core), at(-6.0f, 0.0f), R, deg, tint, coreScale, coreScale);

    // Neck and head.
    const float neckAngle = facing + p.head * 0.55f;
    const Vector2 base = at(66.0f, 0.0f);
    const float neckLen = 1.0f + p.headReach;
    DrawSpriteEx(assets_->Get(dragon_.neck), base, R, neckAngle * kRadToDeg, tint, neckLen, 1.0f);
    const Vector2 neck = Add(base, Rotate({118.0f * unit * neckLen, 0.0f}, neckAngle));
    const float headAngle = facing + p.head;
    const float headDeg = headAngle * kRadToDeg;
    auto onHead = [&](float x, float y) { return Add(neck, Rotate({(x + 6.0f) * unit, y * unit}, headAngle)); };
    DrawSpriteEx(assets_->Get(dragon_.head), neck, R, headDeg, tint, 1.0f + 0.04f * p.breath, 1.0f + 0.04f * p.breath);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), at(-6.0f, 0.0f), R * (0.35f + 0.3f * p.core), 0.0f,
               gfx::WithAlpha(kFrostGlow, (0.2f + 0.4f * p.core) * look.alpha));
    const Color eyes = b.phase >= 3 ? Color{200, 250, 255, 255} : kFrostGlow;
    for (float s : {-1.0f, 1.0f}) {
        DrawSprite(assets_->Get(softGlow_), onHead(66.0f, 21.0f * s), R * 0.13f, 0.0f, gfx::WithAlpha(eyes, (0.5f + 0.4f * p.core) * look.alpha));
    }
    if (p.breath > 0.02f) {  // frost gathering in the jaws
        DrawSprite(assets_->Get(softGlow_), onHead(128.0f, 0.0f), R * (0.2f + 0.25f * p.breath), 0.0f,
                   gfx::WithAlpha(Color{210, 245, 255, 255}, 0.6f * p.breath * look.alpha));
    }
    if (u.hitFlash > 0.0f) {
        const Color f = gfx::WithAlpha(Color{110, 130, 150, 255}, 0.7f * u.hitFlash * look.alpha);
        DrawSpriteEx(assets_->Get(dragon_.body), o, R, deg, f, 1.0f, breathe);
        DrawSprite(assets_->Get(dragon_.head), neck, R, headDeg, f);
    }
    EndBlendMode();
    if (b.exposed > 0.0f) {  // "hit me now": rings close on the heart
        const Vector2 c = at(-6.0f, 0.0f);
        for (int i = 0; i < 2; ++i) {
            const float t = std::fmod(time * 0.9f + 0.5f * static_cast<float>(i), 1.0f);
            const float r = R * (0.8f - 0.55f * t);
            DrawRing(c, r - 4.0f, r, 0.0f, 360.0f, 56, gfx::WithAlpha(Color{190, 245, 255, 255}, 0.8f * t));
        }
    }
}

// A glowing mushroom pushing up out of the ground (upright, never rotated). k = 0 hidden .. 1 fully up.
void WorldRenderer::DrawGlowShroom(Vector2 at, float size, float k, float seed, float alpha, float time) {
    if (k <= 0.02f || alpha <= 0.01f) return;
    const float lean = (Hash(seed) - 0.5f) * 14.0f + 2.0f * std::sin(time * 1.3f + seed);
    DrawShadow({at.x + 3.0f, at.y + 3.0f}, size * 0.3f, 0.25f * alpha);
    DrawSpriteEx(assets_->Get(bossShroom_), at, size, lean, Tinted(WHITE, alpha), 0.75f + 0.25f * k, k, Hash(seed * 1.9f) > 0.5f);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), {at.x, at.y - size * 0.55f * k}, size * 0.42f, 0.0f,
               gfx::WithAlpha(kSporeGlow, (0.12f + 0.06f * std::sin(time * 2.0f + seed * 3.0f)) * alpha * k));
    EndBlendMode();
}

// Spore nests of the Mycelium King (fixed round the arena, veins of light running to the King) and the
// minions of both Shadow bosses. Drawn even when the boss itself is off screen.
void WorldRenderer::DrawShadowExtras(const Boss& b, const BossDef& d, const GameSession& session, float time) {
    const Unit* body = session.Units().Get(b.unit);
    const bool dying = b.state == BossState::Dying;
    const float fadeOut = dying ? Clamp((b.stateLength - b.stateTime) / 1.2f, 0.0f, 1.0f) : 1.0f;
    for (std::size_t i = 0; i < b.nodes.size(); ++i) {
        const Unit* n = session.Units().Get(b.nodes[i]);
        if (n == nullptr || n->kind != UnitKind::BossPart || n->ownerUnit != b.unit) continue;
        if (!CheckCollisionCircleRec(n->position, n->radius * 3.0f, view_)) continue;
        const bool up = n->alive && !dying;
        const float fi = static_cast<float>(i);
        const float grow = PopOut(b.regrow / 0.6f - 0.12f * fi);
        const float size = n->radius * 2.1f;
        if (up && body != nullptr && b.state != BossState::Emerge && !b.burrowed) {  // a vein of light to the King
            const Vector2 to = body->position;
            const Vector2 dir = Sub(to, n->position);
            const float len = Length(dir);
            if (len > 1.0f) {
                const Vector2 f = Scale(dir, 1.0f / len), nn{-f.y, f.x};
                Vector2 prev = n->position;
                const int seg = std::max(4, static_cast<int>(len / 60.0f));
                BeginBlendMode(BLEND_ADDITIVE);
                for (int k = 1; k <= seg; ++k) {
                    const float t = static_cast<float>(k) / static_cast<float>(seg);
                    const float wig = std::sin(t * 9.0f + fi * 2.0f) * 18.0f * std::sin(kPi * t);
                    const Vector2 q = Add(Add(n->position, Scale(f, len * t)), Scale(nn, wig));
                    const float pulse = 0.5f + 0.5f * std::sin(time * 4.0f - t * 8.0f + fi);
                    DrawLineEx(prev, q, 5.0f, gfx::WithAlpha(kSporeGlow, (0.12f + 0.16f * pulse) * grow));
                    prev = q;
                }
                EndBlendMode();
            }
        }
        const float pulse = up ? 1.0f + 0.04f * std::sin(time * 3.0f + fi * 2.0f) : 1.0f;
        DrawShadow({n->position.x + 6.0f, n->position.y + 10.0f}, size * 0.62f, 0.3f * fadeOut);
        DrawSpriteEx(assets_->Get(up ? bossNest_ : bossNestBroken_), n->position, size, 0.0f, Tinted(WHITE, fadeOut),
                     pulse * (up ? grow : 1.0f), pulse * (up ? grow : 1.0f));
        if (up) {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), {n->position.x, n->position.y - size * 0.3f}, size * 0.7f * grow, 0.0f,
                       gfx::WithAlpha(kSporeGlow, (0.22f + 0.5f * n->hitFlash + 0.08f * std::sin(time * 3.0f + fi)) * fadeOut));
            if (n->hitFlash > 0.0f) {
                DrawSpriteEx(assets_->Get(bossNest_), n->position, size, 0.0f, gfx::WithAlpha(Color{120, 100, 140, 255}, 0.7f * n->hitFlash),
                             pulse * grow, pulse * grow);
            }
            EndBlendMode();
        }
    }

    for (const BossMinion& m : b.minions) {
        const Unit* n = session.Units().Get(m.unit);
        if (n == nullptr || !n->alive || !CheckCollisionCircleRec(n->position, d.artRadius * 2.0f, view_)) continue;
        const float in = Clamp(m.age / 0.35f, 0.0f, 1.0f);
        if (m.kind == BossMinion::Kind::Shade) {
            // A shade: Duskweaver's body made of shadow. No ground shadow and a faint flicker: the tell.
            BossPose pose = b.pose;
            pose.walk = m.walk;
            pose.moving = 1.0f;
            pose.sink = 0.0f;
            pose.crouch = m.step >= 1 ? 0.6f : pose.crouch;
            const float flicker = 0.84f + 0.08f * std::sin(time * 13.0f + m.angle * 5.0f);
            DrawDuskRig(b, d, pose, n->position, n->facing, Color{196, 176, 236, 255}, in * flicker, n->hitFlash, time, true);
            continue;
        }
        // Sporeling: waddles, then swells up and bursts.
        const float swell = m.step >= 1 ? Clamp(m.age > 0.0f ? 1.0f - std::max(0.0f, m.timer) / 0.7f : 0.0f, 0.0f, 1.0f) : 0.0f;
        const float hop = std::fabs(std::sin(m.walk * 3.0f)) * 6.0f * (1.0f - swell);
        const float size = n->radius * 4.4f * PopOut(m.age / 0.4f) * (1.0f + 0.35f * swell + 0.05f * swell * std::sin(time * 40.0f));
        DrawShadow({n->position.x + 3.0f, n->position.y + 6.0f}, n->radius * 1.1f, 0.3f);
        const float tilt = 10.0f * std::sin(m.walk * 3.0f) * (1.0f - swell);
        DrawSpriteEx(assets_->Get(bossSporeling_), {n->position.x, n->position.y - hop}, size, tilt, WHITE, 1.0f, 1.0f, n->facing > kPi * 0.5f || n->facing < -kPi * 0.5f);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), {n->position.x, n->position.y - size * 0.25f}, size * (0.4f + 0.4f * swell), 0.0f,
                   gfx::WithAlpha(kSporeGlow, 0.18f + 0.5f * swell + 0.6f * n->hitFlash));
        EndBlendMode();
    }
}

void WorldRenderer::DrawDuskRig(const Boss& b, const BossDef& d, const BossPose& p, Vector2 pos, float facingIn, Color tintIn,
                                float alpha, float hitFlash, float time, bool shade) {
    if (alpha <= 0.01f) return;
    const float R = d.artRadius * (1.0f - 0.05f * p.crouch);
    const float unit = R / 120.0f;
    const float facing = facingIn + p.lean + 0.03f * std::sin(p.walk * 2.4f) * p.moving;
    const float deg = facing * kRadToDeg;
    const float bob = std::fabs(std::sin(p.walk * 2.4f)) * 6.0f * p.moving;
    const float sinkDrop = 18.0f * p.sink;
    auto at = [&](float x, float y) {
        const Vector2 r = Rotate({x * unit, y * unit}, facing);
        return Vector2{pos.x + r.x, pos.y + r.y - bob + sinkDrop};
    };
    const Color tint = Tinted(tintIn, alpha);
    if (!shade) {
        DrawShadow({pos.x + 10.0f, pos.y + 16.0f}, R * 1.35f, 0.34f * alpha);
        DrawShadow(Add(pos, Add(Scale(FromAngle(facing), R * 0.7f), {8.0f, 14.0f})), R * 0.8f, 0.26f * alpha);
    } else {  // shades trail smoke instead
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), at(-40.0f, 0.0f), R * 1.2f, 0.0f, gfx::WithAlpha(Color{120, 60, 200, 255}, 0.12f * alpha));
        EndBlendMode();
    }
    const Sprite& paw = assets_->Get(dusk_.paw);
    const float feet[4][2] = {{30.0f, -54.0f}, {30.0f, 54.0f}, {-112.0f, -58.0f}, {-112.0f, 58.0f}};
    for (int i = 0; i < 4; ++i) {
        const float ph = p.walk * 2.4f + (i < 2 ? 0.0f : kPi) + (feet[i][1] > 0.0f ? 0.4f : 0.0f);
        const float swing = std::sin(ph) * 30.0f * p.moving - 10.0f * p.crouch * (i < 2 ? -1.0f : 1.0f);
        const Vector2 r = Rotate({(feet[i][0] + swing) * unit, feet[i][1] * unit * (1.0f + 0.1f * p.crouch)}, facing);
        DrawSpriteEx(paw, Add(Add(pos, r), {0.0f, sinkDrop}), R, deg, tint, 1.0f, 1.0f, feet[i][1] > 0.0f);
    }
    DrawSprite(assets_->Get(dusk_.tail), at(-150.0f, 0.0f), R, deg + p.tail * kRadToDeg + 4.0f * std::sin(time * 3.3f), tint);
    const float breathe = 1.0f + 0.014f * std::sin(time * 2.6f);
    const float squashX = 1.0f - 0.04f * p.crouch, squashY = (1.0f + 0.05f * p.crouch) * breathe;
    DrawSpriteEx(assets_->Get(dusk_.body), at(0.0f, 0.0f), R, deg, tint, squashX, squashY);
    const float bristle = 1.0f + 0.05f * p.roar + 0.025f * std::sin(time * 34.0f) * p.shake + (b.enraged ? 0.05f : 0.0f);
    DrawSpriteEx(assets_->Get(dusk_.crest), at(0.0f, 0.0f), R, deg, tint, bristle, bristle * breathe);

    const float headAngle = facing + p.head;
    const float headDeg = headAngle * kRadToDeg;
    const Vector2 neck = at(46.0f + p.headReach * 120.0f - 12.0f * p.crouch, 0.0f);
    auto onHead = [&](float x, float y) { return Add(neck, Rotate({(x - 8.0f) * unit, y * unit}, headAngle)); };
    const float ruff = 1.0f + 0.05f * p.roar + 0.03f * std::sin(time * 5.0f);
    DrawSpriteEx(assets_->Get(dusk_.mane), at(34.0f, 0.0f), R, deg + 0.6f * p.head * kRadToDeg + 6.0f * std::sin(time * 1.9f), tint, ruff, ruff);
    const float flick = std::sin(time * 2.7f) * 5.0f - 14.0f * p.roar + (b.state == BossState::Windup ? -12.0f : 0.0f);
    DrawSpriteEx(assets_->Get(dusk_.ear), onHead(-6.0f, -44.0f), R, headDeg - 150.0f - flick, tint, 1.0f, 1.0f, false);
    DrawSpriteEx(assets_->Get(dusk_.ear), onHead(-6.0f, 44.0f), R, headDeg + 150.0f + flick, tint, 1.0f, 1.0f, true);
    const float snap = 1.0f + 0.06f * p.breath;
    DrawSpriteEx(assets_->Get(dusk_.head), neck, R, headDeg, tint, snap, 1.0f);

    BeginBlendMode(BLEND_ADDITIVE);
    const Color glow = b.enraged ? Color{236, 150, 255, 255} : kSporeGlow;
    DrawSprite(assets_->Get(softGlow_), at(6.0f, -40.0f), R * 0.34f, 0.0f, gfx::WithAlpha(glow, (0.25f + 0.3f * p.core) * alpha));
    DrawSprite(assets_->Get(softGlow_), at(6.0f, 40.0f), R * 0.34f, 0.0f, gfx::WithAlpha(glow, (0.25f + 0.3f * p.core) * alpha));
    for (float s : {-1.0f, 1.0f}) {
        DrawSprite(assets_->Get(softGlow_), onHead(70.0f, 22.0f * s), R * 0.14f, 0.0f, gfx::WithAlpha(glow, (0.5f + 0.4f * p.core) * alpha));
    }
    if (p.breath > 0.05f) {  // silk gathering in the jaws
        DrawSprite(assets_->Get(softGlow_), onHead(130.0f, 0.0f), R * (0.12f + 0.16f * p.breath), 0.0f,
                   gfx::WithAlpha(Color{240, 228, 255, 255}, 0.5f * p.breath * alpha));
    }
    if (hitFlash > 0.0f) {
        const Color f = gfx::WithAlpha(Color{130, 110, 150, 255}, 0.75f * hitFlash * alpha);
        DrawSpriteEx(assets_->Get(dusk_.body), at(0.0f, 0.0f), R, deg, f, squashX, squashY);
        DrawSpriteEx(assets_->Get(dusk_.head), neck, R, headDeg, f, snap, 1.0f);
    }
    EndBlendMode();

    if (!shade && b.state == BossState::Stagger) {  // revealed: violet sparks circle the head
        for (int i = 0; i < 5; ++i) {
            const float a = time * 4.0f + kTau * static_cast<float>(i) / 5.0f;
            const Vector2 q = Add(onHead(60.0f, 0.0f), {std::cos(a) * R * 0.55f, std::sin(a) * R * 0.22f - R * 0.55f});
            gfx::FillCircleOutlined(q, 8.0f, 2.5f, i % 2 == 0 ? Color{255, 226, 120, 255} : Color{214, 160, 255, 255}, Color{26, 18, 48, 255});
        }
    }
}

void WorldRenderer::DrawDuskweaver(const Boss& b, const BossDef& d, const Unit& u, const GameSession& session, float time) {
    (void)session;
    const BossPose& p = b.pose;
    BossBody look = BodyLook(b, u, time);
    const Vector2 o = Add(u.position, look.jitter);
    // The dark spot it sinks into / rises from.
    const float spot = b.burrowed ? 1.0f : p.sink;
    if (spot > 0.02f) {
        const float size = d.artRadius * (0.7f + 0.5f * spot);
        DrawSprite(assets_->Get(bossGloom_), u.position, size * 1.2f, time * 20.0f, Tinted(WHITE, 0.9f * spot * look.alpha));
    }
    if (b.burrowed) {
        // Travelling through the shadows: only the spot, two eyes and a trail of smoke show.
        const Vector2 f = FromAngle(u.facing), n{-f.y, f.x};
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), u.position, d.artRadius * 1.1f, 0.0f, gfx::WithAlpha(Color{120, 60, 200, 255}, 0.2f * look.alpha));
        for (float s : {-1.0f, 1.0f}) {
            const Vector2 e = Add(Add(u.position, Scale(f, d.artRadius * 0.35f)), Scale(n, s * d.artRadius * 0.16f));
            DrawSprite(assets_->Get(softGlow_), e, d.artRadius * 0.16f, 0.0f, gfx::WithAlpha(kSporeGlow, 0.9f * look.alpha));
            DrawCircleV(e, 4.0f, gfx::WithAlpha(Color{250, 236, 255, 255}, look.alpha));
        }
        EndBlendMode();
        return;
    }
    DrawDuskRig(b, d, p, o, u.facing, look.tint, look.alpha * (1.0f - 0.92f * p.sink) * look.scale, u.hitFlash, time, false);
}

void WorldRenderer::DrawMyceliumKing(const Boss& b, const BossDef& d, const Unit& u, const GameSession& session, float time) {
    (void)session;
    const BossPose& p = b.pose;
    BossBody look = BodyLook(b, u, time);
    const float rise = 1.0f - p.sink;
    // The mound of mycelium it rises from / sinks into (and travels under while burrowed).
    if (p.sink > 0.02f || b.burrowed) {
        const float k = b.burrowed ? 1.0f : p.sink;
        const float wob = 1.0f + 0.06f * std::sin(time * 14.0f);
        DrawShadow({u.position.x + 6.0f, u.position.y + 10.0f}, d.artRadius * 0.9f * k, 0.35f * look.alpha);
        DrawSpriteEx(assets_->Get(bossNest_), u.position, d.artRadius * 1.25f * k, 0.0f, Tinted(WHITE, look.alpha), wob, wob);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), u.position, d.artRadius * 1.1f * k, 0.0f, gfx::WithAlpha(kSporeGlow, 0.25f * k * look.alpha));
        EndBlendMode();
    }
    if (b.burrowed || rise <= 0.03f) return;
    look.alpha *= Clamp(rise / 0.25f, 0.0f, 1.0f);
    const float R = d.artRadius * look.scale * (0.45f + 0.55f * rise) * (1.0f - 0.04f * p.crouch);
    const float unit = R / 120.0f;
    const float facing = u.facing + p.lean;
    const float deg = facing * kRadToDeg;
    const Vector2 o = Add(u.position, look.jitter);
    auto at = [&](float x, float y) { return Add(o, Rotate({x * unit, y * unit}, facing)); };
    const Color tint = Tinted(look.tint, look.alpha);
    DrawShadow({u.position.x + 16.0f, u.position.y + 26.0f}, R * 1.6f, 0.42f * look.alpha);

    // Hyphae mass and stem, turning slowly.
    DrawSpriteEx(assets_->Get(king_.base), o, R, -p.tail * 4.0f, tint, 1.0f, 1.0f);

    // Tendrils writhing out from under the cap: three tapering segments each.
    const float roots[6] = {0.75f, -0.75f, 1.65f, -1.65f, 2.55f, -2.55f};
    for (int i = 0; i < 6; ++i) {
        const float fi = static_cast<float>(i);
        const float curl = roots[i] > 0.0f ? 1.0f : -1.0f;  // each tendril curls round towards the back
        float ang = facing + roots[i] + 0.12f * std::sin(p.wing + fi * 1.7f) + (i < 2 ? p.lean * 1.5f : 0.0f);
        Vector2 joint = at(std::cos(roots[i]) * 100.0f, std::sin(roots[i]) * 100.0f);
        const float scales[2] = {0.78f, 0.56f};
        for (int k = 0; k < 2; ++k) {
            const float fk = static_cast<float>(k);
            ang += curl * 0.35f * fk + 0.3f * std::sin(p.wing * 1.3f + fi * 1.1f - fk * 0.9f) * (0.6f + 0.4f * p.moving);
            DrawSpriteEx(assets_->Get(king_.tendril), joint, R, ang * kRadToDeg, tint, scales[k] * (0.9f + 0.1f * p.crouch), scales[k],
                         roots[i] > 0.0f);
            joint = Add(joint, Rotate({112.0f * unit * scales[k], 0.0f}, ang));
        }
    }

    // The beast face under the front of the cap, then the cap: tipped back when it wilts (gills bare).
    const float headAngle = facing + p.head;
    const Vector2 faceAt = at(112.0f + 40.0f * p.headReach - 18.0f * p.crouch, 0.0f);
    DrawSpriteEx(assets_->Get(king_.face), faceAt, R, headAngle * kRadToDeg, tint, 1.0f + 0.05f * p.roar, 1.0f);
    const float tip = Clamp(p.cap, -0.3f, 1.0f);
    if (tip > 0.02f) {
        DrawSpriteEx(assets_->Get(king_.gills), at(18.0f * tip, 0.0f), R, deg + p.tail * kRadToDeg * 0.2f, tint, 0.94f, 0.94f);
    }
    const float breathe = 1.0f + 0.015f * std::sin(time * 1.3f);
    const float capX = (1.0f - 0.42f * std::max(0.0f, tip)) * breathe * (1.0f + 0.05f * std::max(0.0f, -tip));
    const float capY = breathe * (1.0f + 0.03f * p.crouch) * (1.0f + 0.05f * std::max(0.0f, -tip));
    const Vector2 capAt = Add(at(-70.0f * std::max(0.0f, tip), 0.0f), {0.0f, -16.0f * unit * (1.0f - p.crouch * 0.5f)});
    // Draw the cap squashed along the facing (tipping back) but still spinning: the spin goes into the art, the
    // squash into a facing-aligned scale.
    DrawSpriteEx(assets_->Get(king_.cap), capAt, R, deg, tint, capX, capY);
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < 7; ++i) {  // the spots glow and turn with the cap
        const float fi = static_cast<float>(i);
        const float a = p.tail + kTau * fi / 7.0f;
        const Vector2 q = Add(capAt, Rotate({std::cos(a) * 92.0f * unit * capX, std::sin(a) * 92.0f * unit * capY}, facing));
        DrawSprite(assets_->Get(softGlow_), q, R * 0.13f, 0.0f, gfx::WithAlpha(kSporeGlow, (0.25f + 0.35f * p.core) * look.alpha));
    }
    EndBlendMode();
    DrawSpriteEx(assets_->Get(king_.crown), Add(capAt, Rotate({-10.0f * unit * tip, 0.0f}, facing)), R, -p.tail * kRadToDeg * 0.6f, tint,
                 capX, capY);

    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), capAt, R * (0.7f + 0.3f * p.core), 0.0f, gfx::WithAlpha(kSporeGlow, (0.1f + 0.22f * p.core) * look.alpha));
    const Color eyes = b.phase >= 3 ? Color{230, 255, 120, 255} : Color{190, 250, 140, 255};
    for (float s : {-1.0f, 1.0f}) {
        const Vector2 e = Add(faceAt, Rotate({70.0f * unit, 24.0f * s * unit}, headAngle));
        DrawSprite(assets_->Get(softGlow_), e, R * 0.12f, 0.0f, gfx::WithAlpha(eyes, (0.5f + 0.4f * p.core) * look.alpha));
    }
    if (u.hitFlash > 0.0f) {
        const Color f = gfx::WithAlpha(Color{120, 100, 140, 255}, 0.7f * u.hitFlash * look.alpha);
        DrawSpriteEx(assets_->Get(king_.cap), capAt, R, deg, f, capX, capY);
    }
    EndBlendMode();
    if (b.exposed > 0.0f) {  // "hit me now": rings close on the bare gills
        const Vector2 c = at(18.0f, 0.0f);
        for (int i = 0; i < 2; ++i) {
            const float t = std::fmod(time * 0.9f + 0.5f * static_cast<float>(i), 1.0f);
            const float r = R * (1.0f - 0.65f * t);
            DrawRing(c, r - 4.0f, r, 0.0f, 360.0f, 64, gfx::WithAlpha(Color{230, 190, 255, 255}, 0.8f * t));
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
        if (s.look == BossShot::Look::Snowball) {
            const float t = Clamp(s.age / s.life, 0.0f, 1.0f);
            const float height = std::sin(kPi * t) * 170.0f;
            const float grow = 1.0f + 0.3f * std::sin(kPi * t);
            DrawShadow({s.position.x + 5.0f, s.position.y + 7.0f}, s.radius * 1.3f, 0.2f + 0.15f * t);
            DrawSprite(assets_->Get(bossSnowball_), {s.position.x, s.position.y - height}, s.radius * 1.15f * grow, s.spin * s.age * kRadToDeg, WHITE);
            continue;
        }
        if (s.look == BossShot::Look::SporePod) {  // lobbed high, lands on its mark
            const float t = Clamp(s.age / s.life, 0.0f, 1.0f);
            const float height = std::sin(kPi * t) * 210.0f;
            const float grow = 1.0f + 0.3f * std::sin(kPi * t);
            DrawShadow({s.position.x + 5.0f, s.position.y + 7.0f}, s.radius * 1.3f, 0.2f + 0.15f * t);
            const Vector2 q{s.position.x, s.position.y - height};
            DrawSprite(assets_->Get(bossPod_), q, s.radius * 4.0f * grow, s.spin * s.age * kRadToDeg, WHITE);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), q, s.radius * 2.2f, 0.0f, gfx::WithAlpha(kSporeGlow, 0.3f));
            EndBlendMode();
            continue;
        }
        if (s.look == BossShot::Look::Spore) {  // a glowing spore ball
            const float out = Clamp((s.life - s.age) / 0.2f, 0.0f, 1.0f) * Clamp(s.age / 0.08f, 0.0f, 1.0f);
            const float wob = 1.0f + 0.12f * std::sin(time * 18.0f + s.spin);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), s.position, s.radius * 2.6f * wob, 0.0f, gfx::WithAlpha(kSporeGlow, 0.45f * out));
            EndBlendMode();
            gfx::FillCircleOutlined(s.position, s.radius * 0.8f * wob, 3.0f, gfx::WithAlpha(Color{150, 84, 220, 255}, out),
                                    gfx::WithAlpha(Color{40, 18, 70, 255}, out));
            DrawCircleV({s.position.x - s.radius * 0.2f, s.position.y - s.radius * 0.2f}, s.radius * 0.35f,
                        gfx::WithAlpha(Color{214, 255, 150, 255}, out));
            continue;
        }
        if (s.look == BossShot::Look::Web) {  // a glob of silk trailing strands back to the jaws
            const float a = std::atan2(s.velocity.y, s.velocity.x);
            const float out = Clamp((s.life - s.age) / 0.2f, 0.0f, 1.0f);
            DrawLineEx(s.from, s.position, 2.0f, gfx::WithAlpha(Color{230, 222, 245, 255}, 0.35f * out));
            DrawShadow({s.position.x + 4.0f, s.position.y + 10.0f}, s.radius * 1.1f, 0.2f * out);
            DrawSprite(assets_->Get(bossWeb_), s.position, s.radius * 7.0f, a * kRadToDeg + 12.0f * std::sin(time * 20.0f + s.spin), Tinted(WHITE, out));
            continue;
        }
        if (s.look == BossShot::Look::Icicle) {  // drops straight down onto its mark
            const float t = Clamp(s.age / s.life, 0.0f, 1.0f);
            DrawShadow(s.to, s.radius * (0.5f + 0.9f * t), 0.15f + 0.3f * t);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawLineEx({s.position.x, s.position.y - 140.0f}, s.position, 10.0f, gfx::WithAlpha(kFrostGlow, 0.25f));
            EndBlendMode();
            DrawSprite(assets_->Get(bossIcicle_), s.position, s.radius * 1.3f, 90.0f, WHITE);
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
            ui::DrawTextCentered(*font, d->openText, {u->position.x, u->position.y - d->artRadius * 1.5f}, 34.0f,
                                 Color{255, 226, 120, 255}, ui::theme::kOutline, 3.0f);
        }
    }
}

}  // namespace elymon
