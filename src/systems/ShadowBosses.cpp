// Phase 4G: the minds of the Shadow Woods bosses.
//   Duskweaver     corrupted shade wolf: rends with both claws, spits a fan of web that holds what it hits, melts
//                  into a dark spot and comes out of the one nearest its prey (Shadow Step), and splits into shades
//                  that circle and pounce one after another. Hit the real one while they circle: REVEALED, the
//                  shades burst and it reels (the counter window).
//   Mycelium King  giant fungal sovereign: three spore nests stand round its arena; while one lives the King takes
//                  little damage and can sink into the mycelium and rise beside a nest (Mycelial Shift). Lash of
//                  tendrils, spore pods that leave toxic clouds, a ring of mushrooms that fills with spores. Phase 2:
//                  sporelings walk out of the nests and burst. Phase 3: its cap spins out a spiral of spores.
//                  Every nest broken: the King wilts and its gills lie open (exposed), then the nests grow back.
#include <algorithm>
#include <cmath>
#include <vector>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/BossBrain.h"
#include "systems/BossArt.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kShade{190, 120, 255, 255};
constexpr Color kSpore{196, 120, 255, 255};
constexpr float kOrbit = 330.0f;       // radius of the shades' circle round the prey
constexpr float kPounceWarn = 0.7f;    // seconds a pounce is telegraphed
constexpr float kPounceGap = 0.45f;    // between two pounces
constexpr float kSporelingWarn = 0.7f;

float Ease(float current, float target, float rate, float dt) { return Lerp(current, target, ExpSmoothing(rate, dt)); }

float Wrap(float a) { return std::atan2(std::sin(a), std::cos(a)); }

// Somewhere open near `want`, moved towards `toward` if `want` is in water or off the map.
Vector2 OpenGround(const World& world, Vector2 want, Vector2 toward, float room) {
    const Terrain& t = world.GetTerrain();
    Vector2 p = want;
    for (int i = 0; i < 16 && t.MoveFree(p) < room; ++i) p = Lerp(p, toward, 0.2f);
    return p;
}
}  // namespace

// ---------------------------------------------------------------------------------------------
// Duskweaver
// ---------------------------------------------------------------------------------------------
void BossBrain::BeginShadeMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move(move);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const float windup = m.windup * (b.enraged ? 0.85f : 1.0f);
    const Vector2 target = Target(u, ctx);
    b.move = move;
    b.aim = target;
    b.dir = Normalize(Sub(target, u.position));
    if (LengthSq(b.dir) < 0.1f) b.dir = FromAngle(u.facing);
    b.hitPlayer = b.hitPet = false;
    b.step = 0;
    b.dropTimer = 0.0f;
    u.facing = std::atan2(b.dir.y, b.dir.x);
    s.SetState(b, BossState::Windup, windup);
    if (move == "rend") {
        // Left claw, then right: two sweeps a moment apart, each a little to its side.
        b.arm = s.Rand(0.0f, 1.0f) < 0.5f ? 0 : 1;
        for (int i = 0; i < 2; ++i) {
            const float side = ((i == 0) == (b.arm == 0)) ? -1.0f : 1.0f;
            BossStrike& k = Strike(s, slot, StrikeShape::Cone, StrikeLook::Rend, u.position, windup + 0.32f * static_cast<float>(i), m.damage);
            k.angle = u.facing + side * 0.22f;
            k.spread = m.spread * kDegToRad;
            k.radius = m.range;
            k.inner = u.radius * 0.2f;
            k.push = 300.0f;
        }
        fx.Sound("boss/dusk_growl", u.position, 4, 0.8f, 0.3f);
    } else if (move == "web") {
        // A fan of web: one line per strand, the strands fly when the wind-up ends (see ShadeAct).
        const int n = std::max(1, m.count + (b.enraged ? 2 : 0));
        const float spread = m.spread * kDegToRad * (b.enraged ? 1.3f : 1.0f);
        for (int i = 0; i < n; ++i) {
            const float f = n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f : 0.0f;
            // Outlives the wind-up by a beat: strikes update before the brain, which turns each lane into a glob.
            BossStrike& lane = Strike(s, slot, StrikeShape::Lane, StrikeLook::WebLine, u.position, windup + 0.1f, 0.0f);
            lane.angle = u.facing + f * spread;
            lane.length = m.range;
            lane.half = m.radius + 8.0f;
        }
        fx.Sound("boss/dusk_growl", u.position, 4, 0.7f, 0.3f);
    } else if (move == "venom") {
        // Rears and spits globs of venom in an arc: one on its prey, the others where it may dodge to. Each
        // lands as a toxic splash and leaves a small cloud.
        const BossMove* cloud = d.Move("cloud");
        const int n = std::max(1, m.count + (b.enraged ? 2 : 0));
        const Vector2 mouth = Add(u.position, Scale(b.dir, u.radius * 0.8f));
        const Vector2 across{-b.dir.y, b.dir.x};
        for (int i = 0; i < n; ++i) {
            const float side = i == 0 ? 0.0f : ((i % 2 == 1) ? 1.0f : -1.0f) * static_cast<float>((i + 1) / 2);
            const Vector2 at = OpenGround(*ctx.world, Add(target, Add(Scale(across, side * m.radius * 2.1f), Scale(b.dir, s.Rand(-60.0f, 60.0f)))),
                                          u.position, 30.0f);
            const float flight = 0.55f + 0.1f * static_cast<float>(i);
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::SporePop, at, windup + flight, m.damage);
            k.radius = m.radius;
            k.push = 160.0f;
            k.patch = cloud != nullptr ? cloud->radius : 0.0f;
            k.part = 300 + i;  // drawing: a venom splash, not a spore pod
            BossShot glob;
            glob.look = BossShot::Look::Venom;
            glob.from = glob.position = mouth;
            glob.to = at;
            glob.age = -windup;
            glob.life = flight;
            glob.radius = 18.0f;
            glob.spin = s.Rand(-5.0f, 5.0f);
            glob.boss = slot;
            s.shots_.push_back(glob);
        }
        bossvfx::Venom(fx, mouth, 14.0f, 6);
        fx.Sound("boss/dusk_growl", u.position, 4, 0.9f, 0.4f);
    } else if (move == "step") {
        // Melts into its own shadow; where it comes out is shown when it is gone (ShadeAct).
        bossvfx::Shadow(fx, u.position, u.radius * 0.6f, 10);
        fx.Sound("boss/shadow_sink", u.position, 5, 1.0f, 0.1f);
    } else if (move == "split") {
        // Shadows gather round it and smother every element on it (owner 2026-12-25), then it bursts into shades.
        const auto& on = u.status.All();
        if (std::any_of(on.begin(), on.end(), [](const StatusEffect& e) { return IsDebuff(e.type) && e.type != StatusType::Knockback; }))
            fx.Text({u.position.x, u.position.y - u.radius - 40.0f}, "CLEANSED!", kShade, 26.0f, 1.1f);
        u.status.Clear();
        bossvfx::Shadow(fx, u.position, u.radius, 14);
        fx.Sound("boss/dusk_howl", u.position, 5, 0.8f, 0.3f);
    }
}

void BossBrain::ShadeAct(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const BossMove& m = *d.Move(b.move == "split" ? "split" : "step");

    if (b.move == "step") {
        // A shadow slides under the ground from the spot it sank into to the one it comes out of.
        const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
        u.position = Lerp(b.orbit, b.aim, t * t * (3.0f - 2.0f * t));
        const Vector2 to = Sub(b.aim, b.orbit);
        if (LengthSq(to) > 1.0f) u.facing = std::atan2(to.y, to.x);
        u.velocity = {0.0f, 0.0f};
        b.dropTimer += dt;
        if (b.dropTimer > 0.07f) {
            b.dropTimer = 0.0f;
            bossvfx::Shadow(fx, u.position, 30.0f, 2, u.facing + kPi, 0.8f);
        }
        if (b.stateTime < b.stateLength) return;
        u.position = b.aim;
        b.burrowed = false;
        u.attackAnim = 1.0f;
        b.step = 0;
        s.SetState(b, BossState::Recover, m.recover * (b.enraged ? 0.75f : 1.0f));  // re-forming: an opening
        StartCooldown(b, d, "step", b.enraged ? 0.6f : 1.0f);
        Turn(u, Target(u, ctx), 100.0f, 1.0f);
        return;
    }

    // Shade Split. Step 0: the real one and its shades circle the prey. Step 1: they pounce one after another.
    const bool revealed = std::max(u.lastPlayerHit, u.lastPetTouch) > b.clock;
    if (revealed && b.arm < 2) {
        // Struck the real one: every shade bursts and it reels out of the shadows - the counter window.
        while (!b.minions.empty()) s.DropMinion(b, b.minions.size() - 1, *ctx.units, fx, true);
        s.CancelStrikes(slot);
        b.burrowed = false;
        b.step = 0;
        bossvfx::Shadow(fx, u.position, u.radius, 30);
        bossvfx::Gloomwave(fx, u.position, u.radius * 1.4f);
        fx.Sound("boss/reveal", u.position, 5, 1.0f);
        fx.Sound(d.hurtSound.c_str(), u.position, 5, 0.9f);
        StartCooldown(b, d, "split", b.enraged ? 0.8f : 1.0f);
        s.SetState(b, BossState::Stagger, b.enraged ? 2.2f : 2.6f);  // b.move stays "split": reeling
        report.events.push_back({BossSystem::Event::Kind::Exposed, b.def, 0});
        return;
    }
    const Vector2 prey = Target(u, ctx);
    b.orbit = Lerp(b.orbit, prey, ExpSmoothing(1.5f, dt));
    const float spin = (b.enraged ? 1.25f : 1.0f) * m.speed / kOrbit * dt;
    auto circle = [&](Vector2& p, float& angle, float& facing, float& walk) {
        angle += spin;
        const Vector2 want = Add(b.orbit, Scale(FromAngle(angle), kOrbit));
        const Vector2 next = OpenGround(*ctx.world, want, b.orbit, 30.0f);
        const Vector2 step = Sub(next, p);
        p = Add(p, Scale(step, std::min(1.0f, 10.0f * dt)));
        facing = LerpAngle(facing, angle + kPi * 0.5f, ExpSmoothing(12.0f, dt));
        walk += Length(step) * std::min(1.0f, 10.0f * dt) * 0.02f;
    };
    // Real one: angle in travelled, timer in idleTimer, stage in arm (0 circling / waiting, 1 pouncing, 2 done).
    auto pounce = [&](float& timer, int& stage, Vector2& p, float& facing, Vector2& to, int minion) {
        if (stage == 0) {
            timer -= dt;
            if (b.step == 1 && timer <= 0.0f) {
                stage = 1;
                to = prey;
                timer = kPounceWarn;
                BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Pounce, to, kPounceWarn, m.damage);
                k.radius = m.radius;
                k.push = 380.0f;
                k.minion = minion;
                fx.Sound("boss/dusk_growl", p, 4, 0.7f, 0.3f);
            }
            return;
        }
        if (stage == 1) {
            timer -= dt;
            const Vector2 dlt = Sub(to, p);
            if (LengthSq(dlt) > 1.0f) facing = LerpAngle(facing, std::atan2(dlt.y, dlt.x), ExpSmoothing(14.0f, dt));
            if (timer < 0.24f) p = Add(p, Scale(dlt, timer > dt ? dt / timer : 1.0f));  // the leap lands as the strike fires
            if (timer <= 0.0f) stage = 2;
        }
    };
    if (b.step == 0) {
        float facing = u.facing;
        circle(u.position, b.travelled, facing, b.pose.walk);
        u.facing = facing;
        for (BossMinion& mn : b.minions) {
            if (Unit* n = ctx.units->Get(mn.unit)) circle(n->position, mn.angle, n->facing, mn.walk);
        }
        if (b.stateTime >= b.stateLength) {
            // Pounce order: a shuffle of the real one and the shades.
            b.step = 1;
            const int n = static_cast<int>(b.minions.size()) + 1;
            std::vector<int> order(static_cast<std::size_t>(n));
            for (int i = 0; i < n; ++i) order[static_cast<std::size_t>(i)] = i;
            for (int i = n - 1; i > 0; --i) std::swap(order[static_cast<std::size_t>(i)], order[static_cast<std::size_t>(s.Rand(0.0f, 0.999f) * static_cast<float>(i + 1))]);
            b.idleTimer = kPounceGap * static_cast<float>(order[0]);
            for (std::size_t i = 0; i < b.minions.size(); ++i) b.minions[i].timer = kPounceGap * static_cast<float>(order[i + 1]);
            s.SetState(b, BossState::Act, 30.0f);  // ends when every copy has pounced
        }
        return;
    }
    float facing = u.facing;
    pounce(b.idleTimer, b.arm, u.position, facing, b.aim, -1);
    u.facing = facing;
    for (std::size_t i = 0; i < b.minions.size();) {
        BossMinion& mn = b.minions[i];
        Unit* n = ctx.units->Get(mn.unit);
        if (n == nullptr) {
            s.DropMinion(b, i, *ctx.units, fx, false);
            continue;
        }
        pounce(mn.timer, mn.step, n->position, n->facing, mn.to, mn.unit);
        if (mn.step == 2) {  // its strike has landed: a shade is only smoke
            s.DropMinion(b, i, *ctx.units, fx, true);
            continue;
        }
        ++i;
    }
    if (b.arm == 2 && b.minions.empty()) {
        b.burrowed = false;
        b.step = 0;
        b.arm = 0;
        u.attackAnim = 1.0f;
        s.SetState(b, BossState::Recover, m.recover);
        StartCooldown(b, d, "split", b.enraged ? 0.8f : 1.0f);
    }
}

void BossBrain::Duskweaver(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const Vector2 player = ctx.player->Position();
    const bool hurt = ctx.units->Clock() - std::max(u.lastPetTouch, u.lastPlayerHit) < 0.5f;
    if (b.state != BossState::Act || b.move != "split") u.hiddenSince = -1.0f;
    auto clearShades = [&] {
        while (!b.minions.empty()) s.DropMinion(b, b.minions.size() - 1, *ctx.units, fx, true);
        b.burrowed = false;
    };

    if (b.engaged) {
        const bool far = Distance(u.position, b.home) > d.leash || Distance(player, u.position) > 1300.0f;
        b.outside = far ? b.outside + dt : 0.0f;
        if (b.outside > 2.5f && b.state != BossState::Act) {
            b.engaged = false;
            b.outside = 0.0f;
            s.CancelStrikes(slot);
            clearShades();
            b.move.clear();
            s.SetState(b, BossState::Return, 0.0f);
            report.events.push_back({BossSystem::Event::Kind::Withdrew, b.def, 0});
        }
        if (!b.enraged && u.hp < u.maxHp * d.enrageAt && (b.state == BossState::Hunt || b.state == BossState::Recover)) {
            b.enraged = true;
            b.phase = 2;
            s.SetState(b, BossState::Recover, 1.6f);
            b.move = "roar";
            bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
            bossvfx::Shadow(fx, u.position, u.radius, 30);
            fx.Sound("boss/dusk_howl", u.position, 5, 1.0f);
            report.events.push_back({BossSystem::Event::Kind::Phase, b.def, 2});
        }
    }

    switch (b.state) {
        case BossState::Emerge:
        case BossState::Dying: break;
        case BossState::Idle: {
            b.idleTimer -= dt;
            if (b.idleTimer <= 0.0f) {
                b.idleTimer = s.Rand(3.0f, 6.0f);
                b.aim = Add(b.home, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(0.0f, 300.0f)));
            }
            if (Distance(u.position, b.aim) > 60.0f && b.idleTimer > 1.5f) Walk(b, u, b.aim, d.speed * 0.3f, 2.0f, dt, ctx);
            else u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            u.status.Remove(StatusType::Knockback);
            const bool seen = !ctx.playerProtected && Distance(player, u.position) < d.detect;
            if (seen || hurt) {
                b.engaged = true;
                b.outside = 0.0f;
                s.SetState(b, BossState::Recover, 1.4f);
                b.move = "roar";
                Turn(u, player, 100.0f, 1.0f);
                bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
                bossvfx::Shadow(fx, u.position, u.radius, 20);
                fx.Sound("boss/dusk_howl", u.position, 5, 1.0f);
                report.events.push_back({BossSystem::Event::Kind::Engaged, b.def, 0});
            }
            break;
        }
        case BossState::Hunt: {
            const Vector2 target = Target(u, ctx);
            const float dist = Distance(target, u.position);
            if (b.moveLag <= 0.0f) {
                const std::string move = dist < 270.0f ? Pick(s, b, {"rend", "step", "web", "split", "venom"}, dist)
                                                       : Pick(s, b, {"web", "venom", "step", "split"}, dist);
                if (!move.empty()) {
                    BeginShadeMove(s, b, slot, move, ctx);
                    break;
                }
            }
            // Prowls: keeps a little distance, padding sideways, then closes in.
            if (dist > 200.0f) {
                const Vector2 to = Normalize(Sub(target, u.position));
                const Vector2 sideStep = Scale(Vector2{-to.y, to.x}, (b.arm == 0 ? 1.0f : -1.0f) * 0.5f);
                Walk(b, u, Add(target, Scale(sideStep, dist)), d.speed * (b.enraged ? 1.15f : 1.0f), 5.0f, dt, ctx);
            } else {
                u.velocity = Scale(u.velocity, std::exp(-8.0f * dt));
                Turn(u, target, 5.0f, dt);
            }
            break;
        }
        case BossState::Windup: {
            u.velocity = Scale(u.velocity, std::exp(-10.0f * dt));
            if ((b.move == "rend" || b.move == "web" || b.move == "venom") && b.stateTime < b.stateLength * 0.6f) Turn(u, Target(u, ctx), 4.0f, dt);
            if (b.move == "venom") {  // venom drips from its jaws as it rears
                b.dropTimer += dt;
                if (b.dropTimer > 0.08f) {
                    b.dropTimer = 0.0f;
                    bossvfx::Venom(fx, Add(u.position, Scale(FromAngle(u.facing), u.radius * 0.85f)), 8.0f, 2);
                }
            }
            if (b.move == "split" || b.move == "step") {
                b.dropTimer += dt;
                if (b.dropTimer > 0.08f) {  // shadows curl round it as it gathers itself
                    b.dropTimer = 0.0f;
                    bossvfx::Shadow(fx, Add(u.position, Scale(FromAngle(s.Rand(0.0f, kTau)), u.radius * 0.8f)), 24.0f, 2);
                }
            }
            if (b.stateTime < b.stateLength) break;
            const BossMove& m = *d.Move(b.move);
            u.attackAnim = 1.0f;
            if (b.move == "web") {
                for (BossStrike& k : s.strikes_) {
                    if (k.boss != slot || k.look != StrikeLook::WebLine || !k.live || k.fired) continue;
                    k.live = false;
                    BossShot web;
                    web.look = BossShot::Look::Web;
                    web.from = web.position = Add(u.position, Scale(FromAngle(k.angle), u.radius * 0.9f));
                    web.velocity = Scale(FromAngle(k.angle), m.speed);
                    web.life = (m.range - u.radius * 0.9f) / m.speed;
                    web.radius = m.radius;
                    web.damage = m.damage;
                    web.root = m.root;
                    web.spin = k.angle;
                    web.boss = slot;
                    s.shots_.push_back(web);
                }
                fx.Sound("boss/web_shoot", u.position, 5, 1.0f);
            }
            if (b.move == "step") {
                // Gone into the dark: it comes out of the dark spot nearest its prey, or opens one behind it.
                const BossMove* gloom = d.Move("gloom");
                const float spot = gloom != nullptr ? gloom->radius : 95.0f;
                s.AddPatch(slot, u.position, spot, "gloom");
                const Vector2 prey = Target(u, ctx);
                Vector2 to{0.0f, 0.0f};
                float best = 1e9f;
                for (const BossPatch& p : s.patches_) {
                    if (p.boss != slot || p.look != BossPatch::Look::Gloom || p.age > p.life - 1.5f) continue;
                    const float dp = Distance(p.position, prey);
                    if (dp < 430.0f && Distance(p.position, u.position) > 260.0f && dp < best) {
                        best = dp;
                        to = p.position;
                    }
                }
                if (best > 1e8f) {
                    Vector2 away = Normalize(Sub(prey, u.position));
                    if (LengthSq(away) < 0.1f) away = FromAngle(u.facing);
                    to = OpenGround(*ctx.world, Add(prey, Scale(away, 230.0f)), prey, u.radius);
                }
                b.orbit = u.position;
                b.aim = to;
                b.burrowed = true;
                const float travel = m.duration * (b.enraged ? 0.8f : 1.0f);
                s.AddPatch(slot, to, spot, "gloom");
                BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::ShadowRise, to, travel, m.damage);
                k.radius = m.radius;
                k.push = 420.0f;
                s.SetState(b, BossState::Act, travel);
                break;
            }
            if (b.move == "split") {
                // Bursts into shades round its prey: itself and `count` copies, evenly on a circle.
                const int shades = std::max(1, m.count + (b.enraged ? 1 : 0));
                const float radius = u.radius;  // `u` may move when the shades are added
                const Vector2 prey = Target(u, ctx);
                const float base = s.Rand(0.0f, kTau);
                const float stepA = kTau / static_cast<float>(shades + 1);
                bossvfx::Shadow(fx, u.position, u.radius, 26);
                b.orbit = prey;
                b.clock = ctx.units->Clock();
                // From here only a fresh, direct hit finds it: nothing burns on, and the pet loses its scent.
                u.status.Clear();
                u.hiddenSince = b.clock;
                if (ctx.pet != nullptr) {
                    ctx.pet->targetUnit = -1;
                    ctx.pet->followUps.clear();
                }
                b.travelled = base;
                b.arm = 0;
                u.position = OpenGround(*ctx.world, Add(prey, Scale(FromAngle(base), kOrbit)), prey, u.radius * 0.5f);
                for (int i = 0; i < shades; ++i) {
                    const float a = base + stepA * static_cast<float>(i + 1);
                    const Vector2 at = OpenGround(*ctx.world, Add(prey, Scale(FromAngle(a), kOrbit)), prey, radius * 0.5f);
                    if (s.AddMinion(b, BossMinion::Kind::Shade, at, 1.0f, radius * 0.8f, *ctx.units) < 0) continue;
                    BossMinion& mn = b.minions.back();
                    mn.angle = a;
                    if (Unit* n = ctx.units->Get(mn.unit)) {
                        n->facing = a + kPi * 0.5f;
                        n->hiddenSince = b.clock;
                    }
                    bossvfx::Shadow(fx, at, radius * 0.6f, 14);
                }
                b.step = 0;
                s.SetState(b, BossState::Act, m.duration * (b.enraged ? 0.85f : 1.0f));
                fx.Sound("boss/shade_split", prey, 5, 1.0f);
                break;
            }
            s.SetState(b, BossState::Recover, m.recover);
            StartCooldown(b, d, b.move, b.enraged ? 0.8f : 1.0f);
            break;
        }
        case BossState::Act: ShadeAct(s, b, slot, dt, ctx, report); break;
        case BossState::Recover:
        case BossState::Stagger:
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            if (b.stateTime >= b.stateLength) {
                b.move.clear();
                b.moveLag = b.enraged ? 0.2f : 0.45f;
                b.arm = s.Rand(0.0f, 1.0f) < 0.5f ? 0 : 1;
                s.SetState(b, BossState::Hunt, 0.0f);
            }
            break;
        case BossState::Return: {
            b.engaged = false;
            if (!b.minions.empty() || b.burrowed) clearShades();
            u.hp = std::min(u.maxHp, u.hp + u.maxHp * 0.25f * dt);
            if (Distance(u.position, b.home) > 70.0f && b.stateTime < 12.0f) {
                Walk(b, u, b.home, d.speed * 2.0f, 5.0f, dt, ctx);
            } else {
                if (Distance(u.position, b.home) > 300.0f) u.position = b.home;
                u.hp = u.maxHp;
                u.status.Clear();
                b.enraged = false;
                b.phase = 1;
                b.step = 0;
                s.SetState(b, BossState::Idle, 0.0f);
            }
            break;
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Mycelium King
// ---------------------------------------------------------------------------------------------
namespace {
float Quick(const Boss& b) { return b.phase >= 3 ? 0.82f : b.phase == 2 ? 0.92f : 1.0f; }
}  // namespace

void BossBrain::BeginKingMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move(move);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const float windup = m.windup * Quick(b);
    const Vector2 target = Target(u, ctx);
    b.move = move;
    b.aim = target;
    b.dir = Normalize(Sub(target, u.position));
    if (LengthSq(b.dir) < 0.1f) b.dir = FromAngle(u.facing);
    b.hitPlayer = b.hitPet = false;
    b.step = 0;
    b.dropTimer = 0.0f;
    const float angle = std::atan2(b.dir.y, b.dir.x);
    s.SetState(b, BossState::Windup, windup);
    const BossMove* cloud = d.Move("cloud");

    if (move == "lash") {
        BossStrike& k = Strike(s, slot, StrikeShape::Cone, StrikeLook::Lash, u.position, windup, m.damage);
        k.angle = angle;
        k.spread = m.spread * kDegToRad;
        k.radius = m.range;
        k.inner = u.radius * 0.3f;
        k.push = 600.0f;
        b.arm = s.Rand(0.0f, 1.0f) < 0.5f ? 0 : 1;
        fx.Sound("boss/king_growl", u.position, 4, 0.9f, 0.3f);
    } else if (move == "spores") {
        // Lobs spore pods: one on its prey, the rest where it may step. Each bursts into a toxic cloud.
        const int n = std::max(1, m.count + b.phase - 1);
        for (int i = 0; i < n; ++i) {
            const Vector2 at = i == 0 ? target : Add(target, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(170.0f, 320.0f)));
            const float flight = 0.7f + 0.12f * static_cast<float>(i);
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::SporePop, at, windup + flight, m.damage);
            k.radius = m.radius;
            k.push = 220.0f;
            k.patch = cloud != nullptr ? cloud->radius : 0.0f;
            BossShot pod;
            pod.look = BossShot::Look::SporePod;
            pod.from = pod.position = Add(u.position, Scale(b.dir, u.radius * 0.6f));
            pod.to = at;
            pod.age = -windup;
            pod.life = flight;
            pod.radius = m.radius * 0.36f;
            pod.spin = s.Rand(-5.0f, 5.0f);
            pod.boss = slot;
            s.shots_.push_back(pod);
        }
        fx.Sound("boss/king_growl", u.position, 4, 0.8f, 0.3f);
    } else if (move == "ring") {
        // Mushrooms rise in a ring round its prey; the ring fills with spores. Phase 2+: a second ring nearby.
        const int n = b.phase >= 2 ? 2 : 1;
        for (int i = 0; i < n; ++i) {
            const Vector2 at = i == 0 ? target : OpenGround(*ctx.world, Add(target, Scale(FromAngle(s.Rand(0.0f, kTau)), 420.0f)), target, 40.0f);
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::FungalRing, at, windup + 0.35f * static_cast<float>(i), m.damage);
            k.radius = m.radius;
            k.push = 200.0f;
            k.linger = 1.4f;
            k.patch = cloud != nullptr ? cloud->radius * 1.25f : 0.0f;
        }
        fx.Sound("boss/ring_grow", target, 5, 1.0f, 0.2f);
    } else if (move == "shift") {
        // Sinks into the mycelium and rises beside the nest nearest its prey; the veins light the way.
        Vector2 nest{0.0f, 0.0f};
        float best = 1e9f;
        for (int id : b.nodes) {
            const Unit* n = ctx.units->Get(id);
            if (n == nullptr || !n->alive || Distance(n->position, u.position) < 320.0f) continue;
            const float dn = Distance(n->position, target);
            if (dn < best) {
                best = dn;
                nest = n->position;
            }
        }
        Vector2 in = Normalize(Sub(b.home, nest));
        if (LengthSq(in) < 0.1f) in = FromAngle(-angle);
        b.orbit = u.position;
        b.aim = OpenGround(*ctx.world, Add(nest, Scale(in, 170.0f)), b.home, u.radius * 0.6f);
        const float travel = m.duration * Quick(b);
        const Vector2 path = Sub(b.aim, u.position);
        BossStrike& vein = Strike(s, slot, StrikeShape::Lane, StrikeLook::Vein, u.position, windup + travel, 0.0f);
        vein.angle = std::atan2(path.y, path.x);
        vein.length = Length(path);
        vein.half = 40.0f;
        vein.quiet = true;  // drawn as glowing veins, not as a red lane
        BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Sprout, b.aim, windup + travel, m.damage);
        k.radius = m.radius;
        k.push = 560.0f;
        fx.Sound("boss/mycelium_rumble", u.position, 5, 1.0f, 0.1f);
    } else if (move == "rot") {
        // Slams its stalk down: rot veins race out in a star, bursting three times along each line. The gaps
        // between the lines are safe; later phases add lines and turn the star.
        const int lanes = std::max(3, m.count + (b.phase >= 3 ? 2 : b.phase == 2 ? 1 : 0));
        const float turn = angle + s.Rand(-0.3f, 0.3f);
        const int group = s.nextGroup_++;
        const Vector2 origin = u.position;
        for (int l = 0; l < lanes; ++l) {
            const float a = turn + kTau * static_cast<float>(l) / static_cast<float>(lanes);
            BossStrike& vein = Strike(s, slot, StrikeShape::Lane, StrikeLook::Vein, origin, windup + 0.5f, 0.0f);
            vein.angle = a;
            vein.length = m.range;
            vein.half = m.width;
            for (int k = 0; k < 3; ++k) {
                const float reach = u.radius * 0.9f + (m.range - u.radius * 0.9f) * (static_cast<float>(k) + 0.6f) / 3.0f;
                BossStrike& burst = Strike(s, slot, StrikeShape::Circle, StrikeLook::SporePop, Add(origin, Scale(FromAngle(a), reach)),
                                           windup + 0.16f * static_cast<float>(k), m.damage);
                burst.radius = m.radius;
                burst.push = 180.0f;
                burst.group = group;
                burst.part = 200 + k;  // drawing: a rot bloom
                if (k == 2 && cloud != nullptr && l % 2 == 0) burst.patch = cloud->radius * 0.7f;
            }
        }
        fx.Sound("boss/mycelium_rumble", u.position, 5, 1.0f, 0.15f);
    } else if (move == "swarm") {
        fx.Sound("boss/king_growl", u.position, 5, 1.0f, 0.3f);
    } else if (move == "spiral") {
        fx.Sound("boss/king_roar", u.position, 5, 0.7f, 0.3f);
    }
}

void BossBrain::KingRelease(BossSystem& s, Boss& b, int slot, const Ctx& ctx) {
    (void)slot;
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move(b.move);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    u.attackAnim = 1.0f;
    if (b.move == "shift") {
        b.burrowed = true;
        bossvfx::Spores(fx, u.position, u.radius, 30, kSpore);
        bossvfx::Soil(fx, u.position, 14, u.radius * 2.0f);
        s.SetState(b, BossState::Act, m.duration * Quick(b));
        return;
    }
    if (b.move == "spiral") {
        b.travelled = u.facing;
        s.SetState(b, BossState::Act, m.duration);
        fx.Sound("boss/spore_spiral", u.position, 5, 1.0f);
        return;
    }
    if (b.move == "swarm") {
        // Sporelings sprout from the living nests (round them, or round the King when none is left).
        const int n = std::max(1, m.count + (b.phase >= 3 ? 1 : 0));
        std::vector<Vector2> from;
        for (int id : b.nodes) {
            if (const Unit* q = ctx.units->Get(id); q != nullptr && q->alive) from.push_back(q->position);
        }
        const Vector2 king = u.position;  // `u` may move when sporelings are added
        if (from.empty()) from.push_back(king);
        for (int i = 0; i < n; ++i) {
            const Vector2 c = from[static_cast<std::size_t>(i) % from.size()];
            const Vector2 at = OpenGround(*ctx.world, Add(c, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(60.0f, 110.0f))), c, 20.0f);
            if (s.AddMinion(b, BossMinion::Kind::Sporeling, at, 220.0f, 32.0f, *ctx.units) < 0) continue;
            BossMinion& mn = b.minions.back();
            mn.timer = m.duration;
            bossvfx::Spores(fx, at, 40.0f, 10, kSpore);
            bossvfx::Soil(fx, at, 5, 160.0f);
        }
        fx.Sound("boss/sprout", king, 4, 0.6f, 0.2f);
    }
    b.step = 0;
    s.SetState(b, BossState::Recover, m.recover * (b.phase >= 3 ? 0.85f : 1.0f));
    StartCooldown(b, d, b.move, b.phase >= 3 ? 0.75f : b.phase == 2 ? 0.88f : 1.0f);
}

void BossBrain::KingAct(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    (void)report;
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const BossMove& m = *d.Move(b.move);
    if (b.move == "shift") {
        // Under the ground, along the veins.
        const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
        u.position = Lerp(b.orbit, b.aim, t);
        b.dropTimer += dt;
        if (b.dropTimer > 0.09f) {
            b.dropTimer = 0.0f;
            bossvfx::Spores(fx, u.position, 30.0f, 3, kSpore);
        }
        if (b.stateTime < b.stateLength) return;
        u.position = b.aim;
        b.burrowed = false;
        Turn(u, Target(u, ctx), 100.0f, 1.0f);
        b.step = 0;
        s.SetState(b, BossState::Recover, m.recover);
        StartCooldown(b, d, "shift", b.phase >= 3 ? 0.75f : 1.0f);
        return;
    }
    // Spiral: the cap spins, spores stream out along two (phase 3: three) turning arms.
    u.velocity = {0.0f, 0.0f};
    const int arms = b.phase >= 3 ? 3 : 2;
    const float every = m.duration / static_cast<float>(std::max(1, m.count));
    b.dropTimer -= dt;
    while (b.dropTimer <= 0.0f && b.stateTime < b.stateLength) {
        b.dropTimer += every;
        const float a0 = b.travelled + b.stateTime * 2.6f;
        for (int i = 0; i < arms; ++i) {
            const float a = a0 + kTau * static_cast<float>(i) / static_cast<float>(arms);
            BossShot sp;
            sp.look = BossShot::Look::Spore;
            sp.from = sp.position = Add(u.position, Scale(FromAngle(a), u.radius * 0.9f));
            sp.velocity = Scale(FromAngle(a), m.speed);
            sp.life = m.range / m.speed;
            sp.radius = m.radius;
            sp.damage = m.damage;
            sp.spin = s.Rand(0.0f, kTau);
            sp.boss = slot;
            s.shots_.push_back(sp);
        }
    }
    if (b.stateTime >= b.stateLength) {
        b.step = 0;
        s.SetState(b, BossState::Recover, m.recover);  // dizzy from spinning: an opening
        StartCooldown(b, d, "spiral", b.phase >= 3 ? 0.8f : 1.0f);
    }
}

void BossBrain::UpdateSporelings(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const BossMove* m = d.Move("swarm");
    const BossMove* cloud = d.Move("cloud");
    if (m == nullptr) return;
    const Unit* king = ctx.units->Get(b.unit);
    for (std::size_t i = 0; i < b.minions.size();) {
        BossMinion& mn = b.minions[i];
        Unit* n = ctx.units->Get(mn.unit);
        if (n == nullptr || !n->alive) {
            s.DropMinion(b, i, *ctx.units, *ctx.effects, false);
            continue;
        }
        mn.timer -= dt;
        if (mn.step == 0) {
            // Waddles after its prey; swells and bursts when it is close or tired.
            const Vector2 prey = king != nullptr ? Target(*king, ctx) : ctx.player->Position();
            const Vector2 to = Sub(prey, n->position);
            const float dist = Length(to);
            if (dist > 1.0f && mn.age > 0.5f && n->status.CanMove()) {
                const float step = std::min(dist, m->speed * n->status.MoveMultiplier() * dt);
                Vector2 p = Add(n->position, Scale(to, step / dist));
                if (ctx.world->GetTerrain().MoveFree(p) > 6.0f) n->position = p;
                n->facing = std::atan2(to.y, to.x);
                mn.walk += step * 0.05f;
            }
            if (dist < 100.0f || mn.timer <= 0.0f) {
                mn.step = 1;
                mn.timer = kSporelingWarn;
                BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::SporePop, n->position, kSporelingWarn, m->damage);
                k.radius = m->radius;
                k.push = 240.0f;
                k.minion = mn.unit;
                k.bound = false;  // once it swells, it bursts
                k.patch = cloud != nullptr ? cloud->radius * 0.75f : 0.0f;
                ctx.effects->Sound("boss/sporeling_swell", n->position, 4, 0.9f, 0.1f);
            }
        } else if (mn.timer <= 0.0f) {
            s.DropMinion(b, i, *ctx.units, *ctx.effects, false);  // the burst was the strike itself
            continue;
        }
        ++i;
    }
}

void BossBrain::MyceliumKing(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const Vector2 player = ctx.player->Position();

    // Fresh nests settle on open ground.
    if (b.regrow < 0.1f) {
        for (int id : b.nodes) {
            if (Unit* n = ctx.units->Get(id)) n->position = n->home = OpenGround(*ctx.world, n->position, b.home, n->radius + 10.0f);
        }
    }
    UpdateSporelings(s, b, slot, dt, ctx);

    if (b.state != BossState::Emerge) {
        b.outside = Distance(player, b.home) > s.ArenaRadius() + 120.0f ? b.outside + dt : 0.0f;
        if (b.outside > s.db_->Rules().leaveSeconds) {
            s.Withdraw(b, ctx, report);
            return;
        }
        const int want = u.hp < u.maxHp * d.enrageAt ? 3 : u.hp < u.maxHp * 0.66f ? 2 : 1;
        if (want > b.phase && !b.burrowed && (b.state == BossState::Hunt || b.state == BossState::Recover)) {
            b.phase = want;
            b.enraged = want >= 3;
            s.CancelStrikes(slot);
            s.SetState(b, BossState::Recover, 2.0f);
            b.move = "roar";
            b.step = 0;
            bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
            bossvfx::Spores(fx, u.position, u.radius * 1.4f, 60, kSpore);
            fx.Sound("boss/king_roar", u.position, 5, 1.0f);
            report.events.push_back({BossSystem::Event::Kind::Phase, b.def, want});
            const std::string open = want == 2 ? "swarm" : "spiral";  // a new phase opens with its new trick
            for (std::size_t i = 0; i < d.moves.size() && i < b.cooldowns.size(); ++i) {
                if (d.moves[i].id == open) b.cooldowns[i] = 0.0f;
            }
        }
    }

    switch (b.state) {
        case BossState::Idle:
        case BossState::Return: s.SetState(b, BossState::Hunt, 0.0f); break;
        case BossState::Dying: break;
        case BossState::Emerge: {
            // Rises out of the fungal ring: the ground swells, the cap pushes up, then it roars.
            b.dropTimer += dt;
            if (b.dropTimer > 0.1f && b.stateTime < 2.2f) {
                b.dropTimer = 0.0f;
                bossvfx::Spores(fx, Add(u.position, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(0.0f, u.radius * 1.2f))), 50.0f, 5, kSpore);
                bossvfx::Soil(fx, u.position, 2, 260.0f);
            }
            if (b.step == 0 && b.stateTime > 2.2f) {
                b.step = 1;
                bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
                bossvfx::Spores(fx, u.position, u.radius * 1.5f, 70, kSpore);
                fx.Sound("boss/king_roar", u.position, 5, 1.0f);
            }
            if (b.stateTime >= b.stateLength) {
                b.step = 0;
                b.moveLag = 0.6f;
                s.SetState(b, BossState::Hunt, 0.0f);
            }
            break;
        }
        case BossState::Hunt: {
            const Vector2 target = Target(u, ctx);
            const float dist = Distance(target, u.position);
            if (b.moveLag <= 0.0f) {
                bool nests = false;
                for (int id : b.nodes) {
                    const Unit* n = ctx.units->Get(id);
                    nests = nests || (n != nullptr && n->alive && Distance(n->position, u.position) > 320.0f);
                }
                std::string move;
                const bool close = dist < 420.0f;
                // Its prey is off at a nest: the King follows through the mycelium.
                if (nests && dist > 650.0f) move = Pick(s, b, {"shift"}, dist);
                if (move.empty()) {
                    if (b.phase >= 3) {
                        move = close ? Pick(s, b, {"lash", "rot", "spores", "ring", "swarm", "spiral"}, dist)
                                     : Pick(s, b, {"spores", "rot", "ring", "shift", "swarm", "spiral"}, dist);
                    } else if (b.phase == 2) {
                        move = close ? Pick(s, b, {"lash", "rot", "spores", "ring", "swarm"}, dist) : Pick(s, b, {"spores", "rot", "ring", "shift", "swarm"}, dist);
                    } else {
                        move = close ? Pick(s, b, {"lash", "rot", "spores", "ring"}, dist) : Pick(s, b, {"spores", "ring", "shift", "rot"}, dist);
                    }
                }
                if (move == "shift" && !nests) move.clear();
                if (!move.empty()) {
                    BeginKingMove(s, b, slot, move, ctx);
                    break;
                }
            }
            Turn(u, target, 2.0f, dt);
            if (dist > 280.0f && Distance(u.position, b.home) < s.ArenaRadius() * 0.6f) Walk(b, u, target, d.speed, 2.0f, dt, ctx);
            else if (Distance(u.position, b.home) >= s.ArenaRadius() * 0.6f) Walk(b, u, b.home, d.speed, 1.0f, dt, ctx);
            else u.velocity = Scale(u.velocity, std::exp(-4.0f * dt));
            break;
        }
        case BossState::Windup: {
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
            if ((b.move == "lash" || b.move == "spores") && t < 0.65f) Turn(u, b.aim, 3.0f, dt);
            b.dropTimer += dt;
            if (b.dropTimer > 0.1f && (b.move == "swarm" || b.move == "spiral" || b.move == "shift" || b.move == "rot")) {
                b.dropTimer = 0.0f;
                bossvfx::Spores(fx, Add(u.position, Scale(FromAngle(s.Rand(0.0f, kTau)), u.radius * 0.7f)), 30.0f, 3, kSpore);
            }
            if (b.stateTime >= b.stateLength) KingRelease(s, b, slot, ctx);
            break;
        }
        case BossState::Act: KingAct(s, b, slot, dt, ctx, report); break;
        case BossState::Recover:
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            if (b.stateTime >= b.stateLength) {
                b.move.clear();
                b.moveLag = b.phase >= 3 ? 0.25f : b.phase == 2 ? 0.4f : 0.6f;
                s.SetState(b, BossState::Hunt, 0.0f);
            }
            break;
        case BossState::Stagger:  // wilted: the gills lie open until the timer (BossSystem) regrows the nests
            u.velocity = {0.0f, 0.0f};
            b.dropTimer += dt;
            if (b.dropTimer > 0.14f) {
                b.dropTimer = 0.0f;
                bossvfx::Motes(fx, u.position, u.radius * 0.6f, 2, kSpore);
            }
            if (b.stateTime >= b.stateLength) {
                b.exposed = 0.0f;
                s.SetState(b, BossState::Recover, 0.6f);
            }
            break;
    }
}

// ---------------------------------------------------------------------------------------------
// Pose
// ---------------------------------------------------------------------------------------------
void BossBrain::ShadowPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    BossPose& p = b.pose;
    const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
    const bool windup = b.state == BossState::Windup;
    const bool recover = b.state == BossState::Recover;
    const bool act = b.state == BossState::Act;
    p.roar = Ease(p.roar, b.move == "roar" || (b.state == BossState::Emerge && b.step == 1) ? 1.0f : 0.0f, 9.0f, dt);
    float look = 0.0f;
    if (b.state == BossState::Hunt || b.state == BossState::Idle || windup) {
        const Vector2 to = Sub(ctx.player->Position(), u->position);
        look = Clamp(Wrap(std::atan2(to.y, to.x) - u->facing), -0.6f, 0.6f);
        if (b.state == BossState::Idle) look = 0.25f * std::sin(u->animTime * 0.7f);
    }

    if (d.tier == BossTier::Sub) {  // Duskweaver
        const bool splitting = act && b.move == "split";
        p.moving = Ease(p.moving, splitting ? 1.0f : Clamp(Length(u->velocity) / std::max(40.0f, d.speed), 0.0f, 1.5f), 7.0f, dt);
        if (splitting) p.walk += dt * 6.0f;
        p.shake = Ease(p.shake, windup ? t * t * 0.8f : (p.roar > 0.3f ? 0.5f : 0.0f), 14.0f, dt);
        float crouch = 0.0f, reach = 0.0f, lean = 0.0f, head = look;
        float tail = 0.14f * std::sin(u->animTime * (2.0f + 6.0f * p.moving));
        float sink = 0.0f;
        if (windup) crouch = 0.3f + 0.6f * t;
        if (b.move == "rend") {
            const float side = b.arm == 0 ? -1.0f : 1.0f;
            if (windup) {
                lean = side * 0.18f * t;
                reach = -0.08f * t;
            } else if (recover) {
                // left swipe, then right
                const float k = b.stateTime < 0.16f ? 1.0f : b.stateTime < 0.34f ? -1.0f : 0.0f;
                lean = -side * 0.22f * k;
                reach = 0.2f * std::fabs(k);
            }
        }
        if (b.move == "web" || b.move == "venom") {
            if (windup) {
                reach = -0.14f * t;
                head = 0.0f;
            } else if (recover && b.stateTime < 0.25f) {
                reach = 0.22f;
            }
        }
        if (b.move == "step") {
            if (windup) sink = t;
            if (act) sink = 1.0f;
            if (recover) sink = Clamp(1.0f - b.stateTime / 0.3f, 0.0f, 1.0f);  // rises out of the spot
        }
        if (b.move == "split" && windup) sink = 0.6f * t;
        if (b.move == "roar") {
            reach = -0.05f;
            head = 0.0f;
            tail = 0.4f * p.roar;
        }
        if (b.state == BossState::Stagger) {  // revealed: reeling, shaking its head
            crouch = 0.7f;
            head = 0.4f * std::sin(b.stateTime * 6.0f);
            lean = 0.06f * std::sin(b.stateTime * 9.0f);
            tail = -0.3f;
        }
        p.crouch = Ease(p.crouch, crouch, 10.0f, dt);
        p.headReach = Ease(p.headReach, reach + 0.08f * p.roar, 16.0f, dt);
        p.head = Ease(p.head, head, recover ? 24.0f : 9.0f, dt);
        p.lean = Ease(p.lean, lean, recover ? 22.0f : 12.0f, dt);
        p.tail = Ease(p.tail, tail, 8.0f, dt);
        p.sink = Ease(p.sink, sink, 12.0f, dt);
        p.breath = Ease(p.breath, (windup && (b.move == "web" || b.move == "venom")) ? t : (recover && b.stateTime < 0.2f) ? 1.0f : 0.5f * p.roar, 18.0f, dt);
        p.core = Ease(p.core, b.enraged ? 1.0f : 0.45f + 0.2f * std::sin(u->animTime * 2.4f) + (windup ? 0.4f : 0.0f), 6.0f, dt);
        return;
    }

    // Mycelium King.
    p.moving = Ease(p.moving, Clamp(Length(u->velocity) / std::max(30.0f, d.speed), 0.0f, 1.5f), 5.0f, dt);
    p.shake = Ease(p.shake, windup && b.move != "lash" ? t * t * 0.7f : (p.roar > 0.3f ? 0.4f : 0.0f), 14.0f, dt);
    float sink = 0.0f, cap = 0.0f, lean = 0.0f, reach = 0.0f, crouch = 0.0f, spin = 0.0f;
    if (b.state == BossState::Emerge) sink = 1.0f - Clamp((b.stateTime - 0.3f) / 1.8f, 0.0f, 1.0f);
    if (b.move == "shift") {
        if (windup) sink = t;
        if (act) sink = 1.0f;
        if (recover) sink = Clamp(1.0f - b.stateTime / 0.35f, 0.0f, 1.0f);
    }
    if (b.move == "lash") {
        const float side = b.arm == 0 ? -1.0f : 1.0f;
        if (windup) {
            lean = side * 0.22f * t;
            reach = -0.06f * t;
        } else if (recover) {
            lean = -side * 0.3f * (1.0f - t);
            reach = 0.14f * (1.0f - t);
        }
    }
    if (b.move == "spores" && windup) {
        crouch = 0.5f * t;
        cap = -0.2f * t;
    }
    if (b.move == "ring" && windup) crouch = 0.35f * t;
    if (b.move == "rot") {  // rears up, then drives its stalk into the ground
        if (windup) {
            crouch = -0.25f * t;
            cap = 0.25f * t;
        } else if (recover) {
            crouch = 0.6f * (1.0f - t);
        }
    }
    if (b.move == "swarm" && windup) {
        cap = 0.3f * t;
        crouch = 0.3f * t;
    }
    if (b.move == "spiral") {
        if (windup) crouch = 0.4f * t;
        if (act) spin = 9.0f;
    }
    if (b.move == "roar" || (b.state == BossState::Emerge && b.step == 1)) {
        cap = std::max(cap, 0.45f * p.roar);
        reach = 0.1f * p.roar;
    }
    if (b.state == BossState::Stagger) {  // wilted: cap tipped back, gills bare
        cap = 1.0f;
        crouch = 1.0f;
        lean = 0.05f * std::sin(b.stateTime * 1.4f);
        look = 0.0f;
    }
    if (b.state == BossState::Dying) {
        cap = 1.0f;
        crouch = 1.0f;
    }
    p.tail += dt * Lerp(0.4f, spin, Clamp(spin / 9.0f, 0.0f, 1.0f));  // cap turning
    p.wing += dt * (1.3f + 1.2f * p.moving + (windup ? 2.0f : 0.0f) + 3.0f * p.roar);  // tendrils writhing
    p.sink = Ease(p.sink, sink, b.state == BossState::Emerge ? 30.0f : 10.0f, dt);
    p.cap = Ease(p.cap, cap, 5.0f, dt);
    p.lean = Ease(p.lean, lean, recover ? 18.0f : 9.0f, dt);
    p.headReach = Ease(p.headReach, reach, 9.0f, dt);
    p.crouch = Ease(p.crouch, crouch, 6.0f, dt);
    p.head = Ease(p.head, look, 4.0f, dt);
    p.walk += Length(u->velocity) * dt * 0.02f;
    const float glow = b.exposed > 0.0f ? 1.0f : b.phase >= 3 ? 0.85f : 0.4f + 0.15f * std::sin(u->animTime * 1.7f) + (windup ? 0.3f * t : 0.0f);
    p.core = Ease(p.core, b.state == BossState::Dying ? 0.0f : glow, b.state == BossState::Dying ? 1.2f : 5.0f, dt);
}

}  // namespace elymon
