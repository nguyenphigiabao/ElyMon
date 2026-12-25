// Inferno Highlands: the minds of the last two biome bosses (docs/BOSS_DESIGN.md, "Inferno Highlands").
//   Cindermaw        giant magma salamander (Sub): bites with a glowing maw, spits a barrage of hot coals in every
//                    direction, splits the ground into lava pools, roars out rings of heat and makes a Magma Charge
//                    that leaves burning ground behind. After a charge it is OVERHEATED (the counter window).
//   Infernal Dragon  ancient fire dragon at the Inferno Altar (Main). Its scales turn part of every blow until its
//                    big attacks (Infernal Breath, Dragon's Wrath, Lava Dominion, Cataclysm) leave the magma core in
//                    its chest exposed. Phase 1 the grounded tyrant (claws, breath, wrath, meteors); phase 2 arena
//                    control (the breath sweeps, meteors leave lava, Lava Dominion floods two quarters); phase 3 the
//                    Cataclysm (it takes to the sky, rains meteors in waves and crashes down where the prey stands).
#include <algorithm>
#include <array>
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/BossBrain.h"
#include "systems/BossArt.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "world/CollisionSystem.h"
#include "world/World.h"

namespace elymon {
using namespace elymon::math;

namespace {
constexpr Color kMagma{255, 140, 40, 255};
constexpr float kBreathTick = 0.26f;    // seconds between pulses of the Infernal Breath
constexpr float kBreathSweep = 1.92f;   // radians the breath sweeps across from phase 2 (110 degrees)
constexpr float kDiveTime = 0.9f;       // Cataclysm: the dive from the sky onto the marked spot

float Smooth(float x) {
    x = Clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
float Ease(float current, float target, float rate, float dt) { return Lerp(current, target, ExpSmoothing(rate, dt)); }
float Wrap(float a) { return std::atan2(std::sin(a), std::cos(a)); }

bool BigMove(const std::string& id) { return id == "breath" || id == "wrath" || id == "dominion" || id == "cataclysm"; }
}  // namespace

// ---------------------------------------------------------------------------------------------
// Attacks: every one lays down its telegraphs at once and returns how long the boss is busy with it.
// ---------------------------------------------------------------------------------------------
float BossBrain::InfernoAttack(BossSystem& s, Boss& b, int slot, const BossMove& m, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const bool main = d.tier == BossTier::Main;
    Unit& u = *ctx.units->Get(b.unit);
    const Vector2 origin = u.position;
    b.move = m.id;
    b.step = 0;
    b.aim = Target(u, ctx);
    Turn(u, b.aim, 100, 1);
    const float facing = u.facing;
    const float bodyRadius = u.radius;
    const Vector2 forward = FromAngle(facing);
    const Vector2 across{-forward.y, forward.x};
    const float lead = m.windup * (b.enraged ? (main ? 0.9f : 0.85f) : 1.0f);
    float last = lead;
    int group = s.nextGroup_++;
    auto mark = [&](StrikeShape shape, StrikeLook look, Vector2 at, float delay, float damage) -> BossStrike& {
        BossStrike& k = Strike(s, slot, shape, look, at, delay, damage);
        k.angle = facing;
        k.radius = m.radius;
        k.linger = 0.4f;
        k.group = group;
        last = std::max(last, delay);
        return k;
    };
    auto inArena = [&](Vector2 p, float margin) {
        if (!main) return p;
        const Vector2 dd = Sub(p, b.home);
        const float dist = Length(dd);
        const float max = s.ArenaRadius() - margin;
        return dist > max ? Add(b.home, Scale(dd, max / dist)) : p;
    };
    auto lob = [&](BossShot::Look look, Vector2 from, Vector2 to, float delay, float flight, float radius) {
        BossShot shot;
        shot.look = look;
        shot.from = from;
        shot.to = to;
        shot.position = from;
        shot.life = flight;
        shot.age = -(delay - flight);  // leaves so that it lands with its strike
        shot.radius = radius;
        shot.spin = s.Rand(-5.0f, 5.0f);
        shot.boss = slot;
        s.shots_.push_back(shot);
    };
    const BossMove* lava = d.Move("lava");
    const char* voice = main ? "boss/infernal_growl" : "boss/cinder_growl";

    if (m.id == "bite") {
        auto& k = mark(StrikeShape::Cone, StrikeLook::MoltenBite, origin, lead, m.damage);
        k.radius = m.range;
        k.spread = m.spread * kDegToRad;
        k.push = 220.0f;
        k.linger = 0.3f;
    } else if (m.id == "coal_barrage") {
        // Hot coals spat high in every direction: three on the prey, the rest scattered all round the salamander.
        const Vector2 mouth = Add(origin, Scale(forward, bodyRadius * 1.15f));
        const int volleys = b.enraged ? 2 : 1;
        for (int v = 0; v < volleys; ++v) {
            const float base = s.Rand(0.0f, kTau);
            const int scatter = std::max(1, m.count - 3);
            for (int i = 0; i < m.count; ++i) {
                Vector2 at;
                if (i < 3) {
                    at = Add(b.aim, Scale(across, static_cast<float>(i - 1) * m.radius * 2.1f * (v == 0 ? 1.0f : 1.4f)));
                } else {
                    const float a = base + kTau * static_cast<float>(i - 3) / static_cast<float>(scatter) + s.Rand(-0.25f, 0.25f);
                    at = Add(origin, Scale(FromAngle(a), s.Rand(260.0f, m.range - 40.0f)));
                }
                const float delay = lead + 0.6f * static_cast<float>(v) + 0.06f * static_cast<float>(i);
                auto& k = mark(StrikeShape::Circle, StrikeLook::CoalImpact, at, delay, m.damage);
                k.group = 0;  // coals land apart: each may hit
                k.push = 140.0f;
                k.part = i;
                k.linger = 0.5f;
                lob(BossShot::Look::Coal, mouth, at, delay, 0.55f + Distance(mouth, at) / 1900.0f, 20.0f);
            }
        }
    } else if (m.id == "magma_charge") {
        // Telegraph only: the dash itself (CinderCharge) hurts what it runs through and lays a trail of lava.
        auto& k = mark(StrikeShape::Lane, StrikeLook::MagmaLane, origin, lead, 0.0f);
        k.length = m.range + bodyRadius;
        k.half = m.width;
        k.linger = 0.0f;
        b.dir = forward;
        b.travelled = 0.0f;
        b.hitPlayer = b.hitPet = false;
        bossvfx::HeatHaze(*ctx.effects, origin, bodyRadius * 0.8f, 4);
        voice = "boss/magma_charge";
    } else if (m.id == "burning_ground") {
        // The ground splits under the prey and around it: lava wells up and stays (Burning Ground).
        const int n = m.count + (b.enraged ? 2 : 0);
        const float base = s.Rand(0.0f, kTau);
        for (int i = 0; i < n; ++i) {
            Vector2 at = b.aim;
            if (i > 0) at = Add(b.aim, Scale(FromAngle(base + kTau * static_cast<float>(i - 1) / static_cast<float>(n - 1)), s.Rand(200.0f, 280.0f)));
            auto& k = mark(StrikeShape::Circle, StrikeLook::LavaErupt, at, lead + 0.24f * static_cast<float>(i), m.damage);
            k.group = 0;
            k.push = 160.0f;
            k.patch = lava != nullptr ? lava->radius : 0.0f;
            k.part = i;
        }
        voice = "boss/cinder_roar";
    } else if (m.id == "infernal_roar") {
        // A blast of heat at its feet, then rings rolling out: back off far, or stay out of reach.
        auto& core = mark(StrikeShape::Circle, StrikeLook::HeatWave, origin, lead, m.damage);
        core.push = 300.0f;
        core.part = 0;
        auto& ring = mark(StrikeShape::Ring, StrikeLook::HeatWave, origin, lead + 0.3f, m.damage * 0.8f);
        ring.inner = m.radius;
        ring.radius = m.radius + m.width;
        ring.push = 320.0f;
        ring.part = 1;
        if (b.enraged) {
            auto& outer = mark(StrikeShape::Ring, StrikeLook::HeatWave, origin, lead + 0.6f, m.damage * 0.7f);
            outer.inner = m.radius + m.width;
            outer.radius = m.radius + m.width * 2.0f;
            outer.push = 340.0f;
            outer.part = 2;
        }
        voice = "boss/cinder_roar";
    } else if (m.id == "claw") {
        b.arm = 1 - b.arm;  // alternates its forelegs
        auto& k = mark(StrikeShape::Cone, StrikeLook::DragonClaw, origin, lead, m.damage);
        k.radius = m.range;
        k.spread = m.spread * kDegToRad;
        k.angle = facing + (b.arm == 0 ? -0.12f : 0.12f);
        k.push = 260.0f;
        k.linger = 0.3f;
    } else if (m.id == "breath") {
        // Infernal Breath: a wide cone of fire in pulses. From phase 2 it sweeps across: run with it or under it.
        const bool sweep = b.phase >= 2;
        const float dir = s.Rand(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f;
        const float total = sweep ? kBreathSweep * dir : 0.0f;
        const int n = m.count + (b.phase >= 3 ? 2 : 0);
        const float spread = sweep ? 48.0f * kDegToRad : m.spread * kDegToRad;
        // The fire pours from the jaws at the end of the long neck (InfernalDragon drawing: ~2.45 art radii out),
        // so the cone starts under the throat and reaches well past the head.
        const float mouth = d.artRadius * 2.45f;
        auto& warn = mark(StrikeShape::Cone, StrikeLook::FireBreath, origin, lead, 0.0f);
        const float reach = mouth + m.range * 0.75f, throat = mouth * 0.55f;
        warn.radius = reach;
        warn.inner = throat;
        warn.spread = spread + std::fabs(total);
        warn.part = 1;
        warn.linger = 0.0f;
        for (int i = 0; i < n; ++i) {
            const float t = n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) : 0.5f;
            auto& k = mark(StrikeShape::Cone, StrikeLook::FireBreath, origin, lead + kBreathTick * static_cast<float>(i), m.damage);
            k.angle = facing + total * (t - 0.5f);
            k.radius = reach;
            k.inner = throat;
            k.length = mouth;  // drawing / VFX: where the stream leaves the jaws
            k.spread = spread;
            k.quiet = true;  // the warning cone above shows it; the fire itself is what you see after
            k.group = 0;
            k.part = 10 + i;
            k.linger = 0.3f;
        }
        b.dir = forward;
        b.orbit = {lead, total};  // drawing: the head follows the sweep
        last += 0.25f;
    } else if (m.id == "wrath") {
        // Dragon's Wrath: the tail sweeps everything behind and beside it, then the wings beat down in front.
        auto& tail = mark(StrikeShape::Cone, StrikeLook::TailSweep, origin, lead, m.damage);
        tail.angle = facing + kPi;
        tail.radius = m.range;
        tail.spread = m.spread * kDegToRad;
        tail.push = 340.0f;
        tail.part = 0;
        group = s.nextGroup_++;
        auto& gust = mark(StrikeShape::Cone, StrikeLook::WingGust, origin, lead + 0.5f, m.damage * 0.85f);
        gust.radius = m.range * 0.92f;
        gust.spread = 150.0f * kDegToRad;
        gust.push = 420.0f;
        gust.part = 1;
    } else if (m.id == "meteors") {
        // Meteor Fall: the first rock on the prey, every third one after it close around the prey (cutting off the
        // way out, never on the same spot), the rest anywhere in the arena.
        const int n = m.count + (b.phase >= 2 ? 3 : 0);
        for (int i = 0; i < n; ++i) {
            Vector2 at = i == 0       ? Add(b.aim, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(0.0f, 60.0f)))
                         : i % 3 == 0 ? Add(b.aim, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(m.radius * 1.6f, m.radius * 2.4f)))
                                      : Add(b.home, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(160.0f, s.ArenaRadius() - 90.0f)));
            at = inArena(at, 70.0f);
            const float delay = lead + 0.2f * static_cast<float>(i);
            auto& k = mark(StrikeShape::Circle, StrikeLook::Meteor, at, delay, m.damage);
            k.group = 0;
            k.push = 200.0f;
            k.part = i;
            k.linger = 0.6f;
            if (b.phase >= 2 && lava != nullptr) {  // the craters keep burning
                k.patch = lava->radius * 0.7f;
                k.length = 4.0f;
            }
            lob(BossShot::Look::Meteor, Add(at, {-360.0f, -1250.0f}), at, delay, 0.85f, 30.0f);
        }
        voice = "boss/infernal_roar";
    } else if (m.id == "dominion") {
        // Lava Dominion: two opposite quarters of the arena (one under the prey) turn to lava for a while.
        const Vector2 to = Sub(b.aim, b.home);
        const float base = (LengthSq(to) > 400.0f ? std::atan2(to.y, to.x) : facing) + (b.phase >= 3 ? s.Rand(-0.4f, 0.4f) : 0.0f);
        const float arena = s.ArenaRadius();
        const float quarter = kPi * 0.5f;
        int first = 0;
        for (int q = 0; q < 2; ++q) {
            const float c = base + kPi * static_cast<float>(q);
            auto& warn = mark(StrikeShape::Cone, StrikeLook::LavaFlood, b.home, lead, 0.0f);
            warn.angle = c;
            warn.spread = quarter + 10.0f * kDegToRad;
            warn.radius = arena - 20.0f;
            warn.inner = 150.0f;
            warn.part = 1;
            warn.linger = 0.0f;
            for (float r : {270.0f, 450.0f, 630.0f}) {
                const int n = std::max(2, static_cast<int>(std::lround(quarter * r / 190.0f)));
                for (int j = 0; j < n; ++j) {
                    const float a = c + quarter * ((static_cast<float>(j) + 0.5f) / static_cast<float>(n) - 0.5f);
                    auto& k = mark(StrikeShape::Circle, StrikeLook::LavaFlood, Add(b.home, Scale(FromAngle(a), r)), lead + r / 1000.0f, m.damage);
                    k.quiet = true;
                    k.patch = m.radius * 0.95f;
                    k.length = m.duration;
                    k.push = 120.0f;
                    k.part = first++ == 0 ? 0 : 2;
                    k.linger = 0.0f;
                }
            }
        }
        voice = "boss/lava_dominion";
    } else if (m.id == "cataclysm") {
        // Cataclysm (phase 3): it takes to the sky over the arena, meteors fall in three waves, then it dives onto
        // the prey (DragonCataclysm marks the landing when the dive starts) and lies there with its core open.
        b.orbit = origin;
        b.travelled = lead;
        const int waves = 3;
        const int per = std::max(2, m.count / waves);
        for (int w = 0; w < waves; ++w) {
            const float base = s.Rand(0.0f, kTau);
            for (int j = 0; j < per; ++j) {
                Vector2 at = j < 2 ? Add(b.aim, Scale(FromAngle(base + kPi * static_cast<float>(j)), 140.0f + 60.0f * static_cast<float>(w)))
                                   : Add(b.home, Scale(FromAngle(base + kTau * static_cast<float>(j) / static_cast<float>(per)), s.Rand(180.0f, s.ArenaRadius() - 90.0f)));
                at = inArena(at, 70.0f);
                const float delay = lead + 0.5f + 1.05f * static_cast<float>(w) + 0.12f * static_cast<float>(j);
                auto& k = mark(StrikeShape::Circle, StrikeLook::Meteor, at, delay, m.damage);
                k.group = 0;
                k.push = 200.0f;
                k.part = j;
                k.linger = 0.6f;
                lob(BossShot::Look::Meteor, Add(at, {-360.0f, -1250.0f}), at, delay, 0.85f, 30.0f);
            }
        }
        last = lead + m.duration + kDiveTime;
        voice = "boss/infernal_roar";
    }
    StartCooldown(b, d, m.id, b.enraged ? 0.85f : 1.0f);
    ctx.effects->Sound(voice, origin, 4, 0.85f, 0.1f);
    return last;
}

// Magma Charge: Cindermaw runs down its lane, burning what it touches and leaving lava in its tracks.
void BossBrain::CinderCharge(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move("magma_charge");
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const float step = m.speed * (b.enraged ? 1.1f : 1.0f) * dt;
    u.position = Add(u.position, Scale(b.dir, step));
    u.velocity = Scale(b.dir, m.speed);
    u.facing = std::atan2(b.dir.y, b.dir.x);
    b.travelled += step;
    b.pose.walk += step * 0.02f;
    b.dropTimer += step;
    if (b.dropTimer > 115.0f) {  // the molten belly scorches the ground: short-lived lava where it ran
        b.dropTimer = 0.0f;
        const Vector2 at = Sub(u.position, Scale(b.dir, u.radius * 0.8f));
        if (const BossMove* lava = d.Move("lava")) {
            const std::size_t before = s.patches_.size();
            s.AddPatch(slot, at, lava->radius * 0.62f, "lava");
            if (s.patches_.size() > before) s.patches_.back().life = 3.5f;
        }
        bossvfx::Flames(fx, at, 30.0f, 4);
        bossvfx::MagmaChunks(fx, at, 3, 260.0f, u.facing + kPi, 1.6f);
        fx.Sound("boss/rock_crack", u.position, 3, 0.7f, 0.1f);
        fx.Shake(0.08f);
    }
    const Vector2 front = Add(u.position, Scale(b.dir, u.radius * 0.7f));
    const float reach = u.radius * 0.85f;
    if (!b.hitPlayer && Distance(front, ctx.player->Position()) < reach + ctx.player->Radius() * 0.7f) {
        b.hitPlayer = s.HitPlayer(d, Sub(u.position, Scale(b.dir, 60.0f)), m.damage, 700.0f, 0.0f, ctx, report);
        if (b.hitPlayer) s.Afflict(true, 0.0f, 0.0f, 0, ctx, m.burn);
        fx.Sound("boss/cinder_bite", u.position, 5, 1.0f, 0.05f);
    }
    if (!b.hitPet && ctx.pet != nullptr && Distance(front, ctx.pet->position) < reach + ctx.pet->Radius() * 0.6f) {
        b.hitPet = s.HitPet(Sub(u.position, Scale(b.dir, 60.0f)), m.damage, 600.0f, 0.0f, ctx);
        if (b.hitPet) s.Afflict(false, 0.0f, 0.0f, 0, ctx, m.burn);
    }
    const bool wall = ctx.world->GetTerrain().MoveFree(Add(u.position, Scale(b.dir, u.radius * 0.9f))) < 8.0f;
    for (Building& bd : ctx.world->Buildings()) {
        if (bd.hp > 0 && Distance(bd.position, front) < ctx.world->BuildingSpecOf(bd.kind).radius + u.radius * 0.6f)
            s.HitBuildings(front, u.radius * 0.6f, m.damage, ctx);
    }
    if (!(wall && b.travelled > 60.0f) && b.travelled < m.range) return;
    u.velocity = Scale(b.dir, m.speed * 0.2f);
    if (b.enraged && b.step == 0 && !wall) {  // enraged: wheels round and charges again before it overheats
        const float lead = InfernoAttack(s, b, slot, m, ctx);
        b.step = 1;
        s.SetState(b, BossState::Windup, lead);
        return;
    }
    // Spent: it skids to a halt, its cracks flare white and it stands OVERHEATED, venting steam (the counter window).
    b.step = 0;
    u.velocity = {};
    s.SetState(b, BossState::Stagger, m.duration > 0.0f ? m.duration : 1.8f);
    bossvfx::MagmaChunks(fx, front, 10, 380.0f, u.facing, 1.8f);
    bossvfx::AshSmoke(fx, u.position, u.radius, 8);
    bossvfx::HeatHaze(fx, u.position, u.radius, 6);
    fx.Sound("boss/sizzle", u.position, 5, 1.0f);
    fx.Sound(d.hurtSound.c_str(), u.position, 4, 0.8f, 0.1f);
    if (wall) fx.Shake(0.3f);
    report.events.push_back({BossSystem::Event::Kind::Exposed, b.def, 0});
}

// Cataclysm flight: up into the sky, over the arena while the meteors fall, then the dive onto the prey.
void BossBrain::DragonCataclysm(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx) {
    (void)dt;
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move("cataclysm");
    Unit& u = *ctx.units->Get(b.unit);
    const float lead = b.travelled;
    const float t = b.stateTime;
    const float hover = lead + m.duration;
    u.velocity = {};
    if (t < lead) {  // the take-off: a crouch, then up and over to the centre of the arena
        const float start = lead * 0.35f;
        const float k = Smooth((t - start) / (lead - start));
        b.airborne = t > start;
        b.altitude = k;
        u.position = Lerp(b.orbit, b.home, k);
    } else if (t < hover) {  // circling high over the arena
        b.airborne = true;
        b.altitude = 1.0f;
        const float a = (t - lead) * 0.9f;
        u.position = Add(b.home, {std::cos(a) * 60.0f, std::sin(a) * 40.0f});
        Turn(u, ctx.player->Position(), 3.0f, dt);
    } else {  // the dive: the landing is marked the moment it starts
        if (b.step == 0) {
            b.step = 1;
            b.orbit = u.position;
            b.aim = Target(u, ctx);
            const Vector2 dd = Sub(b.aim, b.home);
            const float max = s.ArenaRadius() - 160.0f;
            if (Length(dd) > max) b.aim = Add(b.home, Scale(dd, max / Length(dd)));
            const int group = s.nextGroup_++;
            BossStrike& crash = Strike(s, slot, StrikeShape::Circle, StrikeLook::SkyCrash, b.aim, kDiveTime, m.damage * 1.6f);
            crash.radius = m.width;
            crash.push = 420.0f;
            crash.group = group;
            crash.linger = 0.6f;
            if (const BossMove* lava = d.Move("lava")) {
                crash.patch = lava->radius * 1.2f;
                crash.length = 5.0f;
            }
            BossStrike& ring = Strike(s, slot, StrikeShape::Ring, StrikeLook::SkyCrash, b.aim, kDiveTime + 0.22f, m.damage * 0.8f);
            ring.inner = m.width;
            ring.radius = m.width + 190.0f;
            ring.push = 360.0f;
            ring.group = group;
            ring.part = 1;
            ctx.effects->Sound("boss/meteor_fall", b.aim, 5, 1.0f);
        }
        const float k = Smooth((t - hover) / kDiveTime);
        u.position = Lerp(b.orbit, b.aim, k);
        const Vector2 to = Sub(b.aim, b.orbit);
        if (LengthSq(to) > 1.0f) u.facing = std::atan2(to.y, to.x);
        b.altitude = 1.0f - k * k;
        b.airborne = k < 0.9f;
    }
}

void BossBrain::Inferno(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    const bool main = d.tier == BossTier::Main;
    const Vector2 player = ctx.player->Position();
    if (b.engaged && b.state != BossState::Emerge) {
        const bool outside = main ? Distance(player, b.home) > s.ArenaRadius() + 120 :
            Distance(u.position, b.home) > d.leash || Distance(player, u.position) > 1350;
        b.outside = outside ? b.outside + dt : 0.0f;
        if (b.outside > (main ? s.db_->Rules().leaveSeconds : 2.5f)) {
            s.CancelStrikes(slot);
            if (main) { s.Withdraw(b, ctx, report); return; }
            b.engaged = b.airborne = false;
            b.exposed = 0;
            b.step = 0;
            s.SetState(b, BossState::Return, 0);
            report.events.push_back({BossSystem::Event::Kind::Withdrew, b.def, 0});
        }
    }
    if (b.state == BossState::Return) {
        Walk(b, u, b.home, d.speed * 2, 5, dt, ctx);
        if (Distance(u.position, b.home) < 70 || b.stateTime > 12) {
            u.position = b.home;
            u.hp = u.maxHp;
            u.status.Clear();
            b.enraged = false;
            b.phase = 1;
            b.move.clear();
            s.SetState(b, BossState::Idle, 0);
        }
        return;
    }
    if (b.state == BossState::Idle) {
        if ((ctx.playerProtected || Distance(player, u.position) > d.detect) && u.hp >= u.maxHp) return;
        b.engaged = true;
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 1);
        report.events.push_back({BossSystem::Event::Kind::Engaged, b.def, 0});
        s.SetState(b, BossState::Recover, 1.2f);
        b.move = "emerge";  // drawing: it heaves itself up out of the magma bed it lay in
        bossvfx::LavaBurst(*ctx.effects, u.position, u.radius, 34);
        bossvfx::MagmaChunks(*ctx.effects, u.position, 14, 420.0f, -kPi * 0.5f, 3.4f);
        bossvfx::HeatHaze(*ctx.effects, u.position, u.radius, 6);
        bossvfx::FireRing(*ctx.effects, u.position, u.radius * 0.4f, u.radius * 2.0f, 0.5f);
        ctx.effects->Sound("boss/lava_erupt", u.position, 5, 1.0f);
        ctx.effects->Shake(0.3f);
        return;
    }
    if (b.state == BossState::Act) {  // only the Magma Charge runs here
        if (b.move == "magma_charge") CinderCharge(s, b, slot, dt, ctx, report);
        else s.SetState(b, BossState::Recover, 0.5f);
        return;
    }
    if (b.state == BossState::Windup) {
        if (main && b.move == "cataclysm") DragonCataclysm(s, b, slot, dt, ctx);
        if (b.move == "breath" && b.step == 0 && b.stateTime >= b.orbit.x) {  // the stream starts pouring
            b.step = 1;
            ctx.effects->Sound("boss/fire_breath", u.position, 5, 1.0f);
        }
        if (b.stateTime < b.stateLength) return;
        b.airborne = false;
        b.altitude = 0.0f;
        const BossMove* m = d.Move(b.move);
        if (b.move == "coal_barrage") ctx.effects->Sound("boss/coal_spit", u.position, 4, 0.9f);
        if (!main && b.move == "magma_charge") {
            s.SetState(b, BossState::Act, 20.0f);
            b.dropTimer = 0.0f;
            ctx.effects->Sound("boss/rock_crack", u.position, 4, 0.9f);
            return;
        }
        b.moveLag = main ? 0.9f : 0.35f;
        if (main && BigMove(b.move)) {
            // The big attack spent its fire: the chest plates part and the magma core lies bare for a moment.
            const bool cataclysm = b.move == "cataclysm";
            b.exposed = b.exposedTotal = d.exposedSeconds * (cataclysm ? 1.7f : 1.0f) * (b.phase >= 3 ? 1.15f : 1.0f);
            s.SetState(b, BossState::Stagger, b.exposed);
            b.step = 0;
            const Vector2 core = Add(u.position, Scale(FromAngle(u.facing), d.artRadius * 0.32f));
            bossvfx::Flames(*ctx.effects, core, 30.0f, 10);
            bossvfx::Cinders(*ctx.effects, core, 40.0f, 18);
            bossvfx::HeatHaze(*ctx.effects, core, 50.0f, 4);
            ctx.effects->Sound("boss/core_pulse", u.position, 5, 1.0f);
            report.events.push_back({BossSystem::Event::Kind::Exposed, b.def, 0});
            return;
        }
        b.step = 0;
        s.SetState(b, BossState::Recover, m != nullptr ? m->recover : 0.6f);
        return;
    }
    if (b.state != BossState::Hunt) {
        if (b.stateTime < b.stateLength) return;
        s.SetState(b, BossState::Hunt, 0);
    }
    const float fraction = u.hp / u.maxHp;
    const int phase = main ? (fraction < d.enrageAt ? 3 : fraction < 0.66f ? 2 : 1) : (fraction < d.enrageAt ? 2 : 1);
    if (phase > b.phase) {
        b.phase = phase;
        b.enraged = !main || phase == 3;
        b.move = "roar";
        bossvfx::Roar(*ctx.effects, u.position, u.radius, bossvfx::BossRamp(d.id));
        bossvfx::FireRing(*ctx.effects, u.position, u.radius * 0.5f, u.radius * (main ? 3.4f : 2.4f), 0.6f);
        bossvfx::Cinders(*ctx.effects, u.position, u.radius, main ? 40 : 20);
        if (main) {  // the ground round it cracks open and spits lava
            for (int i = 0; i < 8; ++i)
                bossvfx::LavaBurst(*ctx.effects, Add(u.position, Scale(FromAngle(kTau * static_cast<float>(i) / 8.0f), u.radius * 1.6f)), 50.0f, 6);
            ctx.effects->Sound("boss/wing_flap", u.position, 5, 1.0f);
        }
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 1);
        ctx.effects->Shake(main ? 0.5f : 0.3f);
        report.events.push_back({BossSystem::Event::Kind::Phase, b.def, phase});
        s.SetState(b, BossState::Recover, main ? 1.6f : 1.2f);
        return;
    }
    const Vector2 target = Target(u, ctx);
    const float distance = Distance(u.position, target);
    std::string move;
    if (b.moveLag <= 0.0f) {
        if (!main) move = Pick(s, b, {"bite", "coal_barrage", "magma_charge", "burning_ground", "infernal_roar"}, distance);
        else if (phase == 1) move = Pick(s, b, {"claw", "breath", "wrath", "meteors"}, distance);
        else if (phase == 2) move = Pick(s, b, {"claw", "breath", "wrath", "meteors", "dominion"}, distance);
        else move = Pick(s, b, {"claw", "breath", "wrath", "meteors", "dominion", "cataclysm"}, distance);
    }
    if (!move.empty()) {
        u.velocity = {};
        const float duration = InfernoAttack(s, b, slot, *d.Move(move), ctx);
        s.SetState(b, BossState::Windup, duration);
        return;
    }
    if (main) {
        // A slow, heavy stalk towards the prey, never far from the altar.
        const Vector2 next = Add(u.position, Scale(Normalize(Sub(target, u.position)), 60.0f));
        if (distance > u.radius + 150.0f && Distance(next, b.home) < s.ArenaRadius() - 240.0f)
            Walk(b, u, target, d.speed * (phase >= 3 ? 1.3f : 1.0f), 2.0f, dt, ctx);
        else {
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            Turn(u, target, 2.5f, dt);
        }
    } else if (distance > u.radius + 90.0f) {
        Walk(b, u, target, d.speed, 5.0f, dt, ctx);
    } else {
        u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
        Turn(u, target, 4.0f, dt);
    }
}

// ---------------------------------------------------------------------------------------------
// Pose (drawing only). Both: walk/moving gait, head (turn, radians), headReach (lunge), crouch, roar, shake, lean,
// tail (swing), breath (jaws open, fire in the throat), core (magma glow of the cracks / chest core), sink (0 up ..
// 1 under the magma), flinch. Dragon also: wing (beat phase), wingSpread (-0.3 drooped, 0 folded .. 1 spread wide),
// armLift (forelegs raised for a claw / slam), vent (chest plates 0 shut .. 1 wide open).
// ---------------------------------------------------------------------------------------------
void BossBrain::InfernoPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    EffectsSystem& fx = *ctx.effects;
    BossPose& p = b.pose;
    const bool main = d.tier == BossTier::Main;
    const BossMove* m = d.Move(b.move);
    const float lead = m != nullptr ? m->windup * (b.enraged ? (main ? 0.9f : 0.85f) : 1.0f) : 1.0f;
    const float st = b.stateTime;
    const bool windup = b.state == BossState::Windup;
    const bool recover = b.state == BossState::Recover;
    const float prep = windup ? Clamp(st / std::max(0.01f, lead), 0.0f, 1.0f) : 0.0f;
    const float since = windup ? st - lead : recover ? st + 10.0f : -1.0f;  // seconds since the blow landed
    const float speed = Length(u->velocity);
    const float df = Wrap(u->facing - p.facing);
    p.facing = u->facing;
    p.turn = Ease(p.turn, dt > 0.0f ? Clamp(df / dt, -4.0f, 4.0f) : 0.0f, 8.0f, dt);
    p.flinch = Ease(p.flinch, u->hitFlash, 20.0f, dt);
    p.moving = Ease(p.moving, Clamp(speed / std::max(40.0f, d.speed), 0.0f, 1.6f), 7.0f, dt);
    b.regenTimer += dt;  // (unused by Inferno bosses for healing) the beat clock of the ambient effects
    const bool beat = b.regenTimer >= 0.07f;
    if (beat) b.regenTimer = 0.0f;
    const int beatNo = static_cast<int>(u->animTime / 0.07f);
    const float t = u->animTime;
    float crouch = 0.0f, reach = 0.0f, head = 0.0f, roar = 0.0f, shake = 0.0f, breath = 0.0f, sink = 0.0f, lean = 0.0f;
    float tail = 0.22f * std::sin(t * 1.4f), core = 0.45f + 0.12f * std::sin(t * 2.3f), rate = 10.0f;
    if (b.state == BossState::Dying) {
        p.core = Ease(p.core, 0.0f, 1.2f, dt);
        p.shake = Ease(p.shake, 0.2f, 6.0f, dt);
        p.crouch = Ease(p.crouch, 0.8f, 3.0f, dt);
        p.roar = Ease(p.roar, 0.0f, 4.0f, dt);
        p.breath = Ease(p.breath, 0.0f, 4.0f, dt);
        p.wingSpread = Ease(p.wingSpread, -0.3f, 2.0f, dt);
        p.vent = Ease(p.vent, 1.0f, 3.0f, dt);
        return;
    }

    if (!main) {  // ---- Cindermaw ----
        if (b.state == BossState::Idle) {  // dozing half sunk in its magma bed, the cracks breathing slowly
            sink = 0.42f;
            core = 0.35f + 0.25f * std::sin(t * 0.9f);
            if (beat && beatNo % 9 == 0) bossvfx::HeatHaze(fx, u->position, u->radius * 0.8f, 1);
        }
        if (b.move == "emerge" && recover) {  // heaves itself out, lava pouring off its back
            sink = 0.42f * (1.0f - Smooth(st / 0.5f));
            roar = std::sin(Clamp(st / 1.2f, 0.0f, 1.0f) * kPi);
            core = 1.0f;
            rate = 20.0f;
            if (beat && beatNo % 2 == 0) bossvfx::LavaBurst(fx, Add(u->position, Scale(FromAngle(fx.RandomUnit() * kTau), u->radius * 0.6f)), 20.0f, 2);
        }
        if (b.move == "bite") {
            if (windup) {  // draws its head back, jaws parting on the glow inside
                reach = -0.12f * Smooth(prep / 0.7f);
                breath = Smooth(prep);
                crouch = 0.25f * prep;
                shake = prep > 0.8f ? 0.3f : 0.0f;
            } else if (recover) {  // ...and snaps forward
                const float snap = 1.0f - Smooth((st - 0.06f) / 0.35f);
                reach = 0.2f * snap;
                breath = 0.3f * snap;
                lean = 0.05f * snap;
                rate = 30.0f;
            }
        }
        if (b.move == "coal_barrage") {
            if (windup && since < 0.0f) {  // throat swelling with fire, head up
                breath = Smooth(prep);
                reach = -0.06f * prep;
                core = 0.6f + 0.4f * prep;
                crouch = -0.1f * prep;
                shake = prep > 0.7f ? 0.3f : 0.0f;
                if (beat && beatNo % 2 == 0) bossvfx::Cinders(fx, Add(u->position, Scale(FromAngle(u->facing), u->radius * 1.1f)), 16.0f, 2);
            } else if (windup || recover) {  // spits: the head jerks forward with every coal
                breath = 0.7f + 0.3f * std::sin(st * 40.0f);
                reach = 0.08f + 0.04f * std::sin(st * 40.0f);
                core = 0.9f;
                rate = 26.0f;
                if (recover && st > 0.25f) breath = 0.0f;
            }
        }
        if (b.move == "magma_charge") {
            if (windup) {  // digs in, cracks blazing, steam off its back
                crouch = 0.75f * Smooth(prep / 0.6f);
                reach = -0.05f * prep;
                core = 0.6f + 0.4f * prep;
                shake = 0.15f + 0.35f * prep;
                tail = 0.5f * std::sin(st * 14.0f);
                if (beat && beatNo % 2 == 0) bossvfx::MagmaChunks(fx, Sub(u->position, Scale(FromAngle(u->facing), u->radius * 0.6f)), 1, 220.0f, u->facing + kPi, 1.0f);
            }
            if (b.state == BossState::Act) {  // flat out: head low, tail streaming, cracks white-hot
                crouch = 0.35f;
                reach = 0.12f;
                core = 1.0f;
                tail = 0.12f * std::sin(t * 18.0f);
                breath = 0.4f;
                rate = 18.0f;
                if (beat) bossvfx::Flames(fx, Sub(u->position, Scale(FromAngle(u->facing), u->radius * 0.5f)), 30.0f, 2, u->facing + kPi, 0.8f);
            }
        }
        if (b.state == BossState::Stagger) {  // OVERHEATED: slumped, panting, venting steam, cracks flickering
            crouch = 0.6f;
            reach = -0.06f + 0.03f * std::sin(st * 9.0f);
            breath = 0.5f + 0.3f * std::sin(st * 9.0f);
            core = 0.3f + 0.6f * (0.5f + 0.5f * std::sin(st * 17.0f));
            tail = 0.4f * std::sin(st * 5.0f);
            rate = 14.0f;
            if (beat && beatNo % 3 == 0) bossvfx::HeatHaze(fx, u->position, u->radius * 0.7f, 1);
            if (beat && beatNo % 4 == 0) bossvfx::AshSmoke(fx, u->position, u->radius * 0.5f, 1);
        }
        if (b.move == "burning_ground") {
            if (windup && since < 0.0f) {  // rears up on its hind legs...
                crouch = -0.25f * Smooth(prep / 0.6f);
                reach = -0.08f * prep;
                core = 0.6f + 0.4f * prep;
                shake = prep > 0.75f ? 0.4f : 0.0f;
            } else if (windup || recover) {  // ...and slams its forelegs down, splitting the ground
                const float relax = recover ? Smooth(st / 0.5f) : 0.0f;
                crouch = 0.55f * (1.0f - relax);
                reach = 0.06f * (1.0f - relax);
                core = 1.0f;
                rate = 30.0f;
            }
        }
        if (b.move == "infernal_roar") {
            if (windup && since < 0.0f) {  // gathers itself, head up, the glow climbing its throat
                crouch = 0.3f * prep;
                roar = 0.4f * prep;
                breath = prep;
                core = 0.5f + 0.5f * prep;
                shake = 0.2f + 0.4f * prep;
                if (beat && beatNo % 2 == 0) bossvfx::HeatHaze(fx, u->position, u->radius, 1);
            } else if (windup || recover) {  // the roar: jaws wide, heat rolling off it
                const float k = recover ? 1.0f - Smooth((st - 0.3f) / 0.5f) : 1.0f;
                roar = k;
                breath = k;
                core = 0.6f + 0.4f * k;
                shake = 0.5f * k;
                crouch = -0.1f * k;
                rate = 24.0f;
            }
        }
        if (b.move == "roar" && recover) {  // enraged
            const float k = std::sin(Clamp(st / 1.2f, 0.0f, 1.0f) * kPi);
            roar = k;
            breath = k;
            core = 0.6f + 0.4f * k;
            shake = 0.5f * k;
        }
        if (p.flinch > 0.05f) reach -= 0.05f * p.flinch;
        // Head follows the prey a little; the body leans into turns.
        const Vector2 to = Sub(Target(*u, ctx), u->position);
        if (b.state == BossState::Hunt || windup) head = Clamp(Wrap(std::atan2(to.y, to.x) - u->facing), -0.45f, 0.45f);
        // Ambient: heat shimmer off its back, embers rising from the cracks.
        if (beat && beatNo % 5 == 0 && b.state != BossState::Idle) bossvfx::HeatHaze(fx, u->position, u->radius * 0.5f, 1);
        if (beat && beatNo % 4 == 0) bossvfx::Cinders(fx, u->position, u->radius * 0.5f, b.enraged ? 2 : 1);
    } else {  // ---- Infernal Dragon ----
        float spread = 0.0f, vent = 0.0f, flap = 0.0f;
        std::array<float, 2> lift{0.0f, 0.0f};
        if (b.state == BossState::Emerge) {  // climbs out of the fissure under the altar, unfurls, roars
            sink = 1.0f - Smooth((st - 0.3f) / 1.8f);
            spread = Smooth((st - 1.9f) / 0.6f);
            roar = Smooth((st - 2.4f) / 0.3f);
            breath = roar;
            core = 0.3f + 0.7f * Smooth((st - 1.6f) / 0.8f);
            shake = st < 2.2f ? 0.3f : 0.5f;
            rate = 30.0f;
            if (beat && beatNo % 2 == 0) bossvfx::LavaBurst(fx, Add(u->position, Scale(FromAngle(fx.RandomUnit() * kTau), u->radius * fx.RandomUnit())), 30.0f, 3);
            if (st - dt < 2.4f && st >= 2.4f) {
                bossvfx::FireRing(fx, u->position, u->radius * 0.6f, u->radius * 3.2f, 0.7f);
                bossvfx::Cinders(fx, u->position, u->radius, 40);
                fx.Sound("boss/wing_flap", u->position, 5, 1.0f);
                fx.Shake(0.5f);
            }
        }
        if (b.move == "claw") {
            const std::size_t arm = static_cast<std::size_t>(b.arm);
            if (windup) {  // rears the foreleg high, leaning into it
                lift[arm] = Smooth(prep / 0.8f);
                lean = (b.arm == 0 ? -0.08f : 0.08f) * prep;
                reach = -0.05f * prep;
                shake = prep > 0.8f ? 0.3f : 0.0f;
            } else if (recover) {  // the rake
                const float k = 1.0f - Smooth((st - 0.08f) / 0.45f);
                lift[arm] = -0.4f * k;
                lean = (b.arm == 0 ? 0.1f : -0.1f) * k;
                reach = 0.1f * k;
                rate = 30.0f;
            }
        }
        if (b.move == "breath") {
            const float breathLead = b.orbit.x;
            if (windup && st < breathLead) {  // rears back, wings half open, fire climbing the throat
                const float k = Clamp(st / std::max(0.01f, breathLead), 0.0f, 1.0f);
                reach = -0.14f * Smooth(k / 0.7f);
                breath = Smooth(k);
                spread = 0.45f * k;
                core = 0.6f + 0.4f * k;
                shake = k > 0.75f ? 0.3f : 0.0f;
                head = -0.5f * b.orbit.y * Smooth(k);  // turns to the start of the sweep
                if (beat && beatNo % 2 == 0) bossvfx::Cinders(fx, Add(u->position, Scale(FromAngle(u->facing), d.artRadius * 1.2f)), 20.0f, 2);
            } else if (windup) {  // pours it out, head sweeping with the stream
                const int n = std::max(1, m != nullptr ? m->count + (b.phase >= 3 ? 2 : 0) : 6);
                const float span = kBreathTick * static_cast<float>(n - 1);
                const float k = span > 0.0f ? Clamp((st - breathLead) / span, 0.0f, 1.0f) : 0.5f;
                head = b.orbit.y * (k - 0.5f);
                breath = 1.0f;
                reach = 0.1f;
                spread = 0.5f;
                core = 1.0f;
                shake = 0.25f;
                rate = 16.0f;
            } else if (recover) {
                breath = 0.3f * (1.0f - Smooth(st / 0.4f));
            }
        }
        if (b.move == "wrath") {
            if (windup && since < 0.0f) {  // coils: tail drawn round to one side, wings raised high
                tail = -1.0f * Smooth(prep / 0.7f);
                spread = 1.0f * Smooth(prep / 0.6f);
                crouch = 0.35f * prep;
                shake = prep > 0.8f ? 0.4f : 0.0f;
            } else if (windup) {  // the tail lashes across...
                tail = Lerp(-1.0f, 1.4f, Smooth(since / 0.18f));
                spread = since < 0.4f ? 1.0f : Lerp(1.0f, -0.2f, Smooth((since - 0.4f) / 0.12f));  // ...then the wings beat down
                crouch = 0.2f;
                lean = 0.12f * std::sin(Clamp(since / 0.5f, 0.0f, 1.0f) * kPi);
                rate = 34.0f;
                if (since - dt < 0.4f && since >= 0.4f) fx.Sound("boss/wing_flap", u->position, 5, 1.0f);
            }
        }
        if (b.move == "meteors" && (windup || recover)) {  // rears up, roaring at the sky, wings spread
            const float k = windup ? Smooth(prep / 0.6f) : 1.0f - Smooth(st / 0.6f);
            roar = k;
            breath = k;
            spread = 0.85f * k;
            reach = -0.1f * k;
            core = 0.6f + 0.4f * k;
            shake = 0.3f * k;
        }
        if (b.move == "dominion") {
            if (windup && since < 0.0f) {  // both forelegs high, the core blazing
                lift = {Smooth(prep / 0.7f), Smooth(prep / 0.7f)};
                spread = 0.6f * prep;
                core = 0.7f + 0.3f * prep;
                vent = 0.4f * prep;
                shake = 0.2f + 0.3f * prep;
                if (beat && beatNo % 3 == 0) bossvfx::LavaBurst(fx, Add(b.home, Scale(FromAngle(fx.RandomUnit() * kTau), fx.RandomUnit() * s.ArenaRadius() * 0.8f)), 20.0f, 2);
            } else if (windup || recover) {  // ...slammed down: the arena answers
                lift = {-0.4f, -0.4f};
                crouch = 0.4f;
                core = 1.0f;
                rate = 30.0f;
            }
        }
        if (b.move == "cataclysm" && windup) {  // wings wide and beating hard; in the air the beats slow to a glide
            spread = 1.0f;
            flap = b.altitude > 0.5f ? 2.2f : 4.0f * Clamp(prep * 2.0f, 0.0f, 1.0f);
            crouch = prep < 0.35f ? 0.4f * Smooth(prep / 0.35f) : 0.0f;
            core = 0.8f + 0.2f * std::sin(t * 6.0f);
            if (b.step == 1) {  // the dive: wings swept back, jaws open
                spread = 0.3f;
                flap = 0.0f;
                breath = 1.0f;
                reach = 0.1f;
            }
            if (beat && beatNo % 6 == 0 && b.airborne && b.step == 0) fx.Sound("boss/wing_flap", u->position, 4, 0.8f, 0.3f);
        }
        if (b.state == BossState::Stagger) {  // CORE EXPOSED: chest plates open, head low, wings drooping, panting
            vent = 1.0f;
            crouch = 0.5f;
            spread = -0.25f;
            reach = -0.08f;
            breath = 0.3f + 0.2f * std::sin(st * 6.0f);
            core = 0.8f + 0.2f * std::sin(st * 12.0f);
            tail = 0.3f * std::sin(st * 3.0f);
            rate = 9.0f;
            if (beat && beatNo % 2 == 0) bossvfx::Cinders(fx, Add(u->position, Scale(FromAngle(u->facing), d.artRadius * 0.32f)), 24.0f, 2);
            if (beat && beatNo % 5 == 0) bossvfx::HeatHaze(fx, Add(u->position, Scale(FromAngle(u->facing), d.artRadius * 0.32f)), 30.0f, 1);
        }
        if (b.move == "roar" && recover) {  // a new phase: rears, wings spread, the core flares
            const float k = std::sin(Clamp(st / 1.6f, 0.0f, 1.0f) * kPi);
            roar = k;
            breath = k;
            spread = k;
            core = 0.6f + 0.4f * k;
            vent = 0.5f * k;
            shake = 0.5f * k;
        }
        if (b.state == BossState::Hunt && p.moving > 0.1f) {  // a heavy walk: shoulders rolling, wings shifting
            spread = 0.08f + 0.05f * std::sin(p.walk * 2.0f);
            lean = 0.03f * std::sin(p.walk * 2.0f);
        }
        if (p.flinch > 0.05f) {
            reach -= 0.05f * p.flinch;
            shake = std::max(shake, 0.25f * p.flinch);
        }
        if (b.state == BossState::Hunt) {
            const Vector2 to = Sub(Target(*u, ctx), u->position);
            head = Clamp(Wrap(std::atan2(to.y, to.x) - u->facing), -0.5f, 0.5f);
        }
        if (b.enraged) core = std::max(core, 0.75f);
        p.wing += dt * (flap > 0.0f ? flap : 0.6f) * kTau;
        const float idleBeat = flap > 0.0f ? 0.16f * std::sin(p.wing) : 0.03f * std::sin(p.wing);
        p.wingSpread = Ease(p.wingSpread, spread + idleBeat, rate, dt);
        for (std::size_t i = 0; i < 2; ++i) p.armLift[i] = Ease(p.armLift[i], lift[i], rate, dt);
        p.vent = Ease(p.vent, vent, 8.0f, dt);
        // Ambient: embers off the wings and spine; in phase 3 the cracks shed small flames.
        if (beat && beatNo % 3 == 0) bossvfx::Cinders(fx, u->position, u->radius * 0.9f, b.enraged ? 3 : 1);
        if (beat && beatNo % 7 == 0) bossvfx::HeatHaze(fx, u->position, u->radius * 0.6f, 1);
        if (beat && b.enraged && beatNo % 5 == 0 && !b.airborne)
            bossvfx::Flames(fx, Add(u->position, Scale(FromAngle(fx.RandomUnit() * kTau), u->radius * 0.6f)), 16.0f, 1);
    }
    p.crouch = Ease(p.crouch, crouch, rate, dt);
    p.headReach = Ease(p.headReach, reach, rate, dt);
    p.head = Ease(p.head, head, b.move == "breath" && windup ? 10.0f : 5.0f, dt);
    p.roar = Ease(p.roar, roar, 9.0f, dt);
    p.breath = Ease(p.breath, breath, breath > p.breath ? 9.0f : 16.0f, dt);
    p.shake = Ease(p.shake, shake, 14.0f, dt);
    p.lean = Ease(p.lean, lean + Clamp(p.turn * 0.08f, -0.25f, 0.25f), 10.0f, dt);
    p.tail = Ease(p.tail, tail + Clamp(-p.turn * 0.2f, -0.5f, 0.5f), b.move == "wrath" ? 30.0f : 6.0f, dt);
    p.core = Ease(p.core, core, 8.0f, dt);
    p.sink = (b.state == BossState::Emerge || (u->animTime < 0.1f && b.state == BossState::Idle)) ? sink : Ease(p.sink, sink, 5.0f, dt);
}

// Defeat: the cracks cool to black, smoke pours off, rock splits away; the dragon ends in one last gout of fire.
void BossBrain::InfernoDying(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    EffectsSystem& fx = *ctx.effects;
    const bool main = d.tier == BossTier::Main;
    u->velocity = Scale(u->velocity, std::exp(-5.0f * dt));
    b.dropTimer += dt;
    if (b.dropTimer > (main ? 0.14f : 0.2f)) {
        b.dropTimer = 0.0f;
        const Vector2 at = Add(u->position, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(0.0f, u->radius)));
        bossvfx::AshSmoke(fx, at, 40.0f, main ? 3 : 2);
        bossvfx::MagmaChunks(fx, at, main ? 4 : 2, 260.0f, -kPi * 0.5f, 2.4f);
        bossvfx::Cinders(fx, at, 30.0f, 4);
    }
    if (b.step != 99 && b.stateTime > b.stateLength - (main ? 0.9f : 0.5f)) {
        b.step = 99;
        bossvfx::FireRing(fx, u->position, u->radius * 0.3f, u->radius * (main ? 3.2f : 2.2f), 0.7f);
        bossvfx::LavaBurst(fx, u->position, u->radius, main ? 50 : 26);
        bossvfx::AshSmoke(fx, u->position, u->radius, main ? 24 : 12);
        bossvfx::Scorched(fx, u->position, u->radius * 1.3f, 6.0f);
        fx.Sound("boss/lava_erupt", u->position, 5, 1.0f);
        fx.Shake(main ? 0.8f : 0.4f);
    }
}

}  // namespace elymon
