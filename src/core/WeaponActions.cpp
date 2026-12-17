// Weapon Expansion (2026-12-15): the seven Shop weapons in GameSession. Tap LMB = attack; keep it held once the
// weapon is ready = charge; release at a full charge = the charged attack. Melee strikes land after a short wind-up
// (the Warhammer's much later), ranged weapons fire projectiles kept in weaponShots_. Numbers in core/Weapons.cpp.
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "systems/WeaponVfx.h"

namespace elymon {

using namespace elymon::math;

namespace {

// Seconds the attack motion lasts (renderer) and when the melee strike lands inside it.
float AttackDuration(WeaponKind w, bool charged) {
    switch (w) {
        case WeaponKind::Greatsword: return charged ? 0.5f : 0.42f;
        case WeaponKind::DualDaggers: return charged ? 0.36f : 0.22f;
        case WeaponKind::Warhammer: return charged ? 0.78f : 0.6f;
        case WeaponKind::Spear: return charged ? 0.42f : 0.3f;
        case WeaponKind::HeavyCrossbow: return 0.3f;
        case WeaponKind::ArcaneStaff: return charged ? 0.45f : 0.34f;
        case WeaponKind::CrystalLauncher: return charged ? 0.55f : 0.42f;
        default: return 0.3f;
    }
}

float StrikeDelay(WeaponKind w, bool charged) {
    switch (w) {
        case WeaponKind::Greatsword: return charged ? 0.18f : 0.13f;
        case WeaponKind::DualDaggers: return 0.05f;
        case WeaponKind::Warhammer: return charged ? 0.42f : 0.3f;
        case WeaponKind::Spear: return 0.07f;
        default: return 0.0f;
    }
}

const char* SoundKey(WeaponKind w) {
    switch (w) {
        case WeaponKind::HeavyCrossbow: return "crossbow";
        case WeaponKind::ArcaneStaff: return "staff";
        case WeaponKind::CrystalLauncher: return "crystal";
        case WeaponKind::Greatsword: return "greatsword";
        case WeaponKind::DualDaggers: return "dagger";
        case WeaponKind::Warhammer: return "hammer";
        case WeaponKind::Spear: return "spear";
        default: return "greatsword";
    }
}

std::string Sfx(WeaponKind w, const char* what) { return std::string("weapon/") + SoundKey(w) + "_" + what; }

// Shortest angle between two directions.
float AngleBetween(float a, float b) {
    float d = std::fmod(a - b + kPi, 2.0f * kPi);
    if (d < 0.0f) d += 2.0f * kPi;
    return std::fabs(d - kPi);
}

}  // namespace

void GameSession::ResetWeapons() {
    weaponAnim_ = {};
    weaponShots_.clear();
    strikes_.clear();
    stunGuard_.clear();
    weaponHold_ = 0.0f;
    weaponHeld_ = false;
    dashTime_ = 0.0f;
    dashWeapon_ = WeaponKind::None;
    chargedQueued_ = false;
}

void GameSession::DevGiveWeapon(WeaponKind kind, bool select) {
    const ItemId item = WeaponItem(kind);
    if (item == ItemId::None) return;
    if (!player_.Items().Has(item)) GiveItem(item, 1, player_.Position(), false);
    if (!select) return;
    for (int i = 0; i < kHotbarSlotCount; ++i) {
        if (player_.Items().Slot(i).id == item) {
            SelectSlot(i);
            return;
        }
    }
    // Not on the hotbar: swap it into the selected slot's neighbour 4 (bare hands' home).
    for (int i = kHotbarSlotCount; i < Inventory::kSlots; ++i) {
        if (player_.Items().Slot(i).id == item) {
            InventoryMove(i, 3);
            SelectSlot(3);
            return;
        }
    }
}

WeaponKind GameSession::HeldWeapon() const {
    const ItemStack& s = player_.Items().Slot(selectedSlot_);
    return s.Empty() ? WeaponKind::None : WeaponKindOf(s.id);
}

float GameSession::WeaponBonus(const WeaponDef& w, int hitsPerAttack) const {
    // The player's Attack is per sword swing (2 a second): slow weapons get more of it per hit, fast ones less,
    // so it adds the same damage per second whatever the weapon.
    return player_.AttackBonus() * (w.interval / 0.5f) / static_cast<float>(std::max(1, hitsPerAttack));
}

std::vector<int> GameSession::WeaponTargets(Vector2 center, float radius) const {
    std::vector<int> out;
    for (const Unit& u : units_.Units()) {
        if (!u.alive || u.kind == UnitKind::BossPart) continue;
        if (u.kind == UnitKind::Wild && (u.dormant || u.wildState == WildState::Leaving)) continue;
        if (Distance(u.position, center) - u.radius <= radius) out.push_back(u.id);
    }
    return out;
}

bool GameSession::WeaponHit(int unit, const WeaponDef& w, float damage, Vector2 from, Vector2 at, float stun, bool allowCrit) {
    Unit* u = units_.Get(unit);
    if (u == nullptr || !u->alive || damage <= 0.0f) return false;
    const int target = units_.WeakPoint(unit, at);
    float dmg = damage;
    const WildSpecies* species = u->kind == UnitKind::Wild ? wildlife_.SpeciesOf(*u) : nullptr;
    const bool big = u->isBoss || u->kind == UnitKind::Boss || (species != nullptr && species->elite);
    if (big) dmg *= w.bossBonus;
    const bool crit = allowCrit && w.critChance > 0.0f && std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) < w.critChance;
    if (crit) dmg *= w.critMultiplier;
    const Vector2 dir = Normalize(Sub(u->position, from));
    units_.Damage(target, dmg, crit ? Color{255, 214, 90, 255} : Color{255, 236, 200, 255}, effects_, false, DamageSource::Player);
    if (crit) effects_.Text({u->position.x + 18.0f, u->position.y - u->radius - 34.0f}, "CRIT!", Color{255, 210, 80, 255}, 22.0f, 0.8f);
    if (u->alive && u->kind == UnitKind::Wild && w.knock > 0.0f) {
        u->knockVelocity = Add(u->knockVelocity, Scale(dir, w.knock * Clamp(24.0f / u->radius, 0.5f, 1.4f)));
    }
    // Staggers only on animals, never twice in a row on the same one (bosses and Celestials never stagger).
    if (stun > 0.0f && u->alive && u->kind == UnitKind::Wild && !u->isBoss) {
        const bool guarded = std::any_of(stunGuard_.begin(), stunGuard_.end(), [&](const auto& g) { return g.first == unit; });
        if (!guarded) {
            u->status.Apply(StatusType::Shock, stun, 0.0f);
            stunGuard_.push_back({unit, stun + 3.0f});
            effects_.Text({u->position.x, u->position.y - u->radius - 52.0f}, "STAGGERED", Color{255, 200, 110, 255}, 19.0f, 0.9f);
        }
    }
    weaponvfx::Hit(effects_, w.kind, Add(u->position, Scale(dir, -u->radius * 0.5f)), dir, crit, w.shake >= 0.2f);
    PlaySfx(Sfx(w.kind, "hit"), u->position, SoundPriority::Impact, crit ? 0.95f : 0.8f, 0.045f);
    return true;
}

void GameSession::UpdateWeapon(float dt, const FrameInput& input, World& world) {
    WeaponAnim& a = weaponAnim_;
    a.time += dt;
    a.cooldown = std::max(0.0f, a.cooldown - dt);
    for (auto& g : stunGuard_) g.second -= dt;
    stunGuard_.erase(std::remove_if(stunGuard_.begin(), stunGuard_.end(), [](const auto& g) { return g.second <= 0.0f; }),
                     stunGuard_.end());

    // Delayed melee strikes (the blow lands part-way through the swing).
    for (PendingStrike& s : strikes_) {
        s.delay -= dt;
        if (s.delay > 0.0f) continue;
        const WeaponDef& w = GetWeaponDef(s.weapon);
        if (s.wave) {
            WeaponShot wave;
            wave.weapon = s.weapon;
            wave.kind = ShotKind::Wave;
            wave.charged = true;
            wave.position = Add(player_.Position(), Scale(s.dir, player_.Radius() + 30.0f));
            wave.velocity = Scale(s.dir, 1050.0f);
            wave.range = w.chargedRange;
            wave.damage = w.chargedDamage + WeaponBonus(w, 1);
            wave.radius = w.width * 0.5f;
            wave.pierce = 999;
            weaponShots_.push_back(wave);
            PlaySfx(Sfx(s.weapon, "wave"), player_.Position(), SoundPriority::Skill, 0.9f);
        } else {
            WeaponMelee(w, s.charged, s.dir);
        }
        s.delay = -100.0f;
    }
    strikes_.erase(std::remove_if(strikes_.begin(), strikes_.end(), [](const PendingStrike& s) { return s.delay < -50.0f; }), strikes_.end());

    // Shadow Dash / Lunge: the player is carried forward and hits everything brushed on the way.
    if (dashTime_ > 0.0f) {
        dashTime_ -= dt;
        a.dash = std::max(0.0f, dashTime_);
        Vector2 p = Add(player_.Position(), Scale(dashDir_, dashSpeed_ * dt));
        collision_.ResolveCircle(world, p, player_.Radius(), 4, CollisionSystem::Mode::Walker);
        player_.SetPosition(p);
        const WeaponDef& w = GetWeaponDef(dashWeapon_);
        weaponvfx::Dash(effects_, dashWeapon_, p, dashDir_, dt, chargeAcc_);
        for (int id : WeaponTargets(p, player_.Radius() + 26.0f)) {
            if (std::find(dashHit_.begin(), dashHit_.end(), id) != dashHit_.end()) continue;
            dashHit_.push_back(id);
            const Unit* u = units_.Get(id);
            const Vector2 at = u != nullptr ? u->position : p;
            if (dashWeapon_ == WeaponKind::DualDaggers) {
                const float per = w.chargedDamage + WeaponBonus(w, 5) * 0.6f;
                for (int k = 0; k < 5; ++k) WeaponHit(id, w, per, p, at, 0.0f);
                weaponvfx::Swing(effects_, WeaponKind::DualDaggers, at, std::atan2(dashDir_.y, dashDir_.x), 40.0f, 3.0f, true);
            } else {
                WeaponHit(id, w, w.chargedDamage + WeaponBonus(w, 1), p, at, 0.0f);
            }
        }
        if (dashTime_ <= 0.0f) {
            a.dash = 0.0f;
            dashWeapon_ = WeaponKind::None;
        }
    }

    const WeaponKind wk = HeldWeapon();
    if (wk != a.weapon) chargedQueued_ = false;  // switched weapons
    a.weapon = wk;
    if (wk == WeaponKind::None) {
        weaponHeld_ = false;
        a.charging = false;
        a.charge = 0.0f;
        return;
    }
    const WeaponDef& w = GetWeaponDef(wk);
    a.interval = w.interval;
    Vector2 aim = Sub(input.aimWorld, player_.Position());
    aimDistance_ = Length(aim);
    aim = Length(aim) > 1.0f ? Normalize(aim) : FromAngle(player_.Facing());

    if (chargedQueued_ && a.cooldown <= 0.0f && dashTime_ <= 0.0f) {
        chargedQueued_ = false;
        WeaponAttack(w, true, aim, world);
    }
    if (input.usePressed && dashTime_ <= 0.0f) {
        chargedQueued_ = false;
        weaponHeld_ = true;
        weaponHold_ = 0.0f;
        attackedThisPress_ = false;
        if (a.cooldown <= 0.0f) {
            WeaponAttack(w, false, aim, world);
            attackedThisPress_ = true;
        }
    }
    if (weaponHeld_ && input.useHeld) {
        weaponHold_ += dt;
        const float before = a.charge;
        a.charging = weaponHold_ > kChargeDelay;
        a.charge = a.charging ? std::min(1.0f, (weaponHold_ - kChargeDelay) / std::max(0.1f, w.chargeTime)) : 0.0f;
        if (a.charging && before <= 0.0f) PlaySfx("weapon/charge", player_.Position(), SoundPriority::Basic, 0.55f);
        if (a.charge >= 1.0f && before < 1.0f) {
            weaponvfx::ChargeReady(effects_, wk, player_.Position());
            PlaySfx("weapon/charge_ready", player_.Position(), SoundPriority::Skill, 0.8f);
        }
        if (a.charging) weaponvfx::Charge(effects_, wk, player_.Position(), a.charge, dt, chargeAcc_);
    } else if (weaponHeld_) {  // released
        weaponHeld_ = false;
        if (a.charge >= 1.0f && a.cooldown <= 0.0f) {
            WeaponAttack(w, true, aim, world);
        } else if (a.charge >= 1.0f) {
            chargedQueued_ = true;  // still recovering: the charged attack goes off the moment it is ready
        } else if (!attackedThisPress_ && a.cooldown <= 0.0f) {
            WeaponAttack(w, false, aim, world);  // pressed while still recovering: the attack comes on release
        }
        a.charging = false;
        a.charge = 0.0f;
        weaponHold_ = 0.0f;
    }
}

void GameSession::WeaponAttack(const WeaponDef& w, bool charged, Vector2 aim, World& world) {
    (void)world;
    WeaponAnim& a = weaponAnim_;
    a.time = 0.0f;
    a.duration = AttackDuration(w.kind, charged);
    a.charged = charged;
    a.combo += 1;
    a.aim = aim;
    const float speed = std::max(0.3f, player_.AttackSpeed());
    a.cooldown = (charged ? std::max(1.0f, w.interval) * 1.25f : w.interval) / speed;
    const Vector2 pos = player_.Position();
    const float R = player_.Radius();
    const float angle = std::atan2(aim.y, aim.x);

    if (!w.ranged) {
        PlaySfx(Sfx(w.kind, charged ? "charged" : "swing"), pos, SoundPriority::Basic, 0.75f, 0.03f);
        if (charged && (w.kind == WeaponKind::DualDaggers || w.kind == WeaponKind::Spear)) {
            dashWeapon_ = w.kind;
            dashDir_ = aim;
            dashSpeed_ = w.kind == WeaponKind::DualDaggers ? 1150.0f : 1000.0f;
            dashTime_ = w.chargedRange / dashSpeed_;
            dashHit_.clear();
            a.dash = dashTime_;
            if (w.kind == WeaponKind::Spear) weaponvfx::Thrust(effects_, pos, aim, w.chargedRange, true);
            effects_.Shake(w.chargedShake);
            return;
        }
        if (charged && w.kind == WeaponKind::Greatsword) {
            strikes_.push_back({StrikeDelay(w.kind, true), w.kind, true, aim, false});
            strikes_.push_back({StrikeDelay(w.kind, true) + 0.04f, w.kind, true, aim, true});
            return;
        }
        strikes_.push_back({StrikeDelay(w.kind, charged), w.kind, charged, aim, false});
        if (w.kind == WeaponKind::DualDaggers) strikes_.push_back({StrikeDelay(w.kind, charged) + 0.08f, w.kind, charged, aim, false});
        return;
    }

    // Ranged: the projectile leaves the weapon's muzzle.
    const Vector2 muzzle = Add(pos, Scale(aim, R + (w.kind == WeaponKind::CrystalLauncher ? 46.0f : 34.0f)));
    WeaponShot s;
    s.weapon = w.kind;
    s.charged = charged;
    s.position = muzzle;
    switch (w.kind) {
        case WeaponKind::HeavyCrossbow:
            s.kind = ShotKind::Bolt;
            s.velocity = Scale(aim, charged ? 2100.0f : w.speed);
            s.range = charged ? w.chargedRange : w.range;
            s.damage = (charged ? w.chargedDamage : w.damage) + WeaponBonus(w, 1);
            s.radius = charged ? 14.0f : 10.0f;
            s.pierce = charged ? 6 : w.pierce;
            break;
        case WeaponKind::ArcaneStaff:
            s.kind = ShotKind::Orb;
            s.velocity = Scale(aim, charged ? 700.0f : w.speed);
            s.range = Clamp(aimDistance_ - R, 140.0f, w.range);  // bursts at the cursor (or the first enemy on the way)
            s.damage = charged ? 0.0f : w.damage;
            s.radius = charged ? 24.0f : 16.0f;
            break;
        default:  // Crystal Launcher
            s.kind = ShotKind::Shell;
            s.velocity = Scale(aim, charged ? 480.0f : w.speed);
            s.range = Clamp(aimDistance_ - R, 160.0f, w.range);
            s.damage = w.damage;
            s.radius = charged ? 30.0f : 22.0f;
            break;
    }
    weaponShots_.push_back(s);
    weaponvfx::Muzzle(effects_, w.kind, muzzle, aim, charged);
    effects_.Shake(charged ? w.chargedShake * 0.4f : w.shake * 0.3f);
    PlaySfx(Sfx(w.kind, charged ? "charged" : "shot"), pos, SoundPriority::Skill, 0.85f, 0.03f);
    if (w.kind == WeaponKind::HeavyCrossbow) effects_.SoundLater("weapon/crossbow_reload", pos, 0.35f, 2, 0.6f);
    (void)angle;
}

void GameSession::WeaponMelee(const WeaponDef& w, bool charged, Vector2 dir) {
    const Vector2 pos = player_.Position();
    const float R = player_.Radius();
    const float angle = std::atan2(dir.y, dir.x);
    int landed = 0;
    switch (w.attack) {
        case WeaponAttack::Arc: {
            const float reach = R + w.reach;
            const float bonus = WeaponBonus(w, w.hits);
            std::vector<std::pair<float, int>> hits;
            for (int id : WeaponTargets(pos, reach)) {
                const Unit* u = units_.Get(id);
                const float d = std::max(1.0f, Distance(u->position, pos));
                const float widen = std::asin(Clamp(u->radius / d, 0.0f, 1.0f));
                if (AngleBetween(std::atan2(u->position.y - pos.y, u->position.x - pos.x), angle) <= w.arc * 0.5f + widen) hits.push_back({d, id});
            }
            std::sort(hits.begin(), hits.end());
            const std::size_t cap = w.kind == WeaponKind::DualDaggers ? 2u : 8u;
            for (std::size_t i = 0; i < hits.size() && i < cap; ++i) {
                const Unit* u = units_.Get(hits[i].second);
                if (u != nullptr && WeaponHit(hits[i].second, w, w.damage + bonus, pos, u->position, 0.0f)) ++landed;
            }
            weaponvfx::Swing(effects_, w.kind, pos, angle, reach, w.arc, charged);
            break;
        }
        case WeaponAttack::Thrust: {
            const float length = R + w.reach;
            for (int id : WeaponTargets(Add(pos, Scale(dir, length * 0.5f)), length * 0.5f + w.width)) {
                const Unit* u = units_.Get(id);
                const Vector2 rel = Sub(u->position, pos);
                const float along = math::Dot(rel, dir);
                const float side = std::fabs(rel.x * dir.y - rel.y * dir.x);
                if (along < -u->radius || along > length + u->radius || side > w.width * 0.5f + u->radius) continue;
                if (WeaponHit(id, w, w.damage + WeaponBonus(w, 1), pos, u->position, 0.0f)) ++landed;
            }
            weaponvfx::Thrust(effects_, Add(pos, Scale(dir, R * 0.8f)), dir, w.reach, false);
            break;
        }
        case WeaponAttack::Slam: {
            const Vector2 center = charged ? pos : Add(pos, Scale(dir, R + w.reach));
            const float radius = charged ? w.chargedAoe : w.aoe;
            for (int id : WeaponTargets(center, radius)) {
                const Unit* u = units_.Get(id);
                // Earthshatter: full damage at the heart, 60 % at the edge.
                const float k = charged ? 1.0f - 0.4f * Clamp(Distance(u->position, center) / radius, 0.0f, 1.0f) : 1.0f;
                const float dmg = (charged ? w.chargedDamage : w.damage) * k + WeaponBonus(w, 1);
                if (WeaponHit(id, w, dmg, center, u->position, charged ? w.chargedStun : w.stun)) ++landed;
            }
            weaponvfx::Slam(effects_, center, radius, charged);
            PlaySfx(Sfx(w.kind, charged ? "quake" : "slam"), center, SoundPriority::Impact, 1.0f);
            effects_.Shake(charged ? w.chargedShake : w.shake);
            break;
        }
        default: break;
    }
    if (landed > 0 && w.attack != WeaponAttack::Slam) effects_.Shake(w.shake);
}

void GameSession::WeaponExplode(const WeaponShot& s, Vector2 at) {
    const WeaponDef& w = GetWeaponDef(s.weapon);
    const float radius = s.charged ? w.chargedAoe : w.aoe;
    const float damage = (s.charged ? w.chargedDamage : w.aoeDamage) + WeaponBonus(w, 1);
    for (int id : WeaponTargets(at, radius)) {
        if (const Unit* u = units_.Get(id)) WeaponHit(id, w, damage, at, u->position, 0.0f);
    }
    weaponvfx::Explode(effects_, s.weapon, at, radius, s.charged);
    PlaySfx(Sfx(s.weapon, s.charged ? "boom_big" : "boom"), at, SoundPriority::Impact, 1.0f);
    effects_.Shake(s.charged ? w.chargedShake : w.shake);
    // Crystal Launcher: crystals fly out of the blast.
    const int shards = s.charged ? w.chargedShards : w.shards;
    for (int i = 0; i < shards; ++i) {
        WeaponShot sh;
        sh.weapon = s.weapon;
        sh.kind = ShotKind::Shard;
        sh.charged = s.charged;
        const float a = 2.0f * kPi * (static_cast<float>(i) + 0.3f * effects_.RandomUnit()) / static_cast<float>(shards);
        sh.position = Add(at, Scale(FromAngle(a), radius * 0.35f));
        sh.velocity = Scale(FromAngle(a), 720.0f);
        sh.range = s.charged ? 260.0f : 190.0f;
        sh.damage = w.shardDamage;
        sh.radius = 9.0f;
        weaponShots_.push_back(sh);
    }
    // Arcane Nova: a burning field stays for a moment.
    if (s.weapon == WeaponKind::ArcaneStaff && s.charged && w.fieldSeconds > 0.0f) {
        WeaponShot f;
        f.weapon = s.weapon;
        f.kind = ShotKind::Field;
        f.charged = true;
        f.position = at;
        f.radius = radius * 0.75f;
        f.damage = w.fieldDamage;
        f.life = w.fieldSeconds;
        f.tick = 0.4f;
        weaponShots_.push_back(f);
    }
}

void GameSession::UpdateWeaponShots(float dt, World& world) {
    std::vector<int> nearby;
    const std::size_t count = weaponShots_.size();  // explosions append shards / fields: handled next frame
    for (std::size_t i = 0; i < count; ++i) {
        WeaponShot s = weaponShots_[i];  // a copy: WeaponExplode may grow the vector
        if (s.done) continue;
        s.age += dt;
        const WeaponDef& w = GetWeaponDef(s.weapon);
        if (s.kind == ShotKind::Field) {
            s.life -= dt;
            s.tick -= dt;
            weaponvfx::Field(effects_, s.position, s.radius, dt, s.trail);
            if (s.tick <= 0.0f) {
                s.tick += 0.4f;
                for (int id : WeaponTargets(s.position, s.radius)) {
                    if (const Unit* u = units_.Get(id)) WeaponHit(id, w, s.damage, s.position, u->position, 0.0f, false);
                }
            }
            if (s.life <= 0.0f) s.done = true;
            weaponShots_[i] = s;
            continue;
        }
        const Vector2 step = Scale(s.velocity, dt);
        s.position = Add(s.position, step);
        s.travelled += Length(step);
        weaponvfx::Trail(effects_, s.weapon, static_cast<int>(s.kind), s.charged, s.position, s.velocity, dt, s.trail);
        // Enemies.
        for (int id : WeaponTargets(s.position, s.radius)) {
            if (s.done) break;
            if (std::find(s.hit.begin(), s.hit.end(), id) != s.hit.end()) continue;
            const Unit* u = units_.Get(id);
            if (u == nullptr) continue;
            if (s.kind == ShotKind::Orb || s.kind == ShotKind::Shell) {
                if (s.damage > 0.0f) WeaponHit(id, w, s.damage, s.position, u->position, 0.0f, false);
                WeaponExplode(s, s.position);
                s.done = true;
                break;
            }
            s.hit.push_back(id);
            WeaponHit(id, w, s.damage, s.position, u->position, 0.0f, s.kind != ShotKind::Shard);
            if (s.kind == ShotKind::Bolt) {
                s.damage *= w.pierceFalloff;
                if (--s.pierce <= 0) s.done = true;
            } else if (s.kind == ShotKind::Shard) {
                s.done = true;
            }
        }
        if (s.done) {
            weaponShots_[i] = s;
            continue;
        }
        // Trees, rocks and the world edge stop bolts, orbs and shells (waves and shards fly over props).
        bool blocked = world.GetTerrain().Edge(s.position) < 0.0f;
        if (!blocked && (s.kind == ShotKind::Bolt || s.kind == ShotKind::Orb || s.kind == ShotKind::Shell)) {
            world.QueryColliders(s.position, s.radius, nearby);
            for (int id : nearby) {
                const WorldProp& p = world.Props()[static_cast<std::size_t>(id)];
                if (p.active && p.colliderRadius > 0.0f && Distance(p.position, s.position) < p.colliderRadius + s.radius * 0.5f) blocked = true;
            }
        }
        if (blocked || s.travelled >= s.range) {
            if (s.kind == ShotKind::Orb || s.kind == ShotKind::Shell) {
                WeaponExplode(s, s.position);
            } else if (s.kind == ShotKind::Bolt) {
                weaponvfx::Hit(effects_, s.weapon, s.position, Normalize(s.velocity), false, false);
                if (blocked) PlaySfx(Sfx(s.weapon, "hit"), s.position, SoundPriority::Basic, 0.5f, 0.05f);
            }
            s.done = true;
        }
        weaponShots_[i] = s;
    }
    weaponShots_.erase(std::remove_if(weaponShots_.begin(), weaponShots_.end(), [](const WeaponShot& s) { return s.done; }),
                       weaponShots_.end());
}

}  // namespace elymon
