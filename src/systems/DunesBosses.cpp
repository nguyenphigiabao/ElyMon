// Golden Dunes: the scorpion dives to a marked breach; the colossus vents after three attacks.
#include <algorithm>
#include <cmath>
#include "core/MathUtils.h"
#include "entities/Player.h"
#include "systems/BossBrain.h"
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
    float last = lead;
    int group = s.nextGroup_++;
    auto mark = [&](StrikeShape shape, StrikeLook look, Vector2 at, float delay) -> BossStrike& {
        BossStrike& k = Strike(s, slot, shape, look, at, delay, m.damage);
        k.angle = u.facing;
        k.radius = m.radius;
        k.linger = 0.58f;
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
            auto& k = mark(StrikeShape::Lane, StrikeLook::SandLane, Add(origin, Scale(side, offset)), lead + 0.24f * i);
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
            if (ctx.world->GetTerrain().Free(next) < u.radius) break;
            b.aim = next;
        }
        b.burrowed = true;
        mark(StrikeShape::Circle, StrikeLook::SandBreak, b.aim, lead);
    } else if (m.id == "quake") {
        for (int i = 0; i < m.count; ++i) {
            const float reach = m.range * (i + 1) / m.count;
            mark(StrikeShape::Circle, StrikeLook::SolarHammer, Add(origin, Scale(forward, reach)), lead + 0.2f * i);
        }
    } else if (m.id == "thorn_bloom") {
        // A rosette grows around the target. The missing petal is the escape route.
        mark(StrikeShape::Circle, StrikeLook::ThornBloom, b.aim, lead);
        for (int i = 1; i < m.count; ++i) {
            const float angle = u.facing + kTau * i / m.count;
            mark(StrikeShape::Circle, StrikeLook::ThornBloom, Add(b.aim, Scale(FromAngle(angle), m.radius * 1.85f)), lead + 0.42f);
        }
    } else { // Amber Pulse and Awakening: safe inside the advancing annulus.
        for (int i = 0; i < m.count; ++i) {
            const float outer = m.range * (i + 1) / m.count;
            auto& k = mark(StrikeShape::Ring, StrikeLook::AmberRing, origin, lead + 0.48f * i);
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
    }
    if (b.state == BossState::Emerge || b.burrowed || Length(u.velocity) > 35) {
        b.dropTimer += dt;
        if (b.dropTimer >= 0.13f) {
            b.dropTimer = 0;
            bossvfx::Dust(*ctx.effects, u.position, u.radius * 0.75f, main ? 8 : 4);
        }
    }
    if (b.state == BossState::Windup) {
        if (b.burrowed) u.position = Lerp(b.orbit, b.aim, Clamp(b.stateTime / b.stateLength, 0, 1));
        if (b.stateTime < b.stateLength) return;
        b.burrowed = false;
        if (main && ++b.step >= 3) {
            b.step = 0;
            b.exposed = b.exposedTotal = d.exposedSeconds;
            s.SetState(b, BossState::Stagger, b.exposed);
            bossvfx::Roar(*ctx.effects, u.position, u.radius, kSun);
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
        bossvfx::Roar(*ctx.effects, u.position, u.radius, kSun);
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 1);
        report.events.push_back({BossSystem::Event::Kind::Phase, b.def, phase});
        s.SetState(b, BossState::Recover, 1.2f);
        return;
    }
    const Vector2 target = Target(u, ctx);
    const float distance = Distance(u.position, target);
    std::string move;
    if (!main) move = Pick(s, b, {"pincer", "surge", "burrow", "amber_pulse"}, distance);
    else if (phase == 1) move = Pick(s, b, {"quake", "thorn_bloom", "sun_hammer"}, distance);
    else if (phase == 2) move = Pick(s, b, {"quake", "thorn_bloom", "sun_hammer", "sandstorm"}, distance);
    else move = Pick(s, b, {"quake", "thorn_bloom", "sun_hammer", "sandstorm", "awakening"}, distance);
    if (!move.empty()) {
        u.velocity = {};
        const float duration = DunesAttack(s, b, slot, *d.Move(move), ctx);
        s.SetState(b, BossState::Windup, duration);
    } else if (distance > u.radius + 90) Walk(b, u, target, d.speed, main ? 2.0f : 5.0f, dt, ctx);
    else Turn(u, target, 4, dt);
}
}  // namespace elymon
