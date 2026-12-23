#include "systems/BeastVfx.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/MythicVfx.h"

// The pets' effects, one door for the gameplay code: every pet has its own art (systems/pets, one function per pet, VFX
// Overhaul 2026-12-22). The sounds a Base Pet's body part makes live here; a Mythical's art plays its own.
namespace elymon::vfx {

using namespace math;
using art::Act;
using art::Cue;

namespace {
std::string g_signature;
bool g_ultimate = false;    // the skill playing is the pet's R
Vector2 g_dashFrom{};       // where the dash in progress started (the furrow it tears runs from here)
float g_dashAngle = 0.0f;

struct PetLook {
    const char* id;
    art::PetArt draw;
    VfxRamp ramp;
};
constexpr PetLook kLooks[] = {
    {"african_wild_dog", art::WildDog, VfxRamp::HoundEmber}, {"bengal_tiger", art::Tiger, VfxRamp::TigerFlame},
    {"lion", art::Lion, VfxRamp::LionSun}, {"fire_salamander", art::Salamander, VfxRamp::MoltenSkin},
    {"arctic_fox", art::ArcticFox, VfxRamp::FoxSnow}, {"polar_bear", art::PolarBear, VfxRamp::BearGlacier},
    {"snow_leopard", art::SnowLeopard, VfxRamp::LeopardSilver}, {"reindeer", art::Reindeer, VfxRamp::Aurora},
    {"sea_turtle", art::SeaTurtle, VfxRamp::TurtleSea}, {"crocodile", art::Crocodile, VfxRamp::CrocMurk},
    {"octopus", art::Octopus, VfxRamp::OctoInk}, {"blue_crab", art::BlueCrab, VfxRamp::CrabDeep},
    {"boar", art::Boar, VfxRamp::BoarMud}, {"rhinoceros", art::Rhino, VfxRamp::RhinoStone},
    {"elephant", art::Elephant, VfxRamp::ElephantSand}, {"armadillo", art::Armadillo, VfxRamp::DilloClay},
    {"jaguar", art::Jaguar, VfxRamp::JaguarStorm}, {"golden_eagle", art::GoldenEagle, VfxRamp::EagleGold},
    {"electric_eel", art::ElectricEel, VfxRamp::EelPlasma}, {"peregrine_falcon", art::Falcon, VfxRamp::FalconCyan},
    {"scorpion", art::Scorpion, VfxRamp::ScorpionSting}, {"tarantula", art::Tarantula, VfxRamp::TarantulaLime},
    {"poison_dart_frog", art::DartFrog, VfxRamp::FrogAzure}, {"komodo_dragon", art::Komodo, VfxRamp::KomodoRot},
    {"phoenix", art::Phoenix, VfxRamp::PhoenixGold}, {"magma_chimera", art::MagmaChimera, VfxRamp::ChimeraMagma}, {"cerberus", art::Cerberus, VfxRamp::CerberusBlood},
    {"yeti", art::Yeti, VfxRamp::YetiAvalanche}, {"glacial_qilin", art::GlacialQilin, VfxRamp::QilinCrystal}, {"frost_wyrm", art::FrostWyrm, VfxRamp::WyrmStorm},
    {"leviathan", art::Leviathan, VfxRamp::LeviathanDeep}, {"kraken", art::Kraken, VfxRamp::KrakenAbyss}, {"hippocampus", art::Hippocampus, VfxRamp::HippoSurf},
    {"thunderbird", art::Thunderbird, VfxRamp::ThunderbirdAmber}, {"raiju", art::Raiju, VfxRamp::RaijuFlare}, {"storm_pegasus", art::StormPegasus, VfxRamp::PegasusSilver},
    {"behemoth", art::Behemoth, VfxRamp::BehemothDust}, {"world_turtle", art::WorldTurtle, VfxRamp::TurtleMoss}, {"gargoyle", art::Gargoyle, VfxRamp::GargoyleGranite},
    {"hydra", art::Hydra, VfxRamp::HydraAcid}, {"basilisk", art::Basilisk, VfxRamp::BasiliskGaze}, {"manticore", art::Manticore, VfxRamp::ManticorePlague},
};

const PetLook* LookOf(const std::string& id) {
    const auto it = std::find_if(std::begin(kLooks), std::end(kLooks), [&](const PetLook& l) { return id == l.id; });
    return it != std::end(kLooks) ? it : nullptr;
}

VfxRamp RampOf(Element e) {  // the pet's own colours; a plain element when none is set
    if (const PetLook* look = LookOf(g_signature)) return look->ramp;
    switch (e) {
        case Element::Fire: return VfxRamp::FoxFire;
        case Element::Ice: return VfxRamp::OwlFrost;
        case Element::Water: return VfxRamp::OtterBubble;
        case Element::Earth: return VfxRamp::PangolinOre;
        case Element::Lightning: return VfxRamp::CheetahVolt;
        case Element::Poison: return VfxRamp::CobraViolet;
        default: return VfxRamp::White;
    }
}

bool Draw(EffectsSystem& fx, const Cue& cue) {
    const PetLook* look = LookOf(g_signature);
    if (look != nullptr) look->draw(fx, cue);
    return look != nullptr;
}

bool Is(const std::string& fx, std::initializer_list<const char*> names) {
    return std::any_of(names.begin(), names.end(), [&](const char* n) { return fx == n; });
}

const char* ElementHitSound(Element e) {
    switch (e) {
        case Element::Fire: return "fire/flame_shot_hit";
        case Element::Ice: return "ice/shard_hit";
        case Element::Water: return "water/splash";
        case Element::Earth: return "earth/pebble_hit";
        case Element::Lightning: return "lightning/claw";
        case Element::Poison: return "poison/venom_hit";
        default: return "beast/impact_light";
    }
}

const char* ElementBigSound(Element e) {
    switch (e) {
        case Element::Fire: return "fire/fireball_explode";
        case Element::Ice: return "ice/shard_hit";
        case Element::Water: return "water/splash";
        case Element::Earth: return "earth/slam";
        case Element::Lightning: return "lightning/zap";
        case Element::Poison: return "poison/poison_orb_burst";
        default: return "beast/impact_heavy";
    }
}

// Body sound of an fx (BeastAudio.cpp).
const char* BodySound(const std::string& fx) {
    if (Is(fx, {"claw", "talon", "maul"})) return fx == "maul" ? "beast/maul" : "beast/claw";
    if (Is(fx, {"bite", "frenzy", "skull"})) return "beast/bite";
    if (Is(fx, {"gore", "charge"})) return "beast/gore";
    if (Is(fx, {"stomp", "quake", "trunk"})) return "beast/stomp";
    if (fx == "tail") return "beast/tail";
    if (fx == "pincer") return "beast/pincer";
    if (fx == "sting") return "beast/sting";
    if (fx == "roar") return "beast/roar";
    if (fx == "howl" || fx == "storm") return "beast/howl";
    if (fx == "trumpet") return "beast/trumpet";
    if (fx == "screech" || fx == "dive" || fx == "wing" || fx == "feather") return "beast/screech";
    if (fx == "croak" || fx == "tongue") return "beast/croak";
    if (fx == "hiss") return "beast/hiss";
    if (fx == "ink") return "beast/ink";
    if (fx == "web") return "beast/web";
    if (fx == "spit") return "beast/spit";
    if (fx == "shock") return "beast/shock";
    if (fx == "shell") return "beast/shell";
    if (fx == "burrow") return "beast/dig";
    if (fx == "tentacle") return "beast/tentacle";
    if (fx == "pounce") return "beast/leap";
    if (fx == "aurora") return "beast/aurora";
    return "beast/whoosh";
}

// The blow itself: weight on the camera and in the ears.
void StrikeSound(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, bool empowered) {
    const bool heavy = BeastHeavy(style) || empowered;
    if (heavy) fx.Shake(empowered ? 0.08f : 0.04f);
    fx.Sound(BodySound(style), at, heavy ? 3 : 1, heavy ? 0.8f : 0.55f, 0.06f);
    fx.Sound(ElementHitSound(e), at, 1, heavy ? 0.5f : 0.32f, 0.08f);
    if (empowered) fx.Sound("beast/impact_heavy", at, 3, 0.7f, 0.1f);
}

float AngleOf(Vector2 from, Vector2 to) {
    const Vector2 d = Sub(to, from);
    return LengthSq(d) < 1.0f ? 0.0f : std::atan2(d.y, d.x);
}
}  // namespace

BeastSignature::BeastSignature(const std::string& petId, bool ultimate) : previous_(g_signature), previousUltimate_(g_ultimate) {
    g_signature = petId;
    g_ultimate = ultimate;
}
BeastSignature::~BeastSignature() {
    g_signature = previous_;
    g_ultimate = previousUltimate_;
}
const std::string& CurrentBeastSignature() { return g_signature; }
bool CurrentBeastUltimate() { return g_ultimate; }

VfxRamp PetRamp(const std::string& petId, VfxRamp otherwise) {
    const PetLook* look = LookOf(petId);
    return look != nullptr ? look->ramp : otherwise;
}

bool BeastTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, float dt) {
    static const std::string kFly = "fly";
    return Draw(fx, {Act::Fly, kFly, false, at, at, std::atan2(velocity.y, velocity.x), 0.0f, radius, dt});
}

bool BeastHeavy(const std::string& fx) {
    return Is(fx, {"gore", "maul", "stomp", "trunk", "quake", "charge", "tail", "shell"});
}

bool BeastSignatureHit(EffectsSystem& fx, Element, Vector2 at, float angle, float size, float power) {
    static const std::string kHit = "hit";
    return Draw(fx, {Act::Hit, kHit, g_ultimate, at, at, angle, 0.0f, size, 0.0f, power});
}

bool art::Play(EffectsSystem& fx, const Cue& cue) { return Draw(fx, cue); }

void art::Spirit(EffectsSystem& fx, VfxSprite figure, Vector2 at, float size, float angle, float speed, float life, bool upright, VfxRamp light) {
    kit::Travel(fx, VfxSprite::SoftGlow, at, size * 1.7f, angle, speed, 1.0f, life * 0.85f, false, RampTone(light, 1), VfxLayer::Over, VfxBlend::Additive, 0.34f, 1.2f);
    const bool left = !upright && std::cos(angle) < 0.0f;
    VfxSpec s;
    s.sprite = figure;
    s.layer = VfxLayer::Top;
    s.alpha0 = 0.95f;
    s.alpha1 = 0.85f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.18f;
    s.popIn = 0.18f;
    s.speedMin = s.speedMax = std::max(1.5f, speed);
    s.spread = 0.0f;
    s.drag = 1.0f;
    s.randomAngle = false;
    s.mirror = left;
    s.angle = upright ? 0.0f : left ? angle - kPi : angle;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1, angle);
}

void art::Drop(EffectsSystem& fx, VfxSprite thing, Vector2 at, float size, Vector2 from, float seconds, bool pointed, VfxRamp trail) {
    const Vector2 start = Add(at, from);
    const float distance = Distance(start, at);
    kit::Streak(fx, start, at, size * 0.55f, trail, {seconds + 0.12f, 0.6f, 0.85f, 0.3f, 0.6f, 2});
    kit::Travel(fx, thing, start, size, std::atan2(at.y - start.y, at.x - start.x), distance / seconds, 0.0f, seconds, pointed, WHITE, VfxLayer::Top, VfxBlend::Alpha, 1.0f, 1.0f);
}

// ---- Basic attacks ------------------------------------------------------------------------------------------------------

void BeastStrike(EffectsSystem& fx, const std::string& style, Element e, Vector2 from, Vector2 to, float petRadius, bool empowered) {
    if (IsMythicFx(style)) { Draw(fx, {Act::Strike, style, false, to, from, AngleOf(from, to), 0.0f, petRadius, 0.0f, empowered ? 1.35f : 1.0f, empowered}); return; }
    const float size = std::max(18.0f, petRadius * 0.9f) * (empowered ? 1.35f : 1.0f);
    if (!BeastSignatureHit(fx, e, to, AngleOf(from, to), size, empowered ? 1.35f : 1.0f)) kit::Blast(fx, to, size, RampOf(e), {0.25f});
    StrikeSound(fx, style, e, to, empowered);
}

void BeastShot(EffectsSystem& fx, const std::string& style, Element, Vector2 at, float angle) {
    Draw(fx, {Act::Shot, style, g_ultimate, at, at, angle});
    if (IsMythicFx(style)) return;
    fx.Sound(BodySound(style), at, 1, 0.42f, 0.06f);
}

// ---- Skills -------------------------------------------------------------------------------------------------------------

void BeastCast(EffectsSystem& fx, const std::string& style, Element, Vector2 at, float angle, float petRadius) {
    Draw(fx, {Act::Cast, style, g_ultimate, at, at, angle, 0.0f, petRadius});
    if (IsMythicFx(style)) return;
    fx.Sound(BodySound(style), at, 3, 0.75f, 0.08f);
}

void BeastCone(EffectsSystem& fx, const std::string& style, Element e, Vector2 origin, float angle, float spread, float range) {
    Draw(fx, {Act::Cone, style, g_ultimate, origin, origin, angle, spread, range});
    if (IsMythicFx(style)) return;
    if (BeastHeavy(style) || g_ultimate) fx.Shake(g_ultimate ? 0.16f : 0.07f);
    fx.Sound(BodySound(style), origin, 4, 0.85f, 0.08f);
    fx.Sound(ElementBigSound(e), kit::At(origin, angle, range * 0.5f), 3, 0.55f, 0.08f);
}

void BeastPulse(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius) {
    Draw(fx, {Act::Pulse, style, g_ultimate, at, at, 0.0f, 0.0f, radius});
    if (IsMythicFx(style)) return;
    fx.Shake(BeastHeavy(style) ? 0.11f : 0.07f);
    fx.Sound(BodySound(style), at, 4, 0.9f, 0.1f);
    fx.Sound(ElementBigSound(e), at, 3, 0.6f, 0.1f);
}

void BeastNova(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius) {
    Draw(fx, {Act::Nova, style, g_ultimate, at, at, 0.0f, 0.0f, radius});
    if (IsMythicFx(style)) return;
    fx.Shake(0.16f);
    fx.Sound(BodySound(style), at, 5, 1.0f, 0.1f);
    fx.Sound("beast/impact_heavy", at, 5, 0.9f, 0.1f);
    fx.Sound(ElementBigSound(e), at, 4, 0.8f, 0.1f);
}

void BeastZoneStart(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius, float duration) {
    Draw(fx, {Act::Zone, style, g_ultimate, at, at, 0.0f, 0.0f, radius, duration});
    if (IsMythicFx(style)) return;
    if (style == "spit" && e == Element::Fire) return;  // Firestorm brings its own
    if (style == "croak") {
        fx.Sound("beast/croak", at, 4, 0.85f, 0.1f);
        fx.Sound("poison/toxic_pool_start", at, 3, 0.45f, 0.1f);
        return;
    }
    fx.Sound(BodySound(style), at, 4, 0.8f, 0.1f);
    if (style != "web") fx.Sound(ElementBigSound(e), at, 3, 0.65f, 0.1f);
}

void BeastPool(EffectsSystem& fx, Element e, Vector2 at, float radius, float duration) {
    if (e == Element::Magma || e == Element::Venom) { MythicPool(fx, e, at, radius, duration); return; }
    // The pool itself is drawn from the zone; this is the splash it makes.
    const VfxRamp ramp = RampOf(e);
    kit::Blast(fx, at, radius * 0.9f, ramp, {0.45f, 0.5f, 1.0f, 0.7f, 0.4f, 1}, 0.75f);
    kit::Throw(fx, at, 16, kit::Matter::Slime, ramp, {4.2f, radius * 1.8f, 230.0f, 0.0f, kTau, 5.0f, 0.8f});
    if (e == Element::Fire) kit::Decal(fx, VfxSprite::Scorch, at, radius, 0.0f, WHITE, duration + 0.4f, 0.7f);
    fx.Sound(e == Element::Poison ? "poison/toxic_pool_start" : ElementBigSound(e), at, 3, 0.6f, 0.15f);
}

void BeastChain(EffectsSystem& fx, const std::string& style, Element e, Vector2 from, Vector2 to, bool last) {
    Draw(fx, {Act::Chain, style, g_ultimate, to, from, AngleOf(from, to), 0.0f, 36.0f, 0.0f, 1.0f, last});
    if (IsMythicFx(style)) return;
    StrikeSound(fx, style.empty() ? "claw" : style, e, to, last);
}

void BeastBite(EffectsSystem& fx, const std::string& style, Element e, Vector2 from, Vector2 to, float targetRadius) {
    Draw(fx, {Act::Bite, style, g_ultimate, to, from, AngleOf(from, to), 0.0f, std::max(24.0f, targetRadius)});
    if (IsMythicFx(style)) return;
    if (style == "skull") {
        fx.Shake(0.13f);
        fx.Sound("lightning/thunder_strike", to, 5, 0.85f, 0.1f);
    }
    StrikeSound(fx, Is(style, {"tentacle", "tongue", "web", "skull"}) ? "bite" : style, e, to, true);
}

void BeastBuff(EffectsSystem& fx, const std::string& style, Element, Vector2 at, float radius) {
    if (IsMythicFx(style)) { Draw(fx, {Act::Buff, style, false, at, at, 0.0f, 0.0f, radius}); return; }  // Stone Fortress, Fortress Shell: their real reach
    Draw(fx, {Act::Buff, style, g_ultimate, at, at, 0.0f, 0.0f, std::min(radius, 120.0f)});  // it wraps the pet, never the whole screen
    fx.Sound(BodySound(style), at, 3, 0.7f, 0.1f);
    fx.Sound("beast/buff", at, 3, 0.65f, 0.1f);
}

void BeastHeal(EffectsSystem& fx, Element e, Vector2 at, float radius) {
    kit::Swirl(fx, at, radius * 1.7f, RampOf(e), {0.65f, 0.65f, 0.6f, 0.4f, 0.35f, 1}, 0.35f, 2, 0.35f);
    kit::Drift(fx, VfxSprite::Heart, at, 5, {6.5f, 26.0f, 0.0f, kTau, -75.0f, 0.5f, 0.8f, radius * 0.7f, 0.01f});
    kit::Motes(fx, at, radius, 12, RampOf(e), 3.0f, 80.0f);
    fx.Sound("beast/heal", at, 3, 0.6f, 0.1f);
}

void BeastShield(EffectsSystem& fx, Element e, Vector2 at, float radius) {
    kit::Dome(fx, at, radius * 1.5f, RampOf(e), {0.6f, 0.75f, 0.7f, 0.5f, 0.4f, 2});
    kit::Motes(fx, at, radius * 1.2f, 6, RampOf(e), 2.8f, 40.0f);
    fx.Sound("beast/shield", at, 3, 0.6f, 0.15f);
}

// ---- Dashes and pounces -------------------------------------------------------------------------------------------------

void BeastDashStart(EffectsSystem& fx, const std::string& style, Element, Vector2 at, float angle, bool leap) {
    g_dashFrom = at;
    g_dashAngle = angle;
    Cue cue{Act::Launch, style, g_ultimate, at, at, angle};
    cue.leap = leap;
    Draw(fx, cue);
    if (IsMythicFx(style)) return;
    fx.Sound(leap ? "beast/leap" : "beast/charge_run", at, 4, 0.8f, 0.1f);
    fx.Sound(BodySound(style), at, 3, 0.55f, 0.1f);
}

void BeastDashStep(EffectsSystem& fx, const std::string& style, Element, Vector2 at, float angle, bool leap, float dt) {
    g_dashAngle = angle;
    Cue cue{Act::Dash, style, g_ultimate, at, g_dashFrom, angle, 0.0f, 40.0f, dt};
    cue.leap = leap;
    Draw(fx, cue);
}

void BeastDashHit(EffectsSystem& fx, const std::string& style, Element e, Vector2 at) {
    if (IsMythicFx(style)) { Draw(fx, {Act::RunDown, style, g_ultimate, at, g_dashFrom, g_dashAngle}); return; }
    BeastSignatureHit(fx, e, at, g_dashAngle, 26.0f, 1.0f);
    Draw(fx, {Act::RunDown, style, g_ultimate, at, g_dashFrom, g_dashAngle});
    StrikeSound(fx, style == "pounce" ? "claw" : style, e, at, false);
}

void BeastImpact(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius) {
    Draw(fx, {Act::Land, style, g_ultimate, at, g_dashFrom, g_dashAngle, 0.0f, radius});
    if (IsMythicFx(style)) return;
    fx.Sound("beast/land", at, 4, 0.9f, 0.1f);
    if (g_ultimate && Is(g_signature, {"peregrine_falcon", "jaguar", "arctic_fox", "reindeer", "rhinoceros", "armadillo"})) return;  // their own thunder
    fx.Shake(BeastHeavy(style) ? 0.14f : 0.08f);
    if (e == Element::Lightning) fx.Sound("lightning/thunder_strike", at, 5, 0.85f, 0.1f);
    fx.Sound(ElementBigSound(e), at, 3, 0.65f, 0.1f);
}

// ---- Ultimate wind-up and zones -----------------------------------------------------------------------------------------

void BeastChargeStart(EffectsSystem& fx, const std::string& style, Element, Vector2 at) {
    Draw(fx, {Act::Gather, style, true, at, at});
    if (IsMythicFx(style)) return;
    if (g_signature == "golden_eagle" || g_signature == "peregrine_falcon") fx.Sound("lightning/storm_charge", at, 4, 0.6f, 0.2f);
    fx.Sound("beast/charge_up", at, 5, 0.85f, 0.2f);
    if (Is(style, {"roar", "howl", "trumpet", "screech", "frenzy"})) fx.Sound(BodySound(style), at, 4, 0.7f, 0.2f);
}

void BeastCharge(EffectsSystem& fx, const std::string& style, Element e, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    if (IsMythicFx(style)) { Draw(fx, {Act::Windup, style, true, at, at, 0.0f, progress, radius, dt}); return; }
    VfxSpec s;  // the element rises off the area about to be struck
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.color0 = RampTone(RampOf(e), 3);
    s.color1 = RampTone(RampOf(e), 2);
    s.color2 = RampTone(RampOf(e), 1);
    s.alpha0 = 0.6f;
    s.alpha1 = 0.5f;
    s.alpha2 = 0.0f;
    s.spawnRadius = radius * (1.0f - 0.6f * progress);
    s.speedMin = 30.0f;
    s.speedMax = 110.0f;
    s.sizeMin = 2.4f;
    s.sizeMax = 5.0f;
    s.gravity = -80.0f;
    s.lifeMin = 0.25f;
    s.lifeMax = 0.45f;
    fx.EmitRate(s, at, 120.0f, dt, accumulator);
}

// The puddle left by a glob and the octopus' ink: what rises off it (the surface is drawn from the zone).
void BeastZoneTick(EffectsSystem& fx, Element e, Vector2 at, float radius, float fade, float dt, float& accumulator) {
    if (fade <= 0.05f) return;
    accumulator += (3.0f + radius * 0.05f) * fade * dt;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        const Vector2 p = kit::Around(fx, at, radius * 0.85f);
        if (e == Element::Fire) {
            kit::Geyser(fx, p, std::min(110.0f, radius * kit::Rnd(fx, 0.4f, 0.65f)), RampOf(e), 1, 0.0f, {0.5f, 0.65f, 0.95f, 0.3f, 0.6f, 2});
            kit::Motes(fx, p, 8.0f, 3, RampOf(e), 3.0f);
        } else if (e == Element::Water && g_signature == "sea_turtle") {
            kit::Blast(fx, p, kit::Rnd(fx, 14.0f, 26.0f), RampOf(e), {0.4f, 0.35f, 0.9f, 0.1f, 0.3f, 1}, 0.8f);
            kit::Throw(fx, p, 5, kit::Matter::Water, RampOf(e), {3.8f, 70.0f, 190.0f, 0.0f, kTau, 4.0f, 0.7f});
        } else if (e == Element::Water) {
            kit::Cloud(fx, p, radius * kit::Rnd(fx, 0.2f, 0.32f), VfxRamp::OctoInk, {1.1f, 0.0f, 0.6f, 0.0f, 0.5f, 1}, {kit::Rnd(fx, -14.0f, 14.0f), -16.0f});
            kit::Drift(fx, VfxSprite::Bubble1, p, 1, {5.0f, 8.0f, -kPi * 0.5f, 1.0f, -34.0f, 0.5f, 0.6f, 6.0f, 0.0f, Color{150, 150, 220, 255}});
        } else {
            // Titan Quake: the field goes on settling, stones hop, dust breathes out of the cracks
            if (e == Element::Earth) kit::Throw(fx, p, 4, kit::Matter::Stone, RampOf(e), {4.6f, 60.0f, 210.0f, 0.0f, kTau, 5.0f, 1.4f});
            kit::Haze(fx, p, std::min(110.0f, radius * 0.5f), 1, RampOf(e), 0.4f);
        }
    }
}

// The living grounds of four Ultimates: Firestorm, River Ambush, Stampede Quake, Venom Eruption.
void BeastStyleZoneTick(EffectsSystem& fx, int style, Vector2 at, float radius, float fade, float dt) {
    if (fade <= 0.05f) return;
    static const std::string kZone = "zone";
    const Cue cue{Act::Tick, kZone, true, at, at, 0.0f, 0.0f, radius, dt, fade * std::max(0.6f, radius / 160.0f)};
    switch (style) {
        case 3: art::Crocodile(fx, cue); break;
        case 4: art::Boar(fx, cue); break;
        case 5: art::Scorpion(fx, cue); break;
        case 6: art::Salamander(fx, cue); break;
        default: break;
    }
}

}  // namespace elymon::vfx
