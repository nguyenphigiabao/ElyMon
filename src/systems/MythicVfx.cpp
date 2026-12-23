#include "systems/MythicVfx.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"
#include "systems/BeastVfx.h"

namespace elymon::vfx {

using namespace math;
using namespace kit;
using art::Act;
using art::Cue;
using S = VfxSprite;

namespace {
struct Mythic {
    const char* id;
    char element;             // first letter of its fx names
    S figure;                 // seen when it evolves
    const char* step;         // what its feet, coils or wings sound like
    float stepVolume, stepEvery;
};
constexpr Mythic kMythics[] = {
    {"phoenix", 'm', S::PhoenixSpirit, "mythic/wing_flap", 0.3f, 0.42f}, {"magma_chimera", 'm', S::MagmaSerpent, "mythic/step", 0.45f, 0.34f},
    {"cerberus", 'm', S::HellMaw, "mythic/step", 0.45f, 0.34f},
    {"yeti", 'g', S::YetiSpirit, "glacial/step", 0.5f, 0.36f}, {"glacial_qilin", 'g', S::QilinSpirit, "glacial/step", 0.3f, 0.28f},
    {"frost_wyrm", 'g', S::WyrmSpirit, "glacial/wing_beat", 0.25f, 0.5f},
    {"leviathan", 't', S::LeviathanSpirit, "tidal/slither", 0.4f, 0.5f}, {"kraken", 't', S::KrakenSpirit, "tidal/squelch", 0.4f, 0.42f},
    {"hippocampus", 't', S::HippocampusSpirit, "tidal/hoof", 0.3f, 0.26f},
    {"thunderbird", 's', S::ThunderbirdSpirit, "thunder/wing_soft", 0.3f, 0.55f}, {"raiju", 's', S::RaijuSpirit, "thunder/step", 0.32f, 0.2f},
    {"storm_pegasus", 's', S::PegasusSpirit, "thunder/hoof", 0.32f, 0.28f},
    {"behemoth", 'q', S::BehemothSpirit, "quake/step", 0.5f, 0.44f}, {"world_turtle", 'q', S::TurtleSpirit, "quake/step", 0.5f, 0.44f},
    {"gargoyle", 'q', S::GargoyleSpirit, "quake/step", 0.35f, 0.36f},
    {"hydra", 'v', S::HydraSpirit, "venom/hiss", 0.32f, 0.0f}, {"basilisk", 'v', S::BasiliskSpirit, "venom/hiss_low", 0.32f, 0.0f},
    {"manticore", 'v', S::ManticoreSpirit, "venom/tail_whoosh", 0.3f, 0.0f},
};

const Mythic* Find(const std::string& id) {
    const auto it = std::find_if(std::begin(kMythics), std::end(kMythics), [&](const Mythic& m) { return id == m.id; });
    return it != std::end(kMythics) ? it : nullptr;
}
bool PetOf(const std::string& id, char element) {
    const Mythic* m = Find(id);
    return m != nullptr && m->element == element;
}
bool FxOf(const std::string& fx, char element) { return fx.size() > 2 && fx[0] == element && fx[1] == '_'; }
const std::string kNone;
}  // namespace

bool IsMythicFx(const std::string& fx) { return fx.size() > 2 && fx[1] == '_' && std::string("mgtsqv").find(fx[0]) != std::string::npos; }
bool IsMythicPet(const std::string& id) { return Find(id) != nullptr; }
bool IsGlacialFx(const std::string& fx) { return FxOf(fx, 'g'); }
bool IsGlacialPet(const std::string& id) { return PetOf(id, 'g'); }
bool IsTidalFx(const std::string& fx) { return FxOf(fx, 't'); }
bool IsTidalPet(const std::string& id) { return PetOf(id, 't'); }
bool IsThunderFx(const std::string& fx) { return FxOf(fx, 's'); }
bool IsThunderPet(const std::string& id) { return PetOf(id, 's'); }
bool IsQuakeFx(const std::string& fx) { return FxOf(fx, 'q'); }
bool IsQuakePet(const std::string& id) { return PetOf(id, 'q'); }
bool IsVenomFx(const std::string& fx) { return FxOf(fx, 'v'); }
bool IsVenomPet(const std::string& id) { return PetOf(id, 'v'); }

void MythicFollowUpBite(EffectsSystem& fx, const std::string& style, int index, Vector2 from, Vector2 to, float targetRadius) {
    Cue cue{Act::Follow, style, false, to, from, std::atan2(to.y - from.y, to.x - from.x), 0.0f, std::max(24.0f, targetRadius)};
    cue.index = index;
    art::Play(fx, cue);
}

void MythicFieldTick(EffectsSystem& fx, Vector2 at, float radius, float fade, int style, bool small, float dt) {
    if (fade <= 0.05f) return;
    Cue cue{Act::Tick, kNone, false, at, at, 0.0f, 0.0f, radius, dt, fade, small};
    cue.index = style;
    art::Play(fx, cue);
}

void MythicStrikeFall(EffectsSystem& fx, Vector2 at, float size, int style) {
    Cue cue{Act::Fall, kNone, true, at, at, 0.0f, 0.0f, size};
    cue.index = style;
    art::Play(fx, cue);
}

void MythicZoneBurst(EffectsSystem& fx, Vector2 at, float radius, int style) {
    Cue cue{Act::Burst, kNone, true, at, at, 0.0f, 0.0f, radius};
    cue.index = style;
    art::Play(fx, cue);
}

void MythicPool(EffectsSystem& fx, Element element, Vector2 at, float radius, float duration) {  // its surface and what rises off it: MythicFieldTick
    const bool magma = element == Element::Magma;
    const VfxRamp ramp = PetRamp(CurrentBeastSignature(), magma ? VfxRamp::PhoenixGold : VfxRamp::HydraAcid);
    Blast(fx, at, radius * 0.9f, ramp, {0.45f, magma ? 0.6f : 0.25f, 1.0f, 0.7f, 0.5f, 1}, 0.75f);
    Throw(fx, at, 16, magma ? Matter::Ember : Matter::Slime, ramp, {4.2f, radius * 1.8f, 240.0f, 0.0f, kTau, 5.0f, 0.8f});
    if (magma) {
        fx.SoundLoop("mythic/boil", at, duration, 2, 0.4f);
        fx.Sound("mythic/lava_splash", at, 3, 0.6f, 0.05f);
    } else {
        fx.Sound("venom/splat", at, 3, 0.7f, 0.05f);
    }
}

void MythicLava(EffectsSystem& fx, Vector2 at, float radius, float seconds, float delay) {
    Beat beat(fx, delay);
    art::Lava(fx, at, radius, PetRamp(CurrentBeastSignature(), VfxRamp::PhoenixGold), seconds);
}

void MythicAuraTick(EffectsSystem& fx, const std::string& petId, Vector2 at, float radius, float facing, float moving, float intensity, float dt, float& stepTimer) {
    const Mythic* pet = Find(petId);
    if (pet == nullptr) return;
    stepTimer -= dt;
    if (pet->element == 'v') {  // now and then a hiss or a sweep of the tail
        if (stepTimer <= 0.0f) {
            stepTimer = Rnd(fx, 3.5f, 6.0f);
            if (moving > 0.2f || fx.RandomUnit() < 0.4f) fx.Sound(pet->step, at, 1, pet->stepVolume, 1.0f);
        }
    } else if (moving > 0.3f && stepTimer <= 0.0f) {
        stepTimer = pet->stepEvery;
        fx.Sound(pet->step, at, 1, pet->stepVolume, pet->element == 's' ? 0.15f : 0.2f);
    } else if (pet->element == 's' && stepTimer <= 0.0f) {
        stepTimer = Rnd(fx, 1.4f, 2.8f);  // standing still: a small crackle
        fx.Sound("thunder/static", at, 1, 0.22f, 0.5f);
    }
    const BeastSignature signature(petId);
    art::Play(fx, {Act::Aura, kNone, false, at, at, facing, moving, radius, dt, intensity});
}

// The Base Pet dissolves into its element, the legend rises out of it, and the power it now has runs out over the ground.
void MythicEvolution(EffectsSystem& fx, Element element, Vector2 at, float radius) {
    const Mythic* pet = Find(CurrentBeastSignature());
    if (pet == nullptr) return;
    struct Scene { const char* start; const char* blow; float blowAt, blowVolume; const char* echo; float echoAt[3], echoVolume; int echoPriority; float shake; Matter matter; };
    static constexpr Scene kScenes[] = {
        {"mythic/evolve", "mythic/explosion_big", 0.25f, 0.9f, "mythic/eruption", {0.35f, 0.55f, -1.0f}, 0.55f, 4, 0.6f, Matter::Ember},
        {"glacial/evolve", "glacial/freeze_wave", 0.25f, 0.85f, "glacial/pillar", {0.35f, 0.55f, -1.0f}, 0.6f, 4, 0.6f, Matter::Ice},
        {"tidal/evolve", "tidal/pressure", 0.25f, 0.85f, "tidal/wave_big", {0.45f, -1.0f, -1.0f}, 0.9f, 4, 0.5f, Matter::Water},
        {"thunder/evolve", "thunder/clap_huge", 0.3f, 1.0f, "thunder/strike", {0.42f, 0.6f, 0.78f}, 0.74f, 4, 0.94f, Matter::Ember},
        {"quake/evolve", "quake/slam", 0.0f, 1.0f, "quake/pillar", {0.25f, 0.43f, 0.61f}, 0.75f, 3, 0.5f, Matter::Stone},
        {"venom/evolve", nullptr, 0.3f, 0.0f, nullptr, {-1.0f, -1.0f, -1.0f}, 0.0f, 0, 0.45f, Matter::Slime},
    };
    const Scene& scene = kScenes[element == Element::Magma ? 0 : element == Element::Glacial ? 1 : element == Element::Tidal ? 2 : element == Element::Thunder ? 3 : element == Element::Quake ? 4 : 5];
    const VfxRamp ramp = PetRamp(pet->id, VfxRamp::White);
    fx.Sound(scene.start, at, 5, 1.0f, 0.5f);
    Gather(fx, at, radius * 2.2f, ramp, scene.matter);
    Beat beat(fx, std::max(0.2f, scene.blowAt));
    art::Spirit(fx, pet->figure, Add(at, {0.0f, -radius * 0.9f}), radius * 1.5f, -kPi * 0.5f, 46.0f, 1.5f, true, ramp);
    Flash(fx, at, radius * 3.0f, ramp, 0.24f);
    Blast(fx, at, radius * 2.0f, ramp, {0.65f, 0.45f, 1.0f, 1.0f, 0.5f, 1}, 0.55f);
    Throw(fx, at, 40, scene.matter, ramp, {5.0f, radius * 4.5f, 380.0f, 0.0f, kTau, radius * 0.4f, 1.2f, true});
    Motes(fx, at, radius * 1.4f, 30, ramp, 4.4f, 130.0f);
    for (int w = 0; w < 3; ++w) {
        Beat wave(fx, 0.12f * static_cast<float>(w));
        Front(fx, at, radius * (2.4f + 0.8f * static_cast<float>(w)), ramp, {0.6f, 0.45f, 0.95f - 0.2f * static_cast<float>(w), 0.7f, 0.65f, 1}, 0.0f, 0.0f, 0.42f);
    }
    for (int i = 0; i < 9; ++i) {
        Beat later(fx, 0.1f + 0.05f * static_cast<float>(i));
        const Vector2 p = At(at, 2.4f * static_cast<float>(i), radius * Rnd(fx, 1.5f, 2.6f));
        Blast(fx, p, radius * Rnd(fx, 0.45f, 0.7f), ramp, {0.45f, 0.5f, 1.0f, 0.4f, 0.6f, 1}, 0.7f);
        Throw(fx, p, 5, scene.matter, ramp, {4.0f, 120.0f, 230.0f, 0.0f, kTau, 5.0f, 0.9f});
    }
    Trace(fx, at, radius * 2.0f, ramp, 3.5f);
    if (scene.matter == Matter::Stone || std::string(pet->id) == "yeti") Shatter(fx, at, radius * 1.9f, {1.1f, 4.0f, Alpha(ramp, 2, 0.7f), {}});
    // the sounds and the shake keep the moments they always had
    const float now = fx.EmitDelay();
    fx.SetEmitDelay(scene.blowAt);
    if (scene.blow != nullptr) fx.Sound(scene.blow, at, element == Element::Thunder || element == Element::Quake ? 5 : 4, scene.blowVolume, 0.04f);
    fx.Shake(scene.shake);
    for (float t : scene.echoAt) {
        if (t < 0.0f) break;
        fx.SetEmitDelay(t);
        fx.Sound(scene.echo, at, scene.echoPriority, scene.echoVolume);
    }
    fx.SetEmitDelay(now);
}

}  // namespace elymon::vfx
