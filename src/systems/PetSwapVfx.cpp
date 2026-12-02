// Phase 4F pet swap: the recalled pet breaks into motes of its element, the new one rises from a ring.
#include "core/MathUtils.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/ElementVfx.h"

namespace elymon::vfx {
using namespace math;

namespace {
// Same element pictures as the 4E pet auras.
VfxSpec Motes(Element e) {
    VfxSpec s;
    s.lifeMin = 0.35f;
    s.lifeMax = 0.65f;
    s.sizeMin = 5.0f;
    s.sizeMax = 10.0f;
    s.sizeEnd = 0.35f;
    s.speedMin = 20.0f;
    s.speedMax = 110.0f;
    s.gravity = -30.0f;
    s.spinMin = -3.0f;
    s.spinMax = 3.0f;
    s.essential = true;
    switch (e) {
        case Element::Fire: s.sprite = VfxSprite::Flame1; s.frames = 3; s.frameRate = 11.0f; s.randomAngle = false; s.alignToVelocity = true; break;
        case Element::Ice: s.sprite = VfxSprite::IceSnow; break;
        case Element::Water: s.sprite = VfxSprite::WaterOrb; break;
        case Element::Earth: s.sprite = VfxSprite::EarthRock; s.gravity = 40.0f; break;
        case Element::Lightning: s.sprite = VfxSprite::ElectricArc; break;
        case Element::Poison: s.sprite = VfxSprite::VenomSkull; s.randomAngle = false; s.spinMin = s.spinMax = 0.0f; break;
        default: s.sprite = VfxSprite::Star4; break;
    }
    return s;
}

float Pitch(Element e) {
    switch (e) {
        case Element::Earth: return 0.82f;
        case Element::Poison: return 0.9f;
        case Element::Fire: return 0.96f;
        case Element::Water: return 1.06f;
        case Element::Ice: return 1.16f;
        case Element::Lightning: return 1.24f;
        default: return 1.0f;
    }
}

VfxShockwave Wave(Element e, Vector2 at, float from, float to, float life) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = from;
    w.radiusEnd = to;
    w.thickness = 10.0f;
    w.color = CombatSystem::ElementColor(e);
    w.life = w.maxLife = life;
    return w;
}
}  // namespace

void PetRecall(EffectsSystem& fx, Element e, Vector2 at, float radius) {
    VfxSpec s = Motes(e);
    s.spawnRadius = radius;
    fx.Emit(s, at, 18);
    fx.Shockwave(Wave(e, at, radius * 1.6f, radius * 0.3f, 0.35f));  // closing in
    fx.SoundPitched("pet/recall", at, Pitch(e), 3, 0.7f, 0.1f);
}

void PetRecallTrail(EffectsSystem& fx, Element e, Vector2 at, float dt, float& accumulator) {
    VfxSpec s = Motes(e);
    s.speedMin = 4.0f;
    s.speedMax = 26.0f;
    s.sizeMin = 4.0f;
    s.sizeMax = 8.0f;
    s.spawnRadius = 10.0f;
    fx.EmitRate(s, at, 70.0f, dt, accumulator);
}

void PetSummon(EffectsSystem& fx, Element e, Vector2 at, float radius) {
    fx.Shockwave(Wave(e, at, radius * 0.4f, radius * 2.6f, 0.55f));
    VfxSpec s = Motes(e);
    s.spawnRadius = radius * 1.2f;
    s.gravity = -70.0f;
    s.lifeMax = 0.85f;
    fx.Emit(s, at, 20);
    fx.SoundPitched("pet/summon", at, Pitch(e), 3, 0.8f, 0.1f);
}

}  // namespace elymon::vfx
