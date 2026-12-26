// Weapon Expansion (2026-12-15): the seven Shop weapons in GameSession. Tap LMB = attack; keep it held once the
// weapon is ready = charge; release at a full charge = the charged attack. Melee strikes land after a short wind-up
// (the Warhammer's much later), ranged weapons fire projectiles kept in weaponShots_. Numbers in core/Weapons.cpp.
#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "systems/BossVfx.h"
#include "systems/ElementVfx.h"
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
        case WeaponKind::ArcaneStaff:
        case WeaponKind::ElemenStaff: return charged ? 0.45f : 0.34f;
        case WeaponKind::CrystalLauncher: return charged ? 0.55f : 0.42f;
        case WeaponKind::StarfallGlaive: return charged ? 1.15f : 0.48f;
        default: return 0.3f;
    }
}

float StrikeDelay(WeaponKind w, bool charged) {
    switch (w) {
        case WeaponKind::Greatsword: return charged ? 0.18f : 0.13f;
        case WeaponKind::DualDaggers: return 0.05f;
        case WeaponKind::Warhammer: return charged ? 0.42f : 0.3f;
        case WeaponKind::Spear: return 0.07f;
        case WeaponKind::StarfallGlaive: return charged ? 0.74f : 0.17f;  // Nova: circle, crystals and spin come first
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
        case WeaponKind::StarfallGlaive: return "glaive";
        default: return "greatsword";
    }
}

std::string Sfx(WeaponKind w, const char* what) { return std::string("weapon/") + SoundKey(w) + "_" + what; }

// ElemenStaff: only the sounds of the element in hand, never a "weapon/*" one (owner 2026-12-26: the Arcane Staff's
// chimes must all go). Fire, Ice and Water have their own set (systems/ElemenStaffAudio.cpp), the others reuse theirs.
// `field` loops while the ground left by the charged orb lasts (nullptr: that element leaves none). `level` evens out
// the borrowed sounds, which used to have the staff's own layer over them; the blasts are loud enough as they are.
struct ElemenSounds {
    const char *shot, *burst, *charge, *ready, *release, *blast, *field;
    float level;
};
const ElemenSounds& ElemenSfx(int e) {
    static const ElemenSounds k[kStaffElements] = {
        {"boss/roots", "boss/roots", "boss/creak", "boss/roots", "boss/roots", "boss/sprout", "boss/creak", 1.15f},
        {"elemen/fire_shot", "elemen/fire_burst", "elemen/fire_charge", "elemen/fire_ready", "elemen/fire_release", "elemen/fire_blast",
         "elemen/fire_field", 1.0f},
        {"elemen/ice_shot", "elemen/ice_burst", "elemen/ice_charge", "elemen/ice_ready", "elemen/ice_release", "elemen/ice_blast",
         "elemen/ice_field", 1.0f},
        {"elemen/water_shot", "elemen/water_burst", "elemen/water_charge", "elemen/water_ready", "elemen/water_release",
         "elemen/water_blast", "elemen/water_field", 1.0f},
        {"quake/impact", "quake/impact", "quake/grind", "quake/impact", "quake/impact", "quake/slam", nullptr, 1.2f},
        {"thunder/bolt_hit", "thunder/bolt_hit", "thunder/static_build", "thunder/bolt_hit", "thunder/bolt_hit", "thunder/clap_huge",
         nullptr, 1.0f},
        {"venom/splat", "venom/splat", "venom/bubble", "venom/splat", "venom/splat", "venom/burst_big", "venom/sizzle_loop", 1.4f},
    };
    return k[std::clamp(e, 0, kStaffElements - 1)];
}

constexpr float kLightningPace = 0.7f;  // ElemenStaff Lightning attacks this much faster (interval x 0.7)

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
    lastWeapon_.clear();
    iceMarks_.clear();
    weaponHold_ = 0.0f;
    weaponHeld_ = false;
    dashTime_ = 0.0f;
    dashWeapon_ = WeaponKind::None;
    chargedQueued_ = false;
    glaiveEnergy_ = 0;
    novaCooldown_ = 0.0f;
    nova_ = {};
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
        if (!u.alive) continue;
        if (u.kind == UnitKind::BossPart) {  // a weak point on a boss in reach is struck through that boss (UnitSystem::WeakPoint)
            const Unit* owner = units_.Get(u.ownerUnit);
            if (owner != nullptr && owner->alive && Distance(owner->position, center) - owner->radius <= radius) continue;
        }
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
    // Kill credit for the Arcane Staff's evolution: the last Shop weapon that hit this unit.
    const auto lw = std::find_if(lastWeapon_.begin(), lastWeapon_.end(), [&](const auto& e) { return e.first == unit; });
    if (lw != lastWeapon_.end()) lw->second = w.kind;
    else lastWeapon_.push_back({unit, w.kind});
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
    weaponvfx::Hit(effects_, w.kind, Add(u->position, Scale(dir, -u->radius * 0.5f)), dir, crit, w.shake >= 0.2f, staffElement_);
    // The ElemenStaff's hits are heard through its burst and the ground it leaves, not once per enemy per tick.
    if (w.kind != WeaponKind::ElemenStaff) PlaySfx(Sfx(w.kind, "hit"), u->position, SoundPriority::Impact, crit ? 0.95f : 0.8f, 0.045f);
    return true;
}

float GameSession::AttackReady() const {
    auto ready = [](float left, float total) { return total > 0.0f ? Clamp(1.0f - left / total, 0.0f, 1.0f) : 1.0f; };
    const HeldItem item = equipment_.SelectedItem();
    if (IsTool(item)) return player_.IsSwinging() ? player_.SwingProgress() : 1.0f;
    if (item == HeldItem::Weapon) return ready(weaponAnim_.cooldown, weaponAnim_.cooldownTotal);
    if (item == HeldItem::Bow) return ready(bowCooldown_, config_.items.bowCooldown);
    if (item == HeldItem::Feeder) return ready(feederCooldown_, config_.items.feederCooldown);
    if (item == HeldItem::Apple || item == HeldItem::Food) return ready(appleCooldown_, config_.items.appleCooldown);
    return 1.0f;
}

void GameSession::UpdateWeapon(float dt, const FrameInput& input, World& world) {
    WeaponAnim& a = weaponAnim_;
    a.time += dt;
    a.cooldown = std::max(0.0f, a.cooldown - dt);
    novaCooldown_ = std::max(0.0f, novaCooldown_ - dt);
    nova_.age += dt;
    for (auto& g : stunGuard_) g.second -= dt;
    stunGuard_.erase(std::remove_if(stunGuard_.begin(), stunGuard_.end(), [](const auto& g) { return g.second <= 0.0f; }),
                     stunGuard_.end());
    for (IceMark& m : iceMarks_) m.time -= dt;
    iceMarks_.erase(std::remove_if(iceMarks_.begin(), iceMarks_.end(), [](const IceMark& m) { return m.time <= 0.0f; }), iceMarks_.end());
    if (lastWeapon_.size() > 256) lastWeapon_.erase(lastWeapon_.begin(), lastWeapon_.begin() + 128);  // units long gone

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
            const bool astral = s.weapon == WeaponKind::StarfallGlaive;
            wave.position = Add(player_.Position(), Scale(s.dir, player_.Radius() + 30.0f));
            wave.velocity = Scale(s.dir, astral ? 900.0f : 1050.0f);
            wave.range = astral ? kAstralWaveRange : w.chargedRange;
            wave.damage = (astral ? kAstralWaveDamage : w.chargedDamage) + WeaponBonus(w, 1);
            wave.radius = w.width * 0.5f;
            wave.pierce = 999;
            weaponShots_.push_back(wave);
            if (astral) weaponvfx::AstralWave(effects_, wave.position, s.dir);
            PlaySfx(Sfx(s.weapon, "wave"), player_.Position(), SoundPriority::Skill, 0.9f);
        } else {
            if (s.charged && s.weapon == WeaponKind::StarfallGlaive) StarfallNova(w, world);
            else WeaponMelee(w, s.charged, s.dir, s.step, s.energy);
        }
        s.delay = -100.0f;
    }
    strikes_.erase(std::remove_if(strikes_.begin(), strikes_.end(), [](const PendingStrike& s) { return s.delay < -50.0f; }), strikes_.end());

    // Shadow Dash / Lunge: the player is carried forward and hits everything brushed on the way.
    if (dashTime_ > 0.0f) {
        dashTime_ -= dt;
        a.dash = std::max(0.0f, dashTime_);
        Vector2 p = Add(player_.Position(), Scale(dashDir_, dashSpeed_ * dt));
        const CollisionSystem::Mode ground = PlayerGround(world, p);
        const Vector2 wanted = p;
        collision_.ResolveCircle(world, p, player_.Radius(), 4, ground);
        if (Distance(player_.Position(), p) < dashSpeed_ * dt * 0.3f) ShotStopped(world, wanted, player_.Radius());  // it stops the dash and breaks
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
    if (wk == WeaponKind::ElemenStaff) weaponvfx::ElemenAura(effects_, staffElement_, player_.Position(), dt, auraAcc_);
    const bool specialReady = wk != WeaponKind::StarfallGlaive || novaCooldown_ <= 0.0f;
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
        if (!specialReady && weaponHold_ > kChargeDelay) {  // the Nova recharges: the hold starts counting once it is back
            weaponHold_ = kChargeDelay;
            Deny("Starfall Nova is ready in " + std::to_string(static_cast<int>(std::ceil(novaCooldown_))) + " s.", 2.0f);
        }
        const float before = a.charge;
        a.charging = weaponHold_ > kChargeDelay;
        a.charge = a.charging ? std::min(1.0f, (weaponHold_ - kChargeDelay) / std::max(0.1f, w.chargeTime)) : 0.0f;
        const ElemenSounds* elemen = wk == WeaponKind::ElemenStaff ? &ElemenSfx(staffElement_) : nullptr;
        if (a.charging && before <= 0.0f) {
            PlaySfx(elemen ? elemen->charge : "weapon/charge", player_.Position(), SoundPriority::Basic, elemen ? 0.7f * elemen->level : 0.55f);
        }
        if (a.charge >= 1.0f && before < 1.0f) {
            weaponvfx::ChargeReady(effects_, wk, player_.Position(), staffElement_);
            PlaySfx(elemen ? elemen->ready : "weapon/charge_ready", player_.Position(), SoundPriority::Skill, 0.8f * (elemen ? elemen->level : 1.0f));
        }
        if (a.charging) weaponvfx::Charge(effects_, wk, player_.Position(), a.charge, dt, chargeAcc_, staffElement_);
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
    const float sinceLast = a.charged ? 1.0e6f : a.time;
    a.time = 0.0f;
    a.duration = AttackDuration(w.kind, charged);
    a.charged = charged;
    a.combo += 1;
    a.step = charged || sinceLast > w.interval + 0.7f ? 0 : (a.step + 1) % kGlaiveSteps;
    a.aim = aim;
    const float speed = std::max(0.3f, player_.AttackSpeed());
    a.cooldown = (charged ? std::max(1.0f, w.interval) * 1.25f : w.interval) / speed;
    if (w.kind == WeaponKind::ElemenStaff && staffElement_ == static_cast<int>(elymon::StaffElement::Lightning)) a.cooldown *= kLightningPace;
    a.cooldownTotal = a.cooldown;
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
        if (w.kind == WeaponKind::StarfallGlaive) {
            const float land = StrikeDelay(w.kind, charged);
            const bool release = !charged && glaiveEnergy_ >= kGlaiveEnergyMax;  // Astral Resonance: this swing lets it go
            strikes_.push_back({land, w.kind, charged, aim, false, a.step, !charged && !release});
            if (release) {
                glaiveEnergy_ = 0;
                strikes_.push_back({land + 0.03f, w.kind, false, aim, true});
            }
            if (charged) {
                novaCooldown_ = kNovaCooldown;
                weaponvfx::NovaGather(effects_, pos, w.chargedAoe, land);
            }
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
    s.element = staffElement_;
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
        case WeaponKind::ElemenStaff:
            s.kind = ShotKind::Orb;
            s.velocity = Scale(aim, charged ? 700.0f : w.speed);
            s.range = Clamp(aimDistance_ - R, 140.0f, w.range);  // bursts at the cursor (or the first enemy on the way)
            s.damage = charged ? 0.0f : w.damage;
            s.radius = charged ? (w.kind == WeaponKind::ElemenStaff ? 30.0f : 24.0f) : 16.0f;
            break;
        default:  // Crystal Launcher
            s.kind = ShotKind::Shell;
            s.velocity = Scale(aim, charged ? 860.0f : w.speed);
            s.range = Clamp(aimDistance_ - R, 160.0f, w.range);
            s.damage = w.damage;
            s.radius = charged ? 30.0f : 22.0f;
            break;
    }
    weaponShots_.push_back(s);
    weaponvfx::Muzzle(effects_, w.kind, muzzle, aim, charged, staffElement_);
    effects_.Shake(charged ? w.chargedShake * 0.4f : w.shake * 0.3f);
    if (w.kind == WeaponKind::ElemenStaff) {
        const ElemenSounds& sfx = ElemenSfx(staffElement_);
        PlaySfx(charged ? sfx.release : sfx.shot, pos, SoundPriority::Skill, (charged ? 0.85f : 0.7f) * sfx.level, 0.03f);
    } else {
        PlaySfx(Sfx(w.kind, charged ? "charged" : "shot"), pos, SoundPriority::Skill, 0.85f, 0.03f);
    }
    if (w.kind == WeaponKind::HeavyCrossbow) effects_.SoundLater("weapon/crossbow_reload", pos, 0.35f, 2, 0.6f);
    (void)angle;
}

// Starfall Nova bursts: everything inside the circle is hit exactly once.
void GameSession::StarfallNova(const WeaponDef& w, const World& world) {
    const Vector2 at = player_.Position();
    for (int id : WeaponTargets(at, w.chargedAoe)) {
        if (const Unit* u = units_.Get(id)) WeaponHit(id, w, w.chargedDamage + WeaponBonus(w, 1), at, u->position, 0.0f);
    }
    const Terrain& land = world.GetTerrain();
    nova_ = {at, 0.0f, 1.0f + 97.0f * effects_.RandomUnit(), !land.Valid() || land.Water(at) <= 0.0f || land.LiquidAt(at) == Terrain::Liquid::Ice};
    weaponvfx::Nova(effects_, at, w.chargedAoe, weaponvfx::Soil(land.Valid() ? land.BiomeAt(at) : Biome::VerdantForest), nova_.ground);
    PlaySfx("weapon/glaive_nova", at, SoundPriority::Ultimate, 1.0f);
    effects_.Shake(w.chargedShake);
}

void GameSession::WeaponMelee(const WeaponDef& w, bool charged, Vector2 dir, int step, bool energy) {
    const Vector2 pos = player_.Position();
    const float R = player_.Radius();
    const float angle = std::atan2(dir.y, dir.x);
    int landed = 0;
    switch (w.attack) {
        case WeaponAttack::Arc: {
            const float reach = R + w.reach;
            const float arc = w.kind == WeaponKind::StarfallGlaive && step == 2 ? 2.0f * kPi : w.arc;  // the spin
            const float bonus = WeaponBonus(w, w.hits);
            std::vector<std::pair<float, int>> hits;
            for (int id : WeaponTargets(pos, reach)) {
                const Unit* u = units_.Get(id);
                const float d = std::max(1.0f, Distance(u->position, pos));
                const float widen = std::asin(Clamp(u->radius / d, 0.0f, 1.0f));
                if (AngleBetween(std::atan2(u->position.y - pos.y, u->position.x - pos.x), angle) <= arc * 0.5f + widen) hits.push_back({d, id});
            }
            std::sort(hits.begin(), hits.end());
            const std::size_t cap = w.kind == WeaponKind::DualDaggers ? 2u : 8u;
            for (std::size_t i = 0; i < hits.size() && i < cap; ++i) {
                const Unit* u = units_.Get(hits[i].second);
                if (u != nullptr && WeaponHit(hits[i].second, w, w.damage + bonus, pos, u->position, 0.0f)) ++landed;
            }
            weaponvfx::Swing(effects_, w.kind, pos, angle, reach, arc, charged);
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
    if (landed > 0 && energy && glaiveEnergy_ < kGlaiveEnergyMax) {  // one per swing, however many it hit
        ++glaiveEnergy_;
        const bool full = glaiveEnergy_ == kGlaiveEnergyMax;
        weaponvfx::Resonance(effects_, pos, full);
        if (full) PlaySfx("weapon/glaive_resonance", pos, SoundPriority::Skill, 0.9f);
    }
}

void GameSession::WeaponExplode(const WeaponShot& s, Vector2 at) {
    const WeaponDef& w = GetWeaponDef(s.weapon);
    if (s.weapon == WeaponKind::ElemenStaff) {
        if (s.charged) {
            ElemenCharged(s, at);
            return;
        }
        // Normal orb: the burst hurts everything round it and lays the element on each one hit.
        const float dmg = w.aoeDamage + WeaponBonus(w, 1);
        for (int id : WeaponTargets(at, w.aoe)) {
            if (const Unit* u = units_.Get(id); u != nullptr && WeaponHit(id, w, dmg, at, u->position, 0.0f)) ElemenEffect(id, s.element, at, dmg);
        }
        weaponvfx::ElemenBurst(effects_, s.element, at, w.aoe, false);
        const ElemenSounds& sfx = ElemenSfx(s.element);
        PlaySfx(sfx.burst, at, SoundPriority::Impact, 0.9f * sfx.level, 0.04f);
        effects_.Shake(w.shake);
        return;
    }
    const float radius = s.charged ? w.chargedAoe : w.aoe;
    const float damage = (s.charged ? w.chargedDamage : w.aoeDamage) + WeaponBonus(w, 1);
    for (int id : WeaponTargets(at, radius)) {
        if (const Unit* u = units_.Get(id)) WeaponHit(id, w, damage, at, u->position, 0.0f);
    }
    weaponvfx::Explode(effects_, s.weapon, at, radius, s.charged);
    PlaySfx(Sfx(s.weapon, s.charged ? "boom_big" : "boom"), at, SoundPriority::Impact, 1.0f);
    effects_.Shake(s.charged ? w.chargedShake : w.shake);
    // Crystal Launcher (owner 2026-12-21): a cluster of crystal sparks scatters and each one bursts in turn, like a
    // firework shell (CrystalSpark). Fuses are staggered so the pops roll out one after another.
    const int shards = s.charged ? w.chargedShards : w.shards;
    for (int i = 0; i < shards; ++i) {
        WeaponShot sh;
        sh.weapon = s.weapon;
        sh.kind = ShotKind::Shard;
        sh.charged = s.charged;
        const float a = 2.0f * kPi * (static_cast<float>(i) + 0.5f * effects_.RandomUnit()) / static_cast<float>(shards);
        sh.position = Add(at, Scale(FromAngle(a), radius * 0.25f));
        sh.velocity = Scale(FromAngle(a), (s.charged ? 520.0f : 440.0f) + 260.0f * effects_.RandomUnit());
        sh.life = 0.18f + 0.42f * (static_cast<float>(i) + effects_.RandomUnit()) / static_cast<float>(shards);
        sh.range = 1.0e6f;
        sh.damage = w.shardDamage;
        sh.radius = 9.0f;
        sh.color = i;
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
    const std::size_t count = weaponShots_.size();  // explosions append shards / fields: handled next frame
    for (std::size_t i = 0; i < count; ++i) {
        WeaponShot s = weaponShots_[i];  // a copy: WeaponExplode may grow the vector
        if (s.done) continue;
        s.age += dt;
        const WeaponDef& w = GetWeaponDef(s.weapon);
        if (s.kind == ShotKind::Field && s.weapon == WeaponKind::ElemenStaff) {
            ElemenField(s, dt);
            weaponShots_[i] = s;
            continue;
        }
        if (s.kind == ShotKind::Shard && s.weapon == WeaponKind::CrystalLauncher) {
            // A crystal spark: slows as it flies, bursts when its fuse runs out or it touches an enemy.
            s.velocity = Scale(s.velocity, std::exp(-2.6f * dt));
            s.position = Add(s.position, Scale(s.velocity, dt));
            s.life -= dt;
            weaponvfx::Trail(effects_, s.weapon, static_cast<int>(s.kind), s.charged, s.position, s.velocity, dt, s.trail, s.color);
            const bool touch = !WeaponTargets(s.position, s.radius).empty();
            if (s.life <= 0.0f || touch || world.GetTerrain().Edge(s.position) < 0.0f) {
                CrystalSpark(s, s.position);
                s.done = true;
            }
            weaponShots_[i] = s;
            continue;
        }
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
        weaponvfx::Trail(effects_, s.weapon, static_cast<int>(s.kind), s.charged, s.position, s.velocity, dt, s.trail, s.element);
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
            blocked = ShotStopped(world, s.position, s.radius * 0.5f);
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

// ---------------------------------------------------------------------------------------------
// Crystal Launcher sparks, Arcane Staff evolution, ElemenStaff (owner 2026-12-21; trial numbers)
// ---------------------------------------------------------------------------------------------
void GameSession::CrystalSpark(const WeaponShot& s, Vector2 at) {
    const WeaponDef& w = GetWeaponDef(s.weapon);
    const float radius = s.charged ? 80.0f : 66.0f;
    for (int id : WeaponTargets(at, radius)) {
        if (const Unit* u = units_.Get(id)) WeaponHit(id, w, s.damage, at, u->position, 0.0f, false);
    }
    weaponvfx::CrystalPop(effects_, at, s.color, s.charged);
    PlaySfx("weapon/crystal_pop", at, SoundPriority::Basic, 0.6f, 0.035f, 0.9f + 0.25f * effects_.RandomUnit());
    effects_.Shake(0.03f);
}

void GameSession::DevStaffKit() {
    DevSampleItems();
    player_.SetLevel(50);
    Inventory& inv = player_.Items();
    const int gold = inv.gold;
    inv = Inventory{};
    inv.gold = gold;
    inv.Slot(0) = ItemStack{ItemId::ElemenStaff, 1};  // no Arcane Staff: the ElemenStaff replaced it (owner 2026-12-22)
    inv.Slot(1) = ItemStack{ItemId::StarfallGlaive, 1};
    inv.Slot(2) = ItemStack{ItemId::CrystalLauncher, 1};
    inv.Slot(3) = ItemStack{ItemId::Meat, GetItemInfo(ItemId::Meat).stack};
    staffStacks_ = kStaffEvolution;
    DevWearArmor(ArmorSet::Celestial);
    ResetWeapons();
    SelectSlot(0);
    RefreshHeld();
    SyncGear();
    player_.Heal(player_.MaxHp());
}

void GameSession::DevArsenal() {
    player_.SetLevel(50);
    Inventory& inv = player_.Items();
    const int gold = inv.gold;
    inv = Inventory{};
    inv.gold = gold;
    const ItemId order[] = {ItemId::Greatsword, ItemId::DualDaggers, ItemId::Warhammer, ItemId::Spear, ItemId::HeavyCrossbow,
                            ItemId::ArcaneStaff, ItemId::CrystalLauncher, ItemId::ElemenStaff, ItemId::StarfallGlaive,
                            ItemId::SerpentFang, ItemId::ExecutionCleaver, ItemId::Sword, ItemId::Bow, ItemId::AppleCrossbow,
                            ItemId::Axe, ItemId::Pickaxe, ItemId::Arrow, ItemId::Apple};
    static_assert(std::size(order) == 2 * Inventory::kHotbar);
    int slot = 0;
    for (ItemId id : order) inv.Slot(slot++) = ItemStack{id, GetItemInfo(id).stack};
    staffStacks_ = kStaffEvolution;
    ResetWeapons();
    SelectSlot(0);
    RefreshHeld();
    player_.Heal(player_.MaxHp());
}

void GameSession::DevSwapHotbar() {
    for (int i = 0; i < Inventory::kHotbar; ++i) std::swap(player_.Items().Slot(i), player_.Items().Slot(Inventory::kHotbar + i));
    ResetWeapons();
    RefreshHeld();
}

void GameSession::DevStaffTargets() {
    static const char* kKinds[] = {"wolf", "deer", "wild_boar", "wolf", "bear", "tiger", "elephant", "deer", "wild_boar", "rhino"};
    const Vector2 p = player_.Position();
    for (int i = 0; i < 10; ++i) {
        const float a = static_cast<float>(i) * 0.628f;
        DevSpawnWild(kKinds[i], {p.x + std::cos(a) * 520.0f, p.y + std::sin(a) * 520.0f});
    }
}

int GameSession::StaffStacksFor(const UnitSystem::Death& death, const WildSpecies* species, const BossDef* boss) {
    (void)death;
    if (boss != nullptr) {
        if (boss->tier == BossTier::Celestial) return boss->crystalTier >= 2 ? 15 : boss->crystalTier == 1 ? 5 : 3;
        return boss->tier == BossTier::Main ? 20 : 10;
    }
    if (species != nullptr) return species->elite ? 3 : 1;
    return 0;
}

void GameSession::AddStaffStacks(int stacks, Vector2 at) {
    if (stacks <= 0 || staffStacks_ >= kStaffEvolution) return;
    staffStacks_ = std::min(kStaffEvolution, staffStacks_ + stacks);
    effects_.Text({at.x, at.y - 132.0f}, "+" + std::to_string(stacks) + " Evolution (" + std::to_string(staffStacks_) + "/" +
                  std::to_string(kStaffEvolution) + ")", Color{200, 150, 255, 255}, 20.0f, 1.6f);
    if (staffStacks_ >= kStaffEvolution) {
        notifications_.Push("Arcane Staff fully evolved! The ElemenStaff is now in the Shop (Weapons).", Color{200, 150, 255, 255}, 6.0f);
        weaponvfx::ChargeReady(effects_, WeaponKind::ArcaneStaff, player_.Position());
        PlaySfx("weapon/charge_ready", player_.Position(), SoundPriority::Ui, 0.9f);
    }
}

void GameSession::CycleStaffElement() {
    staffElement_ = (staffElement_ + 1) % kStaffElements;
    const Vector2 p = player_.Position();
    weaponvfx::ElemenSwitch(effects_, staffElement_, p);
    const weaponvfx::Palette pal = weaponvfx::Of(WeaponKind::ElemenStaff, staffElement_);
    effects_.Text({p.x, p.y - 70.0f}, std::string(StaffElementName(staffElement_)), pal.light, 24.0f, 1.0f);
    const ElemenSounds& sfx = ElemenSfx(staffElement_);
    PlaySfx(sfx.ready, p, SoundPriority::Ui, 0.7f * sfx.level);
}

TradeResult GameSession::CheckShopBuy(const ShopOffer& offer) const {
    if (offer.item == ItemId::ElemenStaff && staffStacks_ < kStaffEvolution) return TradeResult::LevelTooLow;
    return CheckTrade(player_.Items(), offer, TradeSide::Buy, player_.Level());
}

void GameSession::ElemenEffect(int unit, int element, Vector2 from, float damage) {
    Unit* u = units_.Get(unit);
    if (u == nullptr || !u->alive) return;
    // Hard crowd control (root, freeze, stun, knock-back) only on animals, like every weapon: bosses and
    // Celestials get the softer half (slows, burns, poison).
    const bool animal = u->kind == UnitKind::Wild && !u->isBoss;
    const bool boss = !animal;
    const Vector2 p = u->position;
    switch (static_cast<elymon::StaffElement>(element)) {
        case elymon::StaffElement::Nature:
            if (animal) u->status.Apply(StatusType::Root, 1.2f, 0.0f);
            else u->status.Apply(StatusType::Chill, 1.5f, 0.25f, 0.0f, 1, true);
            bossvfx::VineBind(effects_, p, u->radius + 10.0f);
            break;
        case elymon::StaffElement::Fire:
            u->status.Apply(StatusType::Burn, 3.0f, 14.0f, 0.0f, 3, boss);
            bossvfx::BurnFlare(effects_, p, u->radius, 6);
            break;
        case elymon::StaffElement::Ice: {
            u->status.Apply(StatusType::Chill, 2.0f, 0.35f, 0.0f, 1, boss);
            auto m = std::find_if(iceMarks_.begin(), iceMarks_.end(), [&](const IceMark& k) { return k.unit == unit; });
            if (m == iceMarks_.end()) {
                iceMarks_.push_back({unit, 0, 0.0f});
                m = iceMarks_.end() - 1;
            }
            m->stacks += 1;
            m->time = 4.0f;
            bossvfx::FrostMotes(effects_, p, u->radius + 8.0f, 4 * m->stacks);
            if (m->stacks >= 3) {  // the 3rd stack freezes (bosses: a heavy slow)
                if (animal) u->status.Apply(StatusType::Freeze, 1.6f, 0.0f);
                else u->status.Apply(StatusType::Chill, 2.0f, 0.6f, 0.0f, 1, true);
                effects_.Text({p.x, p.y - u->radius - 52.0f}, animal ? "FROZEN!" : "CHILLED!", Color{190, 235, 255, 255}, 20.0f, 0.9f);
                bossvfx::FreezeBurst(effects_, p, u->radius + 12.0f);
                PlaySfx("ice/freeze", p, SoundPriority::Impact, 0.8f, 0.1f);
                iceMarks_.erase(m);
            }
            break;
        }
        case elymon::StaffElement::Water:
            if (animal) u->knockVelocity = Add(u->knockVelocity, Scale(Normalize(Sub(p, from)), 420.0f * Clamp(24.0f / u->radius, 0.5f, 1.4f)));
            bossvfx::Splash(effects_, p, u->radius, 8);
            break;
        case elymon::StaffElement::Earth: {
            const bool guarded = std::any_of(stunGuard_.begin(), stunGuard_.end(), [&](const auto& g) { return g.first == unit; });
            if (animal && !guarded) {
                u->status.Apply(StatusType::Shock, 0.6f, 0.0f);
                stunGuard_.push_back({unit, 2.0f});
            }
            bossvfx::StunDust(effects_, p, u->radius);
            break;
        }
        case elymon::StaffElement::Lightning: {
            // Jumps to the two nearest other enemies for half the damage.
            std::vector<std::pair<float, int>> near;
            for (int id : WeaponTargets(p, 240.0f)) {
                if (id == unit) continue;
                if (const Unit* o = units_.Get(id)) near.push_back({Distance(o->position, p), id});
            }
            std::sort(near.begin(), near.end());
            const WeaponDef& w = GetWeaponDef(WeaponKind::ElemenStaff);
            for (std::size_t i = 0; i < near.size() && i < 2; ++i) {
                const Unit* o = units_.Get(near[i].second);
                if (o == nullptr) continue;
                weaponvfx::ElemenBolt(effects_, p, o->position, false);
                WeaponHit(near[i].second, w, damage * 0.5f, p, o->position, 0.0f, false);
            }
            break;
        }
        case elymon::StaffElement::Poison:
            u->status.Apply(StatusType::Poison, 4.0f, 9.0f, 0.0f, 4, boss);
            bossvfx::Venom(effects_, p, u->radius, 5);
            break;
        default: break;
    }
}

void GameSession::ElemenCharged(const WeaponShot& s, Vector2 at) {
    const WeaponDef& w = GetWeaponDef(WeaponKind::ElemenStaff);
    const elymon::StaffElement e = static_cast<elymon::StaffElement>(s.element);
    float radius = w.chargedAoe;
    float dmg = w.chargedDamage + WeaponBonus(w, 1);
    if (e == elymon::StaffElement::Earth || e == elymon::StaffElement::Lightning) radius *= 1.15f;  // wide stuns
    if (e == elymon::StaffElement::Fire) dmg *= 1.15f;                                       // the biggest blast
    if (e == elymon::StaffElement::Water) dmg *= 0.8f;                                       // the whirlpool does the rest
    if (e == elymon::StaffElement::Poison) dmg *= 0.7f;                                      // the poison zone does the rest
    for (int id : WeaponTargets(at, radius)) {
        Unit* u = units_.Get(id);
        if (u == nullptr || !WeaponHit(id, w, dmg, at, u->position, 0.0f)) continue;
        if (!u->alive) continue;
        const bool animal = u->kind == UnitKind::Wild && !u->isBoss;
        switch (e) {
            case elymon::StaffElement::Nature:
                if (animal) u->status.Apply(StatusType::Root, 2.2f, 0.0f);
                else u->status.Apply(StatusType::Chill, 2.0f, 0.4f, 0.0f, 1, true);
                break;
            case elymon::StaffElement::Fire: u->status.Apply(StatusType::Burn, 4.0f, 14.0f, 0.0f, 3, !animal); u->status.Apply(StatusType::Burn, 4.0f, 14.0f, 0.0f, 3, !animal); break;
            case elymon::StaffElement::Ice:
                if (animal) u->status.Apply(StatusType::Freeze, 2.2f, 0.0f);
                else u->status.Apply(StatusType::Chill, 2.5f, 0.6f, 0.0f, 1, true);
                break;
            case elymon::StaffElement::Earth:
            case elymon::StaffElement::Lightning:
                if (animal) {
                    u->status.Apply(StatusType::Shock, e == elymon::StaffElement::Earth ? 1.4f : 1.2f, 0.0f);
                    stunGuard_.push_back({id, 3.0f});
                }
                if (e == elymon::StaffElement::Lightning) weaponvfx::ElemenBolt(effects_, at, u->position, true);
                break;
            case elymon::StaffElement::Poison: u->status.Apply(StatusType::Poison, 5.0f, 9.0f, 0.0f, 4, !animal); u->status.Apply(StatusType::Poison, 5.0f, 9.0f, 0.0f, 4, !animal); break;
            default: break;
        }
        if (animal && (e == elymon::StaffElement::Ice || e == elymon::StaffElement::Earth || e == elymon::StaffElement::Lightning || e == elymon::StaffElement::Nature)) {
            static const char* kWord[kStaffElements] = {"ROOTED!", "", "FROZEN!", "", "STUNNED!", "STUNNED!", ""};
            effects_.Text({u->position.x, u->position.y - u->radius - 52.0f}, kWord[s.element], weaponvfx::Of(WeaponKind::ElemenStaff, s.element).light, 19.0f, 0.9f);
        }
    }
    weaponvfx::ElemenBurst(effects_, s.element, at, radius, true);
    PlaySfx(ElemenSfx(s.element).blast, at, SoundPriority::Impact, 1.0f);
    effects_.Shake(w.chargedShake);
    // Lingering ground: vines that keep rooting, a fire that keeps burning, frozen ground, the whirlpool, the poison zone.
    if (e == elymon::StaffElement::Earth || e == elymon::StaffElement::Lightning) return;
    WeaponShot f;
    f.weapon = WeaponKind::ElemenStaff;
    f.kind = ShotKind::Field;
    f.charged = true;
    f.position = at;
    f.element = s.element;
    f.radius = radius * (e == elymon::StaffElement::Water ? 1.0f : 0.85f);
    f.damage = w.fieldDamage;
    f.life = e == elymon::StaffElement::Poison ? 4.0f : w.fieldSeconds;
    f.tick = 0.4f;
    weaponShots_.push_back(f);
    if (const ElemenSounds& sfx = ElemenSfx(s.element); sfx.field != nullptr) effects_.SoundLoop(sfx.field, at, f.life, 2, 0.5f * sfx.level);
}

void GameSession::ElemenField(WeaponShot& s, float dt) {
    const WeaponDef& w = GetWeaponDef(WeaponKind::ElemenStaff);
    const elymon::StaffElement e = static_cast<elymon::StaffElement>(s.element);
    s.life -= dt;
    s.tick -= dt;
    weaponvfx::ElemenField(effects_, s.element, s.position, s.radius, dt, s.trail);
    if (e == elymon::StaffElement::Water) {  // the whirlpool pulls animals towards its heart every frame
        for (int id : WeaponTargets(s.position, s.radius)) {
            Unit* u = units_.Get(id);
            if (u == nullptr || u->kind != UnitKind::Wild || u->isBoss) continue;
            const Vector2 to = Sub(s.position, u->position);
            const float d = Length(to);
            if (d > 14.0f) u->knockVelocity = Add(Scale(u->knockVelocity, 0.6f), Scale(Normalize(to), std::min(260.0f, d * 3.0f)));
        }
    }
    if (s.tick <= 0.0f) {
        s.tick += 0.4f;
        for (int id : WeaponTargets(s.position, s.radius)) {
            Unit* u = units_.Get(id);
            if (u == nullptr || u->hiddenSince >= 0.0f) continue;  // the ground does not find Duskweaver among its shades
            const bool animal = u->kind == UnitKind::Wild && !u->isBoss;
            WeaponHit(id, w, s.damage, s.position, u->position, 0.0f, false);
            if (!u->alive) continue;
            switch (e) {
                case elymon::StaffElement::Nature: if (animal) u->status.Apply(StatusType::Root, 0.6f, 0.0f); break;
                case elymon::StaffElement::Fire: u->status.Apply(StatusType::Burn, 3.0f, 14.0f, 0.0f, 3, !animal); break;
                case elymon::StaffElement::Ice: u->status.Apply(StatusType::Chill, 0.8f, 0.4f, 0.0f, 1, !animal); break;
                case elymon::StaffElement::Poison:
                    u->status.Apply(StatusType::Chill, 0.8f, 0.4f, 0.0f, 1, !animal);
                    u->status.Apply(StatusType::Poison, 4.0f, 9.0f, 0.0f, 4, !animal);
                    break;
                default: break;
            }
        }
    }
    if (s.life <= 0.0f) s.done = true;
}

}  // namespace elymon
