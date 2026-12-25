// Azure Coast: the minds of the coast bosses.
//   Reefbreaker     giant tide ray (Sub): lives out at sea and heals over time (both bosses): wing slam, water spouts, a wave that rolls out in bands, an undertow that drags the
//                   player in before it crashes, and a breach: it leaps to a marked spot and lies DAZED on the
//                   water for a moment (the counter window).
//   Abyssal Kraken  giant octopus out in the open sea at the Tidal Altar (Main): tentacles rise from holes round the arena
//                   and slam along marked lanes, then lie there to be cut. Three cut tentacles make it SURFACE
//                   (head exposed). It also sweeps, spits ink, opens whirlpools, raises geysers and (last phase)
//                   sends a tsunami with one safe gap.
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
constexpr Color kTide{125, 240, 255, 255};
constexpr float kTentacleRadius = 64.0f;

float Smooth(float x) {
    x = Clamp(x, 0.0f, 1.0f);
    return x * x * (3.0f - 2.0f * x);
}
}  // namespace

// Drags the player and the pet towards `center` (an undertow, a whirlpool). Walking straight out still wins.
void BossBrain::Pull(BossSystem& s, Vector2 center, float radius, float speed, float dt, const Ctx& ctx) {
    (void)s;
    auto drag = [&](Vector2 p) {
        const Vector2 d = Sub(center, p);
        const float dist = Length(d);
        if (dist > radius || dist < 24.0f) return p;
        const float k = 0.55f + 0.45f * (1.0f - dist / radius);  // stronger near the centre
        return Add(p, Scale(d, std::min(dist - 20.0f, speed * k * dt) / dist));
    };
    if (!ctx.playerProtected && !ctx.player->IsDead()) {
        Vector2 p = drag(ctx.player->Position());
        ctx.collision->ResolveCircle(*ctx.world, p, ctx.player->Radius(), 4, CollisionSystem::Mode::Walker);
        ctx.player->SetPosition(p);
    }
    if (ctx.pet != nullptr && !ctx.pet->IsKnockedOut() && !ctx.pet->dashing) {
        ctx.pet->position = drag(ctx.pet->position);
        ctx.collision->ResolveCircle(*ctx.world, ctx.pet->position, ctx.pet->Radius(), 4, CollisionSystem::Mode::Walker);
    }
}

float BossBrain::CoastAttack(BossSystem& s, Boss& b, int slot, const BossMove& m, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const bool main = d.tier == BossTier::Main;
    Unit& u = *ctx.units->Get(b.unit);
    const Vector2 origin = u.position;
    const Terrain& terrain = ctx.world->GetTerrain();
    b.move = m.id;
    b.aim = Target(u, ctx);
    Turn(u, b.aim, 100, 1);
    // Adding tentacle units can move the unit array: keep what is needed of the body in locals.
    const float facing = u.facing;
    const float bodyRadius = u.radius;
    b.arm = b.aim.x < origin.x ? 0 : 1;  // drawing: the Kraken sweeps with the arm on the target's side
    const Vector2 forward = FromAngle(facing);
    const Vector2 side{-forward.y, forward.x};
    const float lead = m.windup * (main && b.phase >= 3 ? 0.9f : 1.0f);
    float last = lead;
    int group = s.nextGroup_++;
    auto mark = [&](StrikeShape shape, StrikeLook look, Vector2 at, float delay, float damage) -> BossStrike& {
        BossStrike& k = Strike(s, slot, shape, look, at, delay, damage);
        k.angle = facing;
        k.radius = m.radius;
        k.linger = 0.45f;
        k.group = group;
        last = std::max(last, delay);
        return k;
    };
    // Kraken attacks stay inside its arena.
    auto inArena = [&](Vector2 p, float margin) {
        const Vector2 d = Sub(p, b.home);
        const float dist = Length(d);
        const float max = s.ArenaRadius() - margin;
        return dist > max ? Add(b.home, Scale(d, max / dist)) : p;
    };
    if (m.id == "wing_slam") {
        auto& k = mark(StrikeShape::Cone, StrikeLook::TideWing, origin, lead, m.damage);
        k.radius = m.range;
        k.spread = m.spread * kDegToRad;
        k.push = 280.0f;
    } else if (m.id == "wave") {
        // Bands of one crescent wave roll outwards: step back out of it or run through the gaps behind each band.
        const int waves = b.enraged ? 2 : 1;
        const float start = bodyRadius * 0.6f;
        for (int w = 0; w < waves; ++w) {
            if (w > 0) group = s.nextGroup_++;
            for (int i = 0; i < m.count; ++i) {
                const float outer = start + (m.range - start) * static_cast<float>(i + 1) / static_cast<float>(m.count);
                auto& k = mark(StrikeShape::Cone, StrikeLook::TideWave, origin, lead + 0.2f * static_cast<float>(i) + 0.95f * static_cast<float>(w), m.damage);
                k.radius = outer;
                k.inner = std::max(0.0f, outer - m.width);
                k.spread = m.spread * kDegToRad;
                k.push = 300.0f;
                k.part = i + 10 * w;
                k.linger = 0.3f;
            }
        }
    } else if (m.id == "undertow") {
        b.orbit = origin;
        auto& zone = mark(StrikeShape::Circle, StrikeLook::Undertow, origin, lead, 0.0f);  // the current (drawn, never hurts)
        zone.radius = m.range;
        zone.quiet = true;
        zone.part = 1;
        auto& k = mark(StrikeShape::Circle, StrikeLook::Undertow, origin, lead, m.damage);
        k.radius = m.radius;
        k.push = 340.0f;
    } else if (m.id == "breach") {
        // Leaps along a line that ends on open water (an aquatic ray never leaves the sea), lands on the marked spot.
        b.orbit = origin;
        const Vector2 to = Sub(b.aim, origin);
        const float want = std::min(m.range, std::max(260.0f, Length(to)));
        const Vector2 dir = LengthSq(to) > 1.0f ? Normalize(to) : forward;
        Vector2 land = origin;
        for (float dist = 20.0f; dist <= want; dist += 20.0f) {
            const Vector2 p = Add(origin, Scale(dir, dist));
            // A sea creature leaps out of the water and crashes back into it, never onto land.
            if (d.aquatic ? terrain.SeaFree(p) < bodyRadius * 0.5f : terrain.MoveFree(p) < bodyRadius) break;
            land = p;
        }
        b.aim = land;
        u.facing = std::atan2(dir.y, dir.x);
        b.airborne = true;
        b.altitude = 0.0f;
        auto& k = mark(StrikeShape::Circle, StrikeLook::Breach, land, lead, m.damage);
        k.push = 320.0f;
        k.linger = 0.7f;
        if (b.enraged) {  // enraged: the landing sends a ripple across the water
            group = s.nextGroup_++;
            auto& r = mark(StrikeShape::Ring, StrikeLook::Ripple, land, lead + 0.45f, m.damage * 0.6f);
            r.inner = m.radius;
            r.radius = m.radius + 170.0f;
            r.push = 200.0f;
        }
    } else if (m.id == "spouts") {
        // Water spouts burst one after another along a line through the target and beyond it, so standing still or
        // running straight back both get caught; enraged, a second line crosses the first.
        const int lines = b.enraged ? 2 : 1;
        const Vector2 to = Sub(b.aim, origin);
        const float base = LengthSq(to) > 1.0f ? std::atan2(to.y, to.x) : facing;
        for (int l = 0; l < lines; ++l) {
            if (l > 0) group = s.nextGroup_++;
            const float a = base + (l == 0 ? 0.0f : (s.Rand(0.0f, 1.0f) < 0.5f ? 0.9f : -0.9f));
            const Vector2 dir = FromAngle(a);
            const Vector2 start = l == 0 ? Sub(b.aim, Scale(dir, m.radius * 1.6f * 2.0f)) : Sub(b.aim, Scale(dir, m.radius * 1.6f * 2.0f));
            for (int i = 0; i < m.count; ++i) {
                const Vector2 at = Add(start, Scale(dir, m.radius * 1.6f * static_cast<float>(i)));
                auto& k = mark(StrikeShape::Circle, StrikeLook::Geyser, at, lead + 0.26f * static_cast<float>(i) + 0.4f * static_cast<float>(l), m.damage);
                k.push = 240.0f;
                k.part = 100 + i;
                k.linger = 0.55f;
                bossvfx::Bubbles(*ctx.effects, at, m.radius * 0.5f, 4);
            }
        }
        ctx.effects->Sound("boss/ray_cry", origin, 4, 0.8f, 0.2f);
    } else if (m.id == "slam") {
        // Tentacles rise from holes round the target and slam across it, one after another.
        const int n = m.count + (b.phase >= 3 ? 1 : 0);
        const float base = s.Rand(0.0f, kTau);
        for (int i = 0; i < n; ++i) {
            const float a = base + kTau * static_cast<float>(i) / static_cast<float>(n) + s.Rand(-0.3f, 0.3f);
            Vector2 hole = inArena(Add(b.aim, Scale(FromAngle(a), 300.0f)), 70.0f);
            if (Distance(hole, b.home) < bodyRadius + 90.0f) hole = Add(b.home, Scale(Normalize(Sub(hole, b.home)), bodyRadius + 90.0f));
            Vector2 lane = Sub(b.aim, hole);
            if (LengthSq(lane) < 900.0f) lane = Sub(hole, b.home);
            const float angle = std::atan2(lane.y, lane.x);
            const float delay = lead + 0.38f * static_cast<float>(i);
            auto& k = mark(StrikeShape::Lane, StrikeLook::TentacleSlam, hole, delay, m.damage);
            k.angle = angle;
            k.length = m.radius;
            k.half = m.width;
            k.push = 260.0f;
            k.part = i;
            const int unit = s.AddMinion(b, BossMinion::Kind::Tentacle, hole, d.nodeHp, kTentacleRadius, *ctx.units);
            if (unit >= 0) {
                BossMinion& t = b.minions.back();
                t.from = hole;
                t.angle = angle;
                t.length = m.radius;
                t.timer = delay;
                t.lie = m.duration;
                t.step = 0;
                t.to = Add(hole, Scale(FromAngle(angle), m.radius * 0.55f));
                s.strikes_.back().minion = unit;  // cutting it while it rises stops its slam
                ctx.effects->Sound("boss/tentacle_rise", hole, 3, 0.9f, 0.2f);
                bossvfx::Bubbles(*ctx.effects, hole, 40.0f, 8);
            }
        }
    } else if (m.id == "sweep") {
        auto& k = mark(StrikeShape::Cone, StrikeLook::TentacleSweep, origin, lead, m.damage);
        k.radius = m.range;
        k.inner = bodyRadius * 0.5f;
        k.spread = m.spread * kDegToRad;
        k.push = 360.0f;
    } else if (m.id == "ink") {
        const BossMove* pool = d.Move("ink_pool");
        const Vector2 mouth = Add(origin, {0.0f, -40.0f});
        for (int i = 0; i < m.count; ++i) {
            Vector2 at = b.aim;
            if (i > 0) {
                const float sgn = i % 2 == 1 ? 1.0f : -1.0f;
                const Vector2 across{-std::sin(facing), std::cos(facing)};
                at = Add(b.aim, Add(Scale(across, sgn * s.Rand(170.0f, 240.0f)), Scale(forward, s.Rand(-80.0f, 120.0f))));
            }
            at = inArena(at, 60.0f);
            const float delay = lead + 0.15f * static_cast<float>(i);
            auto& k = mark(StrikeShape::Circle, StrikeLook::InkSplash, at, delay, m.damage);
            k.patch = pool != nullptr ? pool->radius : 0.0f;
            k.part = i;
            BossShot shot;
            shot.look = BossShot::Look::Ink;
            shot.from = mouth;
            shot.to = at;
            shot.position = mouth;
            shot.life = 0.62f;
            shot.age = -(delay - shot.life);  // leaves the mouth so that it lands with its strike
            shot.radius = 26.0f;
            shot.spin = s.Rand(-4.0f, 4.0f);
            shot.boss = slot;
            s.shots_.push_back(shot);
        }
    } else if (m.id == "whirlpool") {
        b.orbit = inArena(b.aim, 80.0f);
        auto& zone = mark(StrikeShape::Circle, StrikeLook::Whirlpool, b.orbit, lead, 0.0f);
        zone.radius = m.radius;
        zone.quiet = true;
        zone.part = 1;
        auto& k = mark(StrikeShape::Circle, StrikeLook::Whirlpool, b.orbit, lead, m.damage);
        k.radius = m.width;
        k.push = 300.0f;
        k.linger = 0.6f;
    } else if (m.id == "geysers") {
        // Spouts burst in widening rings round the target: keep moving outwards between them.
        static constexpr std::array<int, 3> kRing{1, 4, 5};
        static constexpr std::array<float, 3> kDist{0.0f, 215.0f, 400.0f};
        const float turn = s.Rand(0.0f, kTau);
        int made = 0;
        for (int r = 0; r < 3 && made < m.count; ++r) {
            for (int i = 0; i < kRing[static_cast<std::size_t>(r)] && made < m.count; ++i, ++made) {
                const float a = turn + kTau * static_cast<float>(i) / static_cast<float>(kRing[static_cast<std::size_t>(r)]) + 0.5f * static_cast<float>(r);
                const Vector2 at = inArena(Add(b.aim, Scale(FromAngle(a), kDist[static_cast<std::size_t>(r)])), 60.0f);
                auto& k = mark(StrikeShape::Circle, StrikeLook::Geyser, at, lead + 0.55f * static_cast<float>(r), m.damage);
                k.push = 180.0f;
                k.part = r;
            }
        }
    } else if (m.id == "tsunami") {
        // A wall of water rolls out from the pool; one gap beside the target is the only way through.
        const float gap = (s.Rand(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f) * s.Rand(170.0f, 250.0f);
        const float span = s.ArenaRadius();
        const float half = m.width;
        const std::array<std::array<float, 2>, 2> walls{{{-span, gap - half}, {gap + half, span}}};
        const int slices = 5;
        const float slice = m.range / static_cast<float>(slices);
        const Vector2 back = Sub(origin, Scale(forward, bodyRadius * 0.4f));
        for (const auto& w : walls) {
            const float c = (w[0] + w[1]) * 0.5f, h = (w[1] - w[0]) * 0.5f;
            for (int j = 0; j < slices; ++j) {
                auto& k = mark(StrikeShape::Lane, StrikeLook::Tsunami, Add(Add(back, Scale(side, c)), Scale(forward, slice * static_cast<float>(j))),
                               lead + 0.14f * static_cast<float>(j), m.damage);
                k.length = slice;
                k.half = h;
                k.push = 380.0f;
                k.part = j;
            }
        }
        auto& safe = mark(StrikeShape::Lane, StrikeLook::Tsunami, Add(back, Scale(side, gap)), lead, 0.0f);  // the way through
        safe.length = m.range;
        safe.half = half;
        safe.quiet = true;
        safe.part = 99;
    }
    StartCooldown(b, d, m.id, b.enraged ? 0.85f : 1.0f);
    if (main) ctx.effects->Sound(m.id == "ink" ? "boss/ink_spit" : m.id == "whirlpool" ? "boss/whirlpool" : m.id == "tsunami" ? "boss/tsunami"
                                 : "boss/kraken_growl", origin, 4, 0.85f, 0.1f);
    else ctx.effects->Sound(m.id == "undertow" ? "boss/undertow" : m.id == "breach" ? "boss/breach" : "boss/ray_cry", origin, 4, 0.8f, 0.12f);
    return last;
}

// Kraken tentacles: rise from their hole, slam, lie along the lane (cut them now), then sink back.
void BossBrain::UpdateTentacles(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    for (std::size_t i = 0; i < b.minions.size();) {
        BossMinion& m = b.minions[i];
        Unit* u = ctx.units->Get(m.unit);
        if (m.kind != BossMinion::Kind::Tentacle || u == nullptr) {
            ++i;
            continue;
        }
        m.timer -= dt;
        m.walk += dt;
        const Vector2 f = FromAngle(m.angle);
        u->facing = m.angle;
        u->velocity = {};
        if (m.step == 0) {  // rising out of the hole: it can already be cut, which stops its slam
            u->position = Add(m.from, Scale(f, 40.0f));
            if (m.timer <= 0.0f) {
                m.step = 1;
                m.timer = m.lie;
                m.age = 0.0f;
                u->position = m.to;
                u->radius = 76.0f;
            }
        } else if (m.step == 1) {  // lying along the lane, twitching
            u->position = m.to;
            if (m.timer <= 0.0f) {
                m.step = 2;
                m.timer = 0.5f;
                u->damageTaken = 0.0f;
                ctx.effects->Sound("boss/tentacle_rise", m.from, 3, 0.7f, 0.2f);
                bossvfx::Splash(*ctx.effects, m.from, 40.0f, 10);
            }
        } else if (m.timer <= 0.0f) {  // gone back under: no pop, it just slipped away
            s.DropMinion(b, i, *ctx.units, *ctx.effects, false);
            continue;
        }
        ++i;
    }
}

void BossSystem::SeverTentacle(Boss& b, Vector2 at, const Context& ctx) {
    const BossDef& d = *DefOf(b);
    EffectsSystem& fx = *ctx.effects;
    bossvfx::InkCloud(fx, at, 80.0f, 18);
    bossvfx::Splash(fx, at, 60.0f, 24);
    fx.Sound("boss/kraken_hurt", at, 5, 0.9f, 0.1f);
    fx.Sound("boss/tentacle_cut", at, 5, 1.0f, 0.05f);
    fx.Shake(0.2f);
    ++b.nodesBroken;
    pending_.push_back({Event::Kind::NodeBroken, b.def, std::max(0, d.severs - b.nodesBroken)});
    if (b.nodesBroken < d.severs) return;
    // Three cut: the Kraken heaves its head out of the pool, dazed. Every other tentacle sinks away.
    b.nodesBroken = 0;
    const int slot = static_cast<int>(&b - bosses_.data());
    CancelStrikes(slot);
    while (!b.minions.empty()) DropMinion(b, b.minions.size() - 1, *ctx.units, fx, false);
    b.exposed = b.exposedTotal = d.exposedSeconds;
    SetState(b, BossState::Stagger, d.exposedSeconds);
    b.move.clear();
    if (const Unit* u = ctx.units->Get(b.unit)) {
        bossvfx::WaterRing(fx, u->position, u->radius * 0.6f, u->radius * 2.6f, 0.8f);
        bossvfx::Splash(fx, u->position, u->radius, 60);
        bossvfx::Roar(fx, u->position, u->radius, bossvfx::BossRamp(d.id));
        fx.Sound("boss/kraken_roar", u->position, 5, 1.0f);
    }
    pending_.push_back({Event::Kind::Exposed, b.def, 0});
}

void BossBrain::Coast(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    const bool main = d.tier == BossTier::Main;
    const Vector2 player = ctx.player->Position();
    if (main) {
        u.position = b.home;  // it never leaves its pool
        u.velocity = {};
        UpdateTentacles(s, b, dt, ctx);
    }
    if (b.engaged && b.state != BossState::Emerge) {
        const bool outside = main ? Distance(player, b.home) > s.ArenaRadius() + 120 :
            Distance(u.position, b.home) > d.leash || Distance(player, u.position) > 1350;
        b.outside = outside ? b.outside + dt : 0.0f;
        if (b.outside > (main ? s.db_->Rules().leaveSeconds : 2.5f)) {
            s.CancelStrikes(slot);
            if (main) { s.Withdraw(b, ctx, report); return; }
            b.engaged = b.airborne = false;
            b.exposed = 0;
            s.SetState(b, BossState::Return, 0);
            report.events.push_back({BossSystem::Event::Kind::Withdrew, b.def, 0});
        }
    }
    if (b.state == BossState::Return) {
        b.airborne = false;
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
        s.SetState(b, BossState::Recover, 1.0f);
        b.move = "emerge";  // drawing: it heaves itself up out of the sea
        bossvfx::Splash(*ctx.effects, u.position, u.radius, 40);
        bossvfx::WaterRing(*ctx.effects, u.position, u.radius * 0.5f, u.radius * 2.2f, 0.6f);
        bossvfx::Foam(*ctx.effects, u.position, u.radius, 12);
        ctx.effects->Shake(0.25f);
        return;
    }
    if (b.state == BossState::Windup) {
        const BossMove* m = d.Move(b.move);
        if (b.move == "undertow" && m != nullptr && b.stateTime < m->windup) Pull(s, b.orbit, m->range, m->speed, dt, ctx);
        if (b.move == "whirlpool" && m != nullptr && b.stateTime < m->windup) Pull(s, b.orbit, m->radius * 1.15f, m->speed, dt, ctx);
        if (b.move == "breach" && m != nullptr) {  // the leap: an arc from where it stood to the marked spot
            const float t = Clamp(b.stateTime / std::max(0.01f, m->windup), 0.0f, 1.0f);
            const float k = Smooth((t - 0.18f) / 0.82f);
            u.position = Lerp(b.orbit, b.aim, k);
            b.altitude = std::sin(kPi * k);
        }
        const bool landed = b.move == "breach" && m != nullptr && b.stateTime >= m->windup;
        if (b.stateTime < b.stateLength && !landed) return;
        b.moveLag = main ? 0.45f : 0.3f;
        if (b.move == "breach") {  // lands hard on the water and lies there, dazed (the counter window)
            b.airborne = false;
            b.altitude = 0.0f;
            u.position = b.aim;
            const float stranded = m != nullptr && m->duration > 0.0f ? m->duration : 2.2f;
            s.SetState(b, BossState::Stagger, stranded);
            bossvfx::Foam(*ctx.effects, u.position, u.radius, 14);
            ctx.effects->Sound(d.hurtSound.c_str(), u.position, 4, 0.8f, 0.1f);
            return;
        }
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
        bossvfx::WaterRing(*ctx.effects, u.position, u.radius, u.radius * 2.8f, 0.7f);
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 1);
        report.events.push_back({BossSystem::Event::Kind::Phase, b.def, phase});
        s.SetState(b, BossState::Recover, 1.2f);
        return;
    }
    const Vector2 target = Target(u, ctx);
    const float distance = Distance(u.position, target);
    std::string move;
    if (b.moveLag <= 0.0f) {
        if (!main) move = Pick(s, b, {"wing_slam", "wave", "undertow", "breach", "spouts"}, distance);
        else if (phase == 1) move = Pick(s, b, {"slam", "sweep", "ink"}, distance);
        else if (phase == 2) move = Pick(s, b, {"slam", "sweep", "ink", "whirlpool", "geysers"}, distance);
        else move = Pick(s, b, {"slam", "sweep", "ink", "whirlpool", "geysers", "tsunami"}, distance);
    }
    if (!move.empty()) {
        u.velocity = {};
        const float duration = CoastAttack(s, b, slot, *d.Move(move), ctx);
        s.SetState(b, BossState::Windup, duration);
    } else if (!main && distance > u.radius + 90) {
        Walk(b, u, target, d.speed, 4.0f, dt, ctx);
    } else {
        if (!main) u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
        Turn(u, target, main ? 3.0f : 4.0f, dt);
    }
}

// ---------------------------------------------------------------------------------------------
// Pose (drawing only).
// Reefbreaker: wing = flap phase, wingSpread +1 wings raised high .. -1 slammed down, armAngle = wings swept
//   forward (both), tail = tail swing, sink = lying in the wet sand, crouch = body pressed flat, core = eye /
//   rune glow, headReach = lunge, lean = banking into turns.
// Kraken: sink 0 head fully out .. 1 gone under (0.45 = its usual crouch in the pool), roar, core = rune glow,
//   breath = cheeks swollen with ink, armLift = the two great tentacles beside the head raised, head = where its
//   eyes look, crouch = slumped (dazed), shake.
// ---------------------------------------------------------------------------------------------
namespace {
float Ease(float current, float target, float rate, float dt) { return Lerp(current, target, ExpSmoothing(rate, dt)); }
float Wrap(float a) { return std::atan2(std::sin(a), std::cos(a)); }
}  // namespace

void BossBrain::CoastPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    EffectsSystem& fx = *ctx.effects;
    BossPose& p = b.pose;
    const bool main = d.tier == BossTier::Main;
    const BossMove* m = d.Move(b.move);
    const float lead = m != nullptr ? m->windup : 1.0f;
    const float st = b.stateTime;
    const bool windup = b.state == BossState::Windup;
    const bool recover = b.state == BossState::Recover;
    const float prep = windup ? Clamp(st / std::max(0.01f, lead), 0.0f, 1.0f) : 0.0f;
    const float since = windup ? st - lead : recover ? st + 10.0f : -1.0f;
    const float speed = Length(u->velocity);
    const float df = Wrap(u->facing - p.facing);
    p.facing = u->facing;
    p.turn = Ease(p.turn, dt > 0.0f ? Clamp(df / dt, -4.0f, 4.0f) : 0.0f, 8.0f, dt);
    p.flinch = Ease(p.flinch, u->hitFlash, 20.0f, dt);
    p.moving = Ease(p.moving, Clamp(speed / std::max(40.0f, d.speed), 0.0f, 1.5f), 7.0f, dt);
    p.roar = Ease(p.roar, (b.move == "roar" && recover) || (b.state == BossState::Emerge && st > 2.3f) ? 1.0f : 0.0f, 9.0f, dt);
    b.dropTimer += dt;
    const bool beat = b.dropTimer >= 0.06f;
    if (beat) b.dropTimer = 0.0f;
    const int beatNo = static_cast<int>(u->animTime / 0.06f);
    if (b.state == BossState::Dying) {
        p.shake = Ease(p.shake, 0.25f, 6.0f, dt);
        p.core = Ease(p.core, 0.0f, 1.5f, dt);
        p.sink = Ease(p.sink, main ? 1.0f : 0.0f, main ? 0.9f : 4.0f, dt);
        p.wingSpread = Ease(p.wingSpread, -0.4f, 3.0f, dt);
        return;
    }

    if (!main) {  // Reefbreaker
        const float t = u->animTime;
        float spread = 0.15f * std::sin(t * 1.6f), sweep = 0.0f, tail = 0.25f * std::sin(t * 1.3f);
        float crouch = 0.0f, sink = 0.0f, lunge = 0.0f, shake = 0.0f, core = 0.35f + 0.1f * std::sin(t * 2.6f), rate = 10.0f;
        float flap = 1.4f + 3.2f * Clamp(p.moving, 0.0f, 1.0f);  // wing beats per second x 2pi below
        if (b.state == BossState::Idle) {
            sink = 0.38f;
            flap = 0.6f;
            spread = 0.06f * std::sin(t * 0.9f);
        }
        if (b.move == "emerge" && recover) {  // lifts out of the water with one big beat
            sink = 0.38f * (1.0f - Smooth(st / 0.3f));
            spread = 0.9f * std::sin(Clamp(st / 0.9f, 0.0f, 1.0f) * kPi);
            core = 0.9f;
            rate = 22.0f;
        }
        if (b.move == "wing_slam") {
            if (windup) {  // both wings rise high and fold forward over the head
                const float k = Smooth(prep / 0.8f);
                spread = 1.0f * k;
                sweep = 0.35f * k;
                crouch = 0.3f * k;
                shake = prep > 0.8f ? 0.4f : 0.0f;
                flap = 0.0f;
            } else if (recover) {  // ...then come down hard in front
                const float snap = Smooth(st / 0.08f), relax = Smooth((st - 0.25f) / 0.4f);
                spread = Lerp(Lerp(1.0f, -0.8f, snap), 0.0f, relax);
                sweep = Lerp(0.6f, 0.0f, relax);
                lunge = 0.12f * snap * (1.0f - relax);
                crouch = 0.5f * (1.0f - relax);
                rate = 40.0f;
            }
        }
        if (b.move == "wave") {
            if (windup && since < 0.0f) {  // draws back, wings raised, water heaping in front of it
                const float k = Smooth(prep / 0.7f);
                spread = 0.9f * k;
                sweep = -0.25f * k;
                lunge = -0.08f * k;
                crouch = 0.4f * k;
                shake = prep > 0.75f ? 0.35f : 0.0f;
                if (beat && prep > 0.3f) bossvfx::Splash(fx, Add(u->position, Scale(FromAngle(u->facing), u->radius * 1.1f)), 20.0f, 2, u->facing, 1.0f);
            } else if (windup || recover) {  // one huge forward beat pushes the wave out
                const float k = recover ? 1.0f - Smooth((st - 0.1f) / 0.5f) : 1.0f;
                spread = -0.7f * k;
                sweep = 0.5f * k;
                lunge = 0.14f * k;
                crouch = 0.3f * k;
                rate = 30.0f;
            }
        }
        if (b.move == "undertow") {
            if (windup) {  // wings beat fast and shallow, the runes brighten: the current pulls in
                spread = 0.25f * std::sin(st * 22.0f);
                flap = 0.0f;
                crouch = 0.35f;
                core = 0.4f + 0.6f * prep;
                shake = 0.2f + 0.3f * prep;
                if (beat) {
                    const float a = st * 5.0f + static_cast<float>(beatNo);
                    bossvfx::Foam(fx, Add(b.orbit, Scale(FromAngle(a), m != nullptr ? m->range * 0.8f : 400.0f)), 20.0f, 1);
                }
            } else if (recover) {  // the crash: slammed flat
                const float relax = Smooth((st - 0.2f) / 0.5f);
                spread = -0.6f * (1.0f - relax);
                crouch = 0.6f * (1.0f - relax);
                rate = 30.0f;
            }
        }
        if (b.move == "breach" && windup) {  // a crouch, a leap, wings spread wide in the glide
            const float t2 = Clamp(st / std::max(0.01f, lead), 0.0f, 1.0f);
            if (t2 < 0.18f) {
                crouch = Smooth(t2 / 0.18f) * 0.6f;
                spread = 0.5f;
            } else {
                spread = 0.95f - 0.3f * std::max(0.0f, (t2 - 0.8f) / 0.2f);
                flap = 0.0f;
                tail = 0.4f * std::sin(st * 8.0f);
            }
            core = 0.8f;
            rate = 18.0f;
            if (beat && t2 < 0.2f) bossvfx::Splash(fx, u->position, u->radius * 0.6f, 3);
            if (beat && beatNo % 2 == 0 && t2 > 0.2f) bossvfx::Splash(fx, u->position, 20.0f, 1, kPi * 0.5f, 0.6f);  // water dripping off
        }
        if (b.state == BossState::Stagger) {  // DAZED: lying flat on the water, wings flapping weakly
            crouch = 0.7f;
            spread = -0.3f + 0.25f * std::sin(st * 9.0f);
            tail = 0.6f * std::sin(st * 7.0f);
            flap = 0.0f;
            core = 0.2f;
            rate = 14.0f;
            if (beat && beatNo % 4 == 0) bossvfx::Bubbles(fx, u->position, u->radius * 0.6f, 1);
        }
        if (b.move == "roar" && recover) {  // enraged: rears its front, wings high, runes blazing
            const float k = std::sin(Clamp(st / 1.2f, 0.0f, 1.0f) * kPi);
            spread = 1.0f * k;
            lunge = 0.08f * k;
            core = 0.4f + 0.6f * k;
            shake = 0.5f * k;
        }
        if (p.flinch > 0.05f) {
            spread -= 0.3f * p.flinch;
            lunge -= 0.05f * p.flinch;
        }
        p.wing += dt * flap * kTau * 0.5f;
        const float beatAmount = flap > 0.0f ? 0.18f * Clamp(p.moving + 0.3f, 0.0f, 1.0f) * std::sin(p.wing) : 0.0f;
        p.wingSpread = Ease(p.wingSpread, spread + beatAmount, rate, dt);
        p.armAngle[0] = p.armAngle[1] = Ease(p.armAngle[0], sweep, rate, dt);
        p.tail = Ease(p.tail, tail + Clamp(-p.turn * 0.15f, -0.4f, 0.4f), 6.0f, dt);
        p.crouch = Ease(p.crouch, crouch, rate, dt);
        p.sink = u->animTime < 0.1f && b.state == BossState::Idle ? sink : Ease(p.sink, sink, b.move == "emerge" ? 30.0f : 5.0f, dt);
        p.headReach = Ease(p.headReach, lunge, rate, dt);
        p.lean = Ease(p.lean, Clamp(p.turn * 0.1f, -0.3f, 0.3f), 10.0f, dt);
        p.shake = Ease(p.shake, shake, 14.0f, dt);
        p.core = Ease(p.core, b.enraged ? std::max(core, 0.6f) : core, 10.0f, dt);
        // A wet trail: drops and foam flicked off the wing tips while it glides over the water.
        if (beat && beatNo % 3 == 0 && speed > 50.0f && !b.airborne) {
            const float sideSign = beatNo % 6 == 0 ? 1.0f : -1.0f;
            const Vector2 tip = Add(u->position, Rotate({-10.0f, sideSign * u->radius * 1.3f}, u->facing));
            bossvfx::Splash(fx, tip, 10.0f, 1, u->facing + kPi, 0.8f);
            bossvfx::Foam(fx, Sub(u->position, Scale(FromAngle(u->facing), u->radius * 0.8f)), 20.0f, 1);
        }
        return;
    }

    // Abyssal Kraken.
    float sink = 0.45f + 0.03f * std::sin(u->animTime * 1.2f), core = 0.4f + 0.15f * std::sin(u->animTime * 1.8f);
    float breath = 0.0f, crouch = 0.0f, shake = 0.0f, rate = 6.0f;
    std::array<float, 2> lift{0.15f * std::sin(u->animTime * 1.1f), 0.15f * std::sin(u->animTime * 1.1f + 1.7f)};
    if (b.state == BossState::Emerge) {  // rises out of the dark pool, then roars
        sink = 1.0f - 0.55f * Smooth((st - 0.5f) / 1.7f) - 0.3f * Smooth((st - 2.2f) / 0.4f);
        lift = {Smooth((st - 1.6f) / 0.8f), Smooth((st - 1.8f) / 0.8f)};
        core = 0.3f + 0.7f * Smooth((st - 2.0f) / 0.6f);
        shake = st < 2.2f ? 0.25f : 0.4f;
        rate = 30.0f;
        if (beat) {
            bossvfx::Bubbles(fx, u->position, u->radius * 1.2f, 3);
            if (beatNo % 3 == 0) bossvfx::Splash(fx, Add(u->position, Scale(FromAngle(fx.RandomUnit() * kTau), u->radius)), 20.0f, 3);
        }
        if (st - dt < 2.3f && st >= 2.3f) {
            bossvfx::WaterRing(fx, u->position, u->radius, u->radius * 3.0f, 0.8f);
            bossvfx::Splash(fx, u->position, u->radius, 50);
        }
    }
    if (b.move == "slam") {  // the two great arms rise beside the head while tentacles break the surface
        if (windup && since < 0.0f) {
            const float k = Smooth(prep / 0.7f);
            lift = {0.9f * k, 0.9f * k};
            sink = 0.38f;
            core = 0.5f + 0.4f * prep;
            shake = prep > 0.8f ? 0.3f : 0.0f;
            rate = 12.0f;
        } else if (windup || recover) {
            const float relax = recover ? Smooth(st / 0.4f) : 0.0f;
            lift = {-0.3f * (1.0f - relax), -0.3f * (1.0f - relax)};
            sink = 0.5f;
            rate = 24.0f;
        }
    }
    if (b.move == "sweep") {
        const int arm = b.arm;
        if (windup) {
            lift[static_cast<std::size_t>(arm)] = Smooth(prep / 0.7f);
            sink = 0.4f;
            shake = prep > 0.75f ? 0.3f : 0.0f;
            rate = 14.0f;
        } else if (recover) {
            lift[static_cast<std::size_t>(arm)] = -0.4f * (1.0f - Smooth(st / 0.6f));
            rate = 26.0f;
        }
    }
    if (b.move == "ink") {
        if (windup && since < 0.0f) {  // the mantle swells, cheeks full of ink
            breath = Smooth(prep);
            sink = 0.36f;
            shake = prep > 0.7f ? 0.25f : 0.0f;
            rate = 12.0f;
            if (beat && beatNo % 3 == 0) bossvfx::InkCloud(fx, Add(u->position, {0.0f, -20.0f}), 20.0f, 1);
        } else if (windup || recover) {  // spits: a jerk back, ink spraying from the siphon
            breath = 0.0f;
            sink = 0.42f;
            crouch = recover ? 0.0f : 0.2f;
            rate = 30.0f;
        }
    }
    if (b.move == "whirlpool") {  // sinks low and turns the water; the runes burn
        if (windup) {
            sink = 0.62f;
            core = 0.6f + 0.4f * prep;
            lift = {0.4f * std::sin(st * 6.0f), 0.4f * std::sin(st * 6.0f + kPi)};
            shake = 0.2f;
            if (beat && beatNo % 2 == 0) bossvfx::Bubbles(fx, b.orbit, m != nullptr ? m->radius * 0.6f : 200.0f, 2);
        }
    }
    if (b.move == "geysers" && windup) {
        sink = 0.55f;
        core = 0.5f + 0.5f * prep;
        shake = 0.3f;
    }
    if (b.move == "tsunami") {
        if (windup && since < 0.0f) {  // rears tall out of the pool, arms high
            const float k = Smooth(prep / 0.8f);
            sink = Lerp(0.45f, 0.12f, k);
            lift = {1.0f * k, 1.0f * k};
            core = 0.5f + 0.5f * prep;
            shake = 0.3f * prep;
            rate = 10.0f;
        } else if (windup || recover) {  // ...and crashes down to send the wall out
            const float relax = recover ? Smooth((st - 0.3f) / 0.8f) : 0.0f;
            sink = Lerp(0.66f, 0.45f, relax);
            lift = {-0.4f * (1.0f - relax), -0.4f * (1.0f - relax)};
            rate = 24.0f;
        }
    }
    if (b.move == "roar" && recover) {
        const float k = std::sin(Clamp(st / 1.2f, 0.0f, 1.0f) * kPi);
        sink = 0.45f - 0.25f * k;
        lift = {k, k};
        core = 0.5f + 0.5f * k;
        shake = 0.5f * k;
    }
    if (b.state == BossState::Stagger) {  // SURFACED: the whole head out of the water, slumped and dazed
        sink = 0.02f + 0.02f * std::sin(st * 3.0f);
        crouch = 0.6f;
        lift = {-0.5f, -0.5f};
        core = 0.2f + 0.1f * std::sin(st * 6.0f);
        rate = 8.0f;
        if (beat && beatNo % 3 == 0) bossvfx::Splash(fx, Add(u->position, {fx.RandomUnit() * u->radius * 1.6f - u->radius * 0.8f, -40.0f}), 14.0f, 2, kPi * 0.5f, 0.5f);
    }
    if (p.flinch > 0.05f) shake = std::max(shake, 0.3f * p.flinch);
    // Eyes follow the target; while dazed they roll.
    const Vector2 to = Sub(Target(*u, ctx), u->position);
    const float look = b.state == BossState::Stagger ? std::sin(st * 2.0f) * 0.8f : Clamp(to.x / 600.0f, -1.0f, 1.0f);
    p.head = Ease(p.head, look, 5.0f, dt);
    p.headReach = Ease(p.headReach, b.state == BossState::Stagger ? 0.0f : Clamp(to.y / 600.0f, -1.0f, 1.0f), 5.0f, dt);
    for (std::size_t i = 0; i < 2; ++i) p.armLift[i] = Ease(p.armLift[i], lift[i], rate, dt);
    p.sink = b.state == BossState::Emerge ? sink : Ease(p.sink, sink, rate, dt);
    p.core = Ease(p.core, b.enraged ? std::max(core, 0.7f) : core, 6.0f, dt);
    p.breath = Ease(p.breath, breath, breath > p.breath ? 8.0f : 30.0f, dt);
    p.crouch = Ease(p.crouch, crouch, 8.0f, dt);
    p.shake = Ease(p.shake, shake, 14.0f, dt);
    // The pool is never still: bubbles rise round the head.
    if (beat && beatNo % 5 == 0) bossvfx::Bubbles(fx, Add(u->position, {fx.RandomUnit() * u->radius * 2.0f - u->radius, 10.0f}), 30.0f, 1);
}

}  // namespace elymon
