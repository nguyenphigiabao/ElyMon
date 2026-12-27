// Celestial Crystal System (2026-12-13): one mind for the eighteen Celestials (data/celestials.json). A Celestial
// rises from the crystal it guards (BossState::Emerge), fights the player and the pet, and goes back to its crystal
// (healing) when they leave. Each move's "kind" picks its shape; the biome tints it and adds its element:
//   Verdant  agile fighter: blade combos, vine lash, leaps, leaf shards; the Titan marches thorn spires, brambles
//   Glacial  frost tank: frost rays, crystal wards, glacier slams that leave ice, spike lines, frost rings
//   Shadow   assassin: claw combos, blinks behind the prey, dagger fans, dashes, void rifts, gloom
//   Solar    support: sun bolts and rays from range, blessings that heal and shield nearby Celestials, judgement
//   Tidal    mage: tide orbs from range, crashing waves, whirlpools that drag, tide lanes, geysers
//   Magma    brute: molten combos, charges, eruptions that leave lava, quakes, meteors
// Ancients add their signature (kind "elite"): blows on the player AND the pet at once.
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/BossArt.h"
#include "systems/BossBrain.h"
#include "systems/CelestialVfx.h"
#include "systems/EffectsSystem.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
float Ease(float current, float target, float rate, float dt) { return Lerp(current, target, ExpSmoothing(rate, dt)); }
float Wrap(float a) { return std::atan2(std::sin(a), std::cos(a)); }

bool Ranged(const BossDef& d) {
    return d.build == 's' && (d.biome == Biome::GoldenDunes || d.biome == Biome::AzureCoast);
}

bool LeavesPatch(const BossDef& d, const BossMove& m) {
    bool has = false;
    for (const BossMove& p : d.moves) has = has || p.kind == "patch";
    if (!has) return false;
    return m.kind == "pool" || (m.kind == "rain" && (d.biome == Biome::InfernoHighlands || d.biome == Biome::FrozenTundra));
}

// Who the Ancient's signature falls on: the player, and the pet too when it stands.
std::vector<Vector2> Victims(const BossSystem::Context& ctx) {
    std::vector<Vector2> v;
    if (!ctx.playerProtected && !ctx.player->IsDead()) v.push_back(ctx.player->Position());
    if (ctx.pet != nullptr && !ctx.pet->IsKnockedOut()) v.push_back(ctx.pet->position);
    if (v.empty()) v.push_back(ctx.player->Position());
    return v;
}
}  // namespace

void BossBrain::Celestial(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    const Vector2 player = ctx.player->Position();

    if (b.state == BossState::Emerge) {
        u.velocity = {};
        Turn(u, player, 3.0f, dt);
        celestialvfx::Rising(*ctx.effects, u.position, d.artRadius * 0.7f, d.biome, b.stateTime - dt, b.stateTime, b.stateLength);
        if (b.stateTime < b.stateLength) return;
        b.engaged = true;
        b.moveLag = 0.35f;
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 1.0f);
        report.events.push_back({BossSystem::Event::Kind::Engaged, b.def, 0});
        b.move = "roar";
        s.SetState(b, BossState::Recover, 0.6f);
        return;
    }

    // It guards its crystal: too far from it, or the prey gone, and it walks back and mends.
    if (b.engaged && b.state != BossState::Return) {
        const bool away = Distance(u.position, b.home) > d.leash || Distance(player, u.position) > 1450.0f || ctx.player->IsDead();
        b.outside = away ? b.outside + dt : 0.0f;
        if (b.outside > 3.0f) {
            s.CancelStrikes(slot);
            b.engaged = b.airborne = false;
            b.altitude = 0.0f;
            s.SetState(b, BossState::Return, 0.0f);
            report.events.push_back({BossSystem::Event::Kind::Withdrew, b.def, 0});
        }
    }
    if (b.state == BossState::Return) {
        Walk(b, u, b.home, d.speed * 1.5f, 5.0f, dt, ctx);
        u.hp = std::min(u.maxHp, u.hp + u.maxHp * 0.1f * dt);
        if (Distance(u.position, b.home) < 60.0f || b.stateTime > 14.0f) {
            u.hp = u.maxHp;
            u.status.Clear();
            b.enraged = false;
            b.phase = 1;
            b.outside = 0.0f;
            s.SetState(b, BossState::Idle, 0.0f);
        }
        return;
    }
    if (b.state == BossState::Idle) {
        Turn(u, Add(u.position, FromAngle(u.facing + 0.3f * std::sin(b.stateTime * 0.4f))), 0.5f, dt);
        if ((ctx.playerProtected || Distance(player, u.position) > d.detect) && u.hp >= u.maxHp) return;
        b.engaged = true;
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 0.9f);
        report.events.push_back({BossSystem::Event::Kind::Engaged, b.def, 0});
        s.SetState(b, BossState::Recover, 0.5f);
        return;
    }
    if (b.state == BossState::Windup) {
        CelestialAct(s, b, slot, dt, ctx, report);
        return;
    }
    if (b.state != BossState::Hunt) {
        u.velocity = Scale(u.velocity, std::exp(-8.0f * dt));
        if (b.stateTime < b.stateLength) return;
        s.SetState(b, BossState::Hunt, 0.0f);
    }

    // Enraged below `enrageAt`: faster moves, brighter core.
    if (!b.enraged && u.hp < u.maxHp * d.enrageAt) {
        b.enraged = true;
        b.phase = 2;
        b.move = "roar";
        s.CancelStrikes(slot);
        celestialvfx::Element(*ctx.effects, u.position, u.radius * 1.5f, d.biome, 24);
        bossvfx::Roar(*ctx.effects, u.position, u.radius, celestialvfx::Ramp(d.biome));
        ctx.effects->Sound(d.roarSound.c_str(), u.position, 5, 1.0f);
        report.events.push_back({BossSystem::Event::Kind::Phase, b.def, 2});
        s.SetState(b, BossState::Recover, 1.0f);
        return;
    }

    const Vector2 target = Target(u, ctx);
    const float distance = Distance(u.position, target);
    if (b.moveLag <= 0.0f) {
        // Ready moves within reach; something new is favoured, the Ancient's signature most of all.
        std::vector<int> ready;
        const BossMove* forced = !s.forced_.empty() ? d.Move(s.forced_) : nullptr;
        if (forced != nullptr) {
            s.forced_.clear();
            BeginCelestialMove(s, b, slot, *forced, ctx);
            return;
        }
        bool hurtAlly = false;
        for (const Boss& o : s.bosses_) {
            const BossDef* od = s.DefOf(o);
            const Unit* ou = od != nullptr && od->tier == BossTier::Celestial ? ctx.units->Get(o.unit) : nullptr;
            if (ou != nullptr && ou->alive && o.state != BossState::Dying && ou->hp < ou->maxHp * 0.8f && Distance(ou->position, u.position) < 640.0f) hurtAlly = true;
        }
        for (std::size_t i = 0; i < d.moves.size() && i < b.cooldowns.size(); ++i) {
            const BossMove& m = d.moves[i];
            if (m.kind == "patch" || b.cooldowns[i] > 0.0f || distance > m.range) continue;
            if (m.kind == "heal" && !hurtAlly) continue;
            if (m.kind == "shield" && u.hp > u.maxHp * 0.9f) continue;
            if (m.kind == "elite" && u.hp > u.maxHp * 0.9f) continue;
            const int weight = m.kind == "elite" ? 4 : (b.lastMove != m.id ? 2 : 1);
            for (int w = 0; w < weight; ++w) ready.push_back(static_cast<int>(i));
        }
        if (!ready.empty()) {
            const int pick = ready[static_cast<std::size_t>(s.Rand(0.0f, 0.999f) * static_cast<float>(ready.size()))];
            u.velocity = {};
            BeginCelestialMove(s, b, slot, d.moves[static_cast<std::size_t>(pick)], ctx);
            return;
        }
    }

    // Footwork between blows: mages keep their distance, assassins circle, the rest close in.
    const float strafe = std::sin(static_cast<float>(b.unit) * 1.7f + b.stateTime * 0.7f) > 0.0f ? 1.0f : -1.0f;
    const Vector2 to = distance > 1.0f ? Scale(Sub(target, u.position), 1.0f / distance) : FromAngle(u.facing);
    const Vector2 side{-to.y * strafe, to.x * strafe};
    if (Ranged(d)) {
        if (distance < 260.0f) Walk(b, u, Sub(u.position, Scale(Sub(to, Scale(side, 0.6f)), 200.0f)), d.speed, 5.0f, dt, ctx);
        else if (distance > 460.0f) Walk(b, u, target, d.speed, 5.0f, dt, ctx);
        else Walk(b, u, Add(u.position, Scale(side, 160.0f)), d.speed * 0.6f, 4.0f, dt, ctx);
        Turn(u, target, 6.0f, dt);
    } else if (d.biome == Biome::ShadowWoods && distance < u.radius + 140.0f) {
        Walk(b, u, Add(u.position, Scale(Add(side, Scale(to, 0.25f)), 160.0f)), d.speed * 0.75f, 6.0f, dt, ctx);
        Turn(u, target, 6.0f, dt);
    } else if (distance > u.radius + 70.0f) {
        Walk(b, u, target, d.speed * (b.enraged ? 1.15f : 1.0f), d.build == 'h' ? 3.0f : 6.0f, dt, ctx);
    } else {
        u.velocity = Scale(u.velocity, std::exp(-8.0f * dt));
        Turn(u, target, 4.0f, dt);
    }
}

void BossBrain::BeginCelestialMove(BossSystem& s, Boss& b, int slot, const BossMove& m, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    Unit& u = *ctx.units->Get(b.unit);
    const Terrain& terrain = ctx.world->GetTerrain();
    const Vector2 origin = u.position;
    b.move = m.id;
    b.step = 0;
    b.orbit = origin;
    b.aim = Target(u, ctx);
    Turn(u, b.aim, 100.0f, 1.0f);
    const Vector2 forward = FromAngle(u.facing);
    const float lead = m.windup;
    const float damage = m.damage * b.power;
    const int group = s.nextGroup_++;
    float last = lead;
    b.arm = (b.arm + 1) % 2;
    auto mark = [&](StrikeShape shape, StrikeLook look, Vector2 at, float delay) -> BossStrike& {
        BossStrike& k = Strike(s, slot, shape, look, at, delay, damage);
        k.angle = u.facing;
        k.radius = m.radius;
        k.spread = m.spread * kDegToRad;
        k.chill = m.slow;
        k.group = group;
        k.linger = 0.5f;
        last = std::max(last, delay);
        return k;
    };
    auto clampReach = [&](Vector2 p, float reach) {
        const Vector2 dv = Sub(p, origin);
        const float len = Length(dv);
        return len > reach ? Add(origin, Scale(dv, reach / len)) : p;
    };
    auto onLand = [&](Vector2 p, Vector2 back, float need) {
        for (int i = 0; i < 12 && terrain.MoveFree(p) < need; ++i) p = Lerp(p, back, 0.2f);
        return p;
    };
    const std::string& kind = m.kind;
    if (kind == "combo") {
        for (int i = 0; i < m.count; ++i) {
            auto& k = mark(StrikeShape::Cone, StrikeLook::CrystalSlash, Add(origin, Scale(forward, 28.0f * static_cast<float>(i))), lead + 0.28f * static_cast<float>(i));
            k.group = s.nextGroup_++;  // every blow of the combo can land
            k.part = i;
            k.push = i + 1 == m.count ? 220.0f : 90.0f;
        }
    } else if (kind == "smash") {
        auto& k = mark(StrikeShape::Cone, StrikeLook::CrystalSlash, origin, lead);
        k.part = 10;
        k.push = 280.0f;
    } else if (kind == "lane") {
        for (int i = 0; i < m.count; ++i) {
            const float off = (static_cast<float>(i) - static_cast<float>(m.count - 1) * 0.5f) * 0.34f;
            auto& k = mark(StrikeShape::Lane, StrikeLook::CrystalLane, Add(origin, Scale(FromAngle(u.facing + off), u.radius * 0.5f)), lead + 0.1f * static_cast<float>(i));
            k.angle = u.facing + off;
            k.length = m.range;
            k.half = m.width;
            k.push = 160.0f;
            k.part = i;
        }
    } else if (kind == "dash") {
        const float want = std::min(m.range, Distance(origin, b.aim) + 140.0f);
        Vector2 end = origin;
        for (float dist = 20.0f; dist <= want; dist += 20.0f) {
            const Vector2 next = Add(origin, Scale(forward, dist));
            if (terrain.MoveFree(next) < u.radius * 0.7f || Distance(next, b.home) > d.leash - u.radius) break;
            end = next;
        }
        b.aim = end;
        const float length = Distance(origin, end);
        const float travel = std::max(0.18f, length / std::max(100.0f, m.speed));
        b.travelled = travel;
        auto& lane = mark(StrikeShape::Lane, StrikeLook::CrystalLane, origin, lead + travel);
        lane.damage = 0.0f;  // the telegraph; the body does the hitting
        lane.length = length + u.radius;
        lane.half = m.width;
        lane.part = 9;
        lane.linger = 0.0f;
        for (float dist = 0.0f; dist <= length; dist += 90.0f) {
            auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalSpire, Add(origin, Scale(forward, dist)), lead + travel * (dist / std::max(1.0f, length)));
            k.radius = m.width * 1.1f;
            k.quiet = true;
            k.push = 340.0f;
            k.part = 60;  // drawing: a trail of small spires, no telegraph of its own
            k.linger = 0.0f;
        }
        auto& end2 = mark(StrikeShape::Circle, StrikeLook::CrystalBurst, end, lead + travel + 0.06f);
        end2.radius = m.width * 1.7f;
        end2.damage = damage * 0.7f;
        end2.group = s.nextGroup_++;
        end2.push = 260.0f;
    } else if (kind == "leap") {
        Vector2 land = clampReach(b.aim, m.range);
        if (Distance(land, b.home) > d.leash - u.radius) land = Add(b.home, Scale(Normalize(Sub(land, b.home)), d.leash - u.radius));
        land = onLand(land, origin, u.radius * 0.6f);
        b.aim = land;
        auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalStar, land, lead);
        k.push = 380.0f;
        k.linger = 0.8f;
    } else if (kind == "blink") {
        // Vanishes into crystal light and steps out behind the prey, already swinging.
        const Vector2 prey = b.aim;
        const Vector2 away = Distance(prey, origin) > 1.0f ? Normalize(Sub(prey, origin)) : forward;
        Vector2 behind = Add(prey, Scale(away, u.radius + 70.0f));
        if (terrain.MoveFree(behind) < u.radius) behind = Add(prey, Scale(Vector2{-away.y, away.x}, u.radius + 70.0f));
        if (terrain.MoveFree(behind) < u.radius) behind = Add(prey, Scale(Vector2{away.y, -away.x}, u.radius + 70.0f));
        if (terrain.MoveFree(behind) < u.radius) behind = origin;
        b.orbit = behind;
        auto& k = mark(StrikeShape::Cone, StrikeLook::CrystalSlash, behind, lead);
        k.angle = std::atan2(prey.y - behind.y, prey.x - behind.x);
        k.push = 220.0f;
        k.part = 11;
    } else if (kind == "volley" || kind == "bolt" || kind == "heal" || kind == "shield") {
        last = lead + 0.05f;  // CelestialRelease at `lead`
    } else if (kind == "burst") {
        auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalBurst, origin, lead);
        k.push = 300.0f;
    } else if (kind == "rings") {
        for (int i = 0; i < m.count; ++i) {
            const float outer = m.range * static_cast<float>(i + 1) / static_cast<float>(m.count);
            auto& k = mark(StrikeShape::Ring, StrikeLook::CrystalRing, origin, lead + 0.42f * static_cast<float>(i));
            k.radius = outer;
            k.inner = std::max(0.0f, outer - m.width);
            k.group = s.nextGroup_++;
            k.part = i;
            k.push = 200.0f;
        }
    } else if (kind == "rain" || kind == "pool") {
        const Vector2 center = clampReach(b.aim, m.range);
        const bool patch = LeavesPatch(d, m);
        for (int i = 0; i < m.count; ++i) {
            Vector2 at = center;
            if (i > 0) {
                const float a = u.facing + kTau * static_cast<float>(i) / static_cast<float>(m.count) + s.Rand(-0.4f, 0.4f);
                at = Add(center, Scale(FromAngle(a), s.Rand(110.0f, 220.0f)));
            }
            auto& k = mark(StrikeShape::Circle, kind == "pool" ? StrikeLook::CrystalBurst : StrikeLook::CrystalSpire, at,
                           lead + (kind == "pool" ? 0.2f : 0.16f) * static_cast<float>(i));
            k.group = s.nextGroup_++;
            k.part = 20 + i;
            k.push = 140.0f;
            if (patch) k.patch = m.radius * 0.85f;
        }
    } else if (kind == "pillars") {
        const float reach = std::min(m.range, Distance(origin, b.aim) + 120.0f);
        for (int i = 0; i < m.count; ++i) {
            const float t = static_cast<float>(i + 1) / static_cast<float>(m.count);
            auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalSpire, Add(origin, Scale(forward, reach * t)), lead + 0.11f * static_cast<float>(i));
            k.part = 40 + i;
            k.push = 180.0f;
        }
    } else if (kind == "pull") {
        const Vector2 center = onLand(clampReach(b.aim, m.range), origin, 10.0f);
        b.orbit = center;
        auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalBurst, center, lead + m.duration);
        k.radius = m.radius * 0.7f;
        k.push = 260.0f;
        k.part = 30;
    } else if (kind == "elite") {
        const std::vector<Vector2> victims = Victims(ctx);
        switch (d.biome) {
            case Biome::VerdantForest:  // Overgrowth: a crown of thorn spires round each of them, then the heart of it
                for (const Vector2 v : victims) {
                    const int gap = static_cast<int>(s.Rand(0.0f, 5.99f));
                    for (int i = 0; i < 6; ++i) {
                        if (i == gap) continue;
                        auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalSpire, Add(v, Scale(FromAngle(kTau * static_cast<float>(i) / 6.0f), 160.0f)), lead);
                        k.radius = 75.0f;
                    }
                    mark(StrikeShape::Circle, StrikeLook::CrystalStar, v, lead + 0.55f).group = s.nextGroup_++;
                    auto& r = mark(StrikeShape::Ring, StrikeLook::CrystalRing, v, lead + 1.0f);
                    r.radius = 300.0f;
                    r.inner = 210.0f;
                    r.group = s.nextGroup_++;
                }
                break;
            case Biome::FrozenTundra:  // Absolute Zero: a frozen star on each, rings of ice rolling out
                for (const Vector2 v : victims) {
                    mark(StrikeShape::Circle, StrikeLook::CrystalStar, v, lead);
                    for (int i = 0; i < 2; ++i) {
                        auto& r = mark(StrikeShape::Ring, StrikeLook::CrystalRing, v, lead + 0.45f * static_cast<float>(i + 1));
                        r.radius = 260.0f + 120.0f * static_cast<float>(i);
                        r.inner = r.radius - 100.0f;
                        r.group = s.nextGroup_++;
                    }
                }
                break;
            case Biome::ShadowWoods:  // Twin Shadows: two crossing cuts through each, then a void star
                for (const Vector2 v : victims) {
                    const float a = s.Rand(0.0f, kTau);
                    for (int i = 0; i < 2; ++i) {
                        const float ang = a + kPi * 0.5f * static_cast<float>(i);
                        auto& k = mark(StrikeShape::Lane, StrikeLook::CrystalLane, Sub(v, Scale(FromAngle(ang), 280.0f)), lead + 0.35f * static_cast<float>(i));
                        k.angle = ang;
                        k.length = 560.0f;
                        k.half = 48.0f;
                        k.group = s.nextGroup_++;
                    }
                    mark(StrikeShape::Circle, StrikeLook::CrystalStar, v, lead + 0.85f).group = s.nextGroup_++;
                }
                break;
            case Biome::GoldenDunes:  // Solar Crown: two crowns of sun spires closing, the sun falling in the middle
                for (const Vector2 v : victims) {
                    for (int c = 0; c < 2; ++c) {
                        const float rr = c == 0 ? 300.0f : 180.0f;
                        const int gr = s.nextGroup_++;
                        for (int i = 0; i < 8; ++i) {
                            auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalSpire,
                                           Add(v, Scale(FromAngle(kTau * (static_cast<float>(i) + 0.5f * static_cast<float>(c)) / 8.0f), rr)), lead + 0.4f * static_cast<float>(c));
                            k.radius = 70.0f;
                            k.group = gr;
                        }
                    }
                    mark(StrikeShape::Circle, StrikeLook::CrystalStar, v, lead + 0.85f).group = s.nextGroup_++;
                }
                break;
            case Biome::AzureCoast: {  // Maelstrom: the sea drags both in between, crystal geysers burst on each
                Vector2 c{0.0f, 0.0f};
                for (const Vector2 v : victims) c = Add(c, v);
                c = Scale(c, 1.0f / static_cast<float>(victims.size()));
                b.orbit = c;
                for (const Vector2 v : victims) {
                    for (int i = 0; i < 2; ++i) mark(StrikeShape::Circle, StrikeLook::CrystalSpire, v, lead + 0.45f * static_cast<float>(i)).group = s.nextGroup_++;
                }
                auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalStar, c, lead + 1.4f);
                k.radius = 230.0f;
                k.group = s.nextGroup_++;
                break;
            }
            default:  // Magma Cataclysm: three falls of molten crystal on each, leaving lava
                for (const Vector2 v : victims) {
                    for (int i = 0; i < m.count; ++i) {
                        const Vector2 at = i == 0 ? v : Add(v, Scale(FromAngle(s.Rand(0.0f, kTau)), s.Rand(60.0f, 140.0f)));
                        auto& k = mark(StrikeShape::Circle, StrikeLook::CrystalStar, at, lead + 0.5f * static_cast<float>(i));
                        k.group = s.nextGroup_++;
                        k.patch = 90.0f;
                    }
                }
                break;
        }
        ctx.effects->Sound(celestialvfx::Sfx(d.biome).elite, origin, 5, celestialvfx::Sfx(d.biome).level);
        ctx.effects->Shake(0.25f);
    }
    StartCooldown(b, d, m.id, b.enraged ? 0.8f : 1.0f);
    ctx.effects->Sound(celestialvfx::Sfx(d.biome).charge, origin, 4, 0.8f * celestialvfx::Sfx(d.biome).level, 0.1f);
    s.SetState(b, BossState::Windup, last);
}

void BossBrain::CelestialRelease(BossSystem& s, Boss& b, int slot, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const BossMove* m = d.Move(b.move);
    Unit* u = ctx.units->Get(b.unit);
    if (m == nullptr || u == nullptr) return;
    EffectsSystem& fx = *ctx.effects;
    if (m->kind == "bolt" || m->kind == "volley") {
        const Vector2 target = Target(*u, ctx);
        const float base = std::atan2(target.y - u->position.y, target.x - u->position.x);
        u->facing = base;
        const int count = m->kind == "bolt" ? (b.enraged ? 2 : 1) : m->count;
        const float spread = m->kind == "bolt" ? 0.16f : m->spread * kDegToRad;
        for (int i = 0; i < count; ++i) {
            const float a = count == 1 ? base : base + spread * (static_cast<float>(i) / static_cast<float>(count - 1) - 0.5f);
            BossShot shot;
            shot.look = BossShot::Look::Crystal;
            shot.position = Add(u->position, Scale(FromAngle(a), u->radius * 0.9f));
            shot.velocity = Scale(FromAngle(a), m->speed);
            shot.life = m->range / std::max(100.0f, m->speed) + 0.15f;
            shot.radius = m->radius;
            shot.damage = m->damage * b.power;
            shot.root = m->bind;
            shot.poison = m->poison;
            shot.frost = m->frost;
            shot.burn = m->burn;
            shot.stun = m->stun;
            shot.chill = m->slow;
            shot.spin = s.Rand(-8.0f, 8.0f);
            shot.boss = slot;
            s.shots_.push_back(shot);
        }
        celestialvfx::Element(fx, Add(u->position, Scale(FromAngle(base), u->radius)), 26.0f, d.biome, 5);
        fx.Sound(celestialvfx::Sfx(d.biome).bolt, u->position, 4, 0.8f * celestialvfx::Sfx(d.biome).level, 0.05f);
    } else if (m->kind == "heal") {
        // A blessing: every Celestial nearby (itself included) mends and gains a crystal shield.
        for (Boss& o : s.bosses_) {
            const BossDef* od = s.DefOf(o);
            Unit* ou = od != nullptr && od->tier == BossTier::Celestial ? ctx.units->Get(o.unit) : nullptr;
            if (ou == nullptr || !ou->alive || o.state == BossState::Dying || Distance(ou->position, u->position) > m->radius) continue;
            const float amount = ou->maxHp * m->duration;
            ou->hp = std::min(ou->maxHp, ou->hp + amount);
            ou->status.Apply(StatusType::Shield, 5.0f, amount * 0.5f);
            o.heal = 1.2f;
            celestialvfx::Heal(fx, ou->position, od->artRadius, od->biome);
            fx.Text({ou->position.x, ou->position.y - ou->radius - 50.0f}, "+" + std::to_string(static_cast<int>(amount)), Color{170, 255, 150, 255}, 24.0f, 1.2f);
        }
        fx.Sound(celestialvfx::Sfx(d.biome).heal, u->position, 4, 0.8f * celestialvfx::Sfx(d.biome).level);
    } else if (m->kind == "shield") {
        u->status.Apply(StatusType::Shield, 6.0f, u->maxHp * m->duration);
        b.heal = 1.0f;
        celestialvfx::Ward(fx, u->position, d.artRadius, d.biome, d.artRadius * 0.9f);
        fx.Text({u->position.x, u->position.y - u->radius - 50.0f}, "CRYSTAL WARD", celestialvfx::Of(d.biome).light, 26.0f, 1.3f);
    }
}

void BossBrain::CelestialAct(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report) {
    (void)report;
    const BossDef& d = *s.DefOf(b);
    const BossMove* m = d.Move(b.move);
    Unit& u = *ctx.units->Get(b.unit);
    if (m == nullptr) {
        s.SetState(b, BossState::Recover, 0.3f);
        return;
    }
    const float lead = m->windup;
    const std::string& kind = m->kind;
    const Terrain& terrain = ctx.world->GetTerrain();
    if (kind == "combo" && b.stateTime > lead * 0.7f) {
        // Steps into every blow.
        const Vector2 next = Add(u.position, Scale(FromAngle(u.facing), 95.0f * dt));
        if (terrain.MoveFree(next) > u.radius * 0.6f) u.position = next;
    } else if (kind == "dash" && b.stateTime >= lead) {
        const float k = Clamp((b.stateTime - lead) / std::max(0.05f, b.travelled), 0.0f, 1.0f);
        const Vector2 before = u.position;
        u.position = Lerp(b.orbit, b.aim, k);
        u.velocity = Scale(Sub(u.position, before), 1.0f / std::max(0.001f, dt));
        if (k < 1.0f && s.Rand(0.0f, 1.0f) < 0.5f) celestialvfx::Element(*ctx.effects, u.position, u.radius * 0.5f, d.biome, 2);
    } else if (kind == "leap") {
        const float start = lead * 0.35f;
        const float x = Clamp((b.stateTime - start) / (lead - start), 0.0f, 1.0f);
        const float k = x * x * (3.0f - 2.0f * x);
        b.airborne = b.stateTime > start && b.stateTime < lead;
        b.altitude = b.airborne ? std::sin(kPi * k) : 0.0f;
        if (b.stateTime > start) u.position = Lerp(b.orbit, b.aim, std::min(k, 1.0f));
        u.velocity = {};
    } else if (kind == "blink" && b.step == 0 && b.stateTime >= lead * 0.45f) {
        b.step = 1;
        celestialvfx::Blink(*ctx.effects, u.position, u.radius, d.biome);
        u.position = b.orbit;
        u.facing = std::atan2(b.aim.y - u.position.y, b.aim.x - u.position.x);
        celestialvfx::Blink(*ctx.effects, u.position, u.radius, d.biome);
    } else if ((kind == "pull" || (kind == "elite" && d.biome == Biome::AzureCoast)) && b.stateTime >= lead * 0.6f) {
        const float until = kind == "pull" ? lead + m->duration : lead + 1.4f;
        const float radius = kind == "pull" ? m->radius : 460.0f;
        if (b.stateTime < until) {
            Pull(s, b.orbit, radius, kind == "pull" ? m->speed : 240.0f, dt, ctx);
            if (s.Rand(0.0f, 1.0f) < 0.6f) {
                const float a = s.Rand(0.0f, kTau);
                celestialvfx::Undertow(*ctx.effects, b.orbit, radius, a, s.Rand(0.3f, 0.9f), d.biome);
            }
        }
    }
    if ((kind == "volley" || kind == "bolt" || kind == "heal" || kind == "shield") && b.step == 0 && b.stateTime >= lead) {
        b.step = 1;
        CelestialRelease(s, b, slot, ctx);
    }
    if (b.stateTime < b.stateLength) return;
    b.airborne = false;
    b.altitude = 0.0f;
    b.moveLag = d.Elite() ? 0.3f : 0.2f;
    s.SetState(b, BossState::Recover, m->recover * (b.enraged ? 0.8f : 1.0f));
}

// ---------------------------------------------------------------------------------------------
// Pose (drawing only). Upright crystal humanoid (WorldRenderer::DrawCelestial):
//   armLift 0 hanging .. 1 raised overhead, armAngle = swung outwards, armReach = thrust at the blow,
//   crouch > 0 gathered, lean = leaning into a blow / a dash, sink = melted into light (emerge, blink),
//   core = chest core glow, shake = trembling wind-up, roar = arms flung wide.
// ---------------------------------------------------------------------------------------------
void BossBrain::CelestialPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    const Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    BossPose& p = b.pose;
    const float speed = Length(u->velocity);
    p.moving = Ease(p.moving, Clamp(speed / std::max(40.0f, d.speed), 0.0f, 1.0f), 8.0f, dt);
    p.flinch = std::max(0.0f, std::max(p.flinch - dt * 4.0f, u->hitFlash > 0.0f ? 1.0f : 0.0f));
    b.heal = std::max(0.0f, b.heal - dt);
    const float turn = Wrap(u->facing - p.facing) / std::max(0.001f, dt);
    p.facing = u->facing;
    p.turn = Ease(p.turn, Clamp(turn, -6.0f, 6.0f), 6.0f, dt);

    float lift[2] = {0.0f, 0.0f}, angle[2] = {0.15f, 0.15f}, reach[2] = {0.0f, 0.0f};
    float crouch = 0.0f, lean = 0.0f, core = b.enraged ? 0.75f : 0.45f, shake = 0.0f, roar = 0.0f, sink = 0.0f;
    // A gentle idle sway of the arms while walking.
    const float sw = std::sin(p.walk * kTau) * p.moving;
    lift[0] = 0.08f + 0.12f * std::max(0.0f, sw);
    lift[1] = 0.08f + 0.12f * std::max(0.0f, -sw);

    if (b.state == BossState::Emerge) {
        // Underground while the ground rumbles, then it climbs out in heaves (shaking), then braces and rises tall.
        const float t = Clamp(b.stateTime / std::max(0.1f, b.stateLength), 0.0f, 1.0f);
        const float breach = celestialvfx::kBreachAt, out = 0.85f;
        const float q = Clamp((t - breach) / (out - breach), 0.0f, 1.0f);
        const float heave = q - 0.055f * std::sin(q * kTau * 1.5f);  // three pushes, never sinking back
        sink = 1.0f - Clamp(1.0f - (1.0f - heave) * (1.0f - heave), 0.0f, 1.0f);
        core = 1.0f;
        shake = t < out ? 0.35f + 0.45f * q : 0.0f;
        crouch = t < out ? 0.5f : 0.5f * (1.0f - (t - out) / (1.0f - out));
        lift[0] = lift[1] = t < breach ? 0.9f : 0.9f - 0.5f * q + 0.4f * Clamp((t - out) / (1.0f - out), 0.0f, 1.0f);
        angle[0] = angle[1] = 0.8f;
    } else if (b.state == BossState::Windup) {
        const BossMove* m = d.Move(b.move);
        const float lead = m != nullptr ? m->windup : 0.6f;
        const float t = Clamp(b.stateTime / std::max(0.05f, lead), 0.0f, 1.0f);
        const float after = b.stateTime - lead;
        const std::string kind = m != nullptr ? m->kind : std::string();
        const int arm = b.arm;
        core = 0.6f + 0.4f * t;
        shake = after < 0.0f ? 0.35f * t : 0.0f;
        if (kind == "combo") {
            const int hit = after < 0.0f ? 0 : static_cast<int>(after / 0.28f) + 1;
            const int a = (arm + hit) % 2;
            const float ph = after < 0.0f ? t : std::fmod(after, 0.28f) / 0.28f;
            lift[a] = after < 0.0f ? 0.8f * t : 0.8f * (1.0f - ph);
            angle[a] = after < 0.0f ? 0.9f * t : 0.9f - 1.4f * ph;
            reach[a] = after < 0.0f ? 0.0f : std::sin(kPi * ph);
            lean = 0.25f;
        } else if (kind == "smash" || kind == "blink") {
            lift[arm] = after < 0.0f ? t : std::max(0.0f, 1.0f - after * 4.0f);
            lift[1 - arm] = after < 0.0f ? 0.6f * t : 0.0f;
            angle[arm] = after < 0.0f ? 0.6f : -0.3f;
            reach[arm] = after < 0.0f ? 0.0f : 1.0f;
            crouch = after < 0.0f ? 0.2f * t : 0.35f;
            lean = after < 0.0f ? -0.15f * t : 0.3f;
            if (kind == "blink") {
                const float out = lead * 0.45f;
                sink = b.stateTime < out ? Clamp((b.stateTime - lead * 0.15f) / (out - lead * 0.15f), 0.0f, 1.0f)
                                         : Clamp(1.0f - (b.stateTime - out) / (lead * 0.35f), 0.0f, 1.0f);
            }
        } else if (kind == "lane" || kind == "bolt" || kind == "volley") {
            lift[0] = lift[1] = 0.45f;
            reach[0] = reach[1] = after < 0.0f ? 0.3f * t : 1.0f;
            angle[0] = angle[1] = after < 0.0f ? 0.5f * (1.0f - t) : -0.2f;
            lean = 0.1f;
        } else if (kind == "leap") {
            crouch = b.stateTime < lead * 0.35f ? t * 2.2f : -0.4f * b.altitude;
            lift[0] = lift[1] = b.airborne ? 1.0f : 0.3f;
            angle[0] = angle[1] = b.airborne ? 0.4f : 0.6f;
            if (after >= 0.0f) crouch = 0.5f, lift[0] = lift[1] = 0.0f, reach[0] = reach[1] = 1.0f;
        } else if (kind == "dash") {
            crouch = after < 0.0f ? 0.4f * t : 0.15f;
            lean = after < 0.0f ? -0.2f * t : 0.45f;
            lift[0] = lift[1] = 0.2f;
            angle[0] = angle[1] = -0.3f;
            reach[0] = reach[1] = after < 0.0f ? 0.0f : 0.8f;
        } else if (kind == "heal" || kind == "shield") {
            lift[0] = lift[1] = 0.7f * t;
            angle[0] = angle[1] = 1.2f * t;
            core = 1.0f;
        } else if (kind == "pull") {
            lift[0] = lift[1] = 0.6f;
            angle[0] = angle[1] = 0.9f + 0.25f * std::sin(b.stateTime * 9.0f);
            reach[0] = reach[1] = 0.6f;
        } else {  // burst, rings, rain, pillars, pool, elite: both arms raised, then brought down to the ground
            lift[0] = lift[1] = after < 0.0f ? t : std::max(0.0f, 1.0f - after * 5.0f);
            angle[0] = angle[1] = after < 0.0f ? 0.3f : 0.7f;
            reach[0] = reach[1] = after < 0.0f ? 0.0f : 0.7f;
            crouch = after < 0.0f ? -0.15f * t : 0.4f;
            if (kind == "elite") core = 1.0f, roar = after < 0.0f ? t : 0.0f;
        }
    } else if (b.state == BossState::Recover && b.move == "roar") {
        const float t = Clamp(b.stateTime / std::max(0.1f, b.stateLength), 0.0f, 1.0f);
        roar = std::sin(kPi * t);
        lift[0] = lift[1] = 0.8f * roar;
        angle[0] = angle[1] = 1.2f * roar;
        core = 1.0f;
    } else if (b.state == BossState::Recover) {
        crouch = 0.12f;
    } else if (b.state == BossState::Return) {
        core = 0.3f;
    } else if (b.state == BossState::Dying) {
        const float t = Clamp(b.stateTime / std::max(0.1f, b.stateLength), 0.0f, 1.0f);
        crouch = 0.5f * t;
        shake = 0.6f * t;
        core = 1.0f - t;
        lift[0] = lift[1] = 0.0f;
    }
    const float rate = b.state == BossState::Windup ? 14.0f : 7.0f;
    for (int i = 0; i < 2; ++i) {
        p.armLift[static_cast<std::size_t>(i)] = Ease(p.armLift[static_cast<std::size_t>(i)], lift[i], rate, dt);
        p.armAngle[static_cast<std::size_t>(i)] = Ease(p.armAngle[static_cast<std::size_t>(i)], angle[i], rate, dt);
        p.armReach[static_cast<std::size_t>(i)] = Ease(p.armReach[static_cast<std::size_t>(i)], reach[i], rate, dt);
    }
    p.crouch = Ease(p.crouch, crouch, 10.0f, dt);
    p.lean = Ease(p.lean, lean - p.turn * 0.04f, 8.0f, dt);
    p.core = Ease(p.core, core + 0.25f * b.heal, 6.0f, dt);
    p.shake = Ease(p.shake, shake, 12.0f, dt);
    p.roar = Ease(p.roar, roar, 8.0f, dt);
    p.sink = b.state == BossState::Emerge || (b.state == BossState::Windup && sink > 0.0f) ? sink : Ease(p.sink, 0.0f, 10.0f, dt);
}

void BossBrain::CelestialDying(BossSystem& s, Boss& b, float dt, const Ctx& ctx) {
    const BossDef& d = *s.DefOf(b);
    Unit* u = ctx.units->Get(b.unit);
    if (u == nullptr) return;
    EffectsSystem& fx = *ctx.effects;
    const float before = b.stateTime - dt;
    // Cracks of light run over the body, it sags, then bursts into shards.
    if (before <= 0.0f) celestialvfx::Element(fx, u->position, u->radius, d.biome, 14);
    if (s.Rand(0.0f, 1.0f) < 0.35f) celestialvfx::Charge(fx, u->position, u->radius, d.biome);
    const float burst = b.stateLength - 0.2f;
    if (before < burst && b.stateTime >= burst) celestialvfx::Shatter(fx, u->position, u->radius * d.artRadius / std::max(1.0f, d.radius) * 0.7f, d.biome, d.build == 'h');
}

}  // namespace elymon
