// Phase 4G: the minds of the Verdant Forest bosses.
//   Brambleback     giant thorn boar: charges along a lane and leaves brambles behind, gores, raises a ring of
//                   thorns with one gap, sprays quills when enraged. A charge into a wall dazes it.
//   Ancient Treant  giant guardian: fist slams, arm sweeps, root lines, thrown logs, grasping roots, root rings
//                   and (last phase) the forest's fury. Breaking its three resin nodes bares its heart.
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
constexpr Color kSpirit{140, 255, 110, 255};
constexpr float kShotReach = 1000.0f;

float Ease(float current, float target, float rate, float dt) { return Lerp(current, target, ExpSmoothing(rate, dt)); }

// Where each Treant arm rests: the fist sits ahead of and outside the shoulder (art radii, boss space).
Vector2 RestFist(int arm) { return {0.80f, arm == 0 ? -1.28f : 1.28f}; }
}  // namespace

// ---------------------------------------------------------------------------------------------
// Shared
// ---------------------------------------------------------------------------------------------
Vector2 BossBrain::Target(const Unit& u, const Ctx& ctx) {
    const Vector2 p = ctx.player->Position();
    if (ctx.pet == nullptr || ctx.pet->IsKnockedOut()) return p;
    const float dPlayer = Distance(p, u.position);
    const float dPet = Distance(ctx.pet->position, u.position);
    return (ctx.playerProtected || dPet + 170.0f < dPlayer) ? ctx.pet->position : p;
}

void BossBrain::Turn(Unit& u, Vector2 to, float rate, float dt) {
    const Vector2 d = Sub(to, u.position);
    if (LengthSq(d) < 1.0f) return;
    u.facing = LerpAngle(u.facing, std::atan2(d.y, d.x), ExpSmoothing(rate, dt));
}

void BossBrain::Walk(Boss& b, Unit& u, Vector2 to, float speed, float turn, float dt, const Ctx& ctx) {
    const Vector2 d = Sub(to, u.position);
    if (LengthSq(d) < 16.0f || !u.status.CanMove()) {
        u.velocity = Scale(u.velocity, std::exp(-8.0f * dt));
        return;
    }
    const Terrain& t = ctx.world->GetTerrain();
    const float base = std::atan2(d.y, d.x);
    static constexpr float kOffsets[7] = {0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.6f, -1.6f};
    float best = -1e9f;
    Vector2 dir = FromAngle(base);
    for (float off : kOffsets) {
        const Vector2 f = FromAngle(base + off);
        const Vector2 ahead = Add(u.position, Scale(f, u.radius + 60.0f));
        const float free = u.aquatic ? t.SeaFree(ahead) + u.radius * 0.5f : t.MoveFree(ahead);
        const float score = std::cos(off) * 1.2f + Clamp((free - u.radius) / 80.0f, -3.0f, 0.3f);
        if (score > best) {
            best = score;
            dir = f;
        }
    }
    u.velocity = Lerp(u.velocity, Scale(dir, speed * u.status.MoveMultiplier()), ExpSmoothing(5.0f, dt));
    u.position = Add(u.position, Scale(u.velocity, dt));
    Turn(u, Add(u.position, dir), turn, dt);
    b.pose.walk += Length(u.velocity) * dt * 0.02f;
}

BossStrike& BossBrain::Strike(BossSystem& s, int slot, StrikeShape shape, StrikeLook look, Vector2 at, float delay, float damage) {
    BossStrike k;
    k.shape = shape;
    k.look = look;
    k.position = at;
    k.delay = k.delayTotal = delay;
    k.damage = damage;
    k.boss = slot;
    k.seed = s.Rand(0.0f, 100.0f);
    // The running move's element rides on every strike it makes (bosses.json poison / stun / frost / bind).
    if (slot >= 0 && slot < static_cast<int>(s.bosses_.size())) {
        const Boss& owner = s.bosses_[static_cast<std::size_t>(slot)];
        const BossDef* d = s.DefOf(owner);
        const BossMove* m = d != nullptr ? d->Move(owner.move == "burrow_land" ? std::string("burrow") : owner.move) : nullptr;
        if (m != nullptr) {
            k.poison = m->poison;
            k.stun = m->stun;
            k.frost = m->frost;
            k.root = m->bind;
            k.burn = m->burn;
        }
    }
    s.strikes_.push_back(k);
    return s.strikes_.back();
}

void BossBrain::StartCooldown(Boss& b, const BossDef& d, const std::string& move, float scale) {
    for (std::size_t i = 0; i < d.moves.size() && i < b.cooldowns.size(); ++i) {
        if (d.moves[i].id == move) b.cooldowns[i] = d.moves[i].cooldown * scale;
    }
    b.lastMove = move;
}

std::string BossBrain::Pick(BossSystem& s, Boss& b, std::initializer_list<const char*> moves, float distance) {
    const BossDef& d = *s.DefOf(b);
    if (!s.forced_.empty() && d.Move(s.forced_) != nullptr) {
        const std::string forced = s.forced_;
        s.forced_.clear();
        return forced;
    }
    std::vector<std::string> ready;
    for (const char* id : moves) {
        for (std::size_t i = 0; i < d.moves.size(); ++i) {
            if (d.moves[i].id != id || b.cooldowns[i] > 0.0f || distance > d.moves[i].range) continue;
            ready.push_back(id);
            if (b.lastMove != id) ready.push_back(id);  // prefers something new
        }
    }
    if (ready.empty()) return {};
    return ready[static_cast<std::size_t>(s.Rand(0.0f, 0.999f) * static_cast<float>(ready.size()))];
}

void BossBrain::Think(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    if (d.tier == BossTier::Celestial) Celestial(s, b, slot, dt, ctx, report);
    else if (d.id == "ancient_treant") Treant(s, b, slot, dt, ctx, report);
    else if (d.id == "rimefang") Rimefang(s, b, slot, dt, ctx, report);
    else if (d.id == "frostwing_dragon") Frostwing(s, b, slot, dt, ctx, report);
    else if (d.id == "duskweaver") Duskweaver(s, b, slot, dt, ctx, report);
    else if (d.id == "mycelium_king") MyceliumKing(s, b, slot, dt, ctx, report);
    else if (d.biome == Biome::GoldenDunes) Dunes(s, b, slot, dt, ctx, report);
    else if (d.biome == Biome::AzureCoast) Coast(s, b, slot, dt, ctx, report);
    else if (d.biome == Biome::InfernoHighlands) Inferno(s, b, slot, dt, ctx, report);
    else Brambleback(s, b, slot, dt, ctx, report);
}

// ---------------------------------------------------------------------------------------------
// Brambleback
// ---------------------------------------------------------------------------------------------
void BossBrain::BeginBoarMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move(move);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const float quick = b.enraged ? 0.82f : 1.0f;
    const float windup = m.windup * quick;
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
    if (move == "charge") {
        BossStrike& k = Strike(s, slot, StrikeShape::Lane, StrikeLook::Charge, u.position, windup, 0.0f);
        k.angle = u.facing;
        k.length = m.range + u.radius;
        k.half = m.width;
        fx.Sound("boss/boar_roar", u.position, 5, 0.9f, 0.4f);
        bossvfx::Dust(fx, Sub(u.position, Scale(b.dir, u.radius)), 50.0f, 8);
    } else if (move == "gore") {
        BossStrike& k = Strike(s, slot, StrikeShape::Cone, StrikeLook::Gore, u.position, windup, m.damage);
        k.angle = u.facing;
        k.spread = m.spread * kDegToRad;
        k.radius = m.range;
        k.push = 520.0f;
        fx.Sound("boss/snort", u.position, 4, 0.9f);
    } else if (move == "thorns") {
        // Thorns burst up in a ring around the target with one gap to slip through.
        const float gap = s.Rand(0.0f, kTau);
        const int n = std::max(4, m.count) + 1;
        const float ring = 190.0f;
        for (int i = 1; i < n; ++i) {
            const Vector2 at = Add(target, Scale(FromAngle(gap + kTau * static_cast<float>(i) / static_cast<float>(n)), ring));
            if (ctx.world->GetTerrain().MoveFree(at) < 10.0f) continue;
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::RootSpike, at, windup + 0.03f * static_cast<float>(i), m.damage);
            k.radius = m.radius;
            k.patch = m.radius;
            k.linger = 1.1f;
            k.push = 160.0f;
        }
        fx.Sound("boss/stomp", u.position, 4, 1.0f);
        bossvfx::Dust(fx, u.position, u.radius, 16);
    } else if (move == "quills") {
        fx.Sound("boss/boar_roar", u.position, 5, 0.8f, 0.4f);
    }
}

void BossBrain::BoarCharge(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move("charge");
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const float step = m.speed * (b.enraged ? 1.12f : 1.0f) * dt;
    u.position = Add(u.position, Scale(b.dir, step));
    u.velocity = Scale(b.dir, m.speed);
    u.facing = std::atan2(b.dir.y, b.dir.x);
    b.travelled += step;
    b.pose.walk += step * 0.02f;
    b.dropTimer += step;
    if (b.dropTimer > 135.0f) {  // brambles grow in its tracks and cut the arena
        b.dropTimer = 0.0f;
        const BossMove* br = d.Move("bramble");
        if (br != nullptr) s.AddPatch(slot, Sub(u.position, Scale(b.dir, u.radius * 0.9f)), br->radius);
        bossvfx::Dust(fx, Sub(u.position, Scale(b.dir, u.radius)), 60.0f, 8);
        bossvfx::Leaves(fx, u.position, 40.0f, 4, u.facing + kPi, 1.4f);
        fx.Sound("boss/hooves", u.position, 4, 0.9f, 0.08f);
        fx.Shake(0.1f);
    }
    const Vector2 front = Add(u.position, Scale(b.dir, u.radius * 0.7f));
    const float reach = u.radius * 0.85f;
    if (!b.hitPlayer && Distance(front, ctx.player->Position()) < reach + ctx.player->Radius() * 0.7f) {
        b.hitPlayer = s.HitPlayer(d, Sub(u.position, Scale(b.dir, 60.0f)), m.damage, 760.0f, 0.0f, ctx, report);
        fx.Sound("boss/gore", u.position, 5, 1.0f, 0.05f);
    }
    if (!b.hitPet && ctx.pet != nullptr && Distance(front, ctx.pet->position) < reach + ctx.pet->Radius() * 0.6f) {
        b.hitPet = s.HitPet(Sub(u.position, Scale(b.dir, 60.0f)), m.damage, 620.0f, 0.0f, ctx);
    }
    // Running into water's edge, the border or a big tree / rock stuns it: the player's counter window.
    bool wall = ctx.world->GetTerrain().MoveFree(Add(u.position, Scale(b.dir, u.radius * 0.9f))) < 8.0f;
    std::vector<int> near;
    ctx.world->QueryColliders(front, u.radius * 0.5f, near);
    for (int id : near) {
        const WorldProp& p = ctx.world->Props()[static_cast<std::size_t>(id)];
        if (p.active && p.colliderRadius >= 24.0f && Distance(p.position, front) < p.colliderRadius + u.radius * 0.45f) wall = true;
    }
    for (Building& bd : ctx.world->Buildings()) {
        if (bd.hp <= 0 || Distance(bd.position, front) > ctx.world->BuildingSpecOf(bd.kind).radius + u.radius * 0.6f) continue;
        s.HitBuildings(front, u.radius * 0.6f, m.damage, ctx);
        wall = true;
    }
    if (wall && b.travelled > 60.0f) {
        u.velocity = {0.0f, 0.0f};
        s.SetState(b, BossState::Stagger, 2.6f);
        b.move.clear();
        StartCooldown(b, d, "charge", 1.0f);
        bossvfx::Slam(fx, front, 130.0f);
        bossvfx::Splinters(fx, front, 18, 400.0f);
        bossvfx::Leaves(fx, front, 60.0f, 26);
        fx.Sound("boss/slam", front, 5, 1.0f);
        fx.Sound("boss/boar_hurt", u.position, 5, 0.9f);
        fx.Text({u.position.x, u.position.y - u.radius - 60.0f}, "DAZED!", Color{255, 224, 120, 255}, 34.0f, 1.8f);
        report.events.push_back({BossSystem::Event::Kind::Exposed, b.def, 0});
        return;
    }
    if (b.travelled >= m.range) {
        u.velocity = Scale(b.dir, m.speed * 0.25f);
        // Enraged: turns and charges a second time.
        if (b.enraged && b.step == 0) {
            b.step = 1;
            BeginBoarMove(s, b, slot, "charge", ctx);
            return;
        }
        b.step = 0;
        s.SetState(b, BossState::Recover, m.recover);
        StartCooldown(b, d, "charge", b.enraged ? 0.75f : 1.0f);
        b.move.clear();
    }
}

void BossBrain::Brambleback(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const Vector2 player = ctx.player->Position();
    const float clock = ctx.units->Clock();
    const bool hurt = clock - std::max(u.lastPetTouch, u.lastPlayerHit) < 0.5f;

    if (b.engaged) {
        const bool far = Distance(u.position, b.home) > d.leash || Distance(player, u.position) > 1250.0f;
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
            s.SetState(b, BossState::Recover, 1.5f);
            b.move = "roar";
            bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
            bossvfx::Leaves(fx, u.position, u.radius, 30);
            fx.Sound("boss/boar_roar", u.position, 5, 1.0f);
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
                b.aim = Add(b.home, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(0.0f, 260.0f)));
            }
            if (Distance(u.position, b.aim) > 60.0f && b.idleTimer > 1.5f) Walk(b, u, b.aim, d.speed * 0.4f, 2.0f, dt, ctx);
            else u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            u.status.Remove(StatusType::Knockback);
            const bool seen = !ctx.playerProtected && Distance(player, u.position) < d.detect;
            if (seen || hurt) {
                b.engaged = true;
                b.outside = 0.0f;
                s.SetState(b, BossState::Recover, 1.3f);
                b.move = "roar";
                Turn(u, player, 100.0f, 1.0f);
                bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
                bossvfx::Leaves(fx, u.position, u.radius, 18);
                fx.Sound("boss/boar_roar", u.position, 5, 1.0f);
                report.events.push_back({BossSystem::Event::Kind::Engaged, b.def, 0});
            }
            break;
        }
        case BossState::Hunt: {
            const Vector2 target = Target(u, ctx);
            const float dist = Distance(target, u.position);
            if (b.moveLag <= 0.0f) {
                std::string move = dist < 250.0f ? Pick(s, b, {"gore", "thorns", "quills"}, dist) : Pick(s, b, {"charge", "thorns", "quills"}, dist);
                if (move == "quills" && !b.enraged) move.clear();  // only when enraged
                if (!move.empty()) {
                    BeginBoarMove(s, b, slot, move, ctx);
                    break;
                }
            }
            if (dist > 190.0f) Walk(b, u, target, d.speed * (b.enraged ? 1.2f : 1.0f), 4.0f, dt, ctx);
            else {
                u.velocity = Scale(u.velocity, std::exp(-8.0f * dt));
                Turn(u, target, 4.0f, dt);
            }
            break;
        }
        case BossState::Windup: {
            u.velocity = Scale(u.velocity, std::exp(-10.0f * dt));
            if (b.move == "charge" && b.stateTime < b.stateLength) {
                // Paws the ground and backs up a little before launching itself.
                u.position = Sub(u.position, Scale(b.dir, 26.0f * dt));
                b.dropTimer += dt;
                if (b.dropTimer > 0.22f) {
                    b.dropTimer = 0.0f;
                    bossvfx::Dust(fx, Sub(u.position, Scale(b.dir, u.radius * 0.8f)), 40.0f, 3);
                }
            }
            if (b.stateTime < b.stateLength) break;
            const BossMove& m = *d.Move(b.move);
            if (b.move == "charge") {
                b.dropTimer = 0.0f;
                s.SetState(b, BossState::Act, 3.0f);
                fx.Sound("boss/charge", u.position, 5, 1.0f);
                break;
            }
            if (b.move == "quills") {
                const int n = std::max(6, m.count);
                for (int i = 0; i < n; ++i) {
                    const float a = u.facing + kTau * (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
                    BossShot q;
                    q.look = BossShot::Look::Quill;
                    q.position = Add(u.position, Scale(FromAngle(a), u.radius * 0.7f));
                    q.velocity = Scale(FromAngle(a), m.speed);
                    q.life = m.range / m.speed;
                    q.radius = m.radius;
                    q.damage = m.damage;
                    q.boss = slot;
                    s.shots_.push_back(q);
                }
                bossvfx::Leaves(fx, u.position, u.radius, 24);
                fx.Sound("boss/quills", u.position, 5, 1.0f);
                fx.Shake(0.25f);
            }
            u.attackAnim = 1.0f;
            s.SetState(b, BossState::Recover, m.recover);
            StartCooldown(b, d, b.move, b.enraged ? 0.8f : 1.0f);
            break;
        }
        case BossState::Act: BoarCharge(s, b, slot, dt, ctx, report); break;
        case BossState::Recover:
        case BossState::Stagger:
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            if (b.stateTime >= b.stateLength) {
                b.move.clear();
                b.moveLag = b.enraged ? 0.25f : 0.5f;
                s.SetState(b, BossState::Hunt, 0.0f);
            }
            break;
        case BossState::Return: {
            b.engaged = false;
            u.hp = std::min(u.maxHp, u.hp + u.maxHp * 0.25f * dt);
            if (Distance(u.position, b.home) > 70.0f && b.stateTime < 12.0f) {
                Walk(b, u, b.home, d.speed * 2.2f, 5.0f, dt, ctx);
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
// Ancient Treant
// ---------------------------------------------------------------------------------------------
void BossBrain::BeginTreantMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move(move);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const float quick = b.phase >= 3 ? 0.8f : b.phase == 2 ? 0.9f : 1.0f;
    const float windup = m.windup * quick;
    const Vector2 target = Target(u, ctx);
    b.move = move;
    b.aim = target;
    b.dir = Normalize(Sub(target, u.position));
    if (LengthSq(b.dir) < 0.1f) b.dir = FromAngle(u.facing);
    const float angle = std::atan2(b.dir.y, b.dir.x);
    const float rel = b.dir.x * -std::sin(u.facing) + b.dir.y * std::cos(u.facing);
    b.arm = rel < 0.0f ? 0 : 1;
    s.SetState(b, BossState::Windup, windup);
    fx.Sound("boss/creak", u.position, 4, 0.9f, 0.3f);

    if (move == "slam") {
        // The fist comes down where the target stands (no farther than its arm reaches).
        const float reach = d.artRadius * 2.6f;
        const Vector2 at = Add(u.position, Scale(b.dir, Clamp(Distance(target, u.position), u.radius + 60.0f, reach)));
        b.aim = at;
        BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Slam, at, windup, m.damage);
        k.radius = m.radius;
        k.push = 560.0f;
    } else if (move == "sweep") {
        BossStrike& k = Strike(s, slot, StrikeShape::Cone, StrikeLook::Gore, u.position, windup, m.damage);
        k.angle = angle;
        k.spread = m.spread * kDegToRad;
        k.radius = m.range;
        k.push = 720.0f;
    } else if (move == "roots") {
        // Lanes of roots race outwards; the telegraph shows the lane, the spikes follow one after another.
        const int lanes = b.phase >= 2 ? m.count + 2 : m.count;
        const int group = s.nextGroup_++;
        for (int i = 0; i < lanes; ++i) {
            const float a = angle + (static_cast<float>(i) - static_cast<float>(lanes - 1) * 0.5f) * 0.42f;
            BossStrike& lane = Strike(s, slot, StrikeShape::Lane, StrikeLook::RootLine, u.position, windup, 0.0f);
            lane.angle = a;
            lane.length = m.range * 0.86f;
            lane.half = m.width;
            for (float dist = u.radius + 40.0f; dist < m.range * 0.86f; dist += m.width * 1.3f) {
                const Vector2 at = Add(u.position, Scale(FromAngle(a), dist));
                if (ctx.world->GetTerrain().MoveFree(at) < 5.0f) break;
                BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::RootSpike, at, windup + (dist - u.radius) / 1500.0f, m.damage);
                k.radius = m.width;
                k.quiet = true;
                k.linger = 0.8f;
                k.push = 200.0f;
                k.group = group;
            }
        }
    } else if (move == "grasp") {
        const int n = b.phase >= 3 ? 3 : b.phase >= 2 ? 2 : 1;
        for (int i = 0; i < n; ++i) {
            const Vector2 at = i == 0 ? target : Add(target, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(150.0f, 260.0f)));
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Grasp, at, windup + 0.12f * static_cast<float>(i), m.damage);
            k.radius = m.radius;
            k.root = m.root;
            k.linger = m.root;
        }
        fx.Sound("boss/rumble", target, 4, 0.9f, 0.2f);
    } else if (move == "ring") {
        // Rings of roots roll outwards (phase 3: inwards); step through once a ring has burst.
        const int n = m.count + (b.phase >= 3 ? 1 : 0);
        for (int i = 0; i < n; ++i) {
            const int order = b.phase >= 3 ? n - 1 - i : i;
            BossStrike& k = Strike(s, slot, StrikeShape::Ring, StrikeLook::RootRing, u.position, windup + 0.62f * static_cast<float>(order), m.damage);
            k.inner = u.radius + 20.0f + m.width * static_cast<float>(i);
            k.radius = k.inner + m.width;
            k.linger = 0.55f;
        }
        fx.Sound("boss/treant_roar", u.position, 5, 0.9f, 0.5f);
    } else if (move == "logs") {
        const int n = m.count + (b.phase >= 3 ? 2 : b.phase >= 2 ? 1 : 0);
        for (int i = 0; i < n; ++i) {
            const Vector2 lead = i == 0 ? Vector2{0.0f, 0.0f} : Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(120.0f, 270.0f));
            const Vector2 at = Add(target, lead);
            const float flight = 0.8f + 0.2f * static_cast<float>(i);
            BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::Log, at, windup + flight, m.damage);
            k.radius = m.radius;
            k.push = 420.0f;
            k.bound = true;
            BossShot log;
            log.look = BossShot::Look::Log;
            log.from = log.position = Add(u.position, Scale(b.dir, u.radius));
            log.to = at;
            log.age = -windup;  // leaves the hands when the wind-up ends
            log.life = flight;
            log.radius = m.radius * 0.6f;
            log.spin = s.Rand(-5.0f, 5.0f);
            log.boss = slot;
            s.shots_.push_back(log);
        }
        b.arm = 2;
    } else if (move == "fury") {
        bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
        fx.Sound("boss/treant_roar", u.position, 5, 1.0f, 0.5f);
        b.arm = 2;
        b.step = 0;
        b.dropTimer = 0.0f;
    }
}

// The moment a wind-up ends.
void BossBrain::TreantRelease(BossSystem& s, Boss& b, int slot, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const BossMove& m = *d.Move(b.move);
    Unit& u = *ctx.units->Get(b.unit);
    u.attackAnim = 1.0f;
    if (b.move == "fury") {
        s.SetState(b, BossState::Act, 3.6f);
        return;
    }
    if (b.move == "slam" && b.phase >= 2 && b.step < b.phase - 1) {
        // Later phases: the other fist follows at once (two, then three slams).
        const int next = b.step + 1;
        BeginTreantMove(s, b, slot, "slam", ctx);
        b.step = next;
        b.stateLength *= 0.72f;
        b.arm = next % 2 == 0 ? b.arm : 1 - b.arm;
        if (!s.strikes_.empty() && s.strikes_.back().look == StrikeLook::Slam) {
            s.strikes_.back().delay *= 0.72f;
            s.strikes_.back().delayTotal *= 0.72f;
        }
        return;
    }
    b.step = 0;
    s.SetState(b, BossState::Recover, m.recover * (b.phase >= 3 ? 0.85f : 1.0f));
    StartCooldown(b, d, b.move, b.phase >= 3 ? 0.75f : b.phase == 2 ? 0.88f : 1.0f);
}

void BossBrain::Treant(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    EffectsSystem& fx = *ctx.effects;
    const Vector2 player = ctx.player->Position();

    if (b.state != BossState::Emerge) {
        // Leaving the arena for long sends the guardian back to sleep.
        b.outside = Distance(player, b.home) > s.ArenaRadius() + 120.0f ? b.outside + dt : 0.0f;
        if (b.outside > s.db_->Rules().leaveSeconds) {
            s.Withdraw(b, ctx, report);
            return;
        }
        const int want = u.hp < u.maxHp * d.enrageAt ? 3 : u.hp < u.maxHp * 0.66f ? 2 : 1;
        if (want > b.phase && (b.state == BossState::Hunt || b.state == BossState::Recover)) {
            b.phase = want;
            b.enraged = want >= 3;
            s.CancelStrikes(slot);
            s.SetState(b, BossState::Recover, 2.0f);
            b.move = "roar";
            b.step = 0;
            bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
            bossvfx::Leaves(fx, u.position, u.radius, 50);
            bossvfx::Motes(fx, u.position, u.radius * 1.6f, 30, kSpirit);
            fx.Sound("boss/treant_roar", u.position, 5, 1.0f);
            report.events.push_back({BossSystem::Event::Kind::Phase, b.def, want});
        }
    }

    switch (b.state) {
        case BossState::Idle:
        case BossState::Return: s.SetState(b, BossState::Hunt, 0.0f); break;
        case BossState::Dying: break;
        case BossState::Emerge: {
            // The ground swells, roots burst out, then the giant rises and roars.
            b.dropTimer += dt;
            if (b.dropTimer > 0.16f && b.stateTime < 2.5f) {
                b.dropTimer = 0.0f;
                const Vector2 at = Add(u.position, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(20.0f, u.radius * 1.3f)));
                bossvfx::SpikesRise(fx, at, 60.0f, false);
                bossvfx::Leaves(fx, at, 40.0f, 4);
                fx.Shake(0.12f);
            }
            if (b.step == 0 && b.stateTime > 2.5f) {
                b.step = 1;
                bossvfx::Roar(fx, u.position, u.radius, bossvfx::BossRamp(d.id));
                bossvfx::Leaves(fx, u.position, u.radius, 60);
                bossvfx::Motes(fx, u.position, u.radius * 1.5f, 40, kSpirit);
                bossvfx::Slam(fx, u.position, u.radius * 1.8f);
                fx.Sound("boss/treant_roar", u.position, 5, 1.0f);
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
                std::string move;
                const bool close = dist < 440.0f;
                if (b.phase >= 3) {
                    move = close ? Pick(s, b, {"slam", "sweep", "grasp", "ring", "fury"}, dist) : Pick(s, b, {"logs", "roots", "grasp", "ring", "fury"}, dist);
                } else if (b.phase == 2) {
                    move = close ? Pick(s, b, {"slam", "sweep", "grasp", "ring"}, dist) : Pick(s, b, {"logs", "roots", "grasp", "ring"}, dist);
                } else {
                    move = close ? Pick(s, b, {"slam", "sweep", "roots"}, dist) : Pick(s, b, {"logs", "roots", "slam"}, dist);
                }
                if (!move.empty()) {
                    b.step = 0;
                    BeginTreantMove(s, b, slot, move, ctx);
                    break;
                }
            }
            // Wades after its target, never far from the heart of the clearing.
            Turn(u, target, 1.7f, dt);
            if (dist > 330.0f && Distance(u.position, b.home) < s.ArenaRadius() * 0.45f) Walk(b, u, target, d.speed, 1.7f, dt, ctx);
            else if (Distance(u.position, b.home) >= s.ArenaRadius() * 0.45f) Walk(b, u, b.home, d.speed, 0.6f, dt, ctx);
            else u.velocity = Scale(u.velocity, std::exp(-4.0f * dt));
            break;
        }
        case BossState::Windup: {
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
            if (b.move == "slam" || b.move == "sweep" || b.move == "logs") {
                if (t < 0.7f) Turn(u, b.move == "slam" ? b.aim : Add(u.position, b.dir), 2.6f, dt);
            }
            if (b.stateTime >= b.stateLength) TreantRelease(s, b, slot, ctx);
            break;
        }
        case BossState::Act: {  // fury: three leaf rings while roots grasp around the target
            const BossMove& m = *d.Move("fury");
            b.dropTimer -= dt;
            u.facing += dt * 0.5f;
            if (b.dropTimer <= 0.0f && b.step < 5) {
                b.dropTimer = 0.66f;
                const int n = std::max(8, m.count);
                for (int i = 0; i < n; ++i) {
                    const float a = kTau * (static_cast<float>(i) + 0.5f * static_cast<float>(b.step % 2)) / static_cast<float>(n);
                    BossShot leaf;
                    leaf.look = BossShot::Look::Leaf;
                    leaf.position = Add(u.position, Scale(FromAngle(a), u.radius * 0.8f));
                    leaf.velocity = Scale(FromAngle(a), m.speed);
                    leaf.life = m.range / m.speed;
                    leaf.radius = m.radius;
                    leaf.damage = m.damage;
                    leaf.spin = 7.0f;
                    leaf.boss = slot;
                    s.shots_.push_back(leaf);
                }
                const BossMove* grasp = d.Move("grasp");
                if (grasp != nullptr && b.step % 2 == 0) {
                    BossStrike& k = Strike(s, slot, StrikeShape::Circle, StrikeLook::RootSpike, Target(u, ctx), 1.0f, grasp->damage);
                    k.radius = grasp->radius * 0.9f;
                    k.linger = 0.9f;
                }
                ++b.step;
                bossvfx::Leaves(fx, u.position, u.radius, 18);
                fx.Sound("boss/quills", u.position, 5, 0.9f);
                fx.Shake(0.2f);
            }
            if (b.stateTime >= b.stateLength) {
                b.step = 0;
                s.SetState(b, BossState::Recover, m.recover);  // spent: a long opening
                StartCooldown(b, d, "fury", 1.0f);
            }
            break;
        }
        case BossState::Recover:
            u.velocity = Scale(u.velocity, std::exp(-6.0f * dt));
            if (b.stateTime >= b.stateLength) {
                b.move.clear();
                b.moveLag = b.phase >= 3 ? 0.25f : b.phase == 2 ? 0.4f : 0.6f;
                s.SetState(b, BossState::Hunt, 0.0f);
            }
            break;
        case BossState::Stagger:  // heart exposed; the node timer (BossSystem) ends it
            u.velocity = {0.0f, 0.0f};
            b.dropTimer += dt;
            if (b.dropTimer > 0.12f) {
                b.dropTimer = 0.0f;
                bossvfx::Motes(fx, u.position, u.radius * 0.5f, 2, kSpirit);
            }
            break;
    }
}

// ---------------------------------------------------------------------------------------------
// Pose and death
// ---------------------------------------------------------------------------------------------
void BossBrain::Pose(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    if (d.tier == BossTier::Celestial) {
        CelestialPose(s, b, dt, ctx);
        return;
    }
    if (d.biome == Biome::FrozenTundra) {
        TundraPose(s, b, dt, ctx);
        return;
    }
    if (d.biome == Biome::GoldenDunes) {
        DunesPose(s, b, dt, ctx);
        return;
    }
    if (d.biome == Biome::InfernoHighlands) {
        InfernoPose(s, b, dt, ctx);
        return;
    }
    if (d.biome == Biome::AzureCoast) {
        CoastPose(s, b, dt, ctx);
        return;
    }
    if (d.biome == Biome::ShadowWoods) {
        ShadowPose(s, b, dt, ctx);
        return;
    }
    const Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    BossPose& p = b.pose;
    const float t = Clamp(b.stateTime / std::max(0.01f, b.stateLength), 0.0f, 1.0f);
    const bool windup = b.state == BossState::Windup;
    const bool recover = b.state == BossState::Recover;
    p.moving = Ease(p.moving, Clamp(Length(u->velocity) / std::max(40.0f, d.speed), 0.0f, 1.5f), 7.0f, dt);
    p.roar = Ease(p.roar, b.move == "roar" || (b.state == BossState::Emerge && b.stateTime > 2.5f) ? 1.0f : 0.0f, 9.0f, dt);
    p.shake = Ease(p.shake, windup ? t * t : (p.roar > 0.3f ? 0.5f : 0.0f), 14.0f, dt);

    if (d.tier == BossTier::Sub) {
        float crouch = 0.0f, reach = 0.0f, head = 0.0f, lean = 0.0f;
        if (windup) crouch = 0.5f + 0.5f * t;
        if (b.state == BossState::Act) reach = 0.16f;
        if (windup && b.move == "gore") {
            head = -0.7f * t;
            reach = -0.1f * t;
        }
        if (recover && b.move == "gore") {
            head = b.stateTime < 0.18f ? 0.9f : 0.35f;
            lean = 0.16f;
            reach = 0.12f;
        }
        if (windup && b.move == "thorns") reach = 0.12f * std::sin(t * 18.0f);
        if (b.state == BossState::Stagger) {
            crouch = 0.7f;
            head = 0.35f * std::sin(b.stateTime * 5.0f);
        }
        if (b.state == BossState::Hunt || b.state == BossState::Idle) {
            const Vector2 to = Sub(ctx.player->Position(), u->position);
            float a = std::atan2(to.y, to.x) - u->facing;
            a = std::atan2(std::sin(a), std::cos(a));
            head = b.state == BossState::Idle ? 0.25f * std::sin(u->animTime * 0.7f) : Clamp(a, -0.5f, 0.5f);
        }
        p.crouch = Ease(p.crouch, crouch, 9.0f, dt);
        p.headReach = Ease(p.headReach, reach + 0.1f * p.roar, 14.0f, dt);
        p.head = Ease(p.head, head, recover ? 24.0f : 9.0f, dt);
        p.lean = Ease(p.lean, lean, 14.0f, dt);
        p.core = Ease(p.core, b.enraged ? 1.0f : 0.45f + 0.2f * std::sin(u->animTime * 2.0f) + (windup ? 0.4f : 0.0f), 6.0f, dt);
        return;
    }

    // Ancient Treant.
    std::array<float, 2> angle{0.0f, 0.0f}, reach{0.0f, 0.0f}, lift{0.0f, 0.0f};
    float rate = 7.0f;
    float lean = 0.0f;
    float crouch = 0.0f;
    const float breathe = std::sin(u->animTime * 1.5f);
    for (int i = 0; i < 2; ++i) {
        angle[static_cast<std::size_t>(i)] = 0.04f * breathe;
        // Arms swing like a slow stride.
        reach[static_cast<std::size_t>(i)] = 0.16f * p.moving * std::sin(p.walk * 3.0f + (i == 0 ? 0.0f : kPi));
    }
    const std::size_t arm = static_cast<std::size_t>(b.arm == 1 ? 1 : 0);
    const float side = arm == 0 ? -1.0f : 1.0f;
    if (b.move == "slam") {
        // Aim the fist: angle from its rest direction to the impact point, and how far to stretch.
        const Vector2 local = Rotate(Sub(b.aim, u->position), -u->facing);
        const Vector2 shoulder = Scale(Vector2{0.03f, side * 0.93f}, d.artRadius);
        const Vector2 rest = Scale(Sub(RestFist(static_cast<int>(arm)), {0.03f, side * 0.93f}), d.artRadius);
        const Vector2 to = Sub(local, shoulder);
        float turn = std::atan2(to.y, to.x) - std::atan2(rest.y, rest.x);
        turn = std::atan2(std::sin(turn), std::cos(turn));
        if (windup) {
            lift[arm] = Clamp(t * 1.6f, 0.0f, 1.0f);
            angle[arm] = turn * t - side * 0.0f;
            reach[arm] = 0.3f * t;
            lean = -side * 0.14f * t;
            if (t > 0.93f) {
                rate = 40.0f;
                lift[arm] = 0.0f;
                reach[arm] = std::max(0.0f, Length(to) / Length(rest) - 1.0f);
            }
        } else if (recover) {
            rate = 34.0f;
            angle[arm] = turn;
            reach[arm] = std::max(0.0f, Length(to) / Length(rest) - 1.0f) * (1.0f - 0.6f * t);
            lean = side * 0.12f * (1.0f - t);
        }
    } else if (b.move == "sweep") {
        if (windup) {
            angle[arm] = side * 1.15f * t;  // drawn far back
            reach[arm] = 0.25f * t;
            lift[arm] = 0.35f * t;
            lean = side * 0.3f * t;
        } else if (recover) {
            rate = 22.0f;
            angle[arm] = -side * 1.7f * (1.0f - t * 0.7f);
            reach[arm] = 0.75f * (1.0f - t);
            lean = -side * 0.34f * (1.0f - t);
        }
    } else if (b.move == "logs") {
        for (std::size_t i = 0; i < 2; ++i) {
            const float sd = i == 0 ? -1.0f : 1.0f;
            if (windup) {
                angle[i] = -sd * 0.5f * t;
                lift[i] = t;
                reach[i] = -0.15f * t;
            } else if (recover) {
                rate = 28.0f;
                angle[i] = -sd * 0.55f * (1.0f - t);
                reach[i] = 0.5f * (1.0f - t);
            }
        }
        crouch = windup ? 0.3f * t : 0.0f;
    } else if (b.move == "roots" || b.move == "grasp" || b.move == "ring" || b.move == "fury") {
        // Both fists are driven into the soil; the forest answers.
        for (std::size_t i = 0; i < 2; ++i) {
            const float sd = i == 0 ? -1.0f : 1.0f;
            if (windup) {
                lift[i] = t < 0.75f ? t * 1.2f : 0.0f;
                angle[i] = -sd * 0.28f * t;
                reach[i] = t > 0.75f ? 0.25f : -0.1f * t;
                if (t > 0.75f) rate = 26.0f;
            } else if (recover || b.state == BossState::Act) {
                angle[i] = -sd * 0.28f + (b.state == BossState::Act ? sd * 0.8f + 0.2f * std::sin(b.stateTime * 9.0f) : 0.0f);
                reach[i] = 0.2f;
                lift[i] = b.state == BossState::Act ? 0.6f : 0.0f;
            }
        }
    } else if (b.move == "roar" || b.state == BossState::Emerge) {
        angle = {-0.55f * p.roar, 0.55f * p.roar};
        lift = {0.5f * p.roar, 0.5f * p.roar};
        reach = {0.1f * p.roar, 0.1f * p.roar};
    }
    if (b.state == BossState::Stagger) {
        angle = {0.45f, -0.45f};
        reach = {-0.22f, -0.22f};
        crouch = 1.0f;
        rate = 5.0f;
    }
    if (b.state == BossState::Dying) {
        angle = {-0.9f, 0.9f};
        reach = {0.1f, 0.1f};
        crouch = 1.0f;
        rate = 2.0f;
    }
    for (std::size_t i = 0; i < 2; ++i) {
        p.armAngle[i] = Ease(p.armAngle[i], angle[i], rate, dt);
        p.armReach[i] = Ease(p.armReach[i], reach[i], rate, dt);
        p.armLift[i] = Ease(p.armLift[i], lift[i], rate, dt);
    }
    p.lean = Ease(p.lean, lean, rate, dt);
    p.crouch = Ease(p.crouch, crouch, 5.0f, dt);
    float a = 0.0f;
    if (b.state == BossState::Hunt || windup) {
        const Vector2 to = Sub(ctx.player->Position(), u->position);
        a = std::atan2(to.y, to.x) - u->facing;
        a = Clamp(std::atan2(std::sin(a), std::cos(a)), -0.7f, 0.7f);
    } else if (b.state == BossState::Stagger) {
        a = 0.16f * std::sin(b.stateTime * 1.6f);
    }
    p.head = Ease(p.head, a, 4.0f, dt);
    p.headReach = Ease(p.headReach, 0.08f * p.roar - 0.12f * p.crouch, 8.0f, dt);
    const float glow = b.exposed > 0.0f ? 1.0f : b.phase >= 3 ? 0.85f : 0.4f + 0.15f * breathe + (windup ? 0.25f * t : 0.0f);
    p.core = Ease(p.core, b.state == BossState::Dying ? 0.0f : glow, b.state == BossState::Dying ? 1.2f : 5.0f, dt);
}

void BossBrain::Dying(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    EffectsSystem& fx = *ctx.effects;
    u->velocity = Scale(u->velocity, std::exp(-5.0f * dt));
    b.dropTimer += dt;
    const bool main = d.tier == BossTier::Main;
    if (d.tier == BossTier::Celestial) {
        CelestialDying(s, b, dt, ctx);
        return;
    }
    if (d.biome == Biome::InfernoHighlands) {
        InfernoDying(s, b, dt, ctx);
        return;
    }
    if (d.biome == Biome::AzureCoast) {  // water pours off it; the Kraken sinks back into the deep in a swirl of ink
        if (b.dropTimer > (main ? 0.15f : 0.2f)) {
            b.dropTimer = 0.0f;
            const Vector2 at = Add(u->position, Scale(FromAngle(s.Rand(0, kTau)), s.Rand(0, u->radius)));
            bossvfx::Splash(fx, at, 40.0f, main ? 8 : 5);
            if (main) bossvfx::InkCloud(fx, at, 50.0f, 3);
            bossvfx::Bubbles(fx, at, 40.0f, 4);
        }
        if (b.step != 99 && b.stateTime > b.stateLength - 0.5f) {
            b.step = 99;
            bossvfx::WaterRing(fx, u->position, u->radius * 0.4f, u->radius * (main ? 3.0f : 2.2f), 0.9f);
            bossvfx::Splash(fx, u->position, u->radius, main ? 70 : 40);
            bossvfx::Motes(fx, u->position, u->radius * 1.3f, main ? 50 : 26, Color{125, 240, 255, 255});
            fx.Sound("boss/splash_land", u->position, 5, 0.9f);
        }
        return;
    }
    if (d.biome == Biome::GoldenDunes) {
        if (b.dropTimer > 0.19f) {
            b.dropTimer = 0.0f;
            const Vector2 fall = Add(u->position, Scale(FromAngle(s.Rand(0, kTau)), s.Rand(0, u->radius)));
            bossvfx::Soil(fx, fall, main ? 7 : 4, 195.0f);
            bossvfx::Dust(fx, fall, 55, main ? 9 : 5);
        }
        return;
    }
    if (b.dropTimer > (main ? 0.16f : 0.22f)) {
        b.dropTimer = 0.0f;
        const Vector2 at = Add(u->position, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(0.0f, u->radius)));
        const bool ice = d.biome == Biome::FrozenTundra;
        const bool shadow = d.biome == Biome::ShadowWoods;
        if (ice) bossvfx::IceBurst(fx, at, 50.0f, 6);
        else if (shadow) bossvfx::Shadow(fx, at, 40.0f, 6);
        else bossvfx::Leaves(fx, at, 40.0f, 8);
        bossvfx::Motes(fx, at, 50.0f, 5, ice ? Color{140, 230, 255, 255} : shadow ? Color{196, 120, 255, 255} : kSpirit);
        if (main && !ice) bossvfx::Splinters(fx, at, 5, 260.0f);
    }
    if (b.step != 99 && b.stateTime > b.stateLength - 0.5f) {  // the spirit lets go
        b.step = 99;
        const bool ice = d.biome == Biome::FrozenTundra;
        const bool shadow = d.biome == Biome::ShadowWoods;
        const Color spirit = ice ? Color{140, 230, 255, 255} : shadow ? Color{196, 120, 255, 255} : kSpirit;
        bossvfx::Roar(fx, u->position, u->radius, bossvfx::BossRamp(d.id));
        if (ice) bossvfx::IceBurst(fx, u->position, u->radius, main ? 60 : 30);
        else if (shadow) bossvfx::Spores(fx, u->position, u->radius, main ? 90 : 46, spirit);
        else bossvfx::Leaves(fx, u->position, u->radius, main ? 90 : 46);
        bossvfx::Motes(fx, u->position, u->radius * 1.4f, main ? 70 : 34, spirit);
        bossvfx::Dust(fx, u->position, u->radius, main ? 40 : 22);
        fx.Sound("boss/slam", u->position, 5, 0.9f);
    }
}

}  // namespace elymon
