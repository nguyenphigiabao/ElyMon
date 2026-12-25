// Golden Dunes: the scorpion dives to a marked breach; the colossus vents after three attacks.
#include <algorithm>
#include <array>
#include <cmath>
#include "core/MathUtils.h"
#include "entities/Player.h"
#include "systems/BossBrain.h"
#include "systems/BossArt.h"
#include "systems/BossVfx.h"
#include "systems/EffectsSystem.h"
#include "world/World.h"

namespace elymon {
using namespace elymon::math;
namespace {
constexpr Color kSun{255, 180, 62, 255};
}

float BossBrain::DunesAttack(BossSystem& s, Boss& b, int slot, const BossMove& m, const Ctx& ctx) {
    Unit& u = *ctx.units->Get(b.unit);
    const Vector2 origin = u.position;
    b.move = m.id;
    b.aim = Target(u, ctx);
    Turn(u, b.aim, 100, 1);
    const Vector2 forward = FromAngle(u.facing);
    const Vector2 side{-forward.y, forward.x};
    const float lead = m.windup;
    b.arm = std::cos(u.facing) < 0.0f ? 0 : 1;  // drawing: the Colossus swings the arm on the side it faces
    float last = lead;
    int group = s.nextGroup_++;
    auto mark = [&](StrikeShape shape, StrikeLook look, Vector2 at, float delay) -> BossStrike& {
        BossStrike& k = Strike(s, slot, shape, look, at, delay, m.damage);
        k.angle = u.facing;
        k.radius = m.radius;
        // How long the after-art stands (drawing only): slabs, crystals and thorns stay a little longer.
        k.linger = look == StrikeLook::SolarHammer && shape == StrikeShape::Circle ? 1.0f
                 : look == StrikeLook::ThornBloom || (look == StrikeLook::SandBreak && shape == StrikeShape::Circle) ? 0.9f
                 : look == StrikeLook::AmberRing || look == StrikeLook::Awakening ? 0.75f : 0.62f;
        k.group = group;
        last = std::max(last, delay);
        return k;
    };
    if (m.id == "pincer" || m.id == "sun_hammer") {
        auto& k = mark(StrikeShape::Cone, m.id == "pincer" ? StrikeLook::SandBreak : StrikeLook::SolarHammer, origin, lead);
        k.radius = m.range;
        k.spread = m.spread * kDegToRad;
        k.push = 260;
    } else if (m.id == "surge" || m.id == "sandstorm") {
        // Parallel walls of sand leave two full walking corridors between them.
        const float span = m.id == "surge" ? 0.0f : 250.0f;
        for (int i = 0; i < m.count; ++i) {
            const float offset = (i - (m.count - 1) * 0.5f) * span;
            auto& k = mark(StrikeShape::Lane, m.id == "surge" ? StrikeLook::SandLane : StrikeLook::Sandstorm,
                           Add(origin, Scale(side, offset)), lead + 0.24f * i);
            k.part = i;
            k.length = m.range;
            k.half = m.width;
        }
    } else if (m.id == "burrow") {
        // Follow the line only while the full body fits on land. The telegraph locks here.
        b.orbit = origin;
        const float distance = std::min(m.range, Distance(origin, b.aim));
        b.aim = origin;
        for (float d = 18; d < distance; d += 18) {
            const Vector2 next = Add(origin, Scale(forward, d));
            if (ctx.world->GetTerrain().MoveFree(next) < u.radius) break;
            b.aim = next;
        }
        b.burrowed = true;
        mark(StrikeShape::Circle, StrikeLook::SandBreak, b.aim, lead);
    } else if (m.id == "sting") {
        // Three stinger jabs: on the target, then a step to each side - sidestepping the first only meets the next.
        const Vector2 to = Sub(b.aim, origin);
        const float dist = Length(to);
        const Vector2 at = dist > m.range ? Add(origin, Scale(to, m.range / dist)) : b.aim;
        const float first = s.Rand(0.0f, 1.0f) < 0.5f ? 1.0f : -1.0f;
        for (int i = 0; i < m.count; ++i) {
            const float sideStep = i == 0 ? 0.0f : (i % 2 == 1 ? first : -first) * m.radius * 1.45f;
            auto& k = mark(StrikeShape::Circle, StrikeLook::SandBreak, Add(at, Scale(side, sideStep)), lead + 0.3f * static_cast<float>(i));
            k.part = 50 + i;  // drawing: a jab, not a breach
            k.push = 200;
            k.group = s.nextGroup_++;  // each jab can land
        }
    } else if (m.id == "rush") {
        // Lowers its head and charges along a marked lane, ploughing the sand; the run ends in a slam.
        b.orbit = origin;
        const float want = std::min(m.range, Distance(origin, b.aim) + 160.0f);
        Vector2 end = origin;
        for (float dist = 20.0f; dist <= want; dist += 20.0f) {
            const Vector2 next = Add(origin, Scale(forward, dist));
            if (ctx.world->GetTerrain().MoveFree(next) < u.radius * 0.7f || Distance(next, b.home) > s.ArenaRadius() - u.radius * 0.6f) break;
            end = next;
        }
        b.aim = end;
        const float length = Distance(origin, end);
        const float travel = std::max(0.2f, length / std::max(100.0f, m.speed));
        b.travelled = travel;
        auto& lane = mark(StrikeShape::Lane, StrikeLook::SandLane, origin, lead + travel);
        lane.damage = 0.0f;  // the telegraph; the body does the hitting
        lane.length = length + m.radius * 0.6f;
        lane.half = m.width;
        lane.part = 9;
        for (float dist = 0.0f; dist <= length; dist += 110.0f) {
            auto& k = mark(StrikeShape::Circle, StrikeLook::SandBreak, Add(origin, Scale(forward, dist)), lead + travel * (dist / std::max(1.0f, length)));
            k.radius = m.radius * 0.8f;
            k.quiet = true;
            k.push = 380;
            k.part = 60;
            k.linger = 0.0f;
        }
        auto& slam = mark(StrikeShape::Circle, StrikeLook::SolarHammer, Add(end, Scale(forward, u.radius * 0.4f)), lead + travel + 0.12f);
        slam.radius = m.radius * 1.25f;
        slam.push = 300;
    } else if (m.id == "leap") {
        // Gathers, leaps (barely hurt in the air) and crashes down on the marked spot; amber rings roll out.
        b.orbit = origin;
        Vector2 land = b.aim;
        const Vector2 to = Sub(land, origin);
        if (Length(to) > m.range) land = Add(origin, Scale(to, m.range / Length(to)));
        const Vector2 fromHome = Sub(land, b.home);
        const float maxR = s.ArenaRadius() - u.radius;
        if (Length(fromHome) > maxR) land = Add(b.home, Scale(fromHome, maxR / Length(fromHome)));
        for (int i = 0; i < 12 && ctx.world->GetTerrain().MoveFree(land) < u.radius * 0.6f; ++i) land = Lerp(land, origin, 0.2f);
        b.aim = land;
        auto& k = mark(StrikeShape::Circle, StrikeLook::SolarHammer, land, lead);
        k.radius = m.radius;
        k.push = 420;
        for (int i = 0; i < m.count; ++i) {
            auto& r = mark(StrikeShape::Ring, StrikeLook::AmberRing, land, lead + 0.38f + 0.36f * static_cast<float>(i));
            r.radius = m.radius + m.width * static_cast<float>(i + 1) + 40.0f;
            r.inner = r.radius - m.width;
            r.part = i;
            r.group = s.nextGroup_++;
            r.damage = m.damage * 0.55f;
        }
    } else if (m.id == "quake") {
        for (int i = 0; i < m.count; ++i) {
            const float reach = m.range * (i + 1) / m.count;
            mark(StrikeShape::Circle, StrikeLook::SolarHammer, Add(origin, Scale(forward, reach)), lead + 0.2f * i).part = i;
        }
    } else if (m.id == "thorn_bloom") {
        // A rosette grows around the target. The missing petal is the escape route.
        mark(StrikeShape::Circle, StrikeLook::ThornBloom, b.aim, lead);
        for (int i = 1; i < m.count; ++i) {
            const float angle = u.facing + kTau * i / m.count;
            mark(StrikeShape::Circle, StrikeLook::ThornBloom, Add(b.aim, Scale(FromAngle(angle), m.radius * 1.85f)), lead + 0.42f).part = i;
        }
    } else { // Amber Pulse and Awakening: safe inside the advancing annulus.
        for (int i = 0; i < m.count; ++i) {
            const float outer = m.range * (i + 1) / m.count;
            auto& k = mark(StrikeShape::Ring, m.id == "awakening" ? StrikeLook::Awakening : StrikeLook::AmberRing, origin, lead + 0.48f * i);
            k.part = i;
            k.radius = outer;
            k.inner = std::max(0.0f, outer - m.width);
        }
    }
    StartCooldown(b, *s.DefOf(b), m.id, b.enraged ? 0.85f : 1.0f);
    ctx.effects->Sound(s.DefOf(b)->tier == BossTier::Main ? "boss/solar_charge" : "boss/sand_rattle", origin, 4, 0.8f);
    return last;
}

void BossBrain::Dunes(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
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
            b.engaged = b.burrowed = false;
            b.exposed = 0;
            s.SetState(b, BossState::Return, 0);
            report.events.push_back({BossSystem::Event::Kind::Withdrew, b.def, 0});
        }
    }
    if (b.state == BossState::Return) {
        b.burrowed = false;
        Walk(b, u, b.home, d.speed * 2, 5, dt, ctx);
        if (Distance(u.position, b.home) < 70 || b.stateTime > 12) {
            u.position = b.home;
            u.hp = u.maxHp;
            u.status.Clear();
            b.enraged = false;
            b.phase = 1;
            s.SetState(b, BossState::Idle, 0);
        }
        return;
    }
    if (b.state == BossState::Idle) {
        if ((ctx.playerProtected || Distance(player, u.position) > d.detect) && u.hp >= u.maxHp) return;
        b.engaged = true;
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 1);
        report.events.push_back({BossSystem::Event::Kind::Engaged, b.def, 0});
        s.SetState(b, BossState::Recover, 0.8f);
        if (!main) {  // drawing: it bursts out of the sand it lay half buried in
            b.move = "emerge";
            bossvfx::SandBurst(*ctx.effects, u.position, u.radius * 0.9f, 40, 420.0f);
            bossvfx::SandRing(*ctx.effects, u.position, u.radius * 0.5f, u.radius * 2.0f, 24.0f, Color{240, 206, 148, 255}, 0.45f);
            bossvfx::DustSettle(*ctx.effects, u.position, u.radius, 8);
            ctx.effects->Shake(0.25f);
        }
    }
    if (b.state == BossState::Windup) {
        if (b.burrowed) u.position = Lerp(b.orbit, b.aim, Clamp(b.stateTime / b.stateLength, 0, 1));
        if (const BossMove* m = d.Move(b.move); m != nullptr && (b.move == "rush" || b.move == "leap")) {
            const float lead = m->windup;
            if (b.move == "rush") {
                const float k = Clamp((b.stateTime - lead) / std::max(0.05f, b.travelled), 0.0f, 1.0f);
                if (b.stateTime >= lead) {
                    const Vector2 before = u.position;
                    u.position = Lerp(b.orbit, b.aim, k);
                    u.velocity = Scale(Sub(u.position, before), 1.0f / std::max(0.001f, dt));
                }
            } else {
                const float start = lead * 0.35f;
                const float x = Clamp((b.stateTime - start) / (lead - start), 0.0f, 1.0f);
                const float k = x * x * (3.0f - 2.0f * x);
                b.airborne = b.stateTime > start && b.stateTime < lead;
                b.altitude = b.airborne ? std::sin(kPi * k) : 0.0f;
                if (b.stateTime > start) u.position = Lerp(b.orbit, b.aim, std::min(k, 1.0f));
                u.velocity = {};
            }
        }
        if (b.stateTime < b.stateLength) return;
        b.burrowed = b.airborne = false;
        b.altitude = 0.0f;
        b.moveLag = main ? 1.1f : 0.35f;  // a moment to close in on foot between blows
        if (main && ++b.step >= 3) {
            b.step = 0;
            b.exposed = b.exposedTotal = d.exposedSeconds;
            s.SetState(b, BossState::Stagger, b.exposed);
            bossvfx::Roar(*ctx.effects, u.position, u.radius, bossvfx::BossRamp(d.id));
            const Vector2 core = Add(u.position, {0.0f, -22.0f * d.artRadius / 120.0f});
            bossvfx::AmberFlash(*ctx.effects, core, 70.0f, 10);
            bossvfx::Steam(*ctx.effects, core, 30.0f, 10);
            ctx.effects->Sound("boss/amber_resonance", u.position, 5, 1);
            report.events.push_back({BossSystem::Event::Kind::Exposed, b.def, 0});
        } else s.SetState(b, BossState::Recover, d.Move(b.move)->recover);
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
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 1);
        report.events.push_back({BossSystem::Event::Kind::Phase, b.def, phase});
        s.SetState(b, BossState::Recover, 1.2f);
        return;
    }
    const Vector2 target = Target(u, ctx);
    const float distance = Distance(u.position, target);
    std::string move;
    if (b.moveLag > 0.0f) move.clear();
    else if (!main) move = Pick(s, b, {"pincer", "sting", "surge", "burrow", "amber_pulse"}, distance);
    else {
        // The Leap is its finisher: wide and hard to dodge, so it comes at most once per phase (1-3 a fight).
        const bool leap = b.leaps < phase;
        if (phase == 1) move = leap ? Pick(s, b, {"quake", "rush", "thorn_bloom", "sun_hammer", "leap"}, distance)
                                    : Pick(s, b, {"quake", "rush", "thorn_bloom", "sun_hammer"}, distance);
        else if (phase == 2) move = leap ? Pick(s, b, {"quake", "rush", "thorn_bloom", "sun_hammer", "sandstorm", "leap"}, distance)
                                         : Pick(s, b, {"quake", "rush", "thorn_bloom", "sun_hammer", "sandstorm"}, distance);
        else move = leap ? Pick(s, b, {"quake", "rush", "thorn_bloom", "sun_hammer", "sandstorm", "leap", "awakening"}, distance)
                         : Pick(s, b, {"quake", "rush", "thorn_bloom", "sun_hammer", "sandstorm", "awakening"}, distance);
        if (move == "leap") ++b.leaps;
    }
    if (!move.empty()) {
        u.velocity = {};
        const float duration = DunesAttack(s, b, slot, *d.Move(move), ctx);
        s.SetState(b, BossState::Windup, duration);
    } else if (distance > u.radius + 90) Walk(b, u, target, d.speed, main ? 2.0f : 5.0f, dt, ctx);
    else Turn(u, target, 4, dt);
}

// ---------------------------------------------------------------------------------------------
// Pose (drawing only): every attack reads as prepare -> release -> impact -> follow-through, timed from the
// strikes DunesAttack queued (the first hit lands at `windup`, the rest follow it).
// Scorpion: armAngle = claw opened outwards, armReach = claw thrust, tail 0 rest .. 1 arched over the back
//   (< 0 slammed down), core = amber stinger glow, sink = buried in the sand, lean = leaning into a turn.
// Colossus: armLift 0 hanging .. 1 overhead, armAngle = arm swung outwards, armReach = 0..1 aimed at the blow,
//   crouch > 0 squashed / < 0 drawn up tall, vent = core shutters open, veins = light running through the body.
// ---------------------------------------------------------------------------------------------
namespace {
float Ease(float current, float target, float rate, float dt) { return Lerp(current, target, ExpSmoothing(rate, dt)); }
float Wrap(float a) { return std::atan2(std::sin(a), std::cos(a)); }
float Smooth(float x) {
    x = Clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
}  // namespace

void BossBrain::DunesPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    EffectsSystem& fx = *ctx.effects;
    BossPose& p = b.pose;
    const bool main = d.tier == BossTier::Main;
    const float unit = d.artRadius / 120.0f;
    const BossMove* m = d.Move(b.move);
    const float lead = m != nullptr ? m->windup : 1.0f;
    const float st = b.stateTime;
    const bool windup = b.state == BossState::Windup;
    const bool recover = b.state == BossState::Recover;
    const float prep = windup ? Clamp(st / std::max(0.01f, lead), 0.0f, 1.0f) : 0.0f;
    const float since = windup ? st - lead : recover ? st + 10.0f : -1.0f;  // time since the first hit (recover: long after)
    const float hit = recover ? st : (windup && since >= 0.0f ? since : 99.0f);  // time since the last blow so far
    const float speed = Length(u->velocity);
    const float df = Wrap(u->facing - p.facing);
    p.facing = u->facing;
    p.turn = Ease(p.turn, dt > 0.0f ? Clamp(df / dt, -4.0f, 4.0f) : 0.0f, 8.0f, dt);
    p.flinch = Ease(p.flinch, u->hitFlash, 20.0f, dt);
    p.moving = Ease(p.moving, Clamp(speed / std::max(40.0f, d.speed), 0.0f, 1.5f), 7.0f, dt);
    p.roar = Ease(p.roar, b.move == "roar" && recover ? 1.0f : (b.state == BossState::Emerge && st > 2.45f ? 1.0f : 0.0f), 9.0f, dt);
    if (b.state == BossState::Dying) {
        p.shake = Ease(p.shake, 0.3f, 6.0f, dt);
        p.core = Ease(p.core, 0.0f, 1.5f, dt);
        p.veins = Ease(p.veins, 0.0f, 2.0f, dt);
        return;
    }
    b.dropTimer += dt;
    const bool beat = b.dropTimer >= 0.06f;  // effect clock: ~16 small emits a second at most
    if (beat) b.dropTimer = 0.0f;
    const int beatNo = static_cast<int>(u->animTime / 0.06f);
    const Vector2 forward = FromAngle(u->facing);

    if (!main) {  // Sandscar Scorpion
        p.walk += speed * dt * 0.03f;  // quicker leg cadence than the shared gait
        std::array<float, 2> open{0.08f * std::sin(u->animTime * 2.3f), 0.08f * std::sin(u->animTime * 2.3f + 1.1f)};
        std::array<float, 2> thrust{0.0f, 0.0f};
        float tail = 0.08f * std::sin(u->animTime * 1.7f), core = 0.25f + 0.1f * std::sin(u->animTime * 3.0f);
        float crouch = 0.0f, sink = 0.0f, lunge = 0.0f, shake = 0.0f, rate = 12.0f;
        if (b.state == BossState::Idle) sink = 0.42f;  // lies half buried in its lair
        if (b.move == "emerge" && recover) {
            sink = 0.42f * (1.0f - Smooth(st / 0.25f));
            open = {0.8f * (1.0f - Smooth(st / 0.8f)), 0.8f * (1.0f - Smooth(st / 0.8f))};
            tail = 0.5f;
            rate = 22.0f;
        }
        if (b.move == "pincer") {
            if (windup) {  // both claws drawn back and spread wide, body low
                const float k = Smooth(prep / 0.75f);
                open = {0.8f * k, 0.8f * k};
                thrust = {-0.28f * k, -0.28f * k};
                crouch = 0.6f * k;
                shake = prep > 0.75f ? 0.5f : 0.0f;
            } else if (recover) {  // snap shut past each other, hold, then let go
                const float snap = Smooth(st / 0.07f), relax = Smooth((st - 0.3f) / 0.35f);
                const float a = Lerp(Lerp(0.8f, -0.42f, snap), 0.0f, relax), r = Lerp(Lerp(-0.28f, 0.38f, snap), 0.0f, relax);
                open = {a, a};
                thrust = {r, r};
                lunge = 0.12f * snap * (1.0f - relax);
                crouch = 0.3f * (1.0f - relax);
                rate = 40.0f;
            }
        }
        if (b.move == "surge") {
            if (windup) {  // claws dig in, the tail flicks back, the body sets to shove
                const float k = Smooth(prep / 0.6f);
                open = {0.25f * k, 0.25f * k};
                thrust = {-0.12f * k + 0.05f * std::sin(st * 30.0f) * k, -0.12f * k + 0.05f * std::sin(st * 30.0f + 1.6f) * k};
                crouch = 0.7f * k;
                tail = -0.25f * k;
                shake = prep > 0.7f ? 0.4f : 0.0f;
                if (beat && prep > 0.3f) {  // sand piles up in front of the claws
                    bossvfx::SandSpray(fx, Add(u->position, Scale(forward, u->radius * 1.1f)), u->facing, 0.9f, 3, 160.0f);
                }
            } else if (recover) {  // the shove: claws sweep forward, body lunges after the wave
                const float k = 1.0f - Smooth((st - 0.15f) / 0.4f);
                open = {-0.1f * k, -0.1f * k};
                thrust = {0.42f * k, 0.42f * k};
                lunge = 0.16f * k;
                crouch = 0.4f * k;
                rate = 30.0f;
            }
        }
        if (b.move == "burrow") {
            if (windup) {
                sink = Smooth(st / 0.4f);  // a staged dive: head first, then the tail
                open = {-0.3f * sink, -0.3f * sink};
                tail = 0.3f * (1.0f - sink);
                if (beat) {
                    if (st < 0.45f) bossvfx::SandSink(fx, u->position, u->radius * 1.1f, 6);
                    else bossvfx::SandSpray(fx, Sub(u->position, Scale(forward, u->radius * 0.6f)), u->facing + kPi, 1.4f, 3, 200.0f);
                    if (b.stateLength - st < 0.4f) bossvfx::SandSpray(fx, b.aim, -kPi * 0.5f, 2.4f, 4, 160.0f);  // the breach boils
                }
                rate = 30.0f;
            } else if (recover) {  // bursts out: claws flung wide, tail high
                sink = 1.0f - Smooth(st / 0.22f);
                const float k = 1.0f - Smooth((st - 0.2f) / 0.6f);
                open = {0.85f * k, 0.85f * k};
                tail = 0.6f * k;
                rate = 30.0f;
            }
        }
        if (b.move == "amber_pulse") {
            if (windup) {  // the tail arches over the back while the stinger fills with amber light
                const float k = Smooth(prep / 0.8f);
                tail = 1.0f * k;
                core = 0.3f + 0.7f * prep;
                open = {0.45f * k, 0.45f * k};
                crouch = 0.45f * k;
                shake = prep > 0.7f ? 0.6f : 0.0f;
                if (beat && beatNo % 2 == 0) bossvfx::Motes(fx, Add(u->position, Rotate({-10.0f * unit, -40.0f * unit}, u->facing)), 60.0f, 2, kSun);
            } else if (recover) {  // the stinger hammers the sand and the ring rolls out
                const float k = Smooth(st / 0.06f), relax = Smooth((st - 0.25f) / 0.5f);
                tail = Lerp(Lerp(1.0f, -0.35f, k), 0.0f, relax);
                core = Lerp(1.0f, 0.25f, Smooth(st / 0.3f));
                crouch = 0.5f * (1.0f - relax);
                open = {0.45f * (1.0f - relax), 0.45f * (1.0f - relax)};
                rate = 40.0f;
            }
        }
        if (b.move == "sting") {
            if (windup && since < 0.0f) {  // the tail arches high over the back, aimed at the prey
                const float k = Smooth(prep / 0.7f);
                tail = 1.1f * k;
                core = 0.3f + 0.7f * k;
                open = {0.3f * k, 0.3f * k};
                crouch = 0.3f * k;
                rate = 18.0f;
            } else if (windup || recover) {  // each jab: down hard, back up
                const float jab = std::exp(-std::fmod(std::max(0.0f, since), 0.3f) * 14.0f);
                const float relax = recover ? Smooth((st - 0.2f) / 0.4f) : 0.0f;
                tail = Lerp(Lerp(1.0f, -0.45f, jab), 0.0f, relax);
                core = 0.9f * (1.0f - relax) + 0.2f;
                lunge = 0.1f * jab * (1.0f - relax);
                crouch = 0.35f * (1.0f - relax);
                rate = 45.0f;
                if (beat && windup && jab > 0.6f) bossvfx::AmberFlash(fx, Add(u->position, Scale(forward, u->radius * 1.3f)), 26.0f, 3);
            }
        }
        if (b.move == "roar" && recover) {  // phase two: rears up, claws raised, tail high and shaking
            const float k = std::sin(Clamp(st / 1.2f, 0.0f, 1.0f) * kPi);
            open = {1.0f * k, 1.0f * k};
            thrust = {0.1f * k, 0.1f * k};
            tail = 0.7f * k;
            core = 0.4f + 0.6f * k;
            shake = 0.6f * k;
        }
        if (p.flinch > 0.05f) {  // hit: claws pull in, the body jerks back
            for (float& a : open) a -= 0.2f * p.flinch;
            lunge -= 0.06f * p.flinch;
        }
        for (std::size_t i = 0; i < 2; ++i) {
            p.armAngle[i] = Ease(p.armAngle[i], open[i], rate, dt);
            p.armReach[i] = Ease(p.armReach[i], thrust[i], rate, dt);
        }
        p.tail = Ease(p.tail, tail, rate, dt);
        p.core = Ease(p.core, b.enraged ? std::max(core, 0.5f) : core, 10.0f, dt);
        p.crouch = Ease(p.crouch, crouch, rate, dt);
        // A fresh scorpion already lies buried in its lair; otherwise the sand closes in or falls away smoothly.
        p.sink = u->animTime < 0.1f && b.state == BossState::Idle ? sink : Ease(p.sink, sink, b.move == "burrow" || b.move == "emerge" ? 40.0f : 6.0f, dt);
        p.headReach = Ease(p.headReach, lunge, rate, dt);
        p.lean = Ease(p.lean, Clamp(p.turn * 0.12f, -0.3f, 0.3f), 10.0f, dt);
        p.shake = Ease(p.shake, shake, 14.0f, dt);
        // Sand kicked up behind the legs.
        if (beat && beatNo % 2 == 0 && speed > 40.0f && !b.burrowed) {
            const float side = beatNo % 4 == 0 ? 1.0f : -1.0f;
            const Vector2 foot = Add(u->position, Rotate({-30.0f * unit, side * 58.0f * unit}, u->facing));
            bossvfx::SandSpray(fx, foot, u->facing + kPi + side * 0.5f, 0.6f, 2, 150.0f);
        }
        return;
    }

    // Thorn Colossus.
    const int a = b.arm == 0 ? 0 : 1;  // the arm a one-armed blow uses
    std::array<float, 2> lift{0.0f, 0.0f}, out{0.0f, 0.0f}, aim{0.0f, 0.0f};
    float crouch = 0.0f, lean = 0.08f * std::sin(u->animTime * 0.9f) * (1.0f - p.moving), shake = 0.0f, rate = 9.0f;
    float veins = 0.15f + 0.1f * static_cast<float>(b.step);  // heat builds with each attack towards the vent
    float core = 0.35f + 0.18f * static_cast<float>(b.step) + 0.08f * std::sin(u->animTime * 2.0f);
    float vent = 0.0f, sink = 0.0f;
    for (std::size_t i = 0; i < 2; ++i) out[i] = 0.05f * std::sin(u->animTime * 1.3f + static_cast<float>(i));
    if (b.state == BossState::Emerge) {  // rises out of the altar sand, then wakes with a roar
        sink = 1.0f - Smooth((st - 0.6f) / 1.8f);
        const float wake = Smooth((st - 2.3f) / 0.5f);
        lift = {0.85f * wake, 0.85f * wake};
        out = {0.45f * wake, 0.45f * wake};
        veins = wake;
        core = 0.3f + 0.7f * wake;
        crouch = -0.12f * wake;
        shake = st < 2.4f ? 0.35f : 0.5f * wake;
        if (beat) {
            if (st < 0.9f) {
                bossvfx::SandSink(fx, u->position, u->radius * 1.3f, 5);
                if (beatNo % 3 == 0) bossvfx::RockChips(fx, Add(u->position, Scale(FromAngle(fx.RandomUnit() * kTau), u->radius * 0.9f)), 2, 200.0f, -kPi * 0.5f, 1.6f);
            } else if (st < 2.5f) {  // sand pours off the shoulders as it climbs out
                for (float side : {-1.0f, 1.0f}) {
                    const Vector2 shoulder = Add(u->position, {side * 90.0f * unit, (-60.0f + 95.0f * sink) * unit});
                    bossvfx::SandSpray(fx, shoulder, kPi * 0.5f + side * 0.6f, 0.7f, 3, 130.0f);
                }
                if (beatNo % 2 == 0) bossvfx::Dust(fx, Add(u->position, {0.0f, 70.0f * unit}), u->radius * 0.6f, 3);
            }
        }
        if (st - dt < 2.5f && st >= 2.5f) {  // the waking roar
            bossvfx::SandRing(fx, u->position, u->radius, u->radius * 3.2f, 34.0f, Color{246, 214, 160, 255}, 0.7f);
            bossvfx::DustSettle(fx, u->position, u->radius * 1.4f, 14);
            bossvfx::AmberFlash(fx, Add(u->position, {0.0f, -22.0f * unit}), 90.0f, 10);
        }
    }
    if (windup && b.step == 2) {  // this attack ends in a vent: the shutters rattle, heat leaks out
        vent = 0.14f + 0.08f * std::sin(st * 38.0f);
        veins = std::max(veins, 0.55f + 0.2f * std::sin(st * 12.0f));
        if (beat && beatNo % 4 == 0) bossvfx::Steam(fx, Add(u->position, {0.0f, -22.0f * unit}), 18.0f, 1);
    }
    if (b.move == "quake") {
        if (windup && since < 0.0f) {  // both fists climb overhead, the body draws up
            const float k = Smooth(prep / 0.75f);
            lift = {1.0f * k, 1.0f * k};
            out = {0.2f * k, 0.2f * k};
            crouch = prep < 0.8f ? -0.14f * k : 0.25f;  // a last gather before the drop
            shake = prep > 0.8f ? 0.5f : 0.0f;
            core += 0.3f * k;
            rate = 12.0f;
        } else if (windup || recover) {  // the fists drive into the sand; cracks run out one by one
            const float relax = recover ? Smooth((st - 0.2f) / 0.5f) : 0.0f;
            lift = {-0.1f * (1.0f - relax), -0.1f * (1.0f - relax)};
            aim = {1.0f - relax, 1.0f - relax};
            crouch = (0.55f + 0.2f * std::exp(-hit * 10.0f)) * (1.0f - relax);
            shake = windup ? 0.3f : 0.0f;
            rate = since < 0.08f ? 50.0f : 14.0f;
        }
    }
    if (b.move == "thorn_bloom") {
        if (windup && since < 0.0f) {  // raises one arm, then plunges it into the sand towards the target
            const float up = Smooth(prep / 0.5f), down = Smooth((prep - 0.6f) / 0.25f);
            lift[a] = 0.7f * up * (1.0f - down);
            aim[a] = down;
            crouch = 0.3f * down;
            veins = std::max(veins, 0.4f * prep);
            rate = 16.0f;
            if (beat && down > 0.5f) bossvfx::Dust(fx, Add(u->position, Scale(Normalize(Sub(b.aim, u->position)), u->radius * 1.1f)), 30.0f, 1);
        } else if (windup) {  // the arm stays buried while the thorns travel under the sand
            aim[a] = 1.0f;
            crouch = 0.35f;
            shake = 0.25f;
        } else if (recover) {  // rips the arm back out
            const float relax = Smooth(st / 0.5f);
            lift[a] = 0.5f * (1.0f - relax) * Smooth(st / 0.12f);
            aim[a] = 1.0f - Smooth(st / 0.15f);
            crouch = 0.2f * (1.0f - relax);
            rate = 20.0f;
        }
    }
    if (b.move == "sun_hammer") {
        if (windup) {  // the arm rises high, the body coils down, trembling with the gathered sun
            const float up = Smooth(prep / 0.6f), coil = Smooth((prep - 0.6f) / 0.35f);
            lift[a] = 1.15f * up;
            out[a] = 0.25f * up;
            out[1 - a] = 0.35f * coil;
            crouch = 0.5f * coil - 0.1f * up * (1.0f - coil);
            lean = (a == 0 ? -1.0f : 1.0f) * 0.1f * up;
            core += 0.4f * up;
            veins = std::max(veins, 0.6f * up);
            shake = 0.6f * coil;
            rate = 12.0f;
            if (beat && coil > 0.2f && beatNo % 2 == 0) bossvfx::Dust(fx, Add(u->position, {0.0f, 70.0f * unit}), u->radius * 0.5f, 2);
        } else if (recover) {  // slam, hold the squash a moment, then straighten
            const float relax = Smooth((st - 0.35f) / 0.6f);
            lift[a] = -0.15f * (1.0f - relax);
            aim[a] = 1.0f - relax;
            crouch = (0.45f + 0.3f * std::exp(-st * 12.0f)) * (1.0f - relax);
            lean = (a == 0 ? -1.0f : 1.0f) * -0.08f * (1.0f - relax);
            rate = st < 0.08f ? 60.0f : 14.0f;
        }
    }
    if (b.move == "sandstorm") {
        if (windup && since < 0.0f) {  // arms swept wide, the body winds round, sand starts to spin
            const float k = Smooth(prep / 0.7f);
            out = {1.0f * k, 1.0f * k};
            lift = {0.35f * k, 0.35f * k};
            lean = -0.14f * k;
            shake = prep > 0.75f ? 0.35f : 0.0f;
            if (beat) {
                const float ang = u->animTime * 7.0f + static_cast<float>(beatNo);
                const Vector2 at = Add(u->position, Scale(FromAngle(ang), u->radius * 1.2f));
                bossvfx::SandSpray(fx, at, ang + kPi * 0.5f, 0.4f, 3, 320.0f);
            }
        } else if (windup || recover) {  // each wall of sand is flung by an arm in turn
            const float lane = windup ? Clamp(std::floor(since / 0.24f), 0.0f, 2.0f) : 2.0f;
            const int arm = static_cast<int>(lane) % 2;
            const float relax = recover ? Smooth((st - 0.2f) / 0.6f) : 0.0f;
            const float k = std::exp(-std::fmod(std::max(0.0f, since), 0.24f) * 8.0f) * (1.0f - relax);
            out = {0.6f * (1.0f - relax), 0.6f * (1.0f - relax)};
            aim[static_cast<std::size_t>(arm)] = 0.8f * k;
            lean = (arm == 0 ? -1.0f : 1.0f) * 0.12f * k;
            rate = 24.0f;
        }
    }
    if (b.move == "awakening") {
        if (windup && since < 0.0f) {  // arms lifted in a V, light climbs from the core through every vein
            const float k = Smooth(prep / 0.8f);
            lift = {0.9f * k, 0.9f * k};
            out = {0.55f * k, 0.55f * k};
            crouch = -0.15f * k;
            veins = prep;
            core = 0.4f + 0.6f * prep;
            shake = 0.4f * prep * prep;
            if (beat && beatNo % 2 == 0) bossvfx::Motes(fx, Add(u->position, {0.0f, -22.0f * unit}), u->radius * 1.4f, 3, kSun);
        } else if (windup || recover) {  // each ring: the body pulses down and the veins flash
            const float relax = recover ? Smooth((st - 0.3f) / 0.8f) : 0.0f;
            const float pulse = std::exp(-std::fmod(std::max(0.0f, since), 0.48f) * 9.0f) * (1.0f - relax);
            lift = {0.75f * (1.0f - relax), 0.75f * (1.0f - relax)};
            out = {0.55f * (1.0f - relax), 0.55f * (1.0f - relax)};
            crouch = 0.35f * pulse;
            veins = std::max(1.0f - relax, 0.3f) * (0.75f + 0.25f * pulse);
            core = 0.7f + 0.3f * pulse;
            rate = 26.0f;
        }
    }
    if (b.move == "rush") {
        const BossMove* rm = d.Move("rush");
        const float lead2 = rm != nullptr ? rm->windup : 1.0f;
        if (windup && st < lead2) {  // head down, arms drawn back, digging in
            const float k = Smooth(st / (lead2 * 0.8f));
            lift = {-0.15f * k, -0.15f * k};
            out = {-0.2f * k, -0.2f * k};
            crouch = 0.45f * k;
            shake = 0.4f * k;
            veins = std::max(veins, 0.5f * k);
            if (beat && beatNo % 2 == 0) bossvfx::SandSpray(fx, Sub(u->position, Scale(forward, u->radius * 0.6f)), u->facing + kPi, 0.8f, 3, 220.0f);
        } else if (windup) {  // the charge: shoulders first, sand thrown up on both sides
            aim = {0.6f, 0.6f};
            crouch = 0.3f;
            lean = 0.05f * std::sin(st * 20.0f);
            rate = 20.0f;
            if (beat) {
                for (float side : {-1.0f, 1.0f}) {
                    const Vector2 flank = Add(u->position, Rotate({0.0f, side * u->radius * 0.9f}, u->facing));
                    bossvfx::SandSpray(fx, flank, u->facing + side * 1.9f, 0.6f, 3, 300.0f);
                }
                bossvfx::RockChips(fx, Add(u->position, Scale(forward, u->radius * 0.8f)), 2, 260.0f, u->facing, 1.2f);
            }
            p.walk += dt * 9.0f;
        } else if (recover) {
            const float relax = Smooth(st / 0.6f);
            crouch = 0.4f * (1.0f - relax);
            aim = {0.8f * (1.0f - relax), 0.8f * (1.0f - relax)};
        }
    }
    if (b.move == "leap") {
        const BossMove* lm = d.Move("leap");
        const float lead2 = lm != nullptr ? lm->windup : 1.5f;
        if (windup && st < lead2 * 0.35f) {  // squats deep, arms swung down and back
            const float k = Smooth(st / (lead2 * 0.35f));
            crouch = 0.7f * k;
            lift = {-0.2f * k, -0.2f * k};
            shake = 0.3f * k;
            if (beat) bossvfx::Dust(fx, Add(u->position, {0.0f, 70.0f * unit}), u->radius * 0.6f, 2);
        } else if (windup && st < lead2) {  // in the air: stretched tall, both arms raised for the crash
            crouch = -0.3f;
            lift = {1.1f, 1.1f};
            out = {0.3f, 0.3f};
            veins = 0.8f;
            core = 0.9f;
            rate = 18.0f;
            if (beat && beatNo % 2 == 0) bossvfx::SandSpray(fx, u->position, kPi * 0.5f, 1.0f, 2, 90.0f);
        } else if (windup || recover) {  // the landing: squashed flat, then straightening
            const float relax = recover ? Smooth((st - 0.2f) / 0.6f) : 0.0f;
            crouch = 0.75f * (1.0f - relax);
            lift = {-0.15f * (1.0f - relax), -0.15f * (1.0f - relax)};
            aim = {1.0f - relax, 1.0f - relax};
            rate = 40.0f;
        }
    }
    if (b.move == "roar" && recover) {  // phase change: arms thrown up, the sun blazes through the veins
        const float k = std::sin(Clamp(st / 1.2f, 0.0f, 1.0f) * kPi);
        lift = {1.0f * k, 1.0f * k};
        out = {0.7f * k, 0.7f * k};
        crouch = -0.15f * k;
        veins = std::max(veins, k);
        core = std::max(core, k);
        shake = 0.5f * k;
    }
    if (b.state == BossState::Stagger) {  // venting: slumped, shutters open, core blazing and steaming
        vent = b.exposed > 0.0f ? 1.0f : 0.0f;
        crouch = 0.4f + 0.04f * std::sin(st * 5.0f);
        lift = {-0.12f, -0.12f};
        out = {-0.08f, -0.08f};
        core = 0.85f + 0.15f * std::sin(st * 9.0f);
        veins = 0.7f;
        rate = 10.0f;
        if (beat && beatNo % 2 == 0) bossvfx::Steam(fx, Add(u->position, {0.0f, -22.0f * unit}), 26.0f, 1);
    }
    if (b.exposed <= 0.0f && b.state != BossState::Stagger && p.vent > 0.5f) {  // the shutters slam shut again
        bossvfx::Dust(fx, Add(u->position, {0.0f, -22.0f * unit}), 30.0f, 4);
        p.vent = 0.0f;
    }
    if (p.flinch > 0.05f) {
        crouch += 0.06f * p.flinch;
        lean += 0.03f * p.flinch;
    }
    for (std::size_t i = 0; i < 2; ++i) {
        p.armLift[i] = Ease(p.armLift[i], lift[i], rate, dt);
        p.armAngle[i] = Ease(p.armAngle[i], out[i], rate, dt);
        p.armReach[i] = Ease(p.armReach[i], aim[i], rate, dt);
    }
    p.crouch = Ease(p.crouch, crouch, rate, dt);
    p.lean = Ease(p.lean, lean, 8.0f, dt);
    p.core = Ease(p.core, b.enraged ? std::max(core, 0.75f) : core, 8.0f, dt);
    p.veins = Ease(p.veins, b.enraged ? std::max(veins, 0.5f) : veins, 8.0f, dt);
    p.vent = Ease(p.vent, vent, vent > 0.5f ? 16.0f : 20.0f, dt);
    p.sink = b.state == BossState::Emerge ? sink : Ease(p.sink, 0.0f, 6.0f, dt);
    p.shake = Ease(p.shake, shake, 14.0f, dt);
    // Heavy footfalls: each foot that comes down raises a puff and a little settling dust.
    const float stepNo = std::floor(p.walk / kPi);
    if (stepNo != p.wing && p.moving > 0.25f) {
        const float side = static_cast<int>(stepNo) % 2 == 0 ? -1.0f : 1.0f;
        const Vector2 foot = Add(u->position, {side * 49.0f * unit, 70.0f * unit});
        bossvfx::Dust(fx, foot, 36.0f, 4);
        bossvfx::DustSettle(fx, foot, 30.0f, 1);
        fx.Shake(0.05f);
    }
    p.wing = stepNo;
}
}  // namespace elymon
