// Pets on water (owner 2026-12-19): the ground Magma / Glacial / Quake Mythicals raise under their feet as they
// cross lakes and the sea. On lava (owner 2026-12-20) Glacial freeze it (ice melts after 3 s in clouds of steam),
// Quake raise rock, Tidal raise cobbles; the fliers pass over and Magma swim through. The player can walk on all
// of it (water: no swimming there; lava: PlayerGround lets them over).
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "systems/BossVfx.h"
#include "world/Terrain.h"
#include "world/World.h"

namespace elymon {

using namespace math;

namespace {
constexpr float kPlatformLife = 4.5f;   // seconds a platform stays before it is gone
constexpr float kPlatformMelt = 1.3f;   // the last part of that: it cools / melts / crumbles away
constexpr float kLavaIceLife = 3.0f;    // ice on lava holds this long (owner 2026-12-20) ...
constexpr float kLavaIceMelt = 0.5f;    // ... then melts away fast
constexpr std::size_t kMaxPlatforms = 48;

float Unit01(std::uint32_t& s) {
    s = s * 1664525u + 1013904223u;
    return static_cast<float>((s >> 8) & 0xFFFFu) / 65535.0f;
}
}  // namespace

GameSession::PetWater GameSession::PetLavaOf(const PetData& d) {
    if (PetWaterOf(d) == PetWater::Fly) return PetWater::Fly;
    switch (d.element) {
        case Element::Magma: return PetWater::Swim;
        case Element::Glacial: return PetWater::Ice;
        case Element::Quake: return PetWater::Earth;
        case Element::Tidal: return PetWater::Cobble;
        default: return PetWater::None;
    }
}

bool GameSession::OnLava(const World& world, Vector2 p) {
    const Terrain& t = world.GetTerrain();
    return t.Water(p) > 0.0f && t.LiquidAt(p) == Terrain::Liquid::Lava;
}

bool GameSession::OnPlatform(Vector2 p, float margin, bool lavaOnly) const {
    for (const WaterPlatform& w : waterPlatforms_) {
        if ((lavaOnly && !w.lava) || w.age >= w.life - w.melt * 0.5f) continue;
        const float r = w.radius * 0.9f + margin;
        if (DistanceSq(w.position, p) < r * r) return true;
    }
    return false;
}

CollisionSystem::Mode GameSession::PlayerGround(const World& world, Vector2& position) {
    using Mode = CollisionSystem::Mode;
    const float margin = player_.Radius() * 0.6f;
    Mode mode = (mounted_ && pet_.Valid() && pet_.lavaWalk) || OnPlatform(position, margin, true) ? Mode::Over : Mode::Walker;
    if (mode == Mode::Walker && playerOnLavaGround_ && world.GetTerrain().WalkerFree(position) < player_.Radius()) {
        const WaterPlatform* best = nullptr;
        for (const WaterPlatform& w : waterPlatforms_) {
            if (!w.lava || w.age >= w.life - w.melt * 0.5f) continue;
            if (best == nullptr || DistanceSq(w.position, position) < DistanceSq(best->position, position)) best = &w;
        }
        if (best != nullptr && Distance(best->position, position) < best->radius * 2.0f) {
            const Vector2 d = Sub(position, best->position);
            const Vector2 dir = LengthSq(d) > 1e-4f ? Normalize(d) : Vector2{1.0f, 0.0f};
            position = Add(best->position, Scale(dir, best->radius * 0.9f + margin - 1.0f));
            mode = Mode::Over;
        }
    }
    playerOnLavaGround_ = mode == Mode::Over && !mounted_;
    return mode;
}

void GameSession::UpdateWaterPlatforms(float dt, const World& world) {
    // Age the platforms; a puff as each one goes (steam off cooled obsidian, a splash of meltwater, mud sinking).
    platformSteamTimer_ -= dt;
    const bool steamTick = platformSteamTimer_ <= 0.0f;
    if (steamTick) platformSteamTimer_ = 0.07f;
    for (WaterPlatform& w : waterPlatforms_) {
        const bool melting = w.age < w.life - w.melt;
        w.age += dt;
        // Ice on lava never stops steaming: white clouds boiling off its rim the whole time it lasts.
        if (w.lava && w.kind == PetWater::Ice && steamTick) {
            bossvfx::Steam(effects_, w.position, w.radius * 1.05f, 2);
            if (Unit01(platformSeed_) < 0.35f) bossvfx::HeatHaze(effects_, w.position, w.radius * 0.8f, 1);
            if (Unit01(platformSeed_) < 0.05f) PlaySfx("glacial/lava_sizzle", w.position, SoundPriority::Basic, 0.18f, 0.5f, 1.15f);
        }
        if (melting && w.age >= w.life - w.melt) {
            if (w.lava && w.kind == PetWater::Ice) {  // the ice gives way: a last great gout of steam
                bossvfx::Steam(effects_, w.position, w.radius * 1.2f, 10);
                bossvfx::IceBurst(effects_, w.position, w.radius * 0.5f, 3);
                bossvfx::Cinders(effects_, w.position, w.radius * 0.7f, 4);
                PlaySfx("glacial/lava_sizzle", w.position, SoundPriority::Basic, 0.32f, 0.25f, 0.95f);
            } else if (w.lava) {  // rock and cobbles sink back into the melt
                bossvfx::MagmaChunks(effects_, w.position, 3, 110.0f);
                bossvfx::Cinders(effects_, w.position, w.radius * 0.6f, 4);
            } else if (w.kind == PetWater::Obsidian) {
                bossvfx::Steam(effects_, w.position, w.radius * 0.6f, 3);
            } else if (w.kind == PetWater::Ice) {
                bossvfx::Foam(effects_, w.position, w.radius * 0.7f, 3);
            } else {
                bossvfx::Splash(effects_, w.position, w.radius * 0.5f, 3);
            }
        }
    }
    waterPlatforms_.erase(std::remove_if(waterPlatforms_.begin(), waterPlatforms_.end(),
                                         [](const WaterPlatform& w) { return w.age >= w.life; }),
                          waterPlatforms_.end());

    if (!pet_.Valid() || pet_.Data() == nullptr || pet_.IsKnockedOut()) return;
    const PetWater waterMode = PetWaterMode();
    const PetWater lavaMode = PetLavaOf(*pet_.Data());
    const Vector2 at = pet_.position;
    const float R = pet_.Radius() * palette::kPetVisualScale * std::max(1.0f, pet_.Data()->artScale) * 0.95f;
    platformFxTimer_ -= dt;

    // A Magma Mythical swimming in lava: the melt churns and spits round it.
    if (lavaMode == PetWater::Swim && pet_.swimming && OnLava(world, at)) {
        if (platformFxTimer_ <= 0.0f) {
            platformFxTimer_ = 0.11f;
            bossvfx::Flames(effects_, at, R * 0.7f, 2);
            bossvfx::Cinders(effects_, at, R * 0.8f, 2);
            bossvfx::HeatHaze(effects_, at, R * 0.9f, 1);
        }
        return;
    }

    const bool raiseWater = waterMode == PetWater::Obsidian || waterMode == PetWater::Ice || waterMode == PetWater::Earth;
    const bool raiseLava = lavaMode == PetWater::Ice || lavaMode == PetWater::Earth || lavaMode == PetWater::Cobble;
    if (!raiseWater && !raiseLava) return;
    // Ice also forms a little ahead at the shore (the water / lava freezes as the pet comes near).
    const Vector2 ahead = Add(at, Scale(FromAngle(pet_.facing), pet_.Radius() * 1.2f));
    const bool wet = raiseWater && OnWater(world, at);
    const bool hot = raiseLava && OnLava(world, at);
    const bool wetAhead = !wet && !hot && waterMode == PetWater::Ice && OnWater(world, ahead);
    const bool hotAhead = !wet && !hot && lavaMode == PetWater::Ice && OnLava(world, ahead);
    if (!wet && !hot && !wetAhead && !hotAhead) return;
    const bool lava = hot || hotAhead;
    const PetWater mode = lava ? lavaMode : waterMode;
    const bool under = wet || hot;  // the pet itself is on the liquid (not only looking at it)

    // Living effects under the pet while it is on the water / lava.
    if (platformFxTimer_ <= 0.0f && under) {
        platformFxTimer_ = 0.11f;
        if (lava && mode == PetWater::Ice) {  // ice on lava: the steam pours up round its feet
            bossvfx::Steam(effects_, at, R * 1.3f, 4);
            bossvfx::HeatHaze(effects_, at, R * 1.0f, 1);
            bossvfx::Snow(effects_, at, R * 0.8f, 1);
        } else if (lava) {  // rock / cobbles over the melt: embers and heat round them
            bossvfx::Cinders(effects_, at, R * 0.9f, 2);
            bossvfx::HeatHaze(effects_, at, R * 0.9f, 1);
            if (mode == PetWater::Earth) bossvfx::Dust(effects_, at, R * 0.7f, 1);
        } else if (mode == PetWater::Obsidian) {  // the water boils round the hot feet
            bossvfx::Steam(effects_, at, R * 1.1f, 2);
            bossvfx::Flames(effects_, at, R * 0.55f, 2);
            bossvfx::Cinders(effects_, at, R * 0.6f, 2);
            bossvfx::Bubbles(effects_, at, R * 1.2f, 1);
        } else if (mode == PetWater::Ice) {  // frost breath off the ice
            bossvfx::Snow(effects_, at, R * 1.0f, 2);
            bossvfx::Steam(effects_, at, R * 0.9f, 1);
        } else {  // grit and dust off the fresh earth
            bossvfx::Dust(effects_, at, R * 0.8f, 1);
            bossvfx::Soil(effects_, at, 1, 90.0f);
        }
    }

    // A new platform wherever the pet would step off the ones already there.
    const float size = mode == PetWater::Cobble ? 0.8f : 1.0f;  // cobbles: smaller, laid more often
    auto covered = [&](Vector2 p) {
        for (const WaterPlatform& w : waterPlatforms_) {
            if (w.age < w.life - w.melt * 0.5f && DistanceSq(w.position, p) < (w.radius * 0.55f) * (w.radius * 0.55f)) return true;
        }
        return false;
    };
    const Vector2 spot = under ? at : ahead;
    if (covered(spot)) return;
    WaterPlatform w;
    const float jitter = R * 0.18f;
    w.position = {spot.x + (Unit01(platformSeed_) - 0.5f) * jitter, spot.y + (Unit01(platformSeed_) - 0.5f) * jitter};
    w.radius = R * size * (1.0f + 0.25f * Unit01(platformSeed_));
    w.lava = lava;
    if (lava && mode == PetWater::Ice) {  // owner: the ice holds 3 s, then melts away fast
        w.life = kLavaIceLife + kLavaIceMelt;
        w.melt = kLavaIceMelt;
    } else {
        w.life = kPlatformLife + 0.8f * Unit01(platformSeed_);
        w.melt = kPlatformMelt;
    }
    w.angle = Unit01(platformSeed_) * kTau;
    w.kind = mode;
    w.seed = platformSeed_;
    if (waterPlatforms_.size() >= kMaxPlatforms) waterPlatforms_.erase(waterPlatforms_.begin());
    waterPlatforms_.push_back(w);
    if (lava && mode == PetWater::Ice) {  // ice meets lava: an explosion of steam, sizzling, molten spatter
        bossvfx::Steam(effects_, w.position, w.radius * 1.2f, 12);
        bossvfx::HeatHaze(effects_, w.position, w.radius, 3);
        bossvfx::Frost(effects_, w.position, w.radius * 0.8f);
        bossvfx::IceBurst(effects_, w.position, w.radius * 0.5f, 3);
        bossvfx::Cinders(effects_, w.position, w.radius * 0.7f, 4);
        bossvfx::MagmaChunks(effects_, w.position, 2, 120.0f);
        PlaySfx("glacial/lava_sizzle", w.position, SoundPriority::Basic, 0.42f, 0.18f, 1.0f);
    } else if (lava) {  // rock / cobbles heave up through the lava
        bossvfx::MagmaChunks(effects_, w.position, mode == PetWater::Earth ? 4 : 2, 140.0f);
        bossvfx::RockChips(effects_, w.position, mode == PetWater::Earth ? 5 : 3, 150.0f);
        bossvfx::Cinders(effects_, w.position, w.radius * 0.7f, 3);
        bossvfx::Steam(effects_, w.position, w.radius * 0.5f, 2);
        PlaySfx(mode == PetWater::Earth ? "quake/rubble" : "mythic/lava_glug", w.position, SoundPriority::Basic, 0.3f, 0.22f,
                mode == PetWater::Earth ? 0.95f : 1.25f);
    } else if (mode == PetWater::Obsidian) {  // lava meets water: a burst of steam, flame and molten spatter
        bossvfx::Steam(effects_, w.position, w.radius, 6);
        bossvfx::Flames(effects_, w.position, w.radius * 0.7f, 4);
        bossvfx::MagmaChunks(effects_, w.position, 3, 150.0f);
        bossvfx::HeatHaze(effects_, w.position, w.radius, 2);
        PlaySfx("mythic/lava_glug", w.position, SoundPriority::Basic, 0.32f, 0.22f, 1.1f);
    } else if (mode == PetWater::Ice) {  // the water locks into thick ice in a breath of frost
        bossvfx::Frost(effects_, w.position, w.radius * 0.9f);
        bossvfx::IceBurst(effects_, w.position, w.radius * 0.6f, 4);
        bossvfx::Snow(effects_, w.position, w.radius, 5);
        PlaySfx("glacial/freeze_on", w.position, SoundPriority::Basic, 0.28f, 0.22f, 1.2f);
    } else {  // rock and soil heave up out of the water
        bossvfx::Splash(effects_, w.position, w.radius * 0.8f, 5);
        bossvfx::RockChips(effects_, w.position, 5, 160.0f);
        bossvfx::Dust(effects_, w.position, w.radius * 0.8f, 3);
        PlaySfx("quake/rubble", w.position, SoundPriority::Basic, 0.3f, 0.22f, 1.1f);
    }
}

}  // namespace elymon
