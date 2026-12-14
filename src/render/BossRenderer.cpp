// Phase 4G drawing of the biome bosses: shrine, arena, telegraphs, bodies, flying pieces. Reads state only.
// Member functions of WorldRenderer, kept in their own file for readability.
#include <algorithm>
#include <array>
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

bool IsCoastLook(StrikeLook look);  // Azure Coast attack looks (CoastBossRenderer.cpp)
bool IsInfernoLook(StrikeLook look);  // Inferno Highlands attack looks (InfernoBossRenderer.cpp)

namespace {
constexpr Color kWarn{240, 82, 58, 255};
constexpr Color kTideGlow{125, 240, 255, 255};
constexpr Color kWarnLight{255, 190, 120, 255};
constexpr Color kSpiritGlow{150, 255, 120, 255};
constexpr Color kAmberGlow{255, 190, 80, 255};
constexpr Color kFrostGlow{150, 228, 255, 255};
constexpr Color kFrostCrack{120, 180, 230, 255};
constexpr Color kSporeGlow{196, 120, 255, 255};
constexpr Color kMagmaGlow{255, 128, 40, 255};

float Hash(float n) {
    const float s = std::sin(n * 127.1f) * 43758.5453f;
    return s - std::floor(s);
}

float PopOut(float t) {  // 0..1, slight overshoot
    const float u = Clamp(t, 0.0f, 1.0f) - 1.0f;
    return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}

bool IsDunesLook(StrikeLook look);  // Golden Dunes attack looks (defined with their art below)

float Smooth01(float x) {
    x = Clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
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
                 find("thorn_colossus", "mask"), find("thorn_colossus", "cactus"), find("thorn_colossus", "core"),
                 find("thorn_colossus", "shutter")};
    ray_ = {find("reefbreaker", "body"), find("reefbreaker", "wing"), find("reefbreaker", "tail")};
    kraken_ = {find("abyssal_kraken", "mantle"), find("abyssal_kraken", "face"), find("abyssal_kraken", "eye")};
    coastShrine_ = find("coast", "shrine");
    coastCoral_ = find("coast", "coral");
    coastInkPool_ = find("coast", "ink_pool");
    coastInkBlob_ = find("coast", "ink_blob");
    dunesWake_ = find("dunes", "sand_wake");
    dunesSlab_ = find("dunes", "slab");
    dunesShard_ = find("dunes", "amber_shard");
    dunesCrack_ = find("dunes", "crack");
    dunesSpine_ = find("dunes", "spine");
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
    InitInfernoArt(assets);
    InitCelestialArt(assets);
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
    DrawCrystalGround(session, time);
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
        const bool coast = defs[i].biome == Biome::AzureCoast;
        const bool inferno = defs[i].biome == Biome::InfernoHighlands;
        DrawShadow({at.x + 8.0f, at.y + 14.0f}, 190.0f, 0.3f * fade);
        DrawSprite(assets_->Get(inferno ? infernoAltar_ : coast ? coastShrine_ : dunes ? dunesAltar_ : ice ? bossAltar_ : shadow ? bossFungalRing_ : bossShrine_), at, 160.0f, 0.0f,
                   Tinted(awake ? Color{170, 170, 160, 255} : WHITE, fade));
        if (!awake) {
            const float pulse = 0.5f + 0.5f * std::sin(time * 1.8f);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), at, 120.0f + 14.0f * pulse, 0.0f,
                       gfx::WithAlpha(inferno ? kMagmaGlow : coast ? kTideGlow : dunes ? kAmberGlow : ice ? kFrostGlow : shadow ? kSporeGlow : kSpiritGlow, (0.16f + 0.16f * pulse) * fade));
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
        if (d->biome == Biome::AzureCoast) {  // the Kraken's dark pool and a ring of coral and wet rock
            DrawKrakenPool(b.home, d->artRadius * 1.45f, grow, time);
            DrawCoastArena(b.home, r, grow, time);
            continue;
        }
        if (d->biome == Biome::InfernoHighlands) {  // basalt outcrops and lava vents round the fight
            DrawInfernoArena(b.home, r, grow, time);
            continue;
        }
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
        if (p.look == BossPatch::Look::Ink) {
            DrawCoastPatch(p, k, fade, time);
            continue;
        }
        if (p.look == BossPatch::Look::Lava) {
            DrawInfernoPatch(p, k, fade, time);
            continue;
        }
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
        if (s.quiet) {  // no red of its own: a pull zone or a safe lane, drawn as sea
            if (IsCoastLook(s.look)) {
                DrawCoastWarning(s, Clamp(1.0f - s.delay / std::max(0.01f, s.delayTotal), 0.0f, 1.0f),
                                 Clamp((s.delayTotal - s.delay) / 0.15f, 0.0f, 1.0f), time);
            }
            if (IsInfernoLook(s.look)) {  // lava welling up where Lava Dominion will flood
                DrawInfernoWarning(s, Clamp(1.0f - s.delay / std::max(0.01f, s.delayTotal), 0.0f, 1.0f),
                                   Clamp((s.delayTotal - s.delay) / 0.15f, 0.0f, 1.0f), time);
            }
            return;
        }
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
        if (IsDunesLook(s.look)) DrawDunesWarning(s, t, in, time);
        if (IsCoastLook(s.look)) DrawCoastWarning(s, t, in, time);
        if (IsInfernoLook(s.look)) DrawInfernoWarning(s, t, in, time);
        return;
    }
    // Roots standing after the hit.
    if (s.linger <= 0.0f) return;
    const float age = -s.delay;
    const float k = PopOut(age / 0.14f) * Clamp((s.linger - age) / 0.22f, 0.0f, 1.0f);
    if (IsDunesLook(s.look)) {
        DrawDunesAfter(s, k, age, time);
        return;
    }
    if (IsCoastLook(s.look)) {
        DrawCoastAfter(s, k, age, time);
        return;
    }
    if (IsInfernoLook(s.look)) {
        DrawInfernoAfter(s, k, age, time);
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
    DrawCrystals(session, time);
    for (const Boss& b : bosses.Bosses()) {
        const BossDef* d = bosses.DefOf(b);
        const Unit* u = session.Units().Get(b.unit);
        if (d == nullptr || u == nullptr) continue;
        if (d->tier == BossTier::Celestial) {
            if (view_.width > 0.0f && !CheckCollisionCircleRec(u->position, d->artRadius * 3.0f, view_)) continue;
            DrawCelestial(b, *d, *u, time);
            if (u->alive) DrawStatusVisuals(u->status, u->position, u->radius, time, u->iceChillVisual > 0.0f);
            continue;
        }
        if (d->biome == Biome::ShadowWoods) DrawShadowExtras(b, *d, session, time);
        if (d->biome == Biome::AzureCoast) DrawCoastExtras(b, *d, session, time);
        if (view_.width > 0.0f && !CheckCollisionCircleRec(u->position, d->artRadius * 3.0f, view_)) continue;
        if (d->id == "ancient_treant") DrawTreant(b, *d, *u, session, time);
        else if (d->id == "duskweaver") DrawDuskweaver(b, *d, *u, session, time);
        else if (d->id == "mycelium_king") DrawMyceliumKing(b, *d, *u, session, time);
        else if (d->id == "rimefang") DrawRimefang(b, *d, *u, time);
        else if (d->id == "frostwing_dragon") DrawFrostwing(b, *d, *u, time);
        else if (d->id == "sandscar_scorpion") DrawSandscar(b, *d, *u, time);
        else if (d->id == "thorn_colossus") DrawColossus(b, *d, *u, time);
        else if (d->id == "reefbreaker") DrawReefbreaker(b, *d, *u, time);
        else if (d->id == "abyssal_kraken") DrawKraken(b, *d, *u, time);
        else if (d->id == "cindermaw") DrawCindermaw(b, *d, *u, time);
        else if (d->id == "infernal_dragon") DrawInfernalDragon(b, *d, *u, time);
        else DrawBrambleback(b, *d, *u, time);
        if (u->alive) DrawStatusVisuals(u->status, u->position, u->radius, time, u->iceChillVisual > 0.0f);
    }
}

// ---------------------------------------------------------------------------------------------
// Golden Dunes attack art. The red telegraph stays the warning; sand, stone and amber are drawn over it and
// always inside its shape, so what the eye follows is exactly what hurts.
// ---------------------------------------------------------------------------------------------
namespace {
constexpr Color kSandLit{255, 230, 170, 255};
constexpr Color kSandMid{226, 184, 120, 255};
constexpr Color kSandDeep{132, 90, 56, 255};
constexpr Color kSafeMark{255, 250, 226, 255};

bool IsDunesLook(StrikeLook look) {
    return look == StrikeLook::SandBreak || look == StrikeLook::SandLane || look == StrikeLook::Sandstorm ||
           look == StrikeLook::AmberRing || look == StrikeLook::Awakening || look == StrikeLook::ThornBloom ||
           look == StrikeLook::SolarHammer;
}

// Pale chevrons walking out through the gap of a Thorn Bloom: the way out.
void DrawEscapeChevrons(Vector2 from, float angle, float radius, float alpha, float time) {
    const Vector2 f = FromAngle(angle), n{-f.y, f.x};
    for (int j = 0; j < 3; ++j) {
        const float x = radius * (1.15f + 0.55f * (static_cast<float>(j) + std::fmod(time * 1.2f, 1.0f)));
        const float a = alpha * Clamp(1.0f - (x / radius - 1.15f) / 1.9f, 0.0f, 1.0f);
        const Vector2 tip = Add(from, Scale(f, x + 40.0f));
        for (float side : {-1.0f, 1.0f}) {
            const Vector2 tail = Add(Add(from, Scale(f, x)), Scale(n, side * 34.0f));
            DrawLineEx(tail, tip, 14.0f, gfx::WithAlpha(Color{90, 60, 36, 255}, a * 0.55f));
            DrawLineEx(tail, tip, 8.0f, gfx::WithAlpha(kSafeMark, a));
        }
    }
}

// A crack drawn as a jagged two-tone line (dark split, amber glow deep inside).
void DrawCrackLine(Vector2 a, Vector2 b, float seed, float reveal, float width, float alpha, float glow) {
    const Vector2 d = Sub(b, a);
    const float len = Length(d);
    if (len < 1.0f || reveal <= 0.0f || alpha <= 0.01f) return;
    const Vector2 f = Scale(d, 1.0f / len), n{-f.y, f.x};
    const int seg = std::max(3, static_cast<int>(len / 34.0f));
    Vector2 prev = a;
    for (int i = 1; i <= seg; ++i) {
        const float k = static_cast<float>(i) / static_cast<float>(seg);
        if (k > reveal + 1e-3f) break;
        const float wob = i == seg ? 0.0f : (Hash(seed + static_cast<float>(i) * 1.7f) - 0.5f) * 26.0f;
        const Vector2 q = Add(Add(a, Scale(f, len * k)), Scale(n, wob));
        DrawLineEx(prev, q, width, gfx::WithAlpha(Color{74, 46, 30, 255}, alpha));
        DrawLineEx(prev, q, width * 0.38f, gfx::WithAlpha(Color{255, 160, 64, 255}, alpha * glow));
        prev = q;
    }
}
}  // namespace

void WorldRenderer::DrawDuneProp(SpriteHandle sprite, Vector2 at, float size, float k, float seed, float alpha) {
    if (k <= 0.02f || alpha <= 0.01f) return;
    const float lean = (Hash(seed) - 0.5f) * 16.0f;
    DrawShadow({at.x + 4.0f, at.y + 4.0f}, size * 0.45f, 0.25f * alpha * Clamp(k, 0.0f, 1.0f));
    DrawSpriteEx(assets_->Get(sprite), at, size, lean, Tinted(WHITE, alpha), 0.7f + 0.3f * Clamp(k, 0.0f, 1.2f), k, false);
}

// A drift of sand: lumps merged into one shape (one ink pass, the shaded fill, the lit top-left of each lump).
void WorldRenderer::DrawSandHeap(Vector2 at, float facing, float size, float alpha) {
    if (size <= 2.0f || alpha <= 0.01f) return;
    constexpr float kLumps[5][3] = {{0.55f, 0.0f, 0.34f}, {0.15f, -0.12f, 0.46f}, {-0.2f, 0.1f, 0.42f}, {-0.55f, -0.04f, 0.3f}, {0.05f, 0.16f, 0.36f}};
    Vector2 c[5];
    float r[5];
    for (int i = 0; i < 5; ++i) {
        c[i] = Add(at, Rotate({kLumps[i][0] * size, kLumps[i][1] * size}, facing));
        r[i] = kLumps[i][2] * size;
    }
    const Color ink = gfx::WithAlpha(Color{120, 82, 52, 255}, alpha);
    for (int i = 0; i < 5; ++i) DrawCircleV(c[i], r[i] + 2.5f, ink);
    for (int i = 0; i < 5; ++i) DrawCircleV(c[i], r[i], gfx::WithAlpha(Color{214, 170, 112, 255}, alpha));
    for (int i = 0; i < 5; ++i) DrawCircleV({c[i].x - r[i] * 0.16f, c[i].y - r[i] * 0.18f}, r[i] * 0.74f, gfx::WithAlpha(Color{240, 208, 152, 255}, alpha));
}

void WorldRenderer::DrawDunesWarning(const BossStrike& s, float t, float in, float time) {
    const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
    const float deg = s.angle * kRadToDeg;
    switch (s.look) {
        case StrikeLook::SandBreak:
            if (s.shape == StrikeShape::Cone) {  // Pincer: sand dragged in towards the claws, the bite line glowing
                for (int i = 0; i < 14; ++i) {
                    const float fi = static_cast<float>(i);
                    const float a = s.angle + (Hash(fi * 3.1f + s.seed) - 0.5f) * s.spread * 0.86f;
                    const float x = std::fmod(time * 1.5f + Hash(fi * 7.3f), 1.0f);
                    const float d0 = Lerp(s.radius * 0.96f, s.radius * 0.38f, x);
                    const Vector2 p0 = Add(s.position, Scale(FromAngle(a), d0));
                    const Vector2 p1 = Add(s.position, Scale(FromAngle(a), d0 - 44.0f));
                    DrawLineEx(p0, p1, 4.0f, gfx::WithAlpha(kSandLit, 0.6f * in * std::sin(kPi * x)));
                }
                const float a0 = (s.angle - s.spread * 0.5f) * kRadToDeg, a1 = (s.angle + s.spread * 0.5f) * kRadToDeg;
                DrawRing(s.position, s.radius * 0.62f - 3.0f, s.radius * 0.62f + 3.0f, a0, a1, 32,
                         gfx::WithAlpha(kSandLit, (0.2f + 0.45f * t) * in));
            } else {  // Burrow breach: the sand turns into a sinkhole where it will burst out
                DrawCircleV(s.position, s.radius * 0.62f * t, gfx::WithAlpha(kSandDeep, 0.28f * in));
                for (int arm = 0; arm < 3; ++arm) {
                    Vector2 prev{};
                    for (int j = 0; j <= 10; ++j) {
                        const float k = static_cast<float>(j) / 10.0f;
                        const float rr = s.radius * 0.95f * (1.0f - k);
                        const float a = kTau * static_cast<float>(arm) / 3.0f + time * 3.4f + k * 2.6f;
                        const Vector2 q = Add(s.position, Scale(FromAngle(a), rr));
                        if (j > 0) DrawLineEx(prev, q, 3.0f + 4.0f * k, gfx::WithAlpha(kSandLit, (0.25f + 0.4f * t) * in));
                        prev = q;
                    }
                }
                if (t > 0.45f) {
                    DrawSprite(assets_->Get(dunesCrack_), s.position, s.radius * 0.62f, s.seed * 57.0f,
                               Tinted(WHITE, Clamp((t - 0.45f) * 2.4f, 0.0f, 1.0f) * in));
                }
            }
            break;
        case StrikeLook::SandLane: {  // Surge: a sand ridge runs down the lane and breaks as it reaches the end
            const float x = s.length * std::pow(t, 1.3f);
            for (float q = 36.0f; q < x - 30.0f; q += 46.0f) {
                const Vector2 c = Add(s.position, Scale(f, q));
                const float a = 0.4f * in * Clamp(q / std::max(1.0f, x), 0.2f, 1.0f);
                DrawLineEx(Add(c, Scale(n, s.half * 0.78f)), Sub(c, Scale(f, 12.0f)), 4.0f, gfx::WithAlpha(kSandLit, a));
                DrawLineEx(Sub(c, Scale(f, 12.0f)), Sub(c, Scale(n, s.half * 0.78f)), 4.0f, gfx::WithAlpha(kSandLit, a));
            }
            if (x > 10.0f) {
                const float wob = 1.0f + 0.08f * std::sin(time * 24.0f);
                DrawSpriteEx(assets_->Get(dunesWake_), Add(s.position, Scale(f, x)), s.half * 1.25f, deg, Tinted(WHITE, in), wob, 1.0f);
            }
            break;
        }
        case StrikeLook::Sandstorm:  // directional streams already blowing down the lane, a far and a near layer
            for (int layer = 0; layer < 2; ++layer) {
                const bool near = layer == 1;
                for (int i = 0; i < 10; ++i) {
                    const float fi = static_cast<float>(i) + (near ? 20.0f : 0.0f);
                    const float x = std::fmod(time * (near ? 1.4f : 0.8f) + Hash(fi * 2.3f + s.seed), 1.0f);
                    const float across = (Hash(fi * 5.1f) - 0.5f) * 1.6f * s.half;
                    const float len = near ? 110.0f : 70.0f;
                    const Vector2 p0 = Add(Add(s.position, Scale(f, x * (s.length - len))), Scale(n, across));
                    DrawLineEx(p0, Add(p0, Scale(f, len)), near ? 4.0f : 10.0f,
                               gfx::WithAlpha(near ? kSandLit : kSandMid, (near ? 0.5f : 0.22f) * in * t * std::sin(kPi * x)));
                }
            }
            break;
        case StrikeLook::AmberRing:
        case StrikeLook::Awakening: {
            const float mid = (s.radius + s.inner) * 0.5f;
            const bool big = s.look == StrikeLook::Awakening;
            const int count = std::max(10, static_cast<int>(mid * kTau / (big ? 120.0f : 90.0f)));
            for (int i = 0; i < count; ++i) {  // amber tips pushing up through the band
                const float fi = static_cast<float>(i);
                const float at = mid + (Hash(fi + s.seed) - 0.5f) * (s.radius - s.inner) * 0.5f;
                const Vector2 q = Add(s.position, Scale(FromAngle(kTau * fi / static_cast<float>(count) + s.seed), at));
                if (CheckCollisionCircleRec(q, 60.0f, view_)) DrawDuneProp(dunesShard_, q, 26.0f + 10.0f * Hash(fi * 1.9f), 0.32f * t * in, fi + s.seed, 1.0f);
            }
            BeginBlendMode(BLEND_ADDITIVE);
            // A bright arc closes round the band: when it meets itself the ring goes off.
            DrawRing(s.position, mid - 4.0f, mid + 4.0f, -90.0f, -90.0f + 360.0f * t, 120, gfx::WithAlpha(kAmberGlow, 0.65f * in));
            if (big && in > 0.5f) {  // light running out from the core along the ground to this ring
                for (int i = 0; i < 8; ++i) {
                    const float a = s.seed + kTau * static_cast<float>(i) / 8.0f;
                    const float r0 = std::max(170.0f, s.inner - 330.0f), r1 = Lerp(r0, s.inner, t);
                    DrawLineEx(Add(s.position, Scale(FromAngle(a), r0)), Add(s.position, Scale(FromAngle(a), r1)), 6.0f,
                               gfx::WithAlpha(kAmberGlow, 0.45f * in));
                }
            }
            EndBlendMode();
            // The inside of the band stays safe: pale dashes along its inner edge.
            if (s.inner > 40.0f) {
                const int dashes = std::max(12, static_cast<int>(s.inner * kTau / 60.0f));
                for (int i = 0; i < dashes; ++i) {
                    const float a = 360.0f * static_cast<float>(i) / static_cast<float>(dashes) + time * 8.0f;
                    DrawRing(s.position, s.inner - 16.0f, s.inner - 11.0f, a, a + 180.0f / static_cast<float>(dashes), 4,
                             gfx::WithAlpha(kSafeMark, 0.55f * in));
                }
            }
            break;
        }
        case StrikeLook::ThornBloom: {  // tips of spines pierce the sand; the centre one points to the gap
            for (int i = 0; i < 5; ++i) {
                const float fi = static_cast<float>(i);
                const Vector2 q = i == 0 ? s.position : Add(s.position, Scale(FromAngle(s.seed + kTau * fi / 4.0f), s.radius * 0.5f));
                DrawCrackLine(s.position, q, s.seed + fi, 1.0f, 6.0f, 0.4f * t * in, 0.0f);
                DrawDuneProp(dunesSpine_, q, (i == 0 ? 40.0f : 30.0f), 0.3f * t * in, fi + s.seed, 1.0f);
            }
            if (s.part == 0) DrawEscapeChevrons(s.position, s.angle, s.radius * 1.6f, 0.85f * in, time);
            break;
        }
        case StrikeLook::SolarHammer:
            if (s.shape == StrikeShape::Cone) {  // Sun Hammer: a sun gathers on the spot the fist will land
                const Vector2 at = Add(s.position, Scale(f, s.radius * 0.6f));
                const float lock = Lerp(s.radius * 0.55f, 46.0f, t);
                DrawRing(at, lock - 4.0f, lock + 4.0f, 0.0f, 360.0f, 64, gfx::WithAlpha(kSandLit, 0.8f * in));
                BeginBlendMode(BLEND_ADDITIVE);
                DrawSprite(assets_->Get(softGlow_), at, 30.0f + 60.0f * t, 0.0f, gfx::WithAlpha(Color{255, 150, 60, 255}, (0.15f + 0.4f * t) * in));
                EndBlendMode();
            } else {  // Ancient Quake: a crack runs out from the last slab to this one, then the ground bulges
                const float spacing = s.radius * 1.875f;  // range / count of the move (840 / 4)
                const Vector2 from = Sub(s.position, Scale(f, spacing));
                DrawCrackLine(from, s.position, s.seed, Clamp(t * 1.25f, 0.0f, 1.0f), 9.0f, 0.85f * in, 0.9f);
                if (t > 0.65f) {
                    DrawDuneProp(dunesSlab_, {s.position.x, s.position.y + s.radius * 0.2f}, s.radius * 0.8f,
                                 0.3f * (t - 0.65f) / 0.35f, s.seed, in);
                }
            }
            break;
        default: break;
    }
}

void WorldRenderer::DrawDunesAfter(const BossStrike& s, float k, float age, float time) {
    const Vector2 f = FromAngle(s.angle), n{-f.y, f.x};
    const float deg = s.angle * kRadToDeg;
    const float fade = Clamp((s.linger - age) / 0.3f, 0.0f, 1.0f);
    switch (s.look) {
        case StrikeLook::SandBreak:
            if (s.shape == StrikeShape::Cone) {  // sand shoved aside: drifts heaped along both edges of the bite
                for (float side : {-1.0f, 1.0f}) {
                    const float a = s.angle + side * s.spread * 0.5f;
                    for (int i = 0; i < 3; ++i) {
                        const float x = s.radius * (0.45f + 0.22f * static_cast<float>(i));
                        const Vector2 q = Add(s.position, Scale(FromAngle(a), x));
                        DrawSandHeap(q, a, (34.0f + 8.0f * static_cast<float>(i)) * k, fade);
                    }
                }
            } else {  // the breach: a crater rim, a dark hollow and broken stones
                DrawCircleV(s.position, s.radius * 0.7f * k, gfx::WithAlpha(kSandDeep, 0.3f * fade));
                DrawSprite(assets_->Get(dunesCrack_), s.position, s.radius * 0.7f, s.seed * 57.0f, Tinted(WHITE, fade));
                for (int i = 0; i < 8; ++i) {
                    const float a = s.seed + kTau * static_cast<float>(i) / 8.0f;
                    const Vector2 q = Add(s.position, Scale(FromAngle(a), s.radius * 0.92f * k));
                    DrawSandHeap(q, a + kPi * 0.5f, 40.0f * k, fade);
                }
                for (int i = 0; i < 7; ++i) {
                    const float fi = static_cast<float>(i);
                    const Vector2 q = Add(s.position, Scale(FromAngle(s.seed * 3.0f + fi * 0.9f), s.radius * (0.4f + 0.7f * Hash(fi + s.seed)) * k));
                    gfx::FillCircleOutlined(q, 5.0f + 5.0f * Hash(fi * 1.3f), 2.0f, gfx::WithAlpha(Color{222, 176, 118, 255}, fade),
                                            gfx::WithAlpha(Color{73, 48, 45, 255}, fade));
                }
            }
            break;
        case StrikeLook::SandLane:  // the ridge broke along the whole lane: a wall of sand slumping back down
            for (float x = 40.0f; x < s.length; x += 86.0f) {
                const float h = Hash(x * 0.01f + s.seed);
                const Vector2 q = Add(Add(s.position, Scale(f, x)), Scale(n, (h - 0.5f) * s.half * 0.4f));
                const float slump = k * (0.55f + 0.45f * fade);
                DrawSpriteEx(assets_->Get(dunesWake_), q, s.half * (0.95f + 0.3f * h), deg, Tinted(WHITE, fade), 1.0f, slump);
            }
            break;
        case StrikeLook::Sandstorm:  // layered streams still racing down the lane, thinning out
            for (int layer = 0; layer < 2; ++layer) {
                const bool near = layer == 1;
                for (int i = 0; i < 16; ++i) {
                    const float fi = static_cast<float>(i) + (near ? 40.0f : 0.0f);
                    const float x = std::fmod(time * (near ? 2.2f : 1.3f) + Hash(fi * 2.3f + s.seed), 1.0f);
                    const float across = (Hash(fi * 5.1f) - 0.5f) * 1.7f * s.half;
                    const float len = near ? 150.0f : 100.0f;
                    const Vector2 p0 = Add(Add(s.position, Scale(f, x * (s.length - len))), Scale(n, across));
                    DrawLineEx(p0, Add(p0, Scale(f, len)), near ? 5.0f : 14.0f,
                               gfx::WithAlpha(near ? kSandLit : kSandMid, (near ? 0.7f : 0.32f) * fade * std::sin(kPi * x)));
                }
            }
            break;
        case StrikeLook::AmberRing:
        case StrikeLook::Awakening: {  // amber crystals crack out of the band, flare, then sink back
            const float mid = (s.radius + s.inner) * 0.5f;
            const bool big = s.look == StrikeLook::Awakening;
            const int count = std::max(10, static_cast<int>(mid * kTau / (big ? 120.0f : 90.0f)));
            for (int i = 0; i < count; ++i) {
                const float fi = static_cast<float>(i);
                const float at = mid + (Hash(fi + s.seed) - 0.5f) * (s.radius - s.inner) * 0.5f;
                const Vector2 q = Add(s.position, Scale(FromAngle(kTau * fi / static_cast<float>(count) + s.seed), at));
                if (CheckCollisionCircleRec(q, 80.0f, view_)) {
                    DrawDuneProp(dunesShard_, q, (big ? 46.0f : 38.0f) + 14.0f * Hash(fi * 1.9f), k * (0.4f + 0.6f * fade), fi + s.seed, 1.0f);
                }
            }
            BeginBlendMode(BLEND_ADDITIVE);
            DrawRing(s.position, s.inner, s.radius, 0.0f, 360.0f, 120, gfx::WithAlpha(kAmberGlow, (big ? 0.1f : 0.16f) * fade * k));
            EndBlendMode();
            break;
        }
        case StrikeLook::ThornBloom:  // a thicket of spines and a cactus burst out of the circle
            for (int i = 0; i < 6; ++i) {
                const float a = static_cast<float>(i) * kTau / 6.0f + s.seed;
                DrawDuneProp(dunesSpine_, Add(s.position, Scale(FromAngle(a), s.radius * 0.55f)), s.radius * 0.6f, k * fade, s.seed + static_cast<float>(i), 1.0f);
            }
            DrawSpriteEx(assets_->Get(colossus_.cactus), {s.position.x, s.position.y + s.radius * 0.15f}, s.radius * 0.9f,
                         std::sin(s.seed) * 10.0f, Tinted(WHITE, fade), 0.85f, k);
            if (s.part == 0 && age < 0.45f) DrawEscapeChevrons(s.position, s.angle, s.radius * 1.6f, 0.85f * fade, time);
            break;
        case StrikeLook::SolarHammer:
            if (s.shape == StrikeShape::Cone) {  // the crater of the blow and its shock ring rolling outwards
                const Vector2 at = Add(s.position, Scale(f, s.radius * 0.6f));
                DrawSprite(assets_->Get(dunesCrack_), at, s.radius * 0.55f, s.seed * 57.0f, Tinted(WHITE, fade));
                DrawSprite(assets_->Get(dunesCrack_), at, s.radius * 0.45f, s.seed * 57.0f + 70.0f, Tinted(WHITE, fade));
                const float wave = 40.0f + s.radius * 0.7f * Clamp(age / 0.35f, 0.0f, 1.0f);
                DrawRing(at, wave - 10.0f, wave, 0.0f, 360.0f, 64, gfx::WithAlpha(kSandLit, 0.7f * Clamp(1.0f - age / 0.4f, 0.0f, 1.0f)));
            } else {  // sandstone slabs heaved out of the ground, a big one and two small
                DrawDuneProp(dunesSlab_, {s.position.x - s.radius * 0.45f, s.position.y - s.radius * 0.1f}, s.radius * 0.8f, k * fade, s.seed + 1.0f, 1.0f);
                DrawDuneProp(dunesSlab_, {s.position.x + s.radius * 0.45f, s.position.y - s.radius * 0.05f}, s.radius * 0.72f, k * fade, s.seed + 2.0f, 1.0f);
                DrawDuneProp(dunesSlab_, {s.position.x, s.position.y + s.radius * 0.25f}, s.radius * 1.2f, k * fade, s.seed, 1.0f);
            }
            break;
        default: break;
    }
}

// Sandscar Scorpion: drawn along its facing. Every joint follows BossPose (DunesPose in DunesBosses.cpp).
void WorldRenderer::DrawSandscar(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    const BossBody look = BodyLook(b, u, time);
    const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
    const float fall = b.state == BossState::Dying ? t : 0.0f;
    const float r = d.artRadius * look.scale * (1.0f + 0.04f * p.roar);
    const float unit = r / 120.0f;
    const float sink = Clamp(p.sink, 0.0f, 1.0f);
    const float angle = u.facing + p.lean * 0.5f;
    const float deg = angle * kRadToDeg;
    const float bob = std::sin(p.walk * 3.0f) * 1.6f * Clamp(p.moving, 0.0f, 1.0f);
    const float lunge = p.headReach * 120.0f;
    const float squat = 1.0f - 0.05f * p.crouch;
    Color tint = Tinted(look.tint, look.alpha);
    if (u.hitFlash > 0.1f) tint = Tinted({255, 193, 160, 255}, look.alpha);
    // Sinking: the shell takes the colour of the sand it slides into.
    const Color sandTint{222, 186, 132, 255};
    auto sunk = [&](Color c, float amount) {
        return Color{static_cast<unsigned char>(Lerp(c.r, sandTint.r, amount)), static_cast<unsigned char>(Lerp(c.g, sandTint.g, amount)),
                     static_cast<unsigned char>(Lerp(c.b, sandTint.b, amount)), c.a};
    };
    const float bodyAlpha = 1.0f - Smooth01((sink - 0.6f) / 0.32f);
    tint = Tinted(sunk(tint, 0.55f * sink), bodyAlpha);
    auto at = [&](float x, float y) { return Add(Add(u.position, look.jitter), Rotate({x * unit, (y + bob) * unit}, angle)); };
    auto part = [&](SpriteHandle handle, float x, float y, float turn, float sx, float sy, bool mirror = false, Color c = WHITE) {
        DrawSpriteEx(assets_->Get(handle), at(x, y), r, deg + turn, c, sx, sy, mirror);
    };
    DrawShadow(Add(u.position, {7.0f, 15.0f}), r * 1.3f * (1.0f - 0.5f * sink), 0.36f * look.alpha * (1.0f - sink));

    if (bodyAlpha > 0.02f) {
        // Legs: two alternating sets of four, stepping with the gait, splayed when it crouches, gone under the sand.
        const float legShow = 1.0f - Smooth01(sink / 0.5f);
        if (legShow > 0.05f) {
            for (float side : {-1.0f, 1.0f}) {
                for (int i = 0; i < 4; ++i) {
                    const float ph = p.walk * 1.5f + (i % 2 == 0 ? 0.0f : kPi) + (side > 0.0f ? kPi : 0.0f);
                    const float swing = std::sin(ph) * 17.0f * Clamp(p.moving, 0.0f, 1.0f);
                    const float raised = std::cos(ph) > 0.0f ? 0.05f * Clamp(p.moving, 0.0f, 1.0f) : 0.0f;
                    const float splay = 8.0f * p.crouch + 6.0f * p.roar - side * p.lean * 30.0f;
                    part(scorpion_.leg, -76.0f + static_cast<float>(i) * 35.0f, side * 40.0f, side * (55.0f - 19.0f * static_cast<float>(i) + swing + splay),
                         legShow * (1.0f + raised), legShow * (1.0f + raised), side < 0.0f, tint);
                }
            }
        }
        // Claws: open outwards (armAngle), thrust forward (armReach); a snap swoosh after Pincer.
        const float clawShow = 1.0f - 0.55f * Smooth01(sink / 0.6f);
        for (float side : {-1.0f, 1.0f}) {
            const std::size_t i = side < 0.0f ? 0 : 1;
            const float open = p.armAngle[i] * kRadToDeg * 0.8f;
            part(scorpion_.claw, 43.0f + p.armReach[i] * 60.0f + lunge * 0.5f, side * 48.0f * (1.0f + 0.1f * p.armAngle[i]),
                 side * (23.0f + open), clawShow, clawShow, side < 0.0f, tint);
        }
        part(scorpion_.body, lunge * 0.4f, 0.0f, 0.0f, squat, squat * (1.0f + 0.016f * std::sin(time * 2.7f)), false, tint);
        // Tail: sways at rest, arches over the back to charge the stinger, hammers down to release it.
        const float arch = std::max(0.0f, p.tail), slam = std::max(0.0f, -p.tail);
        const float tailTurn = std::sin(time * 2.2f) * 6.0f * (1.0f - arch) + p.tail * 100.0f + 24.0f * fall;
        const float tailScale = (1.0f + 0.16f * arch - 0.12f * slam) * (1.0f - 0.4f * Smooth01(sink / 0.7f));
        part(scorpion_.tail, -74.0f, -4.0f, tailTurn, tailScale, tailScale, false, tint);
        // The amber stinger glows: brighter as it charges, flaring as it strikes.
        const Vector2 sting = at(-74.0f + 0.0f, -4.0f);
        const Vector2 tip = Add(sting, Scale(Rotate({-28.0f, -78.0f}, (tailTurn * kDegToRad) + angle), unit * tailScale));
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), tip, 16.0f + 34.0f * p.core, 0.0f, gfx::WithAlpha(kAmberGlow, (0.2f + 0.6f * p.core) * bodyAlpha * look.alpha));
        if (b.move == "pincer" && b.state == BossState::Recover && b.stateTime < 0.2f) {  // the snap: two swooshes meeting
            const float k = 1.0f - b.stateTime / 0.2f;
            const float reach = (43.0f + 110.0f) * unit;
            for (float side : {-1.0f, 1.0f}) {
                const float a0 = deg + side * 55.0f, a1 = deg + side * 6.0f;
                DrawRing(u.position, reach - 8.0f, reach + 8.0f, std::min(a0, a1), std::max(a0, a1), 16, gfx::WithAlpha(kSandLit, 0.75f * k));
            }
        }
        EndBlendMode();
    }
    // The sand closing over it: heaped drifts round the shell, ripples while it moves through the surface.
    if (sink > 0.03f) {
        const float heap = Smooth01(sink / 0.35f) * (1.0f - Smooth01((sink - 0.6f) / 0.3f));  // gone once it is all under
        const int lumps = 10;
        for (int i = 0; i < lumps; ++i) {
            const float a = angle + kTau * static_cast<float>(i) / static_cast<float>(lumps);
            const Vector2 q = Add(u.position, Rotate({std::cos(a - angle) * r * 0.86f, std::sin(a - angle) * r * 0.62f}, angle));
            if (heap > 0.02f) DrawSandHeap(q, a + kPi * 0.5f, r * (0.3f + 0.18f * sink) * heap, look.alpha);
        }
        if (sink < 0.97f && (b.move == "burrow" || b.move == "emerge")) {
            const float wave = std::fmod(time * 2.5f, 1.0f);
            DrawRing(u.position, r * (0.9f + 0.6f * wave), r * (0.9f + 0.6f * wave) + 4.0f, 0.0f, 360.0f, 48,
                     gfx::WithAlpha(kSandLit, 0.6f * (1.0f - wave)));
        }
    }
    if (sink > 0.5f) {  // under the sand: a travelling mound and the wake it ploughs behind it
        const float show = Smooth01((sink - 0.5f) / 0.4f) * look.alpha;
        const float ripple = std::sin(time * 12.0f);
        if (b.burrowed) {  // the furrow it ploughs: smaller drifts falling behind
            for (int i = 4; i >= 1; --i) {
                const float fi = static_cast<float>(i);
                const Vector2 q = Sub(u.position, Scale(FromAngle(u.facing), r * 0.42f * fi));
                DrawSandHeap(Add(q, Scale(FromAngle(u.facing + kPi * 0.5f), std::sin(time * 9.0f + fi) * 6.0f)), u.facing, r * (0.5f - 0.08f * fi), show * (1.0f - 0.18f * fi));
            }
        }
        DrawSandHeap(u.position, u.facing, r * 0.62f * (1.0f + ripple * 0.05f), show);
        if (b.burrowed) {  // the tip of the stinger cutting through the crest
            const Vector2 fin = Sub(u.position, Scale(FromAngle(u.facing), r * 0.15f));
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), fin, 22.0f, 0.0f, gfx::WithAlpha(kAmberGlow, 0.5f * show));
            EndBlendMode();
        }
    }
}

// Thorn Colossus: drawn upright (never rotated); its head, arms and lean show which way it faces.
void WorldRenderer::DrawColossus(const Boss& b, const BossDef& d, const Unit& u, float time) {
    const BossPose& p = b.pose;
    const BossBody look = BodyLook(b, u, time);
    const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
    const float fall = b.state == BossState::Dying ? t : 0.0f;
    const float r = d.artRadius * look.scale;
    const float unit = r / 120.0f;
    const float sink = Clamp(p.sink, 0.0f, 1.0f);
    Color tint = Tinted(look.tint, look.alpha);
    if (u.hitFlash > 0.1f) tint = Tinted({255, 193, 160, 255}, look.alpha);
    const float walk = Clamp(p.moving, 0.0f, 1.0f);
    const float stomp = std::fabs(std::sin(p.walk)) * walk;  // the body drops as each foot lands
    const float breathe = std::sin(time * 1.7f) * 2.5f * (1.0f - walk);
    const float crouch = p.crouch;
    const float air = b.move == "leap" ? Clamp(b.altitude, 0.0f, 1.0f) : 0.0f;  // the Colossus leap
    const float rise = sink * 110.0f + fall * 64.0f - air * 150.0f;  // still under the sand / slumping / in the air
    const float scaleY = std::max(0.1f, (1.0f - 0.5f * sink) * (1.0f - fall * 0.42f));
    const float bodyY = (-11.0f + breathe + 10.0f * crouch - 4.0f * stomp) * scaleY;
    const float squash = 1.0f - 0.12f * crouch;
    const float swayX = p.lean * 40.0f + std::sin(p.walk) * 3.0f * walk;
    const float swayDeg = p.lean * kRadToDeg * 0.5f;
    const Vector2 face = FromAngle(u.facing);
    auto at = [&](float x, float y) { return Add(Add(u.position, look.jitter), {x * unit, y * unit + rise * unit}); };
    auto part = [&](SpriteHandle handle, float x, float y, float turn, float sx, float sy, bool mirror = false) {
        DrawSpriteEx(assets_->Get(handle), at(x, y), r, turn, tint, sx, sy, mirror);
    };
    DrawShadow(Add(u.position, {7.0f, 15.0f}), r * 1.53f * (1.0f + 0.04f * crouch) * (1.0f - 0.35f * air),
               0.36f * look.alpha * (1.0f - sink) * (1.0f - 0.45f * air));
    // Feet plant first; a foot lifts as the other carries the weight.
    for (float side : {-1.0f, 1.0f}) {
        const float lift = std::max(0.0f, std::sin(p.walk + (side > 0.0f ? kPi : 0.0f))) * 12.0f * walk;
        part(colossus_.foot, side * 49.0f, (67.0f - lift) * scaleY, side * 8.0f, 1.0f, scaleY);
    }
    // Shoulder cacti ride on the body.
    for (float side : {-1.0f, 1.0f}) {
        part(colossus_.cactus, swayX + side * 68.0f, (-69.0f + 12.0f * crouch) * scaleY, side * (18.0f + p.armAngle[side < 0.0f ? 0 : 1] * 12.0f) + swayDeg, 0.89f, scaleY);
        part(colossus_.cactus, swayX + side * 34.0f, (-82.0f + 12.0f * crouch) * scaleY, side * 9.0f + swayDeg, 0.53f, 0.72f * scaleY);
    }
    part(colossus_.body, swayX, bodyY, swayDeg, 1.0f, squash * scaleY);
    // Veins: sunlight running out from the core to the shoulders, hips and crown. A pulse travels along them.
    const Vector2 coreAt = at(swayX, (-22.0f + breathe + 10.0f * crouch - 4.0f * stomp) * scaleY);
    const float veins = Clamp(p.veins, 0.0f, 1.0f) * look.alpha;
    if (veins > 0.04f) {
        static constexpr float kVeins[5][4][2] = {
            {{0, 0}, {-26, -18}, {-46, -40}, {-72, -52}}, {{0, 0}, {26, -18}, {46, -40}, {72, -52}},
            {{0, 0}, {-20, 22}, {-34, 44}, {-46, 62}},    {{0, 0}, {20, 22}, {34, 44}, {46, 62}},
            {{0, 0}, {-10, -30}, {6, -48}, {0, -66}}};
        BeginBlendMode(BLEND_ADDITIVE);
        for (int v = 0; v < 5; ++v) {
            Vector2 prev = coreAt;
            for (int j = 1; j < 4; ++j) {
                const Vector2 q = Add(coreAt, {kVeins[v][j][0] * unit, kVeins[v][j][1] * unit * squash * scaleY});
                const float pulse = std::fmod(time * 1.6f + static_cast<float>(v) * 0.13f, 1.0f);
                const float near = 1.0f - Clamp(std::fabs(pulse - static_cast<float>(j) / 3.0f) * 4.0f, 0.0f, 1.0f);
                DrawLineEx(prev, q, (5.0f + 3.0f * near) * unit, gfx::WithAlpha(kAmberGlow, (0.3f + 0.4f * near) * veins));
                DrawLineEx(prev, q, 2.0f * unit, gfx::WithAlpha(Color{255, 244, 200, 255}, 0.5f * veins));
                prev = q;
            }
        }
        EndBlendMode();
    }
    // Arms: lift from hanging to overhead, swing out, and aim the fist at the spot each blow lands.
    const Vector2 aimPoint = b.move == "thorn_bloom" ? b.aim : Add(u.position, Scale(face, r * 1.3f));
    std::array<Vector2, 2> fist{};
    for (float side : {-1.0f, 1.0f}) {
        const std::size_t i = side < 0.0f ? 0 : 1;
        const float lift = Clamp(p.armLift[i], -0.25f, 1.25f);
        float turn = -side * (15.0f + 150.0f * lift + p.armAngle[i] * 35.0f) + swayDeg;
        float stretch = 1.0f + 0.06f * std::max(0.0f, lift);
        const Vector2 shoulder = at(swayX + side * (92.0f + 6.0f * p.vent + fall * 28.0f), (-58.0f + breathe + 14.0f * crouch - 4.0f * stomp + fall * 24.0f) * scaleY);
        const float reach = Clamp(p.armReach[i], 0.0f, 1.0f);
        if (reach > 0.01f) {
            const Vector2 to = Sub(aimPoint, shoulder);
            float want = std::atan2(to.y, to.x) * kRadToDeg - 90.0f;
            want = turn + std::remainder(want - turn, 360.0f);
            turn = Lerp(turn, want, reach);
            stretch = Lerp(stretch, Clamp(Length(to) / (135.0f * unit), 0.85f, 1.4f), reach);
        }
        DrawSpriteEx(assets_->Get(colossus_.arm), shoulder, r, turn, tint, 1.0f, stretch * scaleY, false);
        fist[i] = Add(shoulder, Rotate({0.0f, 128.0f * unit * stretch * scaleY}, turn * kDegToRad));
        if (veins > 0.04f) {  // the light runs down the arm too
            BeginBlendMode(BLEND_ADDITIVE);
            DrawLineEx(shoulder, Lerp(shoulder, fist[i], 0.8f), 5.0f * unit, gfx::WithAlpha(kAmberGlow, 0.35f * veins));
            EndBlendMode();
        }
    }
    if (b.move == "sun_hammer" && b.state == BossState::Windup) {  // the sun gathered in the raised fist
        const float k = Clamp(b.stateTime / 1.1f, 0.0f, 1.0f);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSprite(assets_->Get(softGlow_), fist[b.arm == 0 ? 0 : 1], (40.0f + 70.0f * k) * unit, 0.0f, gfx::WithAlpha(kAmberGlow, 0.25f + 0.55f * k));
        EndBlendMode();
    }
    // The mask turns a little towards where it faces and rears back with a roar.
    part(colossus_.mask, swayX * 1.2f + face.x * 7.0f, (-90.0f + breathe + 16.0f * crouch - 4.0f * stomp + face.y * 4.0f - 6.0f * p.roar) * scaleY,
         swayDeg * 1.2f + face.x * 4.0f, 1.0f + 0.04f * p.roar, scaleY * (1.0f + 0.04f * p.roar));
    // The core: shut behind stone shutters, rattling and leaking light before a vent, thrown open when venting.
    const float vent = Clamp(p.vent, 0.0f, 1.0f);
    const float pulse = 1.0f + 0.06f * std::sin(time * (b.exposed > 0.0f ? 8.0f : 3.0f)) + 0.04f * vent;
    DrawSpriteEx(assets_->Get(colossus_.core), coreAt, r, 0.0f, tint, pulse, pulse * scaleY, false);
    BeginBlendMode(BLEND_ADDITIVE);
    DrawSprite(assets_->Get(softGlow_), coreAt, r * pulse * (0.3f + 0.22f * p.core + 0.15f * vent), 0.0f,
               gfx::WithAlpha(kAmberGlow, (0.12f + 0.3f * p.core + 0.25f * vent) * look.alpha));
    EndBlendMode();
    const float slide = 30.0f * vent * unit;
    const float closed = 1.0f - vent;
    DrawSpriteEx(assets_->Get(colossus_.shutter), Add(coreAt, {-slide, 0.0f}), r, 0.0f, Tinted(tint, 0.35f + 0.65f * closed), 1.0f, scaleY, false);
    DrawSpriteEx(assets_->Get(colossus_.shutter), Add(coreAt, {slide, 0.0f}), r, 180.0f, Tinted(tint, 0.35f + 0.65f * closed), 1.0f, scaleY, true);
    if (closed > 0.3f) {  // the seam between the shutters: heat showing through
        const float heat = Clamp(0.15f + 0.6f * p.veins + 0.3f * vent, 0.0f, 1.0f);
        BeginBlendMode(BLEND_ADDITIVE);
        DrawLineEx(Add(coreAt, {0.0f, -40.0f * unit * scaleY}), Add(coreAt, {0.0f, 38.0f * unit * scaleY}), (3.0f + 4.0f * heat) * unit,
                   gfx::WithAlpha(Color{255, 210, 110, 255}, heat * look.alpha));
        EndBlendMode();
    }
    // Three sun marks under the core: one lights per attack; at three the core vents.
    for (int i = 0; i < 3; ++i) {
        const float fi = static_cast<float>(i) - 1.0f;
        const Vector2 q = at(swayX + fi * 22.0f, (26.0f + std::fabs(fi) * -5.0f + 10.0f * crouch) * scaleY);
        bool lit = b.exposed > 0.0f || i < b.step;
        if (!lit && i == b.step && b.state == BossState::Windup && b.step == 2) lit = std::sin(time * 18.0f) > 0.0f;  // the third one blinks
        gfx::FillCircleOutlined(q, 6.0f * unit, 2.0f * unit, lit ? Color{255, 196, 84, 255} : Color{110, 80, 56, 255}, gfx::WithAlpha(Color{73, 48, 45, 255}, look.alpha));
        if (lit) {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), q, 16.0f * unit, 0.0f, gfx::WithAlpha(kAmberGlow, 0.5f * look.alpha));
            EndBlendMode();
        }
    }
    // Still half under the altar sand while it climbs out.
    if (sink > 0.02f) {
        const float heap = Smooth01(sink / 0.2f);
        for (int i = 0; i < 7; ++i) {
            const float fi = static_cast<float>(i) - 3.0f;
            const Vector2 q = Add(u.position, {fi * 42.0f * unit, (78.0f - std::fabs(fi) * 6.0f) * unit});
            DrawSandHeap(q, fi * 0.15f, r * (0.26f + 0.2f * sink) * heap, look.alpha);
        }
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
        if (s.look == BossShot::Look::Crystal) {
            const Boss* owner = s.boss >= 0 && s.boss < static_cast<int>(session.Bosses().Bosses().size())
                                    ? &session.Bosses().Bosses()[static_cast<std::size_t>(s.boss)] : nullptr;
            const BossDef* od = owner != nullptr ? session.Bosses().DefOf(*owner) : nullptr;
            DrawCelestialShot(s, od != nullptr ? od->biome : Biome::VerdantForest, time);
            continue;
        }
        if (s.look == BossShot::Look::Ink) {
            DrawCoastShot(s, time);
            continue;
        }
        if (s.look == BossShot::Look::Coal || s.look == BossShot::Look::Meteor) {
            DrawInfernoShot(s, time);
            continue;
        }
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
        if (s.look == BossShot::Look::Venom) {  // Duskweaver's venom glob: lobbed, wobbling, dripping
            const float t = Clamp(s.age / s.life, 0.0f, 1.0f);
            const float height = std::sin(kPi * t) * 150.0f;
            DrawShadow({s.position.x + 4.0f, s.position.y + 6.0f}, s.radius * 1.1f, 0.15f + 0.2f * t);
            const Vector2 q{s.position.x, s.position.y - height};
            const Vector2 v = Sub(s.to, s.from);
            const float a = std::atan2(v.y - std::cos(kPi * t) * 600.0f, v.x);
            const float wob = 1.0f + 0.15f * std::sin(time * 22.0f + s.spin);
            for (int i = 1; i <= 3; ++i) {  // a short trail of drops
                const float back = static_cast<float>(i) * s.radius * 0.7f;
                DrawCircleV(Sub(q, Scale(FromAngle(a), back)), s.radius * (0.45f - 0.1f * static_cast<float>(i)), Color{118, 186, 64, 200});
            }
            DrawEllipse(static_cast<int>(q.x), static_cast<int>(q.y), s.radius * 1.15f * wob + 3.0f, s.radius / wob + 3.0f, Color{43, 29, 26, 255});
            DrawEllipse(static_cast<int>(q.x), static_cast<int>(q.y), s.radius * 1.15f * wob, s.radius / wob, Color{124, 196, 70, 255});
            DrawCircleV({q.x + s.radius * 0.2f, q.y + s.radius * 0.2f}, s.radius * 0.45f, Color{92, 54, 130, 220});
            DrawCircleV({q.x - s.radius * 0.35f, q.y - s.radius * 0.3f}, s.radius * 0.25f, Color{214, 255, 150, 255});
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSprite(assets_->Get(softGlow_), q, s.radius * 2.0f, 0.0f, gfx::WithAlpha(Color{176, 236, 96, 255}, 0.25f));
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
        if (d->tier == BossTier::Celestial) {  // a small bar with its level over each Celestial (the Elite has the HUD bar)
            if (const Unit* cu = session.Units().Get(b.unit); cu != nullptr && CheckCollisionCircleRec(cu->position, 400.0f, view_)) {
                DrawCelestialBar(b, *d, *cu, font);
            }
            continue;
        }
        for (int id : b.nodes) {
            const Unit* n = session.Units().Get(id);
            if (n == nullptr || !n->alive) continue;
            const Vector2 c{n->position.x, n->position.y - n->radius - 14.0f};
            DrawRectangleRounded({c.x - 34.0f, c.y - 5.0f, 68.0f, 10.0f}, 1.0f, 8, Color{24, 18, 12, 220});
            DrawRectangleRounded({c.x - 32.0f, c.y - 3.0f, std::max(1.0f, 64.0f * n->hp / n->maxHp), 6.0f}, 1.0f, 8, Color{255, 190, 80, 255});
        }
        for (const BossMinion& m : b.minions) {  // Kraken tentacles: how close each is to being cut
            const Unit* n = session.Units().Get(m.unit);
            if (m.kind != BossMinion::Kind::Tentacle || n == nullptr || !n->alive || m.step == 2 || (m.step == 0 && n->hp >= n->maxHp)) continue;
            const Vector2 c{n->position.x, n->position.y - 64.0f};
            DrawRectangleRounded({c.x - 34.0f, c.y - 5.0f, 68.0f, 10.0f}, 1.0f, 8, Color{14, 20, 40, 220});
            DrawRectangleRounded({c.x - 32.0f, c.y - 3.0f, std::max(1.0f, 64.0f * n->hp / n->maxHp), 6.0f}, 1.0f, 8, Color{120, 236, 255, 255});
        }
        const Unit* u = session.Units().Get(b.unit);
        if (u != nullptr && font != nullptr && b.state == BossState::Stagger) {
            ui::DrawTextCentered(*font, d->openText, {u->position.x, u->position.y - d->artRadius * 1.5f}, 34.0f,
                                 Color{255, 226, 120, 255}, ui::theme::kOutline, 3.0f);
        }
    }
}

}  // namespace elymon
