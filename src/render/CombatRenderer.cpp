// Phase 3 drawing: training ground, pets, targets, projectiles, ground zones,
// skill indicators, markers, status visuals and overhead health bars.
// Member functions of WorldRenderer, kept in their own file for readability.

#include <algorithm>
#include <cmath>
#include <string>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "gfx/ItemArt.h"
#include "gfx/PetArt.h"
#include "gfx/PetRig.h"
#include "data/WildlifeDatabase.h"
#include "systems/WildlifeSystem.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "systems/BeastVfx.h"
#include "systems/MythicVfx.h"
#include "ui/UI.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kInk{42, 31, 23, 255};

void FillCircleAlpha(Vector2 c, float r, Color color, float alpha) { DrawCircleV(c, r, gfx::WithAlpha(color, alpha)); }

void RingAlpha(Vector2 c, float r, float width, Color color, float alpha) {
    DrawRing(c, std::max(0.0f, r - width), r, 0.0f, 360.0f, 64, gfx::WithAlpha(color, alpha));
}

void FillSector(Vector2 o, float angle, float spread, float range, Color color, int steps = 18) {
    for (int i = 0; i < steps; ++i) {
        const float a0 = angle - spread * 0.5f + spread * static_cast<float>(i) / static_cast<float>(steps);
        const float a1 = angle - spread * 0.5f + spread * static_cast<float>(i + 1) / static_cast<float>(steps);
        gfx::FillTriangle(o, Add(o, Scale(FromAngle(a0), range)), Add(o, Scale(FromAngle(a1), range)), color);
    }
}

void Bar(Vector2 center, float width, float height, float ratio, Color fill, float shieldRatio = 0.0f) {
    const float capacity = std::max(1.0f, ratio + shieldRatio);
    ratio /= capacity; shieldRatio /= capacity;
    const Rectangle back{center.x - width * 0.5f - 2.0f, center.y - height * 0.5f - 2.0f, width + 4.0f, height + 4.0f};
    DrawRectangleRounded(back, 1.0f, 8, Color{24, 18, 12, 220});
    const Rectangle in{center.x - width * 0.5f, center.y - height * 0.5f, width * Clamp(ratio, 0.0f, 1.0f), height};
    if (shieldRatio > 0) {
        gfx::FillSplitCapsule({in.x, in.y, in.width + width * shieldRatio, height}, in.x + in.width,
                             fill, Color{171,181,195,255});
    } else if (in.width > 0.5f) DrawRectangleRounded(in, 1.0f, 8, fill);
}
}  // namespace

void WorldRenderer::InitCombatArt(const AssetManager& assets) {
    dummy_ = assets.Find(sprites::kDummy);
    sparringDummy_ = assets.Find(sprites::kSparringDummy);
    movingTarget_ = assets.Find(sprites::kMovingTarget);
    apple_ = assets.Find(sprites::kApple);
    feeder_ = assets.Find(sprites::kFeeder);
    InitBossArt(assets);
}

void WorldRenderer::DrawTrainingGround(const World& world, const Font* font) {
    const Vector2 c = world.TrainingCenter();
    const float r = world.Config().training.radius;
    DrawSprite(assets_->Get(softGlow_), c, r * 1.15f, 0.0f, Color{176, 146, 96, 110});
    RingAlpha(c, r * 0.92f, 6.0f, Color{120, 92, 56, 255}, 0.35f);
    // Fence posts around the ring
    for (int i = 0; i < 18; ++i) {
        const float a = kTau * static_cast<float>(i) / 18.0f;
        if (std::fabs(std::sin(a)) < 0.2f && std::cos(a) < 0.0f) continue;  // gate towards the spawn
        const Vector2 p = Add(c, Scale(FromAngle(a), r * 0.95f));
        gfx::FillCircleOutlined(p, 7.0f, 3.0f, Color{150, 104, 60, 255}, kInk);
    }
    if (font != nullptr) {
        ui::DrawTextCentered(*font, "Training Ground", {c.x, c.y - r * 0.95f - 34.0f}, 30.0f, Color{255, 240, 200, 230},
                             gfx::WithAlpha(ui::theme::kOutline, 0.85f), 3.0f);
    }
}

void WorldRenderer::DrawZones(const GameSession& session, float time) {
    DrawChargeTelegraph(session, time);  // Ultimate wind-up area (VfxRenderer.cpp)
    for (const GroundZone& z : session.Combat().Zones()) {
        const float fade = std::min({1.0f, z.age / 0.2f, z.remaining / 0.4f});
        if (vfx::IsMythicPet(z.signature) || (z.element == Element::Quake && z.style == quake_zone::kRuins)) { DrawMythicZone(z, fade, time); continue; }  // MythicRenderer.cpp
        if (z.style == 1) { DrawWebZone(z, std::min(1.0f, z.remaining / 0.4f), time); continue; }
        if (z.style == 2) { DrawFrogRainZone(z, fade, time); continue; }
        if (z.style >= 3) { DrawBeastZone(z, fade, time); continue; }
        if (z.visual == 2 || z.visual == 4 || (z.element == Element::Fire && (z.small || z.visual == 6))) {
            DrawFireZone(z, fade, time);  // flames come from particles, this is the hot ground
            continue;
        }
        if (z.element == Element::Poison && !z.small) {
            DrawPoisonZone(z, fade, time);  // the stain; bubbles and mist are particles
            continue;
        }
        if (z.element == Element::Ice) {
            DrawIceZone(z, fade, time);
            continue;
        }
        // The storm continues the charge telegraph at full strength (no fade-in blink).
        if (z.visual == 5) { DrawStormZone(z, std::min(1.0f, z.remaining / 0.4f), time); continue; }
        if (z.element == Element::Earth && !z.small) {  // Titan Quake: the field goes on shaking, like the boar's
            GroundZone quake = z;
            quake.style = 4;
            DrawBeastZone(quake, fade, time);
            continue;
        }
        if (z.element == Element::Water) {  // Ink Cloud, Ancient Tide
            DrawStain(z.position, z.radius, vfx::PetRamp(z.signature, VfxRamp::OctoInk), fade);
            continue;
        }
        const Color base = CombatSystem::ElementColor(z.element);
        const Color accent = CombatSystem::ElementAccent(z.element);
        DrawSprite(assets_->Get(softGlow_), z.position, z.radius * 1.1f, 0.0f, gfx::WithAlpha(base, 0.45f * fade));
        FillCircleAlpha(z.position, z.radius, base, 0.18f * fade);
        if (!z.small) RingAlpha(z.position, z.radius, 4.0f, accent, 0.7f * fade);
        switch (z.element) {
            case Element::Ice:
                for (int i = 0; i < 6; ++i) {  // frost cracks
                    const float a = kTau * static_cast<float>(i) / 6.0f + 0.3f;
                    DrawLineEx(z.position, Add(z.position, Scale(FromAngle(a), z.radius * 0.85f)), 2.5f,
                               gfx::WithAlpha(WHITE, 0.5f * fade));
                }
                break;
            case Element::Poison:
                for (int i = 0; i < 7; ++i) {  // bubbling
                    const float phase = time * 2.0f + static_cast<float>(i) * 1.7f;
                    const float grow = std::fmod(phase, 1.0f);
                    const Vector2 p = Add(z.position, Scale(FromAngle(static_cast<float>(i) * 2.4f), z.radius * 0.6f *
                                                                                                    std::fabs(std::sin(static_cast<float>(i) * 1.3f))));
                    RingAlpha(p, 4.0f + grow * 9.0f, 2.0f, accent, (1.0f - grow) * 0.8f * fade);
                }
                break;
            case Element::Fire:
                for (int i = 0; i < 3; ++i) {  // flickering flames
                    const float f = 0.6f + 0.4f * std::sin(time * 14.0f + static_cast<float>(i) * 2.0f);
                    const Vector2 p = Add(z.position, {static_cast<float>(i - 1) * z.radius * 0.4f, 0.0f});
                    FillCircleAlpha(p, z.radius * 0.35f * f, accent, 0.6f * fade);
                }
                break;
            default: break;
        }
    }
}

void WorldRenderer::DrawMarkers(const GameSession& session, float time) {
    const PetController& ai = session.PetAI();
    if (ai.MarkerTime() > 0.0f && !ai.MarkerIsAttack()) {
        const float t = ai.MarkerTime();
        const Vector2 p = ai.MarkerPosition();
        RingAlpha(p, 10.0f + 26.0f * t, 4.0f, Color{120, 255, 160, 255}, t);
        FillCircleAlpha(p, 5.0f, Color{120, 255, 160, 255}, t);
    }
    if (!session.HasPet()) return;
    const Pet& pet = session.ActivePet();
    if (pet.state == PetState::Idle && pet.holdPosition) {
        RingAlpha(pet.moveTarget, 16.0f + 2.0f * std::sin(time * 4.0f), 3.0f, Color{120, 255, 160, 255}, 0.5f);
    }
    if (pet.targetUnit >= 0) {
        if (const Unit* u = session.Units().Get(pet.targetUnit)) {
            if (u->alive) {
                const float r = u->radius + 14.0f;
                for (int i = 0; i < 4; ++i) {  // rotating red brackets
                    const float a = time * 2.0f + kTau * static_cast<float>(i) / 4.0f;
                    DrawRing(u->position, r - 4.0f, r, (a * kRadToDeg), (a * kRadToDeg) + 50.0f, 8,
                             Color{255, 80, 70, 230});
                }
            }
        }
    }
}

void WorldRenderer::DrawIndicators(const GameSession& session, float time) {
    if (!session.IsAiming() || !session.HasPet()) return;
    const Pet& pet = session.ActivePet();
    const SkillSlot slot = static_cast<SkillSlot>(session.AimingSlot());
    const SkillData* skill = session.Skills().Skill(pet, slot);
    if (skill == nullptr) return;
    const int r = std::max(0, pet.SkillRank(slot) - 1);
    const Color base = CombatSystem::ElementColor(skill->element);
    const Color fill = gfx::WithAlpha(base, 0.22f);
    const Color edge = gfx::WithAlpha(base, 0.85f);
    const Vector2 o = pet.position;
    const Vector2 aim = session.AimPoint();
    Vector2 dir = Normalize(Sub(aim, o));
    if (LengthSq(dir) < 0.5f) dir = FromAngle(pet.facing);
    const float angle = std::atan2(dir.y, dir.x);
    const float pulse = 0.85f + 0.15f * std::sin(time * 6.0f);

    switch (skill->targeting) {
        case SkillTargeting::Direction: {
            const bool dash = skill->behavior == SkillBehavior::Dash;
            float length = skill->Get("range", r, 450.0f);
            if (dash) {
                // Same path the dash will take (an R dash stops on the enemy it snaps to).
                const SkillSystem::DashPlan plan = session.Skills().PlanDash(pet, *skill, r, aim, session.Units());
                length = plan.distance;
                dir = plan.direction;
            }
            const float width = dash ? skill->Get("pathWidth", r, 44.0f) : skill->Get("projectileRadius", r, 14.0f) * 2.0f;
            const Vector2 n{-dir.y, dir.x};
            const Vector2 a0 = Add(o, Scale(n, width * 0.5f));
            const Vector2 a1 = Sub(o, Scale(n, width * 0.5f));
            const Vector2 end = Add(o, Scale(dir, length));
            const Vector2 b0 = Add(end, Scale(n, width * 0.5f));
            const Vector2 b1 = Sub(end, Scale(n, width * 0.5f));
            gfx::FillTriangle(a0, a1, b1, fill);
            gfx::FillTriangle(a0, b1, b0, fill);
            DrawLineEx(a0, b0, 2.5f, edge);
            DrawLineEx(a1, b1, 2.5f, edge);
            const Vector2 tip = Add(end, Scale(dir, 22.0f));
            gfx::FillTriangle(Add(end, Scale(n, width * 0.5f + 10.0f)), tip, Sub(end, Scale(n, width * 0.5f + 10.0f)),
                              gfx::WithAlpha(base, 0.7f * pulse));
            const float explode = skill->Get("explodeRadius", r);
            if (explode > 0.0f) RingAlpha(end, explode, 3.0f, base, 0.6f);
            break;
        }
        case SkillTargeting::Cone: {
            const float range = skill->Get("range", r, 200.0f);
            const float spread = skill->Get("angle", r, 60.0f) * kDegToRad;
            FillSector(o, angle, spread, range, fill);
            DrawLineEx(o, Add(o, Scale(FromAngle(angle - spread * 0.5f), range)), 2.5f, edge);
            DrawLineEx(o, Add(o, Scale(FromAngle(angle + spread * 0.5f), range)), 2.5f, edge);
            DrawRing(o, range - 3.0f, range, (angle - spread * 0.5f) * kRadToDeg, (angle + spread * 0.5f) * kRadToDeg, 24,
                     edge);
            break;
        }
        case SkillTargeting::GroundPoint: {
            const float range = skill->Get("range", r, 350.0f);
            RingAlpha(o, range, 2.5f, base, 0.45f);
            const Vector2 p = session.Skills().GroundPoint(pet, *skill, r, aim);
            const float radius = skill->Get("radius", r, 100.0f);
            FillCircleAlpha(p, radius, base, 0.22f);
            RingAlpha(p, radius, 3.0f, base, 0.9f * pulse);
            break;
        }
        case SkillTargeting::SelfArea: {
            const float radius = skill->Get("radius", r, 150.0f);
            FillCircleAlpha(o, radius, base, 0.18f);
            RingAlpha(o, radius, 3.0f, base, 0.9f * pulse);
            break;
        }
        case SkillTargeting::Unit: {
            const float range = skill->Get("range", r, 350.0f);
            RingAlpha(o, range, 2.5f, base, 0.45f);
            const int target = session.Skills().UnitTarget(pet, *skill, r, aim, session.Units());
            if (const Unit* u = session.Units().Get(target)) {
                RingAlpha(u->position, u->radius + 12.0f * pulse, 4.0f, base, 0.95f);
                DrawLineEx(o, u->position, 2.0f, gfx::WithAlpha(base, 0.5f));
            }
            break;
        }
        case SkillTargeting::Self:
        case SkillTargeting::None: {
            RingAlpha(o, pet.Radius() + 18.0f * pulse, 4.0f, base, 0.9f);
            const float radius = skill->Get("radius", r, 0.0f);
            if (radius > 0.0f) RingAlpha(o, radius, 2.0f, base, 0.35f);
            break;
        }
    }
}

void WorldRenderer::DrawUnits(const GameSession& session, const World& world, float time) {
    const Rectangle near = {view_.x - 200.0f, view_.y - 200.0f, view_.width + 400.0f, view_.height + 400.0f};
    const bool cull = view_.width > 0.0f;
    // Phase 4C-1: loot bags lying on the ground (inventory was full). They bob and glint; fade in the last 10 s.
    if (assets_->Has(sprites::kLootBag)) {
        const Sprite& bag = assets_->Get(assets_->Find(sprites::kLootBag));
        for (const GameSession::LootBag& b : session.Bags()) {
            if (cull && !CheckCollisionPointRec(b.position, near)) continue;
            const float fade = Clamp(b.life / 10.0f, 0.0f, 1.0f);
            const float bob = std::sin(b.bob * 3.0f) * 2.5f;
            DrawShadow({b.position.x + 4.0f, b.position.y + 10.0f}, 22.0f, 0.3f * fade);
            DrawSprite(bag, {b.position.x, b.position.y + bob}, 22.0f, 0.0f, gfx::WithAlpha(WHITE, fade));
            const float glint = 0.5f + 0.5f * std::sin(time * 4.0f + b.position.x);
            FillCircleAlpha({b.position.x + 10.0f, b.position.y - 14.0f + bob}, 3.0f + glint * 2.0f, Color{255, 246, 210, 255}, 0.7f * fade * glint);
        }
    }
    // Wild animals' attack telegraphs lie on the ground, under every body.
    for (const Unit& u : session.Units().Units()) {
        if (u.kind != UnitKind::Wild || !u.alive || u.dormant || (u.windup <= 0.0f && u.dash <= 0.0f)) continue;
        if (cull && !CheckCollisionPointRec(u.position, near)) continue;
        if (const WildSpecies* s = session.Wildlife().SpeciesOf(u)) DrawWildTelegraph(u, *s, time);
    }
    for (const Unit& u : session.Units().Units()) {
        if (!u.alive) continue;
        if (u.kind == UnitKind::Wild) {
            if (u.dormant || (cull && !CheckCollisionPointRec(u.position, near))) continue;
            if (const WildSpecies* s = session.Wildlife().SpeciesOf(u)) DrawWildUnit(u, *s, world, time);
            continue;
        }
        if (u.kind == UnitKind::Boss || u.kind == UnitKind::BossPart) continue;  // DrawBosses
        DrawUnit(u, time);
    }
    DrawBosses(session, time);
    // Phase 4C-1: arrows (in flight, then stuck in the ground / a tree for a moment).
    for (const GameSession::ArrowShot& a : session.Arrows()) {
        if (cull && !CheckCollisionPointRec(a.position, near)) continue;
        const float alpha = a.stuck < 0.0f ? 1.0f : Clamp(1.0f - (a.stuck - 1.0f) / 0.5f, 0.0f, 1.0f);
        if (alpha <= 0.0f) continue;
        const Vector2 d = Normalize(a.velocity), n{-d.y, d.x};
        const Vector2 tip = a.position, tail = Sub(a.position, Scale(d, 38.0f));
        DrawLineEx(tail, tip, 4.6f, gfx::WithAlpha(palette::kInk, alpha));
        DrawLineEx(tail, tip, 2.6f, gfx::WithAlpha(Color{196, 150, 98, 255}, alpha));
        gfx::FillTriangle(Add(tip, Scale(d, 9.0f)), Add(tip, Scale(n, 5.0f)), Sub(tip, Scale(n, 5.0f)),
                          gfx::WithAlpha(Color{176, 182, 192, 255}, alpha));
        gfx::FillTriangle(Add(tail, Scale(n, 5.0f)), Add(tail, Scale(d, 10.0f)), tail, gfx::WithAlpha(Color{214, 72, 64, 255}, alpha));
        gfx::FillTriangle(Sub(tail, Scale(n, 5.0f)), tail, Add(tail, Scale(d, 10.0f)), gfx::WithAlpha(Color{214, 72, 64, 255}, alpha));
        if (a.stuck < 0.0f) DrawLineEx(Sub(tail, Scale(d, 26.0f)), tail, 2.0f, Color{255, 250, 230, 70});  // speed streak
    }
    DrawWeaponShots(session, near, cull);  // Weapon Expansion (2026-12-15)
    // Phase 4B-2: spit globs and web strands in flight.
    for (const WildlifeSystem::Shot& sh : session.Wildlife().Shots()) {
        const float a = std::atan2(sh.velocity.y, sh.velocity.x);
        const Vector2 dir = FromAngle(a);
        if (sh.kind == WildAttack::Web) {
            // A spinning tangle of silk: pale disc, radial strands, ink-free (energy/liquid group).
            const float spin = sh.age * 9.0f;
            FillCircleAlpha(sh.position, sh.radius, Color{236, 238, 232, 255}, 0.55f);
            for (int k = 0; k < 6; ++k) {
                const Vector2 r = FromAngle(spin + static_cast<float>(k) * kPi / 3.0f);
                DrawLineEx(Sub(sh.position, Scale(r, sh.radius * 1.3f)), Add(sh.position, Scale(r, sh.radius * 1.3f)), 2.0f,
                           Color{250, 250, 246, 230});
            }
            RingAlpha(sh.position, sh.radius * 0.7f, 1.6f, Color{250, 250, 246, 255}, 0.8f);
            DrawLineEx(sh.position, Sub(sh.position, Scale(dir, 60.0f)), 1.5f, Color{240, 240, 236, 150});
        } else {
            // Ember glob: dark rim, hot core, a short smoky tail.
            for (int k = 1; k <= 4; ++k) {
                const Vector2 q = Sub(sh.position, Scale(dir, static_cast<float>(k) * 9.0f));
                FillCircleAlpha(q, sh.radius * (1.0f - 0.18f * static_cast<float>(k)), Color{255, 120, 50, 255}, 0.35f - 0.07f * static_cast<float>(k));
            }
            FillCircleAlpha(sh.position, sh.radius + 2.0f, Color{120, 34, 20, 255}, 0.95f);
            FillCircleAlpha(sh.position, sh.radius, Color{255, 120, 44, 255}, 1.0f);
            FillCircleAlpha(Add(sh.position, Scale(dir, 2.0f)), sh.radius * 0.55f, Color{255, 222, 140, 255}, 1.0f);
        }
    }
}

void WorldRenderer::DrawWildTelegraph(const Unit& u, const WildSpecies& s, float time) {
    WildDraw* w = u.id < static_cast<int>(wild_.size()) ? &wild_[static_cast<std::size_t>(u.id)] : nullptr;
    const float total = w != nullptr && w->windupMax > 0.0f ? w->windupMax : 0.4f;
    const float t = u.dash > 0.0f ? 1.0f : Clamp(1.0f - u.windup / total, 0.0f, 1.0f);
    const float pulse = 0.75f + 0.25f * std::sin(time * 18.0f);
    const Color warn{236, 78, 58, 255};
    if (IsDashAttack(s.attack) && (total >= 0.4f || u.dash > 0.0f)) {
        // A charging lane: where the animal will run (fills up as the wind-up ends).
        const float len = s.attackRange + 120.0f + u.radius;
        const Vector2 dir = u.dashDir;
        const Vector2 side{-dir.y, dir.x};
        const float half = u.radius * 0.85f;
        const Vector2 a = Add(u.position, Scale(side, half));
        const Vector2 b = Add(u.position, Scale(side, -half));
        const Vector2 c = Add(b, Scale(dir, len));
        const Vector2 d = Add(a, Scale(dir, len));
        const Color fill = gfx::WithAlpha(warn, (u.dash > 0.0f ? 0.12f : 0.18f) * pulse);
        DrawTriangle(a, b, c, fill);
        DrawTriangle(a, c, d, fill);
        DrawTriangle(a, c, b, fill);
        DrawTriangle(a, d, c, fill);
        const Vector2 e = Add(a, Scale(dir, len * t));
        const Vector2 f = Add(b, Scale(dir, len * t));
        const Color filled = gfx::WithAlpha(warn, 0.22f);
        DrawTriangle(a, b, f, filled);
        DrawTriangle(a, f, e, filled);
        DrawTriangle(a, f, b, filled);
        DrawTriangle(a, e, f, filled);
        DrawLineEx(a, d, 2.5f, gfx::WithAlpha(warn, 0.7f));
        DrawLineEx(b, c, 2.5f, gfx::WithAlpha(warn, 0.7f));
        // Arrow head at the end.
        const Vector2 tip = Add(u.position, Scale(dir, len + 26.0f));
        DrawTriangle(Add(d, Scale(side, 10.0f)), tip, Add(c, Scale(side, -10.0f)), gfx::WithAlpha(warn, 0.55f * pulse));
        DrawTriangle(Add(d, Scale(side, 10.0f)), Add(c, Scale(side, -10.0f)), tip, gfx::WithAlpha(warn, 0.55f * pulse));
        return;
    }
    if (u.windup <= 0.0f) return;
    if (IsRangedAttack(s.attack) && total >= 0.48f) {
        // A shot: a dashed aim line that brightens as the spit / web is released.
        const float len = s.attackRange + 60.0f;
        const Vector2 dir = FromAngle(u.facing);
        for (float d = u.radius + 8.0f; d < len; d += 34.0f) {
            const Vector2 a = Add(u.position, Scale(dir, d));
            const Vector2 b = Add(u.position, Scale(dir, std::min(len, d + 18.0f)));
            DrawLineEx(a, b, 3.0f, gfx::WithAlpha(warn, (0.25f + 0.5f * t) * pulse));
        }
        return;
    }
    // A bite: a wedge in front of the jaws that fills as the bite comes.
    const float reach = u.radius + std::max(s.attackRange, 26.0f) * 1.5f + 18.0f;
    const float ang = u.facing * kRadToDeg;
    DrawCircleSector(u.position, reach, ang - 42.0f, ang + 42.0f, 20, gfx::WithAlpha(warn, 0.14f * pulse));
    DrawCircleSector(u.position, u.radius + (reach - u.radius) * t, ang - 42.0f, ang + 42.0f, 20, gfx::WithAlpha(warn, 0.22f));
    DrawRing(u.position, reach - 2.5f, reach, ang - 42.0f, ang + 42.0f, 20, gfx::WithAlpha(warn, 0.7f));
}

void WorldRenderer::DrawWildUnit(const Unit& u, const WildSpecies& s, const World& world, float time) {
    if (u.id >= static_cast<int>(wild_.size())) wild_.resize(static_cast<std::size_t>(u.id) + 1);
    WildDraw& w = wild_[static_cast<std::size_t>(u.id)];
    if (w.generation != u.generation || w.data != &s.visual) {
        w.proxy = Pet{};
        w.proxy.Init(&s.visual, PetRulesConfig{}, 1);
        w.anim = PetAnimState{};
        w.generation = u.generation;
        w.data = &s.visual;
    }
    Pet& p = w.proxy;
    p.position = u.position;
    p.facing = u.facing;
    p.velocity = Add(u.velocity, u.knockVelocity);
    p.animTime = u.animTime;
    p.attackAnim = u.attackAnim;
    p.status = u.status;
    p.dashing = u.dash > 0.0f;
    if (u.windup > 0.0f) {
        w.windupMax = std::max(w.windupMax, u.windup);
        p.chargeSlot = 0;  // the rig's wind-up crouch
        p.chargeTotal = w.windupMax;
        p.chargeRemaining = u.windup;
    } else {
        if (u.dash <= 0.0f) w.windupMax = 0.0f;
        p.chargeSlot = -1;
    }
    w.anim.forceExpression = u.wildState == WildState::Rest ? PetExpression::Closed : PetExpression::Auto;

    const float fade = Clamp(u.fade, 0.0f, 1.0f);
    const float grow = (0.75f + 0.25f * fade) * (u.herdLeader ? 1.25f : 1.0f);
    if (u.herdLeader) DrawSprite(assets_->Get(softGlow_), u.position, u.radius * 3.4f * grow, 0.0f, gfx::WithAlpha(Color{255, 206, 92, 255}, (0.42f + 0.1f * std::sin(time * 3.0f)) * fade));
    if (u.swimming && s.swims) {
        // At home in the water: pale water round it (a dark eel stays readable over the deep sea) and the V of its wake.
        const Vector2 back = FromAngle(u.facing + kPi), side{-back.y, back.x};
        DrawSprite(assets_->Get(softGlow_), Add(u.position, Scale(back, u.radius * 0.5f)), u.radius * 3.0f * grow, 0.0f, gfx::WithAlpha(Color{118, 212, 232, 255}, 0.5f * fade));
        const float run = Clamp(Length(u.velocity) / 90.0f, 0.0f, 1.0f) * (0.85f + 0.15f * std::sin(time * 5.0f + static_cast<float>(u.id)));
        for (float k : {-1.0f, 1.0f}) {
            const Vector2 from = Add(u.position, Add(Scale(back, u.radius * 0.5f), Scale(side, k * u.radius * 1.15f)));
            const Vector2 to = Add(u.position, Add(Scale(back, u.radius * (1.2f + 2.0f * run)), Scale(side, k * u.radius * (1.3f + 0.75f * run))));
            DrawLineEx(from, to, 2.6f, gfx::WithAlpha(Color{236, 250, 255, 255}, 0.5f * run * fade));
        }
    } else {
        DrawShadow({u.position.x + 5.0f, u.position.y + 8.0f}, u.radius * 1.25f * grow, 0.3f * fade);
    }
    const bool stone = u.status.Has(StatusType::Petrify);
    const bool frozen = u.status.Has(StatusType::Freeze);
    Color tint = stone ? Color{150, 146, 140, 255} : frozen ? Color{190, 230, 255, 255}
                 : u.status.Has(StatusType::Chill)  ? Color{205, 232, 255, 255}
                 : u.herdLeader                     ? Color{255, 220, 118, 255} : WHITE;
    tint.a = static_cast<unsigned char>(255.0f * fade);
    rigTint_ = tint;
    if (const PetRig* rig = FindPetRig(s.art, PetVariant(s.art))) {
        DrawRiggedPet(p, *rig, time, w.anim, grow);
    } else if (const PetRig* any = FindPetRig(s.art, DefaultPetVariant(s.art))) {
        DrawRiggedPet(p, *any, time, w.anim, grow);
    }
    rigTint_ = WHITE;
    // Swimming (2026-12-17): the same water veil and foam line as a swimming pet.
    if (u.swimming && !s.swims) DrawImmersion(world, u.position, p.Radius() * palette::kPetVisualScale * grow, time, static_cast<float>(u.id) * 0.37f);
    if (u.hitFlash > 0.0f) FillCircleAlpha(u.position, u.radius * 1.05f, WHITE, 0.4f * u.hitFlash * fade);
    DrawStatusVisuals(u.status, u.position, u.radius, time, u.iceChillVisual > 0.0f);
}

void WorldRenderer::DrawUnit(const Unit& u, float time) {
    DrawShadow({u.position.x + 5.0f, u.position.y + 8.0f}, u.radius * 1.3f, 0.3f);
    const SpriteHandle h = u.kind == UnitKind::MovingTarget   ? movingTarget_
                           : u.kind == UnitKind::SparringDummy ? sparringDummy_
                                                               : dummy_;
    // Petrified targets are stone: no hit wobble, grey under the stone shell.
    const bool stone = u.status.Has(StatusType::Petrify);
    const float wobble = stone ? 0.0f : std::sin(time * 30.0f) * u.wobble * 9.0f;
    const float swing = u.kind == UnitKind::SparringDummy ? std::sin(kPi * u.attackAnim) * 35.0f : 0.0f;
    const float rot = u.facing * kRadToDeg + wobble + swing;
    const bool frozen = u.status.Has(StatusType::Freeze);
    const Color tint = stone    ? Color{150, 146, 140, 255}
                       : frozen ? Color{190, 230, 255, 255}
                                : (u.status.Has(StatusType::Chill) ? Color{205, 232, 255, 255} : WHITE);
    DrawSprite(assets_->Get(h), u.position, u.radius, rot, tint);
    if (u.hitFlash > 0.0f) FillCircleAlpha(u.position, u.radius * 0.95f, WHITE, 0.45f * u.hitFlash);
    DrawStatusVisuals(u.status, u.position, u.radius, time, u.iceChillVisual > 0.0f);
}

void WorldRenderer::DrawPet(const Pet& pet, float time, PetAnimState* anim, float scaleMul) {
    if (!pet.Valid()) return;
    const std::string& id = pet.Data()->id;
    // Phase 3.5H-B: SVG rig when one is selected for this species.
    const std::string variant = PetVariant(id);
    if (variant != "classic") {
        if (const PetRig* rig = FindPetRig(id, variant)) {
            DrawRiggedPet(pet, *rig, time, anim != nullptr ? *anim : sessionPetAnim_, scaleMul);
            return;
        }
    }
    auto it = petSprites_.find(id);
    if (it == petSprites_.end()) {
        PetSprites s;
        s.body = assets_->Find(sprites::PetBody(id));
        s.tail = assets_->Find(sprites::PetTail(id));
        if (assets_->Has(sprites::PetPaw(id))) s.paw = assets_->Find(sprites::PetPaw(id));
        if (assets_->Has(sprites::PetWing(id))) s.wing = assets_->Find(sprites::PetWing(id));
        it = petSprites_.emplace(id, s).first;
    }
    const PetSprites& art = it->second;
    const PetLook& look = PetLookFor(id);

    // Visual size is larger than the collision circle (palette::kPetVisualScale); gameplay is untouched.
    const float R = pet.Radius() * palette::kPetVisualScale * scaleMul;
    const float speed = Length(pet.velocity);
    const float moving = Clamp(speed / 150.0f, 0.0f, 1.0f);
    const float gait = pet.animTime * (9.0f + 5.0f * moving);
    const Vector2 forward = FromAngle(pet.facing);
    const Vector2 side{-forward.y, forward.x};  // the pet's right (+Y in art space)
    const float facingDeg = pet.facing * kRadToDeg;

    // Attack / cast lunge, running hop (screen-up, the shadow stays put) and snake slither.
    const float lunge = std::sin(kPi * pet.attackAnim) * R * 0.22f + std::sin(kPi * pet.castAnim) * R * 0.12f;
    const float hop = std::fabs(std::sin(gait)) * look.hop * R * moving;
    float slither = 0.0f;
    float wiggleDeg = 0.0f;
    if (look.slither) {
        const float w = pet.animTime * (2.0f + 7.0f * moving);
        slither = std::sin(w) * R * (0.03f + 0.06f * moving);
        wiggleDeg = std::sin(w + 1.2f) * (3.0f + 6.0f * moving);
    }
    const Vector2 ground = Add(Add(pet.position, Scale(forward, lunge)), Scale(side, slither));
    const Vector2 pos{ground.x, ground.y - hop};
    auto local = [&](Vector2 base, float x, float y) { return Add(base, Add(Scale(forward, x * R), Scale(side, y * R))); };

    // Breathing when idle, squash & stretch along the body while running or lunging.
    const float breathe = 1.0f + 0.025f * std::sin(pet.animTime * 2.6f) * (1.0f - moving);
    const float stretch = 0.05f * moving * std::cos(2.0f * gait) + 0.08f * std::sin(kPi * pet.attackAnim);
    const float sx = breathe * (1.0f + stretch);
    const float sy = breathe * (1.0f - stretch * 0.7f);

    DrawPetAura(pet, ground, R, time);

    // Paws stay on the ground and step in diagonal pairs.
    if (look.legs == 4 && art.paw != kInvalidSprite) {
        const Sprite& paw = assets_->Get(art.paw);
        const float stride = look.stride * moving;
        struct PawSlot {
            Vector2 at;
            float phase;
        };
        const PawSlot paws[4] = {
            {{look.frontPaw.x, -look.frontPaw.y}, 0.0f},
            {{look.frontPaw.x, look.frontPaw.y}, kPi},
            {{look.backPaw.x, -look.backPaw.y}, kPi},
            {{look.backPaw.x, look.backPaw.y}, 0.0f},
        };
        const Vector2 feetBase = Add(pet.position, Scale(forward, lunge * 0.4f));
        for (const PawSlot& p : paws) {
            const float step = std::sin(gait + p.phase);
            const Vector2 at = local(feetBase, p.at.x + step * stride, p.at.y);
            const float lift = 1.0f + 0.12f * std::max(0.0f, std::cos(gait + p.phase)) * moving;
            DrawSprite(paw, at, look.pawRadius * R * lift, facingDeg, WHITE);
        }
    }

    // Tail behind the body, swaying more while running.
    const float sway = std::sin(pet.animTime * (4.0f + 8.0f * moving)) * (12.0f + 14.0f * moving) * look.tailSway;
    DrawSprite(assets_->Get(art.tail), local(pos, look.tailBase * sx, 0.0f), R, facingDeg + sway - wiggleDeg, WHITE);

    DrawSpriteEx(assets_->Get(art.body), pos, R, facingDeg + wiggleDeg, WHITE, sx, sy);

    // Wings: folded and breathing when idle, flapping while moving or casting.
    if (look.wings && art.wing != kInvalidSprite) {
        const Sprite& wing = assets_->Get(art.wing);
        const float flapRate = 13.0f + 6.0f * moving;
        float open = moving * (0.30f + 0.30f * std::sin(pet.animTime * flapRate)) + 0.04f * std::sin(pet.animTime * 2.6f);
        open += 0.55f * std::sin(kPi * pet.castAnim) + 0.25f * std::sin(kPi * pet.attackAnim);
        const float openDeg = open * kRadToDeg;
        DrawSpriteEx(wing, local(pos, look.wingRoot.x, -look.wingRoot.y), R, facingDeg + openDeg, WHITE, 1.0f, 1.0f, false);
        DrawSpriteEx(wing, local(pos, look.wingRoot.x, look.wingRoot.y), R, facingDeg - openDeg, WHITE, 1.0f, 1.0f, true);
    }

    // Blinking: a short lid close every few seconds, offset per species.
    std::size_t seed = 0;
    for (char ch : id) seed = seed * 31u + static_cast<unsigned char>(ch);
    const float cycle = 3.4f + static_cast<float>(seed % 100u) / 100.0f * 1.8f;
    const float blinkT = std::fmod(pet.animTime + static_cast<float>(seed % 7u), cycle);
    if (blinkT < 0.14f && pet.attackAnim <= 0.0f) {
        const float er = look.eyeRadius * R * 1.15f;
        for (float s : {-1.0f, 1.0f}) {
            const Vector2 eye = local(pos, look.eye.x * sx, s * look.eye.y * sy);
            DrawCircleV(eye, er, look.lid);
            const Vector2 a = Add(eye, Scale(side, -er * 0.85f));
            const Vector2 b = Add(eye, Scale(side, er * 0.85f));
            const Vector2 m = Add(eye, Scale(forward, -er * 0.35f));
            const float w = std::max(1.6f, R * 0.06f);
            DrawLineEx(a, m, w, palette::kInk);
            DrawLineEx(m, b, w, palette::kInk);
        }
    }

    if (pet.dashing) {  // speed streaks
        for (int i = 1; i <= 3; ++i) {
            const Vector2 back = Sub(pos, Scale(forward, R * 0.8f * static_cast<float>(i)));
            FillCircleAlpha(back, R * (0.7f - 0.15f * static_cast<float>(i)), CombatSystem::ElementColor(pet.Data()->element), 0.25f);
        }
    }
    DrawStatusVisuals(pet.status, pet.position, R, time, false, pet.Data()->element);
}

void WorldRenderer::DrawProjectiles(const GameSession& session, float time) {
    (void)time;
    for (const Projectile& p : session.Combat().Projectiles()) {
        if (p.look == ProjectileLook::FlameBolt || p.look == ProjectileLook::Fireball || p.look == ProjectileLook::InfernoOrb) {
            DrawFireProjectile(p, time);  // VFX v2 (VfxRenderer.cpp)
            continue;
        }
        if (p.look == ProjectileLook::Venom || p.look == ProjectileLook::PoisonOrb) {
            DrawVenomProjectile(p, time);  // VFX v2 (VfxRenderer.cpp)
            continue;
        }
        if (p.look == ProjectileLook::Feather || p.look == ProjectileLook::Shard) {
            DrawIceProjectile(p, time);
            continue;
        }
        if (p.look == ProjectileLook::StormFeather || p.look == ProjectileLook::Plasma) {
            DrawStormProjectile(p, time);  // BeastRenderer.cpp
            continue;
        }
        if (p.look == ProjectileLook::WebBall) {
            DrawWebBall(p, time);
            continue;
        }
        if (vfx::IsMythicPet(p.signature)) {
            DrawMythicProjectile(p, time);  // MythicRenderer.cpp
            continue;
        }
        if (p.element == Element::Water || p.element == Element::Earth) {
            DrawElementProjectile(p, time);
            continue;
        }
        const Color base = CombatSystem::ElementColor(p.element);
        const Color accent = CombatSystem::ElementAccent(p.element);
        const float angle = std::atan2(p.velocity.y, p.velocity.x);
        DrawSprite(assets_->Get(softGlow_), p.position, p.radius * 2.4f, 0.0f, gfx::WithAlpha(base, 0.45f));
        switch (p.look) {
            case ProjectileLook::Orb:
                gfx::FillCircleOutlined(p.position, p.radius, 2.5f, base, gfx::Shade(base, 0.6f));
                DrawCircleV(p.position, p.radius * 0.55f, accent);
                break;
            case ProjectileLook::Shard: {
                const Vector2 f = FromAngle(angle);
                const Vector2 n{-f.y, f.x};
                const Vector2 tip = Add(p.position, Scale(f, p.radius * 1.6f));
                const Vector2 back = Sub(p.position, Scale(f, p.radius * 1.4f));
                const Vector2 l = Add(p.position, Scale(n, p.radius * 0.6f));
                const Vector2 r = Sub(p.position, Scale(n, p.radius * 0.6f));
                gfx::FillTriangle(tip, l, back, base);
                gfx::FillTriangle(tip, back, r, gfx::Shade(base, 0.8f));
                gfx::FillTriangle(tip, l, p.position, accent);
                break;
            }
            case ProjectileLook::Feather: {
                const auto leaf = gfx::MakeLeaf(Sub(p.position, Scale(FromAngle(angle), p.radius * 1.4f)), angle,
                                                p.radius * 2.8f, p.radius * 1.1f, 8);
                gfx::FillFan(gfx::Centroid(leaf), leaf, accent);
                DrawLineEx(Sub(p.position, Scale(FromAngle(angle), p.radius * 1.4f)),
                           Add(p.position, Scale(FromAngle(angle), p.radius * 1.2f)), 1.5f, base);
                break;
            }
            case ProjectileLook::Bubble:
                DrawCircleV(p.position, p.radius, gfx::WithAlpha(base, 0.55f));
                RingAlpha(p.position, p.radius, 2.5f, accent, 0.95f);
                DrawCircleV({p.position.x - p.radius * 0.35f, p.position.y - p.radius * 0.35f}, p.radius * 0.25f, WHITE);
                break;
            case ProjectileLook::Stone:
                DrawSprite(assets_->Get(propSprites_[static_cast<std::size_t>(PropKind::Pebble)][0]), p.position,
                           p.radius, p.spin * 40.0f, Color{200, 170, 130, 255});
                break;
            case ProjectileLook::Boulder:
                DrawSprite(assets_->Get(propSprites_[static_cast<std::size_t>(PropKind::Rock)][1]), p.position, p.radius,
                           p.spin * 60.0f, Color{210, 170, 120, 255});
                break;
            case ProjectileLook::Apple:
                DrawSprite(assets_->Get(apple_), p.position, p.radius * 1.1f, p.spin * 50.0f, WHITE);
                break;
            case ProjectileLook::Venom:
            case ProjectileLook::PoisonOrb:
            case ProjectileLook::FlameBolt:
            case ProjectileLook::Fireball:
            case ProjectileLook::WaterJet:
            case ProjectileLook::TidalWave:
            case ProjectileLook::InfernoOrb:
            case ProjectileLook::StormFeather:
            case ProjectileLook::Plasma:
            case ProjectileLook::WebBall:
            case ProjectileLook::MagmaFeather:
            case ProjectileLook::MagmaOrb:
            case ProjectileLook::MagmaBolt:
            case ProjectileLook::GlacialShard:
            case ProjectileLook::GlacialOrb:
            case ProjectileLook::GlacialLance:
            case ProjectileLook::AbyssOrb:
            case ProjectileLook::TideSpear:
            case ProjectileLook::ThunderQuill:
            case ProjectileLook::VenomGlob:
            case ProjectileLook::VenomSpike: break;  // drawn above
        }
    }
}

void WorldRenderer::DrawCombatEffects(const EffectsSystem& effects) {
    for (const ConeFlash& c : effects.Cones()) {
        const float t = c.life / c.maxLife;
        FillSector(c.origin, c.angle, c.spread, c.range * (1.1f - 0.1f * t), gfx::WithAlpha(c.color, 0.45f * t), 14);
    }
    for (const LightningBolt& b : effects.Bolts()) {
        if (b.delay > 0.0f) continue;  // a later beat
        const float t = b.life / b.maxLife;
        const bool pale = b.color.r == 90 && b.color.g == 170 && b.color.b == 255;
        // A discharge never stands still: its joints jump about 25 times a second, its ends stay where they struck.
        const int jump = static_cast<int>(b.life * 25.0f);
        const auto joint = [&](std::size_t i) {
            Vector2 p = b.points[i];
            if ((!pale && b.core.a == 0) || i == 0 || i + 1 == b.points.size()) return p;
            const float reach = std::min(9.0f, 2.0f + b.width * 1.4f), n = static_cast<float>(i) * 12.9f + static_cast<float>(jump) * 78.2f + p.x;
            p.x += (std::fmod(std::fabs(std::sin(n) * 4375.5f), 1.0f) - 0.5f) * 2.0f * reach;
            p.y += (std::fmod(std::fabs(std::sin(n + 4.1f) * 4375.5f), 1.0f) - 0.5f) * 2.0f * reach;
            return p;
        };
        for (std::size_t i = 1; i < b.points.size(); ++i) {
            const Vector2 p0 = joint(i - 1), p1 = joint(i);
            DrawLineEx(p0, p1, b.width * 2.6f, gfx::WithAlpha(b.color, 0.25f * t));
            DrawLineEx(p0, p1, b.width, gfx::WithAlpha(b.color, t));
            if (pale) DrawLineEx(p0, p1, b.width * 0.43f, gfx::WithAlpha(Color{239,252,255,255}, t));
        }
        if (b.core.a > 0) {  // Mythical Thunder: rounded joints and a white-hot core (flickers as it fades)
            const float flicker = t > 0.5f ? 1.0f : (0.55f + 0.45f * std::sin(b.life * 90.0f));
            for (std::size_t i = 0; i < b.points.size(); ++i) {
                if (b.width >= 3.0f) DrawCircleV(joint(i), b.width * 0.5f, gfx::WithAlpha(b.color, t));
                if (i > 0) DrawLineEx(joint(i - 1), joint(i), b.width * 0.42f, gfx::WithAlpha(b.core, t * flicker));
            }
        }
    }
}

void WorldRenderer::DrawStatusVisuals(const StatusEffects& status, Vector2 p, float radius, float time, bool iceChill, Element element) {
    DrawElementStatus(status, p, radius, time, element);
    for (const StatusEffect& e : status.All()) {
        const Color c = StatusColor(e.type);
        switch (e.type) {
            case StatusType::Burn:
            case StatusType::Inferno:
                DrawBurning(p, radius, time, e.type == StatusType::Inferno);  // flame sprites (VfxRenderer.cpp)
                (void)c;
                break;
            case StatusType::Poison:
                DrawPoisoned(p, radius, time, e.stacks);  // toxic bubbles + drip (VfxRenderer.cpp)
                break;
            case StatusType::Chill:
                if (iceChill) {
                    if (!status.Has(StatusType::Freeze)) DrawIced(p, radius, e.duration - e.remaining, false, e.remaining);
                } else {
                    RingAlpha(p, radius + 4.0f, 3.0f, c, 0.6f);
                }
                break;
            case StatusType::Freeze: {
                if (e.strength2 > 0.5f) {  // the Glacial freeze (Mythical Glacial pets): an ice tomb
                    DrawGlacialTomb(p, radius, e.duration - e.remaining, e.remaining);
                    break;
                }
                DrawIced(p, radius, e.duration - e.remaining, true, e.remaining);
                break;
            }
            case StatusType::Shock:
                for (int i = 0; i < 4; ++i) {  // stun stars circling over the head
                    const float a = time * 6.0f + kTau * static_cast<float>(i) / 4.0f;
                    const Vector2 q{p.x + std::cos(a) * radius * 0.7f, p.y - radius - 8.0f + std::sin(a) * 7.0f};
                    const float s = 6.0f + 1.5f * std::sin(time * 9.0f + static_cast<float>(i));
                    DrawPoly(q, 4, s + 1.5f, time * 120.0f, Color{43, 29, 26, 200});
                    DrawPoly(q, 4, s, time * 120.0f, Color{255, 220, 110, 255});
                    DrawCircleV(q, s * 0.35f, Color{255, 252, 230, 255});
                }
                break;
            case StatusType::Root: {  // vines snaking round the body (Ancient Treant, webs)
                const float grow = Clamp((e.duration - e.remaining) / 0.2f, 0.0f, 1.0f) * Clamp(e.remaining / 0.25f, 0.0f, 1.0f);
                if (grow <= 0.01f) break;
                const Color vine{86, 128, 52, 255}, dark{43, 29, 26, 255}, leaf{132, 190, 78, 255};
                for (int v = 0; v < 3; ++v) {
                    const float base = static_cast<float>(v) * kTau / 3.0f + 0.4f;
                    Vector2 prev{p.x + std::cos(base) * radius * 1.25f, p.y + std::sin(base) * radius * 1.25f};
                    for (int j = 1; j <= 8; ++j) {
                        const float t = static_cast<float>(j) / 8.0f * grow;
                        const float a = base + t * 3.4f;
                        const float rr = radius * (1.25f - 0.32f * t) + 3.0f * std::sin(t * 12.0f + static_cast<float>(v));
                        const Vector2 q{p.x + std::cos(a) * rr, p.y + std::sin(a) * rr};
                        DrawLineEx(prev, q, 7.0f, dark);
                        DrawLineEx(prev, q, 4.0f, vine);
                        if (j % 3 == 0) {
                            const Vector2 l = Add(q, Scale(FromAngle(a + kPi * 0.5f), 7.0f));
                            DrawCircleV(l, 4.2f, dark);
                            DrawCircleV(l, 3.0f, leaf);
                        }
                        prev = q;
                    }
                }
                break;
            }
            case StatusType::Decay:  // Venom Curse: violet mist + the cobra's slit eye (VfxRenderer.cpp)
                DrawCursed(p, radius, time);
                break;
            case StatusType::Petrify:  // stone shell, crystals, cracks (VfxRenderer.cpp)
                DrawPetrified(p, radius, time, e.duration, e.remaining);
                break;
            case StatusType::Shield:
                if (element == Element::Water || element == Element::Earth) break;
                DrawShield(p, radius, element == Element::Fire ? VfxRamp::LionSun : element == Element::Lightning ? VfxRamp::CheetahVolt : element == Element::Poison ? VfxRamp::FrogAzure : VfxRamp::OwlFrost, time);
                break;
            case StatusType::Fortify:
                if (element == Element::Earth) break;
                RingAlpha(p, radius + 5.0f, 3.0f, c, 0.55f);
                break;
            case StatusType::Regeneration: {
                if (element == Element::Water) break;
                const float t = std::fmod(time * 1.4f, 1.0f);
                const Vector2 q{p.x + radius * 0.5f, p.y - radius * 0.5f - t * 18.0f};
                DrawLineEx({q.x - 4.0f, q.y}, {q.x + 4.0f, q.y}, 2.5f, gfx::WithAlpha(c, 1.0f - t));
                DrawLineEx({q.x, q.y - 4.0f}, {q.x, q.y + 4.0f}, 2.5f, gfx::WithAlpha(c, 1.0f - t));
                break;
            }
            case StatusType::Haste:
            case StatusType::Overcharge:
                if (element == Element::Lightning) break;
                for (int i = 0; i < 2; ++i) {
                    const float a = time * 9.0f + static_cast<float>(i) * kPi;
                    FillCircleAlpha({p.x + std::cos(a) * radius * 1.05f, p.y + std::sin(a) * radius * 1.05f}, 3.0f, c, 0.9f);
                }
                break;
            default: break;
        }
    }
}

void WorldRenderer::DrawActivePet(const GameSession& session, float time) {
    const GameSession::PetSwapVisual& old = session.SwapVisual();
    if (!old.petId.empty() && session.PetDb() != nullptr) {
        if (const PetData* data = session.PetDb()->Pet(old.petId)) {
            // Dissolves in the first 0.3 s; the motes flying to the player are particles.
            const float t = Clamp(old.timer / 0.3f, 0.0f, 1.0f);
            if (t < 1.0f) {
                Pet ghost;
                ghost.Init(data, session.PetRules(), 1);
                ghost.position = old.from;
                ghost.facing = old.facing;
                ghost.animTime = time;
                PetAnimState anim{};
                rigTint_ = gfx::WithAlpha(gfx::Mix(WHITE, CombatSystem::ElementAccent(old.element), t), 1.0f - t);
                if (const PetRig* rig = FindPetRig(data->id, PetVariant(data->id))) DrawRiggedPet(ghost, *rig, time, anim, 1.0f - 0.45f * t);
                rigTint_ = WHITE;
            }
        }
    }
    sessionPetLift_ = 0.0f;
    if (!session.HasPet()) return;
    const Pet& pet = session.ActivePet();
    if (pet.boltForm && !pet.IsKnockedOut()) {  // a faint golden ghost of the body inside the lightning beast
        const Color saved = rigTint_;
        rigTint_ = Color{255, 232, 150, 70};
        DrawPet(pet, time);
        rigTint_ = saved;
        DrawRaijuBolt(pet, pet.Radius() * palette::kPetVisualScale * pet.Data()->artScale, time);
        return;
    }
    if (pet.IsKnockedOut()) {
        // Base Pet Expansion: the pet collapses and fades instead of vanishing on the spot.
        if (pet.faintAnim <= 0.0f) return;
        const float t = 1.0f - pet.faintAnim;
        const Color saved = rigTint_;
        rigTint_ = gfx::WithAlpha(gfx::Mix(WHITE, Color{120, 116, 130, 255}, std::min(1.0f, t * 1.6f)), 1.0f - Clamp((t - 0.55f) / 0.45f, 0.0f, 1.0f));
        DrawPet(pet, time);
        rigTint_ = saved;
        return;
    }
    if (pet.emergeTimer <= 0.0f) {
        const Color saved = rigTint_;
        if (pet.hurtAnim > 0.0f) rigTint_ = gfx::Mix(rigTint_, Color{255, 150, 140, 255}, 0.55f * pet.hurtAnim);
        DrawPet(pet, time);
        rigTint_ = saved;
        return;
    }
    const float t = 1.0f - Clamp(pet.emergeTimer / Pet::kEmergeSeconds, 0.0f, 1.0f);
    const float R = pet.Radius() * palette::kPetVisualScale;
    const Color c = CombatSystem::ElementColor(pet.Data()->element);
    const Color accent = CombatSystem::ElementAccent(pet.Data()->element);
    const float fade = 1.0f - Clamp((t - 0.7f) / 0.3f, 0.0f, 1.0f);
    FillCircleAlpha(pet.position, R * (0.7f + 0.6f * t), c, 0.30f * fade);
    RingAlpha(pet.position, R * (0.6f + 0.95f * t), 6.0f, c, 0.95f * fade);
    RingAlpha(pet.position, R * (0.45f + 0.7f * t), 2.5f, accent, 0.9f * fade);
    const float grow = Clamp((t - 0.15f) / 0.7f, 0.0f, 1.0f);
    if (grow <= 0.0f) return;
    const float k = grow - 1.0f;
    const float pop = 1.0f + 2.2f * k * k * k + 1.2f * k * k;  // easeOutBack
    rigTint_ = gfx::WithAlpha(gfx::Mix(accent, WHITE, grow), Clamp(grow * 1.6f, 0.0f, 1.0f));
    DrawPet(pet, time, nullptr, std::max(0.1f, pop));
    rigTint_ = WHITE;
}

Element WorldRenderer::PlayerBuffElement(const GameSession& session) {
    if (!session.HasPet()) return Element::Neutral;
    // A shield keeps the look of the pet that gave it, even after a swap.
    const StatusEffect* e = session.GetPlayer().Status().Find(StatusType::Shield);
    if (e != nullptr && e->owner > 0 && session.PetDb() != nullptr) {
        for (const PetData& p : session.PetDb()->Pets()) {
            if (p.tag == e->owner) return p.element;
        }
    }
    return session.ActivePet().Data()->element;
}

void WorldRenderer::DrawOverheadBars(const GameSession& session, const Font* font, float time) {
    const Rectangle near = {view_.x - 100.0f, view_.y - 100.0f, view_.width + 200.0f, view_.height + 200.0f};
    const Player& player = session.GetPlayer();
    const ItemId heldItem = (session.SelectedSlot() >= 0 && session.SelectedSlot() < Inventory::kSlots)
                                ? player.Items().Slot(session.SelectedSlot()).id
                                : ItemId::None;

    for (const auto& toss : session.FoodTosses()) {
        const std::string sprite = ItemSpriteId(toss.food);
        Vector2 pos = Lerp(toss.from, toss.to, toss.progress);
        pos.y -= 10.0f + 22.0f * std::sin(kPi * toss.progress);
        if (assets_->Has(sprite)) DrawSprite(assets_->Get(assets_->Find(sprite)), pos, 9.0f, 80.0f * toss.progress, WHITE);
    }
    // Phase 4E: Elemental Bond transformation showcase (wild rig -> Spirit pet rig).
    for (const GameSession::BondVisual& bv : session.BondVisuals()) {
        const float t = Clamp(bv.timer / bv.duration, 0.0f, 1.0f);
        const float pulse = 1.0f + 0.16f * std::sin(t * kPi * 4.0f);
        Color ec = Color{255, 232, 130, 255};
        switch (bv.element) {
            case Element::Fire: ec = Color{255, 130, 56, 255}; break;
            case Element::Ice: ec = Color{130, 224, 255, 255}; break;
            case Element::Water: ec = Color{90, 188, 255, 255}; break;
            case Element::Earth: ec = Color{176, 212, 92, 255}; break;
            case Element::Lightning: ec = Color{255, 224, 92, 255}; break;
            case Element::Poison: ec = Color{186, 108, 255, 255}; break;
            default: break;
        }
        const float alpha = 1.0f - Clamp((t - 0.72f) / 0.28f, 0.0f, 1.0f);
        DrawCircleV(bv.position, 44.0f * pulse, gfx::WithAlpha(ec, 0.22f * alpha));
        DrawRing(bv.position, 34.0f + 26.0f * t, 39.0f + 26.0f * t, 0.0f, 360.0f, 36, gfx::WithAlpha(ec, 0.85f * alpha));
        if (session.PetDb() != nullptr) {
            if (const PetData* pd = session.PetDb()->Pet(bv.petId)) {
                Pet temp;
                temp.Init(pd, session.PetRules(), 1);
                temp.position = bv.position;
                temp.facing = bv.facing;
                temp.animTime = time;
                PetAnimState bondAnim{};
                bondAnim.forceExpression = PetExpression::Happy;
                rigTint_ = Color{255, 255, 255, static_cast<unsigned char>(255.0f * alpha)};
                if (const PetRig* rig = FindPetRig(pd->id, PetVariant(pd->id))) {
                    DrawRiggedPet(temp, *rig, time, bondAnim, 0.85f + 0.2f * std::sin(t * kPi));
                }
                rigTint_ = WHITE;
            }
        }
    }

    DrawBossBars(session, font);
    for (const Unit& u : session.Units().Units()) {
        if (!u.alive || u.kind == UnitKind::Boss || u.kind == UnitKind::BossPart) continue;
        if (u.kind == UnitKind::Wild) {
            // Wild animals: a bar only once hurt or fighting, and a "!" when they notice you.
            if (u.dormant || (view_.width > 0.0f && !CheckCollisionPointRec(u.position, near))) continue;
            const WildSpecies* s = session.Wildlife().SpeciesOf(u);
            const float head = u.radius * palette::kPetVisualScale + 16.0f;
            if (u.alert > 0.0f && font != nullptr) {
                const bool hostile = u.wildState == WildState::Chase || u.wildState == WildState::Attack;
                const float pop = 1.0f + 0.35f * Clamp((u.alert - 0.8f) * 5.0f, 0.0f, 1.0f);
                ui::DrawTextCentered(*font, "!", {u.position.x, u.position.y - head - 26.0f}, 30.0f * pop,
                                     gfx::WithAlpha(hostile ? Color{255, 96, 72, 255} : Color{255, 222, 110, 255}, Clamp(u.alert * 2.0f, 0.0f, 1.0f)),
                                     gfx::WithAlpha(ui::theme::kOutline, Clamp(u.alert * 2.0f, 0.0f, 1.0f)), 3.0f);
            }
            const bool elite = s != nullptr && s->elite;
            const bool show = elite || u.hp < u.maxHp - 0.5f || u.wildState == WildState::Chase || u.wildState == WildState::Attack;
            if (show && u.fade > 0.5f) {
                const bool passive = s != nullptr && s->behavior == WildBehavior::Passive;
                // Big beasts: always labelled, a wider bar and a gold name so they read as dangerous.
                Bar({u.position.x, u.position.y - head}, elite ? 84.0f : 56.0f, elite ? 9.0f : 7.0f, u.hp / u.maxHp,
                    passive ? Color{232, 186, 84, 255} : Color{236, 86, 72, 255});
                if (font != nullptr && s != nullptr) {
                    ui::DrawTextCentered(*font, s->name, {u.position.x, u.position.y - head - (elite ? 17.0f : 14.0f)},
                                         elite ? 18.0f : 15.0f, elite ? Color{255, 208, 92, 255} : Color{255, 244, 226, 235},
                                         ui::theme::kOutline, 2.0f);
                }
                float x = u.position.x - 24.0f;
                for (const StatusEffect& e : u.status.All()) {
                    if (e.type == StatusType::Knockback) continue;
                    gfx::FillCircleOutlined({x, u.position.y - head + 12.0f}, 4.0f, 1.5f, StatusColor(e.type), kInk);
                    x += 10.0f;
                }
            }
            // Phase 4E: Bond indicator & Trust bar above eligible tameable wild animals.
            if (s != nullptr && s->IsTameable() && !session.OwnsPetSpecies(s->tame) && u.fade > 0.5f) {
                const bool calm = u.wildState == WildState::Idle || u.wildState == WildState::Wander ||
                                  u.wildState == WildState::Rest;
                const float dist = Distance(player.Position(), u.position);
                const bool showBond = calm && u.status.CanAct() && s->AcceptsFood(heldItem) &&
                                      dist <= GameSession::kTameIndicatorRange;
                float yCursor = u.position.y - head - (show ? 28.0f : 4.0f);
                if (showBond || u.tameTrust > 0.f || u.brokenHeart > 0.f) {
                    const float split = u.brokenHeart > 0.f ? 2.f + 9.f * (1.f - u.brokenHeart / 1.4f) : 0.f;
                    const float size = 9.f + 8.f * (split > 0.f ? 1.f : u.tameTrust) + 2.f * u.tameFeedAnim;
                    const Vector2 emblem{u.position.x, yCursor - size + std::sin(time * 4.f) * 1.5f};
                    for (float side : {-1.f, 1.f}) {
                        Vector2 half[20];
                        half[0] = {emblem.x + side * (split + size * 0.25f), emblem.y};
                        for (int i = 0; i <= 18; ++i) {
                            const float t = kPi * i / 18.f;
                            const float sn = std::sin(t);
                            const float y = (13.f * std::cos(t) - 5.f * std::cos(2*t) -
                                             2.f * std::cos(3*t) - std::cos(4*t)) / 16.f;
                            half[i+1] = {emblem.x + side * (split + size * sn*sn*sn), emblem.y - size*y};
                        }
                        DrawTriangle(half[0], side > 0 ? half[1] : half[19], side > 0 ? half[19] : half[1],
                                     side > 0 ? Color{246,80,117,255} : Color{255,130,154,255});
                        for (int i = 1; i < 19; ++i) {
                            const Vector2 a = half[i], b = half[i+1];
                            DrawTriangle(half[0], side > 0 ? b : a, side > 0 ? a : b,
                                         side > 0 ? Color{246,80,117,255} : Color{255,130,154,255});
                            DrawLineEx(a,b,1.7f,Color{108,44,66,255});
                        }
                    }
                    if (font != nullptr && showBond) {
                        const std::string tip = (dist <= GameSession::kTameInteractRange)
                                                    ? (u.tameChewTimer > 0.0f ? "Chewing..." : "LMB  Feed")
                                                    : GetItemInfo(heldItem).name;
                        ui::DrawTextCentered(*font, tip, {u.position.x, emblem.y - size - 9.f}, 14.0f,
                                             Color{255, 240, 178, 255}, ui::theme::kOutline, 2.0f);
                    }
                }
            }
            continue;
        }
        const Vector2 top{u.position.x, u.position.y - u.radius - 20.0f};
        Bar(top, 70.0f, 8.0f, u.hp / u.maxHp, Color{236, 86, 72, 255});
        // Status pips
        float x = top.x - 32.0f;
        for (const StatusEffect& e : u.status.All()) {
            if (e.type == StatusType::Knockback) continue;
            gfx::FillCircleOutlined({x, top.y - 12.0f}, 4.5f, 1.5f, StatusColor(e.type), kInk);
            x += 11.0f;
        }
        if (font != nullptr && u.lastDps > 0.5f) {
            ui::DrawTextCentered(*font, "DPS " + std::to_string(static_cast<int>(u.lastDps + 0.5f)),
                                 {u.position.x, u.position.y + u.radius + 18.0f}, 16.0f, Color{255, 240, 200, 255},
                                 ui::theme::kOutline, 2.0f);
        }
    }
    Bar({player.Position().x, player.Position().y + player.Radius() + 16.0f}, 64.0f, 7.0f, player.Hp() / player.MaxHp(),
        Color{255, 168, 60, 255}, player.Status().ShieldAmount() / player.MaxHp());
    if (session.HasPet() && !session.ActivePet().IsKnockedOut()) {
        const Pet& pet = session.ActivePet();
        Bar({pet.position.x, pet.position.y + pet.Radius() * palette::kPetVisualScale + 12.0f}, 52.0f, 6.0f,
            pet.Hp() / pet.MaxHp(),
            Color{110, 220, 100, 255}, pet.status.ShieldAmount() / pet.MaxHp());
    }
}

}  // namespace elymon
