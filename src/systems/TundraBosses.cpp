// Phase 4G: the minds of the Frozen Tundra bosses.
//   Rimefang          huge frost wolf: burrows under the snow and hunts its prey as a moving mound, then bursts
//                     out biting and is left stuck to the hips (the counter window; longer if the mound ran into
//                     a tree or a rock). Bites, lobs packed snowballs, and (enraged) runs a circle round its prey,
//                     ice spreading in its tracks, before diving into the snow.
//   Frostwing Dragon  crystal-winged ice dragon: claws, tail sweep, frost breath in a fan, lines of ice pillars;
//                     from phase 2 it takes off - hail of icicles, then a dive that ends in a crash: grounded, its
//                     crystal heart lies open (the counter window). Phase 3: frost novas and a sweeping breath.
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
constexpr Color kFrost{140, 230, 255, 255};
constexpr float kBreathPulse = 0.3f;  // seconds between two pulses of frost breath
// Frostwing's head, in art radii from the middle of its body (WorldRenderer::DrawFrostwing: neck 66 + 118, head 134
// more, of 120 units). The breath and its warning fan out from inside the head; the frost shows from the jaws on.
constexpr float kDragonHead = 1.9f;
constexpr float kDragonMouth = 2.75f;

float Ease(float current, float target, float rate, float dt) { return Lerp(current, target, ExpSmoothing(rate, dt)); }

float Wrap(float a) { return std::atan2(std::sin(a), std::cos(a)); }

// Something solid in the way of a running boss: water's edge, the border, big trees / rocks, buildings.
bool Blocked(const BossSystem::Context& ctx, const Unit& u, Vector2 dir, Vector2 front) {
    if (ctx.world->GetTerrain().MoveFree(Add(u.position, Scale(dir, u.radius * 0.9f))) < 8.0f) return true;
    std::vector<int> near;
    ctx.world->QueryColliders(front, u.radius * 0.5f, near);
    for (int id : near) {
        const WorldProp& p = ctx.world->Props()[static_cast<std::size_t>(id)];
        if (p.active && p.colliderRadius >= 24.0f && Distance(p.position, front) < p.colliderRadius + u.radius * 0.45f) return true;
    }
    return false;
}
}  // namespace

// ---------------------------------------------------------------------------------------------
// Rimefang
// ---------------------------------------------------------------------------------------------
void BossBrain::BeginWolfMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx) {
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
    b.travelled = 0.0f;
    b.dropTimer = 0.0f;
    u.facing = std::atan2(b.dir.y, b.dir.x);
    s.SetState(b, BossState::Windup, windup);
    if (move == "burrow") {
        // Digs in with its front paws; it is the place where it bursts out again that has to be dodged.
        b.step = 0;
        b.arm = 0;
        fx.Sound("boss/wolf_dig", u.position, 5, 1.0f, 0.2f);
        fx.Sound("boss/wolf_snarl", u.position, 4, 0.7f, 0.3f);
        bossvfx::Snow(fx, Add(u.position, Scale(b.dir, u.radius * 0.8f)), 40.0f, 10, u.facing + kPi, 1.6f);
    } else if (move == "bite") {
        BossStrike& k = Strike(s, slot, StrikeShape::Cone, StrikeLook::Bite, u.position, windup, m.damage);
        k.angle = u.facing;
        k.spread = m.spread * kDegToRad;
        k.radius = m.range;
        k.push = 420.0f;
        fx.Sound("boss/wolf_snarl", u.position, 4, 0.75f, 0.3f);
    } else if (move == "snowball") {
        // Scoops snow and lobs it; enraged, three at once (one on the target, two where it may dodge).
        const int n = b.enraged ? std::max(1, m.count) : std::max(1, m.count - 1);
        for (int i = 0; i < n; ++i) {
            const Vector2 at = i == 0 ? target : Add(target, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(150.0f, 260.0f)));
            const float flight = 0.65f + 0.12f * static_cast<float>(i);
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Snowball, at, windup + flight, m.damage);
            k.radius = m.radius;
            k.push = 300.0f;
            k.chill = m.slow;
            BossShot ball;
            ball.look = BossShot::Look::Snowball;
            ball.from = ball.position = Add(u.position, Scale(b.dir, u.radius * 1.1f));
            ball.to = at;
            ball.age = -windup;
            ball.life = flight;
            ball.radius = m.radius * 0.5f;
            ball.spin = s.Rand(-6.0f, 6.0f);
            ball.boss = slot;
            s.shots_.push_back(ball);
        }
        bossvfx::Snow(fx, Add(u.position, Scale(b.dir, u.radius)), 50.0f, 10);
        fx.Sound("boss/snow_scoop", u.position, 4, 0.9f, 0.2f);
    } else if (move == "circle") {
        // Runs a circle round its prey, ice spreading in its tracks, then dives into the snow.
        b.orbit = target;
        const Vector2 from = Sub(u.position, target);
        b.travelled = std::atan2(from.y, from.x);  // orbit angle
        b.arm = s.Rand(0.0f, 1.0f) < 0.5f ? 0 : 1;   // direction
        fx.Sound("boss/wolf_howl", u.position, 5, 1.0f, 0.4f);
    }
}

void BossBrain::WolfRun(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const BossMove* frost = d.Move("frost");
    auto trail = [&](float every) {
        if (b.dropTimer < every) return;
        b.dropTimer = 0.0f;
        const Vector2 behind = Sub(u.position, Scale(FromAngle(u.facing), u.radius * 0.8f));
        if (frost != nullptr) s.AddPatch(slot, behind, frost->radius);
        bossvfx::Snow(fx, behind, 50.0f, 6, u.facing + kPi, 1.4f);
        fx.Sound("boss/paws", u.position, 3, 0.8f, 0.1f);
    };
    auto contact = [&](float damage, float push) {
        const Vector2 front = Add(u.position, Scale(FromAngle(u.facing), u.radius * 0.7f));
        const float reach = u.radius * 0.85f;
        const Vector2 from = Sub(u.position, Scale(FromAngle(u.facing), 60.0f));
        if (!b.hitPlayer && Distance(front, ctx.player->Position()) < reach + ctx.player->Radius() * 0.7f) {
            b.hitPlayer = s.HitPlayer(d, from, damage, push, 0.0f, ctx, report);
            if (b.hitPlayer) fx.Sound("boss/bite", u.position, 5, 1.0f, 0.05f);
        }
        if (!b.hitPet && ctx.pet != nullptr && Distance(front, ctx.pet->position) < reach + ctx.pet->Radius() * 0.6f) {
            b.hitPet = s.HitPet(from, damage, push * 0.8f, 0.0f, ctx);
        }
    };

    if (b.move == "circle") {
        const BossMove& m = *d.Move("circle");
        const float radius = std::max(160.0f, m.radius);
        const float side = b.arm == 0 ? 1.0f : -1.0f;
        b.travelled += side * m.speed / radius * dt;
        const Vector2 want = Add(b.orbit, Scale(FromAngle(b.travelled), radius));
        const Vector2 to = Sub(want, u.position);
        const Vector2 dir = LengthSq(to) > 1.0f ? Normalize(to) : FromAngle(u.facing);
        const float step = std::min(Length(to) + m.speed * 0.25f * dt, m.speed * dt);
        u.velocity = Scale(dir, m.speed);
        u.facing = LerpAngle(u.facing, std::atan2(dir.y, dir.x), ExpSmoothing(14.0f, dt));
        const Vector2 next = Add(u.position, Scale(dir, step));
        b.dropTimer += step;
        b.pose.walk += step * 0.02f;
        contact(m.damage, 500.0f);
        trail(115.0f);
        const bool stuck = ctx.world->GetTerrain().MoveFree(next) < u.radius * 0.6f;
        if (!stuck) u.position = next;
        if (b.stateTime >= b.stateLength || stuck) {
            StartCooldown(b, d, "circle", 1.0f);
            BeginWolfMove(s, b, slot, "burrow", ctx);  // ends the run by diving into the snow inside its ring
            b.stateLength = 0.5f;
            b.step = 5;  // a short tunnel
        }
        return;
    }

    // Snow Burrow. Step 0: a mound with the ice crest showing runs after its prey, turning slowly (sidestep it,
    // lead it round a tree or a rock). Step 1: the mound stops and heaves (ring warning), then it bursts out
    // biting - and is left stuck in the snow up to the hips: the counter window.
    const BossMove& m = *d.Move("burrow");
    if (b.step == 0) {
        const Vector2 target = Target(u, ctx);
        const Vector2 to = Sub(target, u.position);
        const float turn = (b.enraged ? 2.5f : 1.9f) * dt;
        u.facing += Clamp(Wrap(std::atan2(to.y, to.x) - u.facing), -turn, turn);
        b.dir = FromAngle(u.facing);
        const float speed = m.speed * (b.enraged ? 1.12f : 1.0f);
        const Vector2 front = Add(u.position, Scale(b.dir, u.radius * 0.7f));
        bool wall = b.travelled > 40.0f && Blocked(ctx, u, b.dir, front);
        for (Building& bd : ctx.world->Buildings()) {
            if (bd.hp <= 0 || Distance(bd.position, front) > ctx.world->BuildingSpecOf(bd.kind).radius + u.radius * 0.5f) continue;
            s.HitBuildings(front, u.radius * 0.6f, m.damage, ctx);
            wall = true;
        }
        if (!wall) {
            const float step = speed * dt;
            u.position = Add(u.position, Scale(b.dir, step));
            u.velocity = Scale(b.dir, speed);
            b.travelled += step;
            b.dropTimer += step;
        }
        if (b.dropTimer >= 64.0f) {  // churned snow behind the mound
            b.dropTimer = 0.0f;
            const Vector2 behind = Sub(u.position, Scale(b.dir, u.radius * 0.45f));
            bossvfx::Furrow(fx, behind, u.facing);
            bossvfx::Snow(fx, Add(u.position, Scale(b.dir, u.radius * 0.4f)), 34.0f, 4, u.facing, 2.4f);
        }
        b.idleTimer -= dt;
        if (b.idleTimer <= 0.0f) {
            b.idleTimer = 0.42f;
            fx.Sound("boss/snow_rumble", u.position, 4, 0.9f, 0.15f);
        }
        if (wall || Length(to) < 60.0f || b.stateTime >= b.stateLength) {
            u.velocity = {0.0f, 0.0f};
            b.step = 1;
            b.arm = wall ? 1 : 0;  // ran into something solid under the snow: stunned for longer
            const float warn = 0.6f;
            s.SetState(b, BossState::Act, warn);
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Erupt, u.position, warn, m.damage);
            k.radius = m.radius * (b.enraged ? 1.15f : 1.0f);
            k.push = 520.0f;
            k.chill = m.slow;
            k.linger = 2.0f;
            if (wall) {
                bossvfx::IceBurst(fx, front, 60.0f, 8);
                fx.Sound("boss/ice_crack", front, 5, 1.0f);
            }
            fx.Sound("boss/snow_rumble", u.position, 5, 1.2f, 0.05f);
        }
        return;
    }

    // Surfacing.
    u.velocity = {0.0f, 0.0f};
    b.dropTimer += dt;
    if (b.dropTimer > 0.1f) {
        b.dropTimer = 0.0f;
        bossvfx::Snow(fx, u.position, u.radius * 0.5f, 3);
    }
    if (b.stateTime < b.stateLength) return;
    // Strikes resolve after the bosses each frame: wait for the burst to land, then see whether it caught the player.
    const BossStrike* burst = nullptr;
    for (const BossStrike& k : s.strikes_) {
        if (k.live && k.boss == slot && k.look == StrikeLook::Erupt) burst = &k;
    }
    if (burst != nullptr && !burst->fired && b.stateTime < b.stateLength + 0.2f) return;
    const bool caught = burst != nullptr && burst->hitPlayer;
    b.burrowed = false;
    u.attackAnim = 1.0f;
    if (b.enraged) {  // flings packed snow all round as it bursts out
        const BossMove* ball = d.Move("snowball");
        for (int i = 0; i < 5; ++i) {
            const float a = s.Rand(0.0f, kTau) * 0.2f + kTau * static_cast<float>(i) / 5.0f;
            const Vector2 at = Add(u.position, Scale(FromAngle(a), s.Rand(260.0f, 380.0f)));
            const float flight = 0.55f + 0.08f * static_cast<float>(i % 3);
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Snowball, at, flight, ball != nullptr ? ball->damage * 0.7f : 30.0f);
            k.radius = ball != nullptr ? ball->radius * 0.8f : 76.0f;
            k.push = 260.0f;
            k.chill = ball != nullptr ? ball->slow : 0.4f;
            BossShot shot;
            shot.look = BossShot::Look::Snowball;
            shot.from = shot.position = u.position;
            shot.to = at;
            shot.life = flight;
            shot.radius = k.radius * 0.5f;
            shot.spin = s.Rand(-6.0f, 6.0f);
            shot.boss = slot;
            s.shots_.push_back(shot);
        }
    }
    b.step = 0;
    StartCooldown(b, d, "burrow", b.enraged ? 0.8f : 1.0f);
    if (caught) {
        // It got its prey: springs clear of the snow and shakes it off - no opening.
        b.move = "burrow_land";
        s.SetState(b, BossState::Recover, d.Move("burrow")->recover);
        bossvfx::Snow(fx, u.position, u.radius * 0.8f, 14);
        fx.Sound("boss/wolf_snarl", u.position, 5, 1.0f, 0.2f);
        return;
    }
    // Missed: the jaws close on snow and it is left stuck to the hips - the counter window.
    const bool bonked = b.arm == 1;
    s.SetState(b, BossState::Stagger, bonked ? 3.2f : b.enraged ? 1.9f : 2.3f);  // b.move stays "burrow": buried to the hips
    if (bonked) fx.Sound(d.hurtSound.c_str(), u.position, 5, 0.9f);
    report.events.push_back({BossSystem::Event::Kind::Exposed, b.def, 0});
}

void BossBrain::Rimefang(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const Vector2 player = ctx.player->Position();
    const bool hurt = ctx.units->Clock() - std::max(u.lastPetTouch, u.lastPlayerHit) < 0.5f;

    if (b.engaged) {
        const bool far = Distance(u.position, b.home) > d.leash || Distance(player, u.position) > 1300.0f;
        b.outside = far ? b.outside + dt : 0.0f;
        if (b.outside > 2.5f && b.state != BossState::Act) {
            b.engaged = false;
            b.outside = 0.0f;
            s.CancelStrikes(slot);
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
            bossvfx::Snow(fx, u.position, u.radius, 30);
            fx.Sound("boss/wolf_howl", u.position, 5, 1.0f);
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
            if (Distance(u.position, b.aim) > 60.0f && b.idleTimer > 1.5f) Walk(b, u, b.aim, d.speed * 0.35f, 2.0f, dt, ctx);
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
                bossvfx::Snow(fx, u.position, u.radius, 18);
                fx.Sound("boss/wolf_howl", u.position, 5, 1.0f);
                report.events.push_back({BossSystem::Event::Kind::Engaged, b.def, 0});
            }
            break;
        }
        case BossState::Hunt: {
            const Vector2 target = Target(u, ctx);
            const float dist = Distance(target, u.position);
            if (b.moveLag <= 0.0f) {
                std::string move = dist < 270.0f ? Pick(s, b, {"bite", "burrow", "snowball", "circle"}, dist)
                                                 : Pick(s, b, {"burrow", "snowball", "circle"}, dist);
                if (move == "circle" && !b.enraged) move.clear();  // only when enraged
                if (!move.empty()) {
                    BeginWolfMove(s, b, slot, move, ctx);
                    break;
                }
            }
            // A wolf keeps its distance a moment, padding sideways, then closes in.
            if (dist > 210.0f) {
                const Vector2 to = Normalize(Sub(target, u.position));
                const Vector2 sideStep = Scale(Vector2{-to.y, to.x}, (b.arm == 0 ? 1.0f : -1.0f) * 0.45f);
                Walk(b, u, Add(target, Scale(sideStep, dist)), d.speed * (b.enraged ? 1.15f : 1.0f), 5.0f, dt, ctx);
            } else {
                u.velocity = Scale(u.velocity, std::exp(-8.0f * dt));
                Turn(u, target, 5.0f, dt);
            }
            break;
        }
        case BossState::Windup: {
            u.velocity = Scale(u.velocity, std::exp(-10.0f * dt));
            if (b.move == "burrow" && b.stateTime < b.stateLength) {
                b.dropTimer += dt;
                if (b.dropTimer > 0.09f) {  // snow thrown back between the legs as it digs
                    b.dropTimer = 0.0f;
                    const float side = s.Rand(-1.0f, 1.0f);
                    const Vector2 paws = Add(u.position, Rotate({u.radius * 0.55f, side * u.radius * 0.4f}, u.facing));
                    bossvfx::Snow(fx, paws, 36.0f, 3, u.facing + kPi + side * 0.4f, 0.9f);
                }
            }
            if (b.move == "circle" && b.stateTime < b.stateLength) Turn(u, Add(u.position, FromAngle(b.travelled + kPi * 0.5f)), 6.0f, dt);
            if (b.stateTime < b.stateLength) break;
            const BossMove& m = *d.Move(b.move);
            if (b.move == "burrow") {  // under the snow
                b.burrowed = true;
                b.dropTimer = 0.0f;
                b.travelled = 0.0f;
                b.idleTimer = 0.0f;
                s.SetState(b, BossState::Act, b.step == 5 ? 1.1f : m.duration * (b.enraged ? 1.15f : 1.0f));
                b.step = 0;
                bossvfx::Snow(fx, u.position, u.radius, 30);
                fx.Sound("boss/snow_thud", u.position, 5, 1.0f);
                break;
            }
            if (b.move == "circle") {
                b.dropTimer = 0.0f;
                s.SetState(b, BossState::Act, std::max(0.6f, m.duration));
                fx.Sound("boss/wolf_lunge", u.position, 5, 0.8f);
                break;
            }
            if (b.move == "snowball") fx.Sound("boss/snow_throw", u.position, 4, 1.0f);
            u.attackAnim = 1.0f;
            s.SetState(b, BossState::Recover, m.recover);
            StartCooldown(b, d, b.move, b.enraged ? 0.8f : 1.0f);
            break;
        }
        case BossState::Act: WolfRun(s, b, slot, dt, ctx, report); break;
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
// Frostwing Dragon
// ---------------------------------------------------------------------------------------------
void BossBrain::BeginDragonMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move(move);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const float quick = b.phase >= 3 ? 0.82f : b.phase == 2 ? 0.92f : 1.0f;
    const float windup = m.windup * quick;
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

    if (move == "claw") {
        BossStrike& k = Strike(s, slot, StrikeShape::Cone, StrikeLook::Claw, u.position, windup, m.damage);
        k.angle = angle;
        k.spread = m.spread * kDegToRad;
        k.radius = m.range;
        k.push = 560.0f;
        fx.Sound("boss/dragon_growl", u.position, 4, 0.9f, 0.3f);
    } else if (move == "tail") {
        // Sweeps what stands behind or beside it, winding up on the far side.
        b.arm = Wrap(angle - u.facing) > 0.0f ? 0 : 1;
        BossStrike& k = Strike(s, slot, StrikeShape::Cone, StrikeLook::Tail, u.position, windup, m.damage);
        k.angle = u.facing + kPi;
        k.spread = m.spread * kDegToRad;
        k.radius = m.range;
        k.inner = u.radius * 0.3f;
        k.push = 760.0f;
        fx.Sound("boss/dragon_growl", u.position, 4, 0.8f, 0.3f);
    } else if (move == "breath") {
        // A fan of frost poured in pulses. Phase 3: the fan sweeps from one side to the other.
        const bool sweep = b.phase >= 3;
        const int n = std::max(2, m.count);
        const float side = s.Rand(0.0f, 1.0f) < 0.5f ? 1.0f : -1.0f;
        b.arm = side > 0.0f ? 1 : 0;
        // Prey under its neck: it backs off while it breathes in, so that its jaws point at them.
        const float head = d.artRadius * kDragonHead;
        const Vector2 back = Sub(u.position, Scale(b.dir, Clamp(head + 110.0f - Distance(target, u.position), 0.0f, 240.0f)));
        const bool room = ctx.world->GetTerrain().MoveFree(back) > u.radius * 0.6f && Distance(back, b.home) < s.ArenaRadius() * 0.85f;
        b.orbit = room ? back : u.position;
        b.aim = Add(b.orbit, Scale(FromAngle(sweep ? angle - side * 0.7f : angle), m.range));  // faces the first pulse
        for (int i = 0; i < n; ++i) {
            const float f = static_cast<float>(i) / static_cast<float>(n - 1);
            const float a = sweep ? angle + side * (-0.7f + 1.4f * f) : angle;
            BossStrike& k = Strike(s, slot, StrikeShape::Cone, StrikeLook::FrostCone, Add(b.orbit, Scale(FromAngle(a), head)),
                                   windup + kBreathPulse * static_cast<float>(i), m.damage);
            k.angle = a;
            k.spread = m.spread * kDegToRad * (sweep ? 0.75f : 1.0f);
            k.radius = m.range;
            k.length = d.artRadius * (kDragonMouth - kDragonHead);  // drawing: where the frost leaves the jaws
            k.chill = m.slow;
            k.push = 90.0f;
            k.quiet = !sweep && i > 0;
        }
        fx.Sound("boss/dragon_inhale", u.position, 5, 1.0f, 0.5f);
    } else if (move == "pillars") {
        // Lines of ice pillars race out of the ground towards the target.
        const int lanes = m.count + (b.phase >= 3 ? 2 : 0);  // odd, so that one always runs at the target
        const int group = s.nextGroup_++;
        for (int i = 0; i < lanes; ++i) {
            const float a = angle + (static_cast<float>(i) - static_cast<float>(lanes - 1) * 0.5f) * 0.46f;
            BossStrike& lane = Strike(s, slot, StrikeShape::Lane, StrikeLook::RootLine, u.position, windup, 0.0f);
            lane.angle = a;
            lane.length = m.range * 0.86f;
            lane.half = m.width;
            for (float dist = u.radius + 40.0f; dist < m.range * 0.86f; dist += m.width * 1.3f) {
                const Vector2 at = Add(u.position, Scale(FromAngle(a), dist));
                if (ctx.world->GetTerrain().MoveFree(at) < 5.0f) break;
                BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::IcePillar, at, windup + (dist - u.radius) / 1700.0f, m.damage);
                k.radius = m.width;
                k.quiet = true;
                k.linger = 1.3f;
                k.push = 220.0f;
                k.group = group;
                k.chill = m.slow;
            }
        }
        fx.Sound("boss/dragon_growl", u.position, 5, 1.0f, 0.3f);
    } else if (move == "nova") {
        // Wings beat down: rings of frost roll outwards, one after another.
        const int n = std::max(1, m.count);
        for (int i = 0; i < n; ++i) {
            BossStrike& k = Strike(s, slot, StrikeShape::Ring, StrikeLook::FrostRing, u.position, windup + 0.55f * static_cast<float>(i), m.damage);
            k.inner = u.radius + 10.0f + m.width * static_cast<float>(i);
            k.radius = k.inner + m.width;
            k.linger = 0.6f;
            k.chill = m.slow;
        }
        fx.Sound("boss/dragon_roar", u.position, 5, 1.0f, 0.5f);
    } else if (move == "glacier") {
        // Glacial Dominion (owner, 2026-12-24: like the Infernal Dragon's lava, but round itself): the ground freezes into
        // one great sheet of ice that runs out from under it and stays; crystals burst up where it passes. Out is the way.
        const Vector2 off = Sub(u.position, b.home);
        const float slack = std::max(0.0f, s.ArenaRadius() + 60.0f - m.radius);  // always leaves open ground inside the arena
        const Vector2 at = Length(off) > slack ? Add(b.home, Scale(Normalize(off), slack)) : u.position;
        BossStrike& warn = Strike(s, slot, StrikeShape::Circle, StrikeLook::IceField, at, windup, 0.0f);
        warn.radius = m.radius;
        const int group = s.nextGroup_++;
        static constexpr float kEdge[4] = {0.0f, 0.36f, 0.68f, 1.0f}, kLag[3] = {0.0f, 0.16f, 0.36f};  // keeps pace with BossPatch::Reach
        for (int i = 0; i < 3; ++i) {
            BossStrike& k = Strike(s, slot, StrikeShape::Ring, StrikeLook::IceField, at, windup + kLag[i], m.damage);
            k.inner = m.radius * kEdge[i];
            k.radius = m.radius * kEdge[i + 1];
            k.quiet = true;  // the warning circle shows it
            k.group = group;
            k.part = i;
            k.push = 180.0f;
            k.chill = m.slow;
            if (i == 0) k.patch = m.radius;  // the sheet itself
        }
        fx.Sound("boss/dragon_roar", u.position, 5, 1.0f, 0.4f);
    } else if (move == "dive" || move == "hail") {
        // Both start with a take-off (wind-up = the wings lifting it).
        b.stateLength = 0.85f;
        fx.Sound("boss/wings", u.position, 5, 1.0f, 0.3f);
        bossvfx::Snow(fx, u.position, u.radius * 1.2f, 30);
    }
}

// The moment a wind-up ends.
void BossBrain::DragonRelease(BossSystem& s, Boss& b, int slot, const Ctx& ctx) {
    (void)slot;
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move(b.move);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    u.attackAnim = 1.0f;
    if (b.move == "breath") {
        s.SetState(b, BossState::Act, kBreathPulse * static_cast<float>(std::max(2, m.count)) + 0.1f);
        fx.Sound("boss/frost_breath", u.position, 5, 1.0f);
        return;
    }
    if (b.move == "hail" && b.step == 0) {
        b.step = 1;
        b.airborne = true;
        s.SetState(b, BossState::Act, m.duration);
        return;
    }
    if (b.move == "dive") {
        if (b.step == 0) {  // airborne: circles to a spot across from its prey
            b.step = 1;
            b.airborne = true;
            const Vector2 target = Target(u, ctx);
            Vector2 spot = Add(target, Scale(FromAngle(s.Rand(0.0f, kTau)), 600.0f));
            const Vector2 off = Sub(spot, b.home);
            const float limit = s.ArenaRadius() * 0.8f;
            if (Length(off) > limit) spot = Add(b.home, Scale(Normalize(off), limit));
            b.orbit = spot;
            s.SetState(b, BossState::Act, 1.1f);
            return;
        }
        if (b.step == 2) {  // dives along the lane
            b.step = 3;
            b.travelled = 0.0f;
            s.SetState(b, BossState::Act, 4.0f);
            fx.Sound("boss/dragon_dive", u.position, 5, 1.0f);
            return;
        }
    }
    b.step = 0;
    s.SetState(b, BossState::Recover, m.recover * (b.phase >= 3 ? 0.85f : 1.0f));
    StartCooldown(b, d, b.move, b.phase >= 3 ? 0.75f : b.phase == 2 ? 0.88f : 1.0f);
}

void BossBrain::DragonFlight(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const BossMove& m = *d.Move(b.move);
    auto fly = [&](Vector2 to, float speed, float turn) {
        const Vector2 dlt = Sub(to, u.position);
        const float len = Length(dlt);
        if (len > 4.0f) {
            const Vector2 dir = Scale(dlt, 1.0f / len);
            u.velocity = Lerp(u.velocity, Scale(dir, std::min(speed, len * 3.0f)), ExpSmoothing(4.0f, dt));
        } else {
            u.velocity = Scale(u.velocity, std::exp(-4.0f * dt));
        }
        u.position = Add(u.position, Scale(u.velocity, dt));
        Turn(u, Add(u.position, LengthSq(u.velocity) > 400.0f ? u.velocity : FromAngle(u.facing)), turn, dt);
    };

    if (b.move == "breath") {
        // Pours frost from its jaws; the strikes are already on their way, this is the look of it.
        const int n = std::max(2, m.count);
        const float f = Clamp(b.stateTime / (kBreathPulse * static_cast<float>(n - 1)), 0.0f, 1.0f);
        const float base = std::atan2(b.dir.y, b.dir.x);
        const float side = b.arm == 1 ? 1.0f : -1.0f;
        const float a = b.phase >= 3 ? base + side * (-0.7f + 1.4f * f) : base;
        u.facing = LerpAngle(u.facing, a, ExpSmoothing(22.0f, dt));  // the head keeps up with the sweep
        u.velocity = Scale(u.velocity, std::exp(-8.0f * dt));
        b.dropTimer -= dt;
        if (b.dropTimer <= 0.0f && b.stateTime < b.stateLength - 0.1f) {
            b.dropTimer = 0.045f;
            const Vector2 mouth = Add(u.position, Scale(FromAngle(u.facing), d.artRadius * kDragonMouth));
            bossvfx::Breath(fx, mouth, u.facing, m.range - d.artRadius * (kDragonMouth - kDragonHead), m.spread * kDegToRad * (b.phase >= 3 ? 0.75f : 1.0f), 5);
        }
        if (b.stateTime >= b.stateLength) {
            b.step = 0;
            s.SetState(b, BossState::Recover, m.recover);  // its frost spent: an opening
            StartCooldown(b, d, "breath", b.phase >= 3 ? 0.8f : 1.0f);
        }
        return;
    }

    if (b.move == "hail") {
        // Hovers over the arena and calls down icicles round its prey.
        const Vector2 target = Target(u, ctx);
        Vector2 hover = Add(target, Scale(FromAngle(u.animTime * 0.6f), 320.0f));
        const Vector2 off = Sub(hover, b.home);
        if (Length(off) > s.ArenaRadius() * 0.6f) hover = Add(b.home, Scale(Normalize(off), s.ArenaRadius() * 0.6f));
        fly(hover, 420.0f, 3.0f);
        b.dropTimer -= dt;
        if (b.dropTimer <= 0.0f && b.stateTime < b.stateLength - m.windup * 0.5f) {
            b.dropTimer = b.phase >= 3 ? 0.22f : 0.3f;
            const bool aimed = b.step % 3 == 1;
            const Vector2 at = aimed ? target : Add(target, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(60.0f, 330.0f)));
            if (ctx.world->GetTerrain().MoveFree(at) > 10.0f && Distance(at, b.home) < s.ArenaRadius() + 60.0f) {  // only inside the arena
                BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Hail, at, m.windup, m.damage);
                k.radius = m.radius;
                k.push = 160.0f;
                k.linger = 0.9f;
                k.bound = false;  // once called, the icicle falls
                const BossMove* frost = d.Move("frost");
                if (frost != nullptr && b.step % 3 == 0) k.patch = frost->radius;
                BossShot ice;
                ice.look = BossShot::Look::Icicle;
                ice.to = at;
                ice.from = ice.position = {at.x, at.y - 620.0f};
                ice.age = -(m.windup - 0.42f);
                ice.life = 0.42f;
                ice.radius = m.radius * 0.5f;
                ice.boss = slot;
                s.shots_.push_back(ice);
            }
            ++b.step;
        }
        if (b.stateTime >= b.stateLength) {
            b.step = 0;
            s.SetState(b, BossState::Recover, m.recover + 0.6f);  // lands during the recovery
            StartCooldown(b, d, "hail", b.phase >= 3 ? 0.8f : 1.0f);
        }
        return;
    }

    // Dive.
    if (b.step == 1) {  // circling up to its starting spot
        fly(b.orbit, 900.0f, 4.0f);
        if (b.stateTime >= b.stateLength || Distance(u.position, b.orbit) < 40.0f) {
            // Locks on: a lane through the target, a crash where it ends.
            const Vector2 target = Target(u, ctx);
            Vector2 dir = Normalize(Sub(target, u.position));
            if (LengthSq(dir) < 0.1f) dir = FromAngle(u.facing);
            float length = std::min(m.range, Distance(target, u.position) + 260.0f);
            auto endAt = [&](float len) { return Add(u.position, Scale(dir, len)); };
            const Terrain& t = ctx.world->GetTerrain();
            while (length > 240.0f && (t.MoveFree(endAt(length)) < u.radius * 0.8f || Distance(endAt(length), b.home) > s.ArenaRadius() * 0.85f)) {
                length -= 40.0f;
            }
            b.dir = dir;
            b.aim = endAt(length);
            u.facing = std::atan2(dir.y, dir.x);
            u.velocity = {0.0f, 0.0f};
            const float windup = m.windup * (b.phase >= 3 ? 0.85f : 1.0f);
            BossStrike& lane = Strike(s, slot, StrikeShape::Lane, StrikeLook::Dive, u.position, windup, 0.0f);
            lane.angle = u.facing;
            lane.length = length;
            lane.half = m.width;
            BossStrike& crash = Strike(s, slot, StrikeShape::Circle, StrikeLook::Crash, b.aim, windup + length / m.speed, m.damage);
            crash.radius = m.radius;
            crash.push = 640.0f;
            crash.chill = d.Move("frost") != nullptr ? d.Move("frost")->slow : 0.0f;
            b.step = 2;
            s.SetState(b, BossState::Windup, windup);
            fx.Sound("boss/dragon_roar", u.position, 5, 0.9f, 0.3f);
        }
        return;
    }
    // b.step == 3: diving down the lane.
    const float total = std::max(1.0f, Distance(u.position, b.aim) + b.travelled);
    const float step = m.speed * dt;
    const float left = Distance(u.position, b.aim);
    u.position = Add(u.position, Scale(b.dir, std::min(step, left)));
    u.velocity = Scale(b.dir, m.speed);
    b.travelled += std::min(step, left);
    b.altitude = Lerp(1.0f, 0.12f, Clamp(b.travelled / total, 0.0f, 1.0f));
    if (b.altitude < 0.6f) {
        const Vector2 front = Add(u.position, Scale(b.dir, u.radius * 0.6f));
        if (!b.hitPlayer && Distance(front, ctx.player->Position()) < u.radius * 0.8f + ctx.player->Radius() * 0.7f) {
            b.hitPlayer = s.HitPlayer(d, Sub(u.position, Scale(b.dir, 60.0f)), m.damage * 0.6f, 700.0f, 0.0f, ctx, report);
            if (b.hitPlayer) s.Afflict(true, 0.0f, 0.0f, m.frost, ctx);
        }
        if (!b.hitPet && ctx.pet != nullptr && Distance(front, ctx.pet->position) < u.radius * 0.8f + ctx.pet->Radius() * 0.6f) {
            b.hitPet = s.HitPet(Sub(u.position, Scale(b.dir, 60.0f)), m.damage * 0.6f, 600.0f, 0.0f, ctx);
            if (b.hitPet) s.Afflict(false, 0.0f, 0.0f, m.frost, ctx);
        }
    }
    b.dropTimer -= dt;
    if (b.dropTimer <= 0.0f) {
        b.dropTimer = 0.05f;
        bossvfx::Snow(fx, u.position, 50.0f, 3, u.facing + kPi, 0.8f);
    }
    if (left <= step) {
        // Crash: grounded and dazed, its crystal heart open to every blow.
        u.position = b.aim;
        u.velocity = {0.0f, 0.0f};
        b.airborne = false;
        b.altitude = 0.0f;
        b.step = 0;
        b.move.clear();
        b.exposed = b.exposedTotal = d.exposedSeconds;
        s.SetState(b, BossState::Stagger, d.exposedSeconds + 0.2f);
        StartCooldown(b, d, "dive", b.phase >= 3 ? 0.8f : 1.0f);
        fx.Sound(d.hurtSound.c_str(), u.position, 5, 1.0f);
        report.events.push_back({BossSystem::Event::Kind::Exposed, b.def, 0});
    }
}

void BossBrain::Frostwing(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const Vector2 player = ctx.player->Position();

    if (b.state != BossState::Emerge) {
        b.outside = Distance(player, b.home) > s.ArenaRadius() + 120.0f ? b.outside + dt : 0.0f;
        if (b.outside > s.db_->Rules().leaveSeconds) {
            s.Withdraw(b, ctx, report);
            return;
        }
        const int want = u.hp < u.maxHp * d.enrageAt ? 3 : u.hp < u.maxHp * 0.66f ? 2 : 1;
        if (want > b.phase && !b.airborne && (b.state == BossState::Hunt || b.state == BossState::Recover)) {
            b.phase = want;
            b.enraged = want >= 3;
            s.CancelStrikes(slot);
            s.SetState(b, BossState::Recover, 2.0f);
            b.move = "roar";
            b.step = 0;
            bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
            bossvfx::Snow(fx, u.position, u.radius * 1.4f, 50);
            bossvfx::Motes(fx, u.position, u.radius * 1.6f, 30, kFrost);
            fx.Sound("boss/dragon_roar", u.position, 5, 1.0f);
            report.events.push_back({BossSystem::Event::Kind::Phase, b.def, want});
            // A new phase opens with its new trick: phase 2 the hail, phase 3 a frost nova.
            const std::string open = want == 2 ? "hail" : "nova";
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
            // Out of the snow-cloud above the altar it glides down, lands, and roars.
            b.airborne = b.step == 0;
            if (b.step == 0) b.altitude = 1.0f - Clamp((b.stateTime - 0.4f) / 1.9f, 0.0f, 1.0f);
            b.dropTimer += dt;
            if (b.dropTimer > 0.12f && b.stateTime < 2.4f) {
                b.dropTimer = 0.0f;
                bossvfx::Snow(fx, Add(u.position, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(0.0f, u.radius * 1.5f))), 60.0f, 5);
            }
            if (b.step == 0 && b.stateTime > 2.3f) {
                b.step = 1;
                b.altitude = 0.0f;
                b.airborne = false;
                bossvfx::IceSlam(fx, u.position, u.radius * 1.6f);
                bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
                bossvfx::Motes(fx, u.position, u.radius * 1.5f, 40, kFrost);
                fx.Sound("boss/dragon_crash", u.position, 5, 1.0f);
                fx.Sound("boss/dragon_roar", u.position, 5, 1.0f);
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
                const Vector2 to = Sub(target, u.position);
                const float rel = std::fabs(Wrap(std::atan2(to.y, to.x) - u.facing));
                std::string move;
                const bool forced = !s.forced_.empty();
                if (rel > 1.9f && dist < 450.0f) move = Pick(s, b, {"tail"}, dist);  // something behind it
                const bool close = dist < 400.0f;
                if (move.empty() && b.phase >= 2) move = Pick(s, b, {"glacier"}, dist);  // its ultimate: as soon as it is ready
                if (move.empty()) {
                    if (b.phase >= 3) {
                        move = close ? Pick(s, b, {"claw", "tail", "breath", "nova", "dive", "hail"}, dist)
                                     : Pick(s, b, {"breath", "pillars", "dive", "hail", "nova"}, dist);
                    } else if (b.phase == 2) {
                        move = close ? Pick(s, b, {"claw", "tail", "breath", "dive", "hail"}, dist)
                                     : Pick(s, b, {"breath", "pillars", "dive", "hail"}, dist);
                    } else {
                        move = close ? Pick(s, b, {"claw", "tail", "breath"}, dist) : Pick(s, b, {"breath", "pillars"}, dist);
                    }
                }
                if (move == "tail" && rel < 1.0f && b.phase < 3 && !forced) move.clear();  // a tail sweep for what is not in front
                if (!move.empty()) {
                    BeginDragonMove(s, b, slot, move, ctx);
                    break;
                }
            }
            Turn(u, target, 2.4f, dt);
            if (dist > 300.0f && Distance(u.position, b.home) < s.ArenaRadius() * 0.55f) Walk(b, u, target, d.speed, 2.4f, dt, ctx);
            else if (Distance(u.position, b.home) >= s.ArenaRadius() * 0.55f) Walk(b, u, b.home, d.speed, 1.0f, dt, ctx);
            else u.velocity = Scale(u.velocity, std::exp(-4.0f * dt));
            break;
        }
        case BossState::Windup: {
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
            if ((b.move == "claw" || b.move == "pillars") && t < 0.65f) Turn(u, b.aim, 3.0f, dt);
            if (b.move == "breath") {
                const Vector2 next = Lerp(u.position, b.orbit, ExpSmoothing(5.0f, dt));
                u.velocity = Scale(Sub(next, u.position), 1.0f / std::max(0.001f, dt));
                b.pose.walk -= Distance(next, u.position) * 0.02f;
                u.position = next;
                Turn(u, b.aim, 6.0f, dt);
            }
            if (b.move == "glacier") {  // the cold is drawn in from all round; the ground creaks
                b.dropTimer -= dt;
                if (b.dropTimer <= 0.0f) {
                    b.dropTimer = 0.09f;
                    bossvfx::FrostGather(fx, u.position, d.Move(b.move)->radius, t);
                    if (b.step++ % 5 == 0) fx.Sound("boss/ice_crack", u.position, 4, 0.35f + 0.4f * t, 0.12f);
                }
            }
            if ((b.move == "dive" || b.move == "hail") && b.step == 0) {
                b.airborne = t > 0.35f;  // the wings lift it off
                b.dropTimer -= dt;
                if (b.dropTimer <= 0.0f) {
                    b.dropTimer = 0.1f;
                    bossvfx::Snow(fx, u.position, u.radius, 6);
                }
            }
            if (b.stateTime >= b.stateLength) DragonRelease(s, b, slot, ctx);
            break;
        }
        case BossState::Act: DragonFlight(s, b, slot, dt, ctx, report); break;
        case BossState::Recover: {
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            if (b.airborne && b.stateTime > 0.5f) {  // lands after the hail, on open ground
                const Terrain& t = ctx.world->GetTerrain();
                for (int i = 0; i < 12 && t.MoveFree(u.position) < u.radius * 0.7f; ++i) u.position = Lerp(u.position, b.home, 0.25f);
                b.airborne = false;
                bossvfx::IceSlam(fx, u.position, u.radius * 1.2f);
                fx.Sound("boss/dragon_crash", u.position, 5, 0.7f);
            }
            if (b.stateTime >= b.stateLength && !b.airborne) {
                b.move.clear();
                b.moveLag = b.phase >= 3 ? 0.25f : b.phase == 2 ? 0.4f : 0.6f;
                s.SetState(b, BossState::Hunt, 0.0f);
            }
            break;
        }
        case BossState::Stagger:  // grounded after the crash: the heart timer (BossSystem) ends it
            u.velocity = {0.0f, 0.0f};
            b.dropTimer += dt;
            if (b.dropTimer > 0.12f) {
                b.dropTimer = 0.0f;
                bossvfx::Motes(fx, u.position, u.radius * 0.5f, 2, kFrost);
            }
            if (b.stateTime >= b.stateLength) {
                b.exposed = 0.0f;
                s.SetState(b, BossState::Recover, 0.6f);
                fx.Sound(d.roarSound.c_str(), u.position, 5, 0.8f);
            }
            break;
    }
}

// ---------------------------------------------------------------------------------------------
// Pose
// ---------------------------------------------------------------------------------------------
void BossBrain::TundraPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    BossPose& p = b.pose;
    const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
    const bool windup = b.state == BossState::Windup;
    const bool recover = b.state == BossState::Recover;
    const bool act = b.state == BossState::Act;
    const bool digging = windup && b.move == "burrow";
    p.moving = Ease(p.moving, digging ? 0.8f : Clamp(Length(u->velocity) / std::max(40.0f, d.speed), 0.0f, 1.5f), 7.0f, dt);
    if (digging) p.walk += dt * 15.0f;  // front paws scrabbling at the snow
    p.roar = Ease(p.roar, b.move == "roar" || (b.state == BossState::Emerge && b.step == 1) ? 1.0f : 0.0f, 9.0f, dt);
    p.shake = Ease(p.shake, windup && b.move != "dive" && b.move != "hail" ? t * t : (p.roar > 0.3f ? 0.5f : 0.0f), 14.0f, dt);
    float look = 0.0f;
    if (b.state == BossState::Hunt || b.state == BossState::Idle || (windup && b.move != "breath")) {
        const Vector2 to = Sub(ctx.player->Position(), u->position);
        look = Clamp(Wrap(std::atan2(to.y, to.x) - u->facing), -0.6f, 0.6f);
        if (b.state == BossState::Idle) look = 0.25f * std::sin(u->animTime * 0.7f);
    }

    if (d.tier == BossTier::Sub) {  // Rimefang
        float crouch = 0.0f, reach = 0.0f, lean = 0.0f, tail = 0.12f * std::sin(u->animTime * (2.0f + 7.0f * p.moving));
        float head = look;
        if (windup) crouch = 0.4f + 0.6f * t;
        if (act) {
            reach = 0.14f;
            tail = 0.08f * std::sin(u->animTime * 14.0f);
        }
        if (windup && b.move == "bite") {
            head = 0.0f;
            reach = -0.12f * t;
        }
        if (recover && b.move == "bite") {
            reach = b.stateTime < 0.16f ? 0.32f : 0.12f;
            lean = 0.1f;
        }
        if (windup && b.move == "snowball") {
            head = -0.5f * t;  // scoops snow with its head down
            reach = 0.1f * t;
        }
        if (recover && b.move == "snowball" && b.stateTime < 0.3f) head = 0.35f;
        if (recover && b.move == "burrow_land") {  // caught its prey: shakes the snow off its coat
            head = 0.3f * std::sin(b.stateTime * 22.0f);
            lean = 0.05f * std::sin(b.stateTime * 22.0f + 1.0f);
            tail = 0.3f;
        }
        if (digging) {
            head = -0.3f + 0.12f * std::sin(u->animTime * 18.0f);  // nose down, digging
            reach = 0.06f;
        }
        if (b.move == "roar") {
            reach = -0.05f;
            head = 0.0f;
            tail = 0.4f * p.roar;
        }
        if (b.state == BossState::Stagger) {
            crouch = 0.8f;
            head = 0.3f * std::sin(b.stateTime * 5.0f);
            tail = -0.3f;
            if (b.move == "burrow") {  // stuck to the hips: thrashes, tugging to get free
                crouch = 0.35f;
                head = 0.42f * std::sin(b.stateTime * 7.5f);
                lean = 0.06f * std::sin(b.stateTime * 11.0f);
                reach = 0.05f + 0.05f * std::sin(b.stateTime * 9.0f);
            }
        }
        p.crouch = Ease(p.crouch, crouch, 10.0f, dt);
        p.headReach = Ease(p.headReach, reach + 0.08f * p.roar, 16.0f, dt);
        p.head = Ease(p.head, head, recover ? 24.0f : 9.0f, dt);
        p.lean = Ease(p.lean, lean, 14.0f, dt);
        p.tail = Ease(p.tail, tail, 8.0f, dt);
        p.breath = Ease(p.breath, (windup && b.move == "bite") ? 0.8f * t : (recover && b.move == "bite" && b.stateTime < 0.2f) ? 1.0f : 0.5f * p.roar, 18.0f, dt);
        p.core = Ease(p.core, b.enraged ? 1.0f : 0.45f + 0.2f * std::sin(u->animTime * 2.0f) + (windup ? 0.4f : 0.0f), 6.0f, dt);
        return;
    }

    // Frostwing Dragon.
    const bool diving = b.move == "dive" && b.step == 3;
    if (b.state != BossState::Emerge && !diving) b.altitude = Ease(b.altitude, b.airborne ? 1.0f : 0.0f, b.airborne ? 2.6f : 7.0f, dt);
    float spread = 0.12f, wingRate = 1.0f, breath = 0.0f, reach = 0.0f, crouch = 0.0f, lean = 0.0f;
    float tail = 0.18f * std::sin(u->animTime * 1.1f) + 0.25f * p.moving * std::sin(p.walk * 1.5f);
    if (b.airborne || b.altitude > 0.05f) {
        spread = 1.0f;
        wingRate = 7.0f;
    }
    if (diving) {
        spread = 0.55f;  // wings half folded for speed
        wingRate = 0.5f;
    }
    if (b.move == "breath") {
        if (windup) {
            breath = t > 0.55f ? (t - 0.55f) / 0.45f * 0.6f : 0.0f;
            reach = -0.22f * t;  // rears back, frost gathering in the throat
            spread = 0.5f * t;
        } else if (act) {
            breath = 1.0f;
            reach = 0.16f;
            spread = 0.5f;
        }
    } else if (b.move == "claw") {
        if (windup) {
            crouch = 0.5f * t;
            lean = -0.12f * t;
            reach = -0.08f * t;
        } else if (recover) {
            lean = 0.18f * (1.0f - t);
            reach = 0.18f * (1.0f - t);
            breath = b.stateTime < 0.2f ? 0.7f : 0.0f;
        }
    } else if (b.move == "tail") {
        const float side = b.arm == 1 ? 1.0f : -1.0f;
        if (windup) {
            tail = side * 0.9f * t;
            lean = side * 0.2f * t;
        } else if (recover) {
            tail = -side * 1.5f * (1.0f - t * 0.8f);
            lean = -side * 0.25f * (1.0f - t);
        }
    } else if (b.move == "pillars") {
        if (windup) {
            crouch = 0.6f * t;
            spread = 0.35f * t;
            breath = 0.3f * t;
        }
    } else if (b.move == "glacier") {
        if (windup) {  // rears up, wings wide, the cold gathering in it...
            spread = 1.0f;
            wingRate = 0.6f + 2.5f * t;
            reach = -0.26f * t;
            breath = 0.7f * t;
        } else if (recover) {  // ...and comes down on the ground
            const float k = 1.0f - t;
            crouch = 0.9f * k;
            spread = 0.35f + 0.5f * k;
            reach = 0.12f * k;
            breath = b.stateTime < 0.3f ? 1.0f : 0.0f;
        }
    } else if (b.move == "nova") {
        if (windup) {
            spread = 1.0f;
            wingRate = 1.0f + 3.0f * t;
            crouch = 0.3f * t;
        }
    } else if ((b.move == "dive" || b.move == "hail") && windup && b.step == 0) {
        spread = 1.0f;
        wingRate = 6.0f;
    }
    if (b.move == "roar" || (b.state == BossState::Emerge && b.step == 1)) {
        spread = std::max(spread, 0.85f * p.roar);
        breath = 0.8f * p.roar;
        reach = 0.1f * p.roar;
    }
    if (b.state == BossState::Stagger) {  // sprawled on the ice, wings dropped wide
        spread = 0.7f;
        wingRate = 0.0f;
        crouch = 1.0f;
        reach = -0.1f;
        tail = 0.1f * std::sin(b.stateTime * 1.4f);
        look = 0.2f * std::sin(b.stateTime * 1.6f);
    }
    if (b.state == BossState::Dying) {
        spread = 0.8f;
        wingRate = 0.0f;
        crouch = 1.0f;
    }
    p.wing += dt * wingRate * (0.8f + 0.2f * p.roar);
    p.wingSpread = Ease(p.wingSpread, spread, 5.0f, dt);
    p.breath = Ease(p.breath, breath, 10.0f, dt);
    p.headReach = Ease(p.headReach, reach, 8.0f, dt);
    p.crouch = Ease(p.crouch, crouch, 6.0f, dt);
    p.lean = Ease(p.lean, lean, recover ? 18.0f : 9.0f, dt);
    p.tail = Ease(p.tail, tail, recover && b.move == "tail" ? 18.0f : 6.0f, dt);
    p.head = Ease(p.head, look, 4.0f, dt);
    const float glow = b.exposed > 0.0f ? 1.0f : b.phase >= 3 ? 0.85f : 0.4f + 0.15f * std::sin(u->animTime * 1.5f) + 0.3f * p.breath;
    p.core = Ease(p.core, b.state == BossState::Dying ? 0.0f : glow, b.state == BossState::Dying ? 1.2f : 5.0f, dt);
}

}  // namespace elymon
