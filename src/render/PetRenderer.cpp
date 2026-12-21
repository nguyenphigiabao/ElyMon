// Phase 3.5H-B: rigged SVG pets. Parts (body, head, ears, tail, crest, paws, eyes) are
// separate baked sprites driven by procedural animation and damped springs.
// Member functions of WorldRenderer; visual only, gameplay state is read, never written.

#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "gfx/PetRig.h"
#include "gfx/Shapes.h"
#include "render/PetPortrait.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "rlgl.h"

namespace elymon {

using namespace elymon::math;

namespace {

float WrapAngle(float a) {
    while (a > kPi) a -= kTau;
    while (a < -kPi) a += kTau;
    return a;
}

Vector2 Rot(Vector2 v, float a) {
    const float c = std::cos(a), s = std::sin(a);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

float Hash01(unsigned& seed) {
    seed = seed * 1664525u + 1013904223u;
    return static_cast<float>((seed >> 8) & 0xFFFFu) / 65535.0f;
}

// Draws a sprite that extends behind its pivot (a tail) bent along a chain of segment
// angles: the texture is laid on a strip of quads that follows the curve.
void DrawSpriteBent(const Sprite& sprite, Vector2 pivotWorld, float radius, float baseAngle, const float* segAngles,
                    int segCount, Color tint) {
    if (sprite.texture.id == 0 || sprite.baseRadius <= 0.0f || segCount <= 0) return;
    const float k = radius / sprite.baseRadius;
    const float w = sprite.worldWidth * k;
    const float h = sprite.worldHeight * k;
    const float front = w * (1.0f - sprite.pivot.x);  // length in front of the pivot
    const float back = w * sprite.pivot.x;            // tail length behind the pivot
    const float top = -h * sprite.pivot.y;
    const float bottom = h * (1.0f - sprite.pivot.y);
    const int columns = 28;

    // Cumulative bend angle at a distance s behind the pivot (smoothly interpolated).
    auto angleAt = [&](float s) {
        if (s <= 0.0f) return baseAngle;
        const float segLen = back / static_cast<float>(segCount);
        float angle = baseAngle;
        float remaining = s;
        for (int i = 0; i < segCount && remaining > 0.0f; ++i) {
            const float part = std::min(remaining, segLen) / segLen;
            angle += segAngles[i] * part;
            remaining -= segLen;
        }
        return angle;
    };

    std::vector<Vector2> centers(columns + 1);
    std::vector<Vector2> normals(columns + 1);
    std::vector<float> us(columns + 1);
    // Column 0 = right edge of the texture (front), last column = tip (left edge).
    Vector2 p = Add(pivotWorld, Scale(FromAngle(baseAngle), front));
    float s = -front;
    const float step = w / static_cast<float>(columns);
    for (int i = 0; i <= columns; ++i) {
        const float a = angleAt(s);
        const Vector2 dir = FromAngle(a);
        centers[static_cast<std::size_t>(i)] = p;
        normals[static_cast<std::size_t>(i)] = {-dir.y, dir.x};
        us[static_cast<std::size_t>(i)] = 1.0f - static_cast<float>(i) / static_cast<float>(columns);
        if (i < columns) {
            const Vector2 nextDir = FromAngle(angleAt(s + step * 0.5f));
            p = Sub(p, Scale(nextDir, step));
            s += step;
        }
    }

    rlSetTexture(sprite.texture.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    for (int i = columns; i > 0; --i) {
        // Quad from column i (closer to the tip, smaller u) to column i-1.
        const std::size_t a = static_cast<std::size_t>(i);
        const std::size_t b = static_cast<std::size_t>(i - 1);
        const Vector2 ta = Add(centers[a], Scale(normals[a], top));
        const Vector2 ba = Add(centers[a], Scale(normals[a], bottom));
        const Vector2 tb = Add(centers[b], Scale(normals[b], top));
        const Vector2 bb = Add(centers[b], Scale(normals[b], bottom));
        rlTexCoord2f(us[a], 0.0f);
        rlVertex2f(ta.x, ta.y);
        rlTexCoord2f(us[a], 1.0f);
        rlVertex2f(ba.x, ba.y);
        rlTexCoord2f(us[b], 1.0f);
        rlVertex2f(bb.x, bb.y);
        rlTexCoord2f(us[b], 0.0f);
        rlVertex2f(tb.x, tb.y);
    }
    rlEnd();
    rlSetTexture(0);
}

// The far end of a strip drawn by DrawSpriteBent (its tip, behind the pivot) and the direction it travels there
// (Hydra: where each neck's head sits). Mirrors DrawSpriteBent's bend integration.
// Hydra (owner 2026-12-13: four heads, a long python body): where each neck grows from the front of the trunk, how
// far it fans out, how long it is and which head sits on it. Outer left = head3 (short, blunt, crested), inner left =
// head (the big horned one), inner right = head2 (slender, long fangs), outer right = head4 (horned crown); the right
// ones are mirrored.
struct HydraNeck {
    float side, spreadDeg, rootX, rootY, len, headScale;
    Vector2 eye;  // eye position on the head, art units at head scale 1
    int head;
};
const HydraNeck& HydraNeckOf(int i) {
    static const HydraNeck k[4] = {{-1.0f, 50.0f, 11.0f, -9.0f, 0.5f, 0.7f, {12.0f, 5.0f}, 3},
                                   {-1.0f, 18.0f, 14.0f, -4.0f, 0.58f, 0.78f, {16.5f, 6.0f}, 1},
                                   {1.0f, 18.0f, 14.0f, 4.0f, 0.58f, 0.72f, {15.7f, 4.2f}, 2},
                                   {1.0f, 50.0f, 11.0f, 9.0f, 0.5f, 0.72f, {14.0f, 5.8f}, 4}};
    return k[std::clamp(i, 0, 3)];
}
const RigPart& HydraHead(const PetRig& rig, int head) {
    const RigPart& h = head == 2 ? rig.head2 : head == 3 ? rig.head3 : head == 4 ? rig.head4 : rig.head;
    return h.Valid() ? h : rig.head;
}

Vector2 BentTip(const Sprite& sprite, Vector2 pivotWorld, float radius, float baseAngle, const float* segAngles, int segCount,
                float* travelAngle) {
    if (sprite.baseRadius <= 0.0f || segCount <= 0) {
        if (travelAngle != nullptr) *travelAngle = baseAngle + kPi;
        return pivotWorld;
    }
    const float back = sprite.worldWidth * (radius / sprite.baseRadius) * sprite.pivot.x;
    const float segLen = back / static_cast<float>(segCount);
    auto angleAt = [&](float s) {
        float angle = baseAngle;
        float remaining = s;
        for (int i = 0; i < segCount && remaining > 0.0f; ++i) {
            angle += segAngles[i] * std::min(remaining, segLen) / segLen;
            remaining -= segLen;
        }
        return angle;
    };
    const int steps = 16;
    const float ds = back / static_cast<float>(steps);
    Vector2 p = pivotWorld;
    for (int i = 0; i < steps; ++i) p = Sub(p, Scale(FromAngle(angleAt((static_cast<float>(i) + 0.5f) * ds)), ds));
    if (travelAngle != nullptr) *travelAngle = angleAt(back) + kPi;
    return p;
}

void FillCircleAlpha(Vector2 c, float r, Color color, float alpha) { DrawCircleV(c, r, gfx::WithAlpha(color, alpha)); }

void RingAlpha(Vector2 c, float r, float width, Color color, float alpha) {
    DrawRing(c, std::max(0.0f, r - width), r, 0.0f, 360.0f, 64, gfx::WithAlpha(color, alpha));
}

}  // namespace

const PetRig* ApprovedPetRig(const std::string& petId) {
    const std::string variant = DefaultPetVariant(petId);
    return variant.empty() ? nullptr : FindPetRig(petId, variant);
}

void DrawPetRigStill(const AssetManager& assets, const PetRig& rig, Vector2 center, float radius, float angle,
                     float time, float run, bool headOnly, Color tint) {
    const float R = radius;
    const float k = R / 30.0f;
    const float gait = time * (9.0f + 5.0f * run);
    const float breath = std::sin(time * 2.4f) * (1.0f - run);
    const float sy = 1.0f + breath * rig.motion.breathe;
    const float hop = std::fabs(std::sin(gait)) * rig.motion.hop * R * run;
    const Vector2 bodyPos{center.x, center.y - hop};
    auto B = [&](Vector2 art) { return Add(bodyPos, Rot({art.x * k, art.y * k * sy}, angle)); };
    auto get = [&](const RigPart& p) -> const Sprite& { return assets.Get(assets.Find(p.sprite)); };
    const float deg = angle * kRadToDeg;

    if (rig.paw.Valid() && !headOnly) {
        const float stride = rig.stride * run;
        const Vector2 slots[4] = {{rig.frontPaw.x, -rig.frontPaw.y}, {rig.frontPaw.x, rig.frontPaw.y},
                                  {rig.backPaw.x, -rig.backPaw.y}, {rig.backPaw.x, rig.backPaw.y}};
        const float phases[4] = {0.0f, kPi, kPi, 0.0f};
        for (int i = 0; i < (rig.motion.twoLegs ? 2 : 4); ++i) {
            const float step = std::sin(gait + phases[i]) * stride;
            DrawSprite(get(rig.paw), Add(center, Rot({(slots[i].x + step) * R, slots[i].y * R}, angle)), R, deg, tint);
        }
    }
    if (rig.tail.Valid() && !headOnly && !rig.motion.tailOver) {
        float segs[6] = {};
        const int n = std::clamp(rig.tailSegments, 1, 6);
        const float amp = Lerp(rig.motion.tailSwayDeg, rig.motion.tailRunDeg, run) * kDegToRad;
        for (int i = 0; i < n; ++i) segs[i] = std::sin(time * (2.6f + 7.0f * run) - static_cast<float>(i) * 0.7f) * amp;
        DrawSpriteBent(get(rig.tail), B(rig.tail.pivot), R, angle, segs, n, tint);
    }
    if (rig.arm.Valid() && rig.arms > 0 && !headOnly) {  // Kraken: the eight arms fanned out, each swaying on its own
        for (int i = 0; i < std::min(rig.arms, 8); ++i) {
            const float side = i % 2 ? 1.0f : -1.0f;
            const float fi = static_cast<float>(i);
            const float base = (16.0f + static_cast<float>(i / 2) * 36.0f) * kDegToRad;
            const float dir = angle + side * (base + 0.07f * std::sin(time * (0.7f + 0.13f * fi) + fi * 1.9f));
            const Vector2 rootLocal{rig.head.pivot.x - 2.0f + std::cos(side * base) * 8.0f, std::sin(side * base) * 10.0f};
            float segs[4] = {};
            for (int j = 0; j < 4; ++j) {
                const float fj = static_cast<float>(j);
                segs[j] = std::sin(time * (1.1f + 0.23f * static_cast<float>(i % 3)) + fi * 1.7f - fj * 0.85f) * (0.16f + 0.07f * fj) * side;
            }
            DrawSpriteBent(get(rig.arm), B(rootLocal), R * (0.78f + 0.04f * static_cast<float>((i / 2) % 2)), dir + kPi, segs, 4, tint);
        }
    }
    if (!headOnly) DrawSpriteEx(get(rig.body), B(rig.body.pivot), R, deg, tint, 1.0f, sy);
    if (rig.wing.Valid() && !headOnly) {
        const float open = rig.motion.wingRestDeg * kDegToRad + 0.04f * std::sin(time * 2.4f) +
                           run * rig.motion.wingFlapDeg * kDegToRad * (0.5f + 0.5f * std::sin(time * 14.0f));
        DrawSpriteEx(get(rig.wing), B(rig.wing.pivot), R, (angle + open) * kRadToDeg, tint, 1.0f, 1.0f, false);
        DrawSpriteEx(get(rig.wing), B({rig.wing.pivot.x, -rig.wing.pivot.y}), R, (angle - open) * kRadToDeg, tint, 1.0f,
                     1.0f, true);
    }
    if (rig.neck.Valid() && rig.necks > 0 && !headOnly) {  // Hydra: the four necks fanned out, a head on each
        static constexpr int kOrder[4] = {0, 3, 1, 2};
        for (int oi = 0; oi < 4; ++oi) {
            const int i = kOrder[oi];
            const float fi = static_cast<float>(i);
            const HydraNeck& n = HydraNeckOf(i);
            const float dir = angle + n.side * n.spreadDeg * kDegToRad + 0.08f * std::sin(time * (0.6f + 0.17f * fi) + fi * 2.3f);
            float segs[4] = {};
            for (int j = 0; j < 4; ++j) segs[j] = std::sin(time * (1.0f + 0.27f * static_cast<float>((i * 3) % 5)) + fi * 1.9f - static_cast<float>(j) * 0.9f) * (0.13f + 0.05f * static_cast<float>(j));
            const Vector2 root = B({n.rootX, n.rootY});
            DrawSpriteBent(get(rig.neck), root, R * n.len, dir + kPi, segs, 4, tint);
            float headA = dir;
            const Vector2 tip = BentTip(get(rig.neck), root, R * n.len, dir + kPi, segs, 4, &headA);
            DrawSpriteEx(get(HydraHead(rig, n.head)), tip, R * n.headScale, headA * kRadToDeg, tint, 1.0f, 1.0f, n.side > 0.0f);
        }
        return;
    }
    Vector2 neck = B(rig.head.pivot);
    if (headOnly) {
        // Put the centre of the head sprite on `center`.
        const Sprite& head = get(rig.head);
        const float off = (0.5f - head.pivot.x) * head.worldWidth * (R / head.baseRadius);
        neck = Sub(center, Rot({off, 0.0f}, angle));
    }
    auto H = [&](Vector2 art) { return Add(neck, Rot({(art.x - rig.head.pivot.x) * k, (art.y - rig.head.pivot.y) * k}, angle)); };
    if (rig.ear.Valid()) {
        const float fold = rig.motion.earFlattenDeg * run * kDegToRad;
        DrawSpriteEx(get(rig.ear), H(rig.ear.pivot), R, (angle - fold) * kRadToDeg, tint, 1.0f, 1.0f, false);
        DrawSpriteEx(get(rig.ear), H({rig.ear.pivot.x, -rig.ear.pivot.y}), R, (angle + fold) * kRadToDeg, tint, 1.0f,
                     1.0f, true);
    }
    DrawSprite(get(rig.head), neck, R, deg, tint);
    if (rig.crest.Valid() && rig.motion.crestMode == 0) {
        const float flicker = 1.0f + 0.07f * std::sin(time * 13.0f);
        DrawSpriteEx(get(rig.crest), H(rig.crest.pivot), R, deg, tint, flicker, 1.0f);
    } else if (rig.crest.Valid() && rig.motion.crestMode == 2) {  // fixed crest (the Leviathan's horns)
        DrawSpriteEx(get(rig.crest), H(rig.crest.pivot), R, deg, tint, 1.0f, 1.0f);
    }
    if (rig.eyeOpen.Valid()) {
        const bool blink = std::fmod(time + 0.7f, 3.8f) < 0.13f && rig.eyeClosed.Valid();
        const Sprite& eye = get(blink ? rig.eyeClosed : rig.eyeOpen);
        DrawSpriteEx(eye, H(rig.eyeOpen.pivot), R, deg, tint, 1.0f, 1.0f, false);
        DrawSpriteEx(eye, H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R, deg, tint, 1.0f, 1.0f, true);
    }
    if (rig.tail.Valid() && rig.motion.tailOver && !headOnly) {  // Manticore: the scorpion tail arched over the back
        float segs[6] = {};
        const int n = std::clamp(rig.tailSegments, 1, 6);
        for (int i = 0; i < n; ++i) segs[i] = 0.2f + std::sin(time * 1.3f - static_cast<float>(i) * 0.6f) * 0.07f;
        DrawSpriteBent(get(rig.tail), B(rig.tail.pivot), R * 0.88f, angle + kPi, segs, n, tint);
    }
}

void WorldRenderer::SetPetVariant(const std::string& petId, const std::string& variant) { petVariants_[petId] = variant; }

std::string WorldRenderer::PetVariant(const std::string& petId) const {
    const auto it = petVariants_.find(petId);
    if (it != petVariants_.end()) return it->second;
    const std::string approved = DefaultPetVariant(petId);
    return approved.empty() ? "classic" : approved;
}

void WorldRenderer::DrawPetAura(const Pet& pet, Vector2 ground, float R, float time) {
    if (pet.Data()->element == Element::Neutral) return;  // wild animals (Phase 4B) have no elemental aura
    const Element element = pet.Data()->element;
    const Vector2 back = Scale(FromAngle(pet.facing), -1.f);
    const Vector2 side{-back.y, back.x};
    for (int i = 0; i < 4; ++i) {
        const float phase = time * (element == Element::Lightning ? 1.75f : 0.82f) + i * 0.25f;
        const float t = phase - std::floor(phase);
        const float angle = i * 2.4f + time * 0.55f;
        const float wave = std::sin(angle + 4.f * t);
        const float pulse = std::sin(kPi * t);
        Vector2 p = Add(ground, Add(Scale(back, R * (0.6f + 0.45f * std::cos(angle))),
                                    Scale(side, R * (i % 2 ? 1.f : -1.f) * (0.7f + t * 0.3f))));
        float height = R * (0.38f + 0.14f * pulse);
        float rotation = 0.f;
        VfxSprite sprite;
        switch (element) {
            case Element::Fire: {
                const int frame = static_cast<int>(time * 11.f + i) % 3;
                sprite = static_cast<VfxSprite>(static_cast<int>(VfxSprite::Flame1) + frame);
                p = Add(p, Scale(back, R * (0.7f + 0.35f * t)));
                p.x += R * 0.12f * wave;
                p.y -= R * (0.15f + 1.0f * t);
                rotation = -90.f + 13.f * wave;
                height *= 1.f - 0.45f * t;
                break;
            }
            case Element::Poison:
                sprite = VfxSprite::VenomSkull;
                p.x += R * 0.18f * wave;
                p.y -= R * (0.3f + t * 1.25f);
                rotation = 9.f * wave;
                height *= 1.25f;
                break;
            case Element::Ice:
                sprite = i % 2 ? VfxSprite::IceSnow : VfxSprite::IceShard;
                p.x += R * 0.22f * wave;
                p.y += R * (t * 0.7f - 1.f);
                rotation = i * 70.f + 55.f * t;
                break;
            case Element::Water:
                sprite = VfxSprite::WaterOrb;
                p.x += R * 0.24f * wave;
                p.y -= R * (0.15f + 1.35f * t * t);
                height *= 0.6f + 0.55f * t;
                break;
            case Element::Earth:
                sprite = VfxSprite::EarthRock;
                p.y -= R * (0.18f + 0.58f * pulse);
                rotation = i * 45.f + t * 75.f;
                height *= i % 2 ? 0.72f : 1.f;
                break;
            case Element::Lightning:
                sprite = VfxSprite::ElectricArc;
                p = Add(p, Scale(back, R * (0.2f + t * 0.5f)));
                rotation = pet.facing * kRadToDeg + (i % 2 ? -18.f : 70.f);
                height *= 0.8f + pulse * 0.55f;
                break;
            default: return;
        }
        DrawVfxSprite(sprite, p, height, rotation, gfx::WithAlpha(rigTint_, pulse * rigTint_.a / 255.f));
    }
    if (pet.levelUpGlow > 0.0f) {
        const float g = Clamp(pet.levelUpGlow, 0.0f, 1.0f);
        const float grow = 1.0f - g;
        FillCircleAlpha(ground, R * 1.4f, CombatSystem::ElementColor(pet.Data()->element), 0.22f * g);
        RingAlpha(ground, R * (0.9f + 1.4f * grow), 5.0f * g + 1.0f, Color{255, 222, 110, 255}, g);
        for (int i = 0; i < 6; ++i) {
            const float a = kTau * static_cast<float>(i) / 6.0f + grow * 1.5f;
            const Vector2 p = Add(ground, {std::cos(a) * R * (0.6f + grow), std::sin(a) * R * 0.5f - grow * R * 1.6f});
            const auto star = gfx::MakeStar(p, 4, 7.0f * g + 2.0f, 2.0f * g + 0.6f, a, 1.6f, 24);
            gfx::FillFan(p, star, gfx::WithAlpha(Color{255, 246, 190, 255}, g));
        }
    }
}

void WorldRenderer::DrawRiggedPet(const Pet& pet, const PetRig& rig, float time, PetAnimState& st, float scaleMul) {
    const RigMotion& mo = rig.motion;
    // Mythical forms are drawn bigger than their hitbox suggests (near Sub-Boss size, `artScale` in pets.json).
    const float artScale = pet.Data() != nullptr ? pet.Data()->artScale : 1.0f;
    const float R = pet.Radius() * palette::kPetVisualScale * scaleMul * artScale;
    const float k = R / 30.0f;  // world units per art unit

    // --- time step from the pet's own animation clock (frame-rate independent)
    float dt = pet.animTime - st.lastAnimTime;
    // A new pet, a restarted clock or a long gap (respawn) starts from a clean pose.
    const std::string petKey = rig.petId + "/" + rig.variant;
    if (st.init && (st.petKey != petKey || dt < 0.0f || dt > 0.25f)) {
        const PetExpression force = st.forceExpression;
        st = PetAnimState{};
        st.forceExpression = force;
    }
    if (!st.init) dt = 0.0f;
    dt = std::min(dt, 1.0f / 30.0f);
    if (!st.init) {
        st.petKey = petKey;
        st.init = true;
        st.bodyAngle = pet.facing;
        st.prevFacing = pet.facing;
        st.seed = 2166136261u ^ static_cast<unsigned>(rig.petId.size() * 977u + rig.variant[0]);
    }
    st.lastAnimTime = pet.animTime;
    st.fly += ((pet.flying ? 1.0f : 0.0f) - st.fly) * (1.0f - std::exp(-5.0f * dt));
    const float fly = st.fly;

    const float speed = Length(pet.velocity);
    const float moving = Clamp(speed / 150.0f, 0.0f, 1.0f);
    const float walk = moving * (1.0f - fly);  // flying: the legs stop stepping
    const float flyLift = fly * R * (0.32f + 0.05f * std::sin(pet.animTime * 2.1f));  // riding the air, a slow bob
    if (&st == &sessionPetAnim_) sessionPetLift_ = flyLift;
    const float gait = pet.animTime * (9.0f + 5.0f * moving) * mo.gaitRate;

    // --- turning: the head leads, the body follows a beat later
    if (dt > 0.0f) {
        const float raw = WrapAngle(pet.facing - st.prevFacing) / dt;
        st.turnRate = Lerp(st.turnRate, Clamp(raw, -12.0f, 12.0f), 1.0f - std::exp(-10.0f * dt));
    }
    st.prevFacing = pet.facing;
    st.bodyAngle += WrapAngle(pet.facing - st.bodyAngle) * (1.0f - std::exp(-11.0f * dt));
    const float headLead = Clamp(WrapAngle(pet.facing - st.bodyAngle), -mo.headLeadMax, mo.headLeadMax);

    // --- idle personality: look around, ear twitches
    st.idleTime = moving < 0.1f && pet.attackAnim <= 0.0f ? st.idleTime + dt : 0.0f;
    float lookGoal = 0.0f;
    if (st.idleTime > 2.2f) {
        st.lookTimer -= dt;
        if (st.lookTimer <= 0.0f) {
            const float r = Hash01(st.seed);
            st.lookTarget = (r < 0.35f ? -1.0f : r < 0.7f ? 1.0f : 0.0f) * mo.lookDeg * kDegToRad * (0.6f + 0.4f * Hash01(st.seed));
            st.lookTimer = 1.4f + 2.2f * Hash01(st.seed);
        }
        lookGoal = st.lookTarget;
    }
    st.headTurn.Step(lookGoal, 30.0f, 9.0f, dt);
    st.twitchTimer -= dt;
    if (st.twitchTimer <= 0.0f) {
        st.twitchSide = Hash01(st.seed) < 0.5f ? 0 : 1;
        st.twitch = 1.0f;
        st.twitchTimer = 2.0f + 4.0f * Hash01(st.seed);
    }
    st.twitch = std::max(0.0f, st.twitch - dt * 7.0f);

    // --- attack / cast / hop / breath
    const float strike = std::sin(kPi * pet.attackAnim);
    const float cast = std::sin(kPi * pet.castAnim);
    // Ultimate charge: every pet draws back while charging and eases out of the pose after the
    // release or a cancel. The cast lunge is held back until the skill actually fires.
    const float chargeGoal = pet.Charging() ? 1.0f - pet.chargeRemaining / std::max(.01f, pet.chargeTotal) : 0.0f;
    st.windup += (chargeGoal - st.windup) * (1.0f - std::exp(-22.0f * dt));
    const bool earthSlam = rig.petId == "pangolin" || rig.petId == "behemoth" || rig.petId == "world_turtle";  // heavy stamps
    const float castPush = pet.Charging() ? 0.0f : cast;
    const float windup = earthSlam ? st.windup : 0.0f;
    const float slam = earthSlam ? castPush : 0.0f;
    // Base Pet Expansion: hit reaction (a quick recoil and squash), knock-out collapse, pounce arc.
    const float hurt = std::sin(kPi * Clamp(pet.hurtAnim, 0.0f, 1.0f));
    const float faint = pet.IsKnockedOut() ? 1.0f - Clamp(pet.faintAnim, 0.0f, 1.0f) : 0.0f;
    const float fall = std::min(1.0f, faint * 2.2f);
    const float leapT = pet.dashLeap && pet.dashTotal > 0.0f ? 1.0f - Clamp(pet.dashRemaining / pet.dashTotal, 0.0f, 1.0f) : -1.0f;
    const float air = leapT >= 0.0f ? std::sin(kPi * leapT) * R * 0.85f : 0.0f;
    const float airScale = leapT >= 0.0f ? 1.0f + 0.14f * std::sin(kPi * leapT) : 1.0f;
    // Mythical: they coil back just before a blow lands (anticipation), then the strike snaps further.
    float coil = 0.0f;
    if (mo.mythic) {
        const bool ready = pet.targetUnit >= 0 && pet.attackAnim <= 0.0f && pet.attackTimer > 0.0f && pet.attackTimer < 0.24f;
        const float goal = ready ? 1.0f - pet.attackTimer / 0.24f : 0.0f;
        st.windupStrike += (goal - st.windupStrike) * (1.0f - std::exp(-25.0f * dt));
        coil = st.windupStrike;
    }
    const float strikeReach = mo.mythic ? 1.35f : 1.0f;
    const float lunge = strike * R * 0.18f * strikeReach + castPush * R * 0.10f + slam * R * .15f - st.windup * R * .1f - hurt * R * 0.14f -
                        coil * R * 0.12f;
    const float hop = std::fabs(std::sin(gait)) * mo.hop * R * walk + air + flyLift;
    const float breath = std::sin(pet.animTime * 2.4f) * (1.0f - moving) * (1.0f - fall);
    const float sx = (1.0f + 0.05f * walk * std::cos(2.0f * gait) + 0.06f * strike - breath * mo.breathe * 0.4f - 0.08f * hurt + 0.08f * fall) * airScale;
    const float sy = (1.0f - 0.035f * walk * std::cos(2.0f * gait) - 0.03f * strike + breath * mo.breathe - slam * .14f + windup * .08f + 0.1f * hurt -
                      0.42f * fall + 0.05f * coil) * airScale;

    // Snakes: the whole body sways; the head counter-rotates so it stays on target.
    float wiggle = 0.0f;
    float lateral = 0.0f;
    if (mo.slither) {
        const float w = pet.animTime * (2.2f + 6.5f * moving);
        wiggle = std::sin(w) * (0.05f + 0.10f * moving);
        lateral = std::sin(w - 1.1f) * R * (0.02f + 0.05f * moving);
    }
    const float body = st.bodyAngle + wiggle + fly * 0.06f * std::sin(pet.animTime * 1.3f) + fall * 0.35f + hurt * 0.08f * std::sin(pet.animTime * 40.0f);
    const Vector2 fwd = FromAngle(body);
    const Vector2 ground = Add(Add(pet.position, Scale(fwd, lunge)), Scale({-fwd.y, fwd.x}, lateral));
    const Vector2 bodyPos{ground.x, ground.y - hop - windup * R * .2f + slam * R * .08f};
    auto B = [&](Vector2 art) { return Add(bodyPos, Rot({art.x * k * sx, art.y * k * sy}, body)); };

    const bool glacial = mo.mythic && pet.Data() != nullptr && pet.Data()->element == Element::Glacial;
    const bool tidal = mo.mythic && pet.Data() != nullptr && pet.Data()->element == Element::Tidal;
    const bool thunder = mo.mythic && pet.Data() != nullptr && pet.Data()->element == Element::Thunder;
    const bool quake = mo.mythic && pet.Data() != nullptr && pet.Data()->element == Element::Quake;
    const bool venom = mo.mythic && pet.Data() != nullptr && pet.Data()->element == Element::Venom;
    // World Turtle Fortress Shell: head, legs and tail drawn in under the shell while it lasts.
    const float tuck = Clamp(pet.shellTimer * 6.0f, 0.0f, 1.0f);
    const bool headHidden = tuck > 0.5f;
    if (thunder && pet.dashing && pet.dashStyle == "s_flash") {  // Raiju Flashstep: it IS the bolt, no body
        DrawRaijuFlash(pet, R, time);
        return;
    }
    if (glacial) DrawGlacialAura(pet, pet.position, R, time, st.windup, coil);
    else if (tidal) DrawTidalAura(pet, pet.position, R, time, st.windup, coil);
    else if (thunder) DrawThunderAura(pet, pet.position, R, time, st.windup, coil);
    else if (quake) DrawQuakeAura(pet, pet.position, R, time, st.windup, coil);
    else if (venom) DrawVenomAura(pet, pet.position, R, time, st.windup, coil);
    else if (mo.mythic) DrawMythicAura(pet, pet.position, R, time, st.windup, coil);
    else DrawPetAura(pet, pet.position, R, time);

    // --- paws: planted on the ground, stepping in diagonal pairs
    if (rig.paw.Valid()) {
        const Sprite& paw = assets_->Get(assets_->Find(rig.paw.sprite));
        const float stride = rig.stride * walk;
        struct Slot {
            Vector2 at;
            float phase;
        };
        const Slot slots[4] = {{{rig.frontPaw.x, -rig.frontPaw.y}, 0.0f},
                               {{rig.frontPaw.x, rig.frontPaw.y}, kPi},
                               {{rig.backPaw.x, -rig.backPaw.y}, kPi},
                               {{rig.backPaw.x, rig.backPaw.y}, 0.0f}};
        const Vector2 feet = Add(Add(pet.position, Scale(fwd, lunge * 0.5f)), {0.0f, -air - flyLift});
        for (int si = 0; si < (mo.twoLegs ? 2 : 4); ++si) {
            const Slot& s = slots[si];
            const float step = std::sin(gait + s.phase) * stride;
            const float in = 1.0f - 0.5f * tuck - 0.22f * fly;  // in flight the legs fold in under the body
            const Vector2 at = Add(feet, Rot({(s.at.x + step) * R * in, s.at.y * R * in}, body));
            const float lift = 1.0f + 0.14f * std::max(0.0f, std::cos(gait + s.phase)) * walk;
            DrawSprite(paw, at, R * lift * (1.0f - 0.35f * tuck), body * kRadToDeg, rigTint_);
        }
    }

    // --- tail: spring chain with follow-through, bent along the curve (the Manticore's is drawn over the back, below)
    if (rig.tail.Valid() && !mo.tailOver) {
        const int n = std::clamp(rig.tailSegments, 1, 6);
        const float swayAmp = Lerp(mo.tailSwayDeg, mo.tailRunDeg, moving) * kDegToRad;
        const float swayRate = 2.6f + 7.0f * moving;
        float prev = 0.0f;
        float segs[6] = {};
        for (int i = 0; i < n; ++i) {
            const float phase = pet.animTime * swayRate - static_cast<float>(i) * 0.7f;
            float target = std::sin(phase) * swayAmp;
            if (i == 0) target += -st.turnRate * mo.tailLag + strike * 0.25f;
            target += prev * 0.35f;
            st.tail[i].Step(target, mo.tailSpring, 9.0f, dt);
            segs[i] = st.tail[i].x;
            prev = st.tail[i].x;
        }
        DrawSpriteBent(assets_->Get(assets_->Find(rig.tail.sprite)), B(rig.tail.pivot), R * (1.0f - 0.45f * tuck), body, segs, n, rigTint_);
    }

    // --- Kraken arms: eight great tentacles fanned around the head, each curling on its own springs and
    // phase; they stream back while it moves, rear up and spread through a charge, the front pair whips
    // forward on a strike and they all lash in on a cast.
    if (rig.arm.Valid() && rig.arms > 0) {
        const Sprite& armSprite = assets_->Get(assets_->Find(rig.arm.sprite));
        const int count = std::min(rig.arms, 8);
        for (int i = 0; i < count; ++i) {
            const float side = i % 2 ? 1.0f : -1.0f;
            const int pair = i / 2;  // 0 = the front pair .. 3 = the back pair
            const float fi = static_cast<float>(i);
            const float base = (16.0f + static_cast<float>(pair) * 36.0f) * kDegToRad;
            float spread = base * (1.0f + 0.22f * st.windup) + moving * 0.28f * static_cast<float>(pair + 1) / 4.0f;
            spread += 0.07f * std::sin(time * (0.7f + 0.13f * fi) + fi * 1.9f);  // each drifts on its own
            if (pair <= 1) spread -= strike * base * 0.55f;                  // the front arms whip forward
            spread -= castPush * base * 0.3f;
            const float dir = body + side * spread;
            const Vector2 rootLocal{rig.head.pivot.x - 2.0f + std::cos(side * base) * 8.0f, std::sin(side * base) * 10.0f};
            float segs[4] = {};
            const float rate = 1.1f + 0.23f * static_cast<float>(i % 3) + 0.9f * moving;
            for (int j = 0; j < 4; ++j) {
                const float fj = static_cast<float>(j);
                const float phase = time * rate + fi * 1.7f - fj * 0.85f;
                float target = std::sin(phase) * (0.16f + 0.07f * fj) * side;
                target += side * (0.12f * st.windup + 0.18f * coil) * (fj + 1.0f) * 0.5f;  // curl up, ready to strike
                target -= side * strike * (pair <= 1 ? 0.22f : 0.06f);
                target += side * moving * 0.05f * std::sin(phase * 1.6f);
                st.arm[i][j].Step(target, 34.0f + 6.0f * fj, 6.5f, dt);
                segs[j] = st.arm[i][j].x;
            }
            const float len = (0.78f + 0.04f * static_cast<float>(pair % 2)) * (1.0f + 0.12f * strike * (pair <= 1 ? 1.0f : 0.0f));
            DrawSpriteBent(armSprite, B(rootLocal), R * len, dir + kPi, segs, 4, rigTint_);
        }
    }

    // --- body
    DrawSpriteEx(assets_->Get(assets_->Find(rig.body.sprite)), B(rig.body.pivot), R, body * kRadToDeg, rigTint_, sx, sy);
    // Mythical back piece (Chimera goat head + spikes, Cerberus spine ridge): rides the body; the goat rears
    // when the Chimera casts and tosses its head now and then.
    if (rig.back.Valid()) {
        const float toss = rig.petId == "magma_chimera" ? 0.05f * std::sin(time * 1.7f) - 0.16f * castPush - 0.1f * st.windup : 0.0f;
        DrawSpriteEx(assets_->Get(assets_->Find(rig.back.sprite)), B(rig.back.pivot), R, (body + toss) * kRadToDeg, rigTint_, sx, sy);
        if (rig.petId == "magma_chimera") {  // the goat's burning eyes
            const float ga = -62.0f * kDegToRad + toss;
            for (float sg : {-1.0f, 1.0f}) {
                const Vector2 local = Add(rig.back.pivot, Rot({62.0f / 4.0f, sg * 10.0f / 4.0f}, ga));
                MythicEyeGlow(B(local), R * 0.16f, 0.55f + 0.25f * castPush, time + sg);
            }
        }
    }

    // --- wings: folded and breathing at rest, flapping while moving, spread when casting
    if (rig.wing.Valid()) {
        const Sprite& wing = assets_->Get(assets_->Find(rig.wing.sprite));
        float open = mo.wingRestDeg * kDegToRad + 0.03f * std::sin(pet.animTime * 2.4f);
        if (pet.Data()->id == "snowy_owl" || mo.mythic) open += st.windup;  // wings spread through the charge
        // In flight: strong beats, then a glide on wings held wide, then beats again.
        const float glide = fly * Clamp(std::sin(pet.animTime * 0.8f) * 2.0f, 0.0f, 1.0f);
        const float beat = std::max(moving, fly) * (1.0f - glide) * (1.0f + 0.5f * fly);
        open += beat * mo.wingFlapDeg * kDegToRad * (0.45f + 0.55f * std::sin(pet.animTime * (12.0f + 5.0f * moving - 4.0f * fly) * mo.gaitRate));
        open += glide * mo.wingFlapDeg * kDegToRad * 1.2f;
        open += (0.9f * cast + 0.4f * strike);
        DrawSpriteEx(wing, B(rig.wing.pivot), R, (body + open) * kRadToDeg, rigTint_, 1.0f, 1.0f, false);
        DrawSpriteEx(wing, B({rig.wing.pivot.x, -rig.wing.pivot.y}), R, (body - open) * kRadToDeg, rigTint_, 1.0f, 1.0f, true);
    }

    // --- Hydra: four necks from the front of the long trunk, each swaying on its own springs with its own head (no
    // two alike, HydraNeckOf). The neck whose turn
    // it is (Pet::headTurn) strikes out; on a cast they all lunge a beat apart; charging the Ultimate they rear back
    // and spread, the heads swelling as they rise.
    if (rig.neck.Valid() && rig.necks > 0) {
        const Sprite& neckSprite = assets_->Get(assets_->Find(rig.neck.sprite));
        static constexpr int kOrder[4] = {0, 3, 1, 2};  // outer pair first, the inner pair on top
        static constexpr int kBiter[4] = {1, 2, 0, 3};  // Pet::headTurn -> the neck that bites
        const int biter = kBiter[std::clamp(pet.headTurn, 0, 3)];
        for (int oi = 0; oi < 4; ++oi) {
            const int i = kOrder[oi];
            const float fi = static_cast<float>(i);
            const HydraNeck& n = HydraNeckOf(i);
            const float side = n.side;
            const float bite = i == biter ? strike : 0.0f;
            const float lungeI = pet.Charging() ? 0.0f : std::sin(kPi * Clamp(pet.castAnim * 1.25f - 0.08f * fi, 0.0f, 1.0f));
            float spread = side * n.spreadDeg * kDegToRad;
            spread *= 1.0f + 0.3f * st.windup - 0.15f * moving - 0.55f * bite - 0.25f * lungeI;
            spread += 0.08f * std::sin(time * (0.6f + 0.17f * fi) + fi * 2.3f);
            const float dir = body + spread;
            float segs[4] = {};
            const float rate = 1.0f + 0.27f * static_cast<float>((i * 3) % 5) + 0.8f * moving;
            for (int j = 0; j < 4; ++j) {
                const float fj = static_cast<float>(j);
                float target = std::sin(time * rate + fi * 1.9f - fj * 0.9f) * (0.13f + 0.05f * fj);
                target += moving * 0.08f * std::sin(time * 6.0f + fi - fj * 1.2f);
                target *= 1.0f - 0.8f * bite - 0.5f * lungeI;
                target -= side * (0.1f * st.windup + 0.08f * coil) * (j < 2 ? 1.0f : -0.6f);  // an S: rearing
                st.arm[i][j].Step(target, 36.0f + 6.0f * fj, 7.0f, dt);
                segs[j] = st.arm[i][j].x;
            }
            const float len = n.len * (1.0f + 0.4f * bite + 0.22f * lungeI - 0.14f * st.windup - 0.1f * coil);
            const Vector2 root = B({n.rootX, n.rootY});
            DrawSpriteBent(neckSprite, root, R * len, dir + kPi, segs, 4, rigTint_);
            float tipAngle = dir;
            const Vector2 tip = BentTip(neckSprite, root, R * len, dir + kPi, segs, 4, &tipAngle);
            const RigPart& hp = HydraHead(rig, n.head);
            const float hs = n.headScale * (1.0f + 0.18f * st.windup + 0.12f * bite);
            const float headA = tipAngle + 0.1f * std::sin(time * 1.3f + fi);
            DrawSpriteEx(assets_->Get(assets_->Find(hp.sprite)), tip, R * hs, headA * kRadToDeg, rigTint_, 1.0f, 1.0f, side > 0.0f);
            const Vector2 eye = n.eye;
            const float flare = 0.6f + 0.35f * std::max(bite, std::max(lungeI, st.windup));
            for (float e : {-1.0f, 1.0f}) {
                VenomEyeGlow(Add(tip, Rot({eye.x * k * hs, e * eye.y * k * hs}, headA)), R * 0.08f * hs, flare, time + fi * 0.37f + e, 0);
            }
        }
    }

    // --- head: leads the turn, looks around, bobs a beat after the hop, reaches on attacks
    if (!headHidden && rig.necks == 0) {
    const float headAngle = body - wiggle * 1.3f + headLead + st.headTurn.x;
    // Cerberus: the two side heads snarl and look around on their own and lunge when it is their bite
    // (Pet::headTurn 1 = left, 2 = right; the middle head bites on 0).
    const bool threeHeads = rig.head2.Valid();
    if (threeHeads) {
        const float spread = mo.sideHeadDeg * kDegToRad;
        st.sideL.Step(0.16f * std::sin(time * 1.1f + 0.7f) + 0.08f * std::sin(time * 3.7f) - 0.15f * moving, 34.0f, 7.0f, dt);
        st.sideR.Step(0.16f * std::sin(time * 0.9f + 2.1f) + 0.08f * std::sin(time * 4.1f + 1.0f) - 0.15f * moving, 34.0f, 7.0f, dt);
        const Sprite& side = assets_->Get(assets_->Find(rig.head2.sprite));
        for (int h = 1; h <= 2; ++h) {
            const float sg = h == 1 ? -1.0f : 1.0f;
            const float bite = pet.headTurn == h ? strike : 0.0f;
            const float swing = (h == 1 ? st.sideL.x : -st.sideR.x);
            const float a = headAngle + sg * spread + sg * swing - sg * bite * spread * 0.85f + sg * st.windup * 0.25f;
            const Vector2 neck2 = Add(B({rig.head2.pivot.x, sg * std::fabs(rig.head2.pivot.y)}),
                                      Scale(FromAngle(a), bite * R * 0.34f + castPush * R * 0.08f - coil * R * 0.08f));
            DrawSpriteEx(side, neck2, R, a * kRadToDeg, rigTint_, 1.0f, 1.0f, h == 2);
            for (float e : {-1.0f, 1.0f}) {
                const Vector2 eye = Add(neck2, Rot({15.2f * k, e * 3.2f * k}, a));
                MythicEyeGlow(eye, R * 0.13f, 0.6f + 0.35f * bite, time * 1.3f + static_cast<float>(h) + e);
            }
        }
    }
    const float mainStrike = threeHeads && pet.headTurn != 0 ? strike * 0.3f : strike;
    const float bob = std::sin(gait - 0.9f) * mo.headBob * R * moving + breath * R * 0.01f;
    // Snakes charging an Ultimate rear back with a flared hood, then strike forward (cast lunge).
    const float rear = mo.slither ? std::sin(std::min(1.0f, st.windup * 1.4f) * kPi * 0.5f) : 0.0f;
    const float hood = 1.0f + 0.12f * rear;
    Vector2 neck = B(rig.head.pivot);
    neck = Add(neck, Scale(FromAngle(headAngle), mainStrike * mo.lungeHead * R + castPush * 0.08f * R - rear * 0.14f * R - coil * 0.1f * R));
    neck.y -= bob;
    auto H = [&](Vector2 art) {
        return Add(neck, Rot({(art.x - rig.head.pivot.x) * k * hood, (art.y - rig.head.pivot.y) * k * hood}, headAngle));
    };

    // Ears: rest pose + fold back while running + lag behind head turns + random twitch.
    if (rig.ear.Valid()) {
        const Sprite& ear = assets_->Get(assets_->Find(rig.ear.sprite));
        const float fold = (mo.earFlattenDeg * moving - mo.earRestDeg) * kDegToRad;
        const float turnLag = -(st.turnRate + st.headTurn.v) * 0.035f;
        const float perk = (strike + cast) * -0.18f;  // ears snap forward on attacks
        const float twitchL = st.twitchSide == 0 ? st.twitch * 0.35f * std::sin(st.twitch * 18.0f) : 0.0f;
        const float twitchR = st.twitchSide == 1 ? st.twitch * 0.35f * std::sin(st.twitch * 18.0f) : 0.0f;
        st.earL.Step(fold + perk + turnLag + twitchL, mo.earSpring, 10.0f, dt);
        st.earR.Step(fold + perk - turnLag + twitchR, mo.earSpring, 10.0f, dt);
        // Left ear (art side -Y) points back-out: a negative rotation folds it back along the
        // skull, a positive one perks it forward. The right ear is the mirror image.
        DrawSpriteEx(ear, H(rig.ear.pivot), R, (headAngle - st.earL.x) * kRadToDeg, rigTint_, 1.0f, 1.0f, false);
        DrawSpriteEx(ear, H({rig.ear.pivot.x, -rig.ear.pivot.y}), R, (headAngle + st.earR.x) * kRadToDeg, rigTint_, 1.0f,
                     1.0f, true);
    }

    DrawSprite(assets_->Get(assets_->Find(rig.head.sprite)), neck, R * hood, headAngle * kRadToDeg, rigTint_);

    if (rig.crest.Valid() && mo.crestMode == 0) {
        const float flicker = 1.0f + 0.07f * std::sin(time * 13.0f) + 0.04f * std::sin(time * 23.0f + 1.3f);
        const float lean = (std::sin(time * 3.1f) * 6.0f - st.turnRate * 4.0f - moving * 10.0f) * kDegToRad;
        DrawSpriteEx(assets_->Get(assets_->Find(rig.crest.sprite)), H(rig.crest.pivot), R,
                     (headAngle + lean) * kRadToDeg, rigTint_, flicker, 1.0f / std::sqrt(flicker));
    } else if (rig.crest.Valid() && mo.crestMode == 2) {
        // Static crest (antlers): turns with the head, no flicker.
        DrawSpriteEx(assets_->Get(assets_->Find(rig.crest.sprite)), H(rig.crest.pivot), R * hood, headAngle * kRadToDeg, rigTint_,
                     1.0f, 1.0f);
    } else if (rig.crest.Valid() && mo.crestMode == 1) {
        // Tongue flick: shoots out and back every couple of seconds, faster when attacking.
        const float period = rear > 0.0f ? 0.32f : (pet.attackAnim > 0.0f ? 0.6f : 2.3f);
        const float t = std::fmod(pet.animTime + 0.4f, period);
        const float ext = t < 0.28f ? std::sin(kPi * std::min(1.0f, t / std::min(0.28f, period * 0.9f))) : 0.0f;
        if (ext > 0.05f) {
            const float flick = std::sin(time * 40.0f) * 8.0f * kDegToRad;
            DrawSpriteEx(assets_->Get(assets_->Find(rig.crest.sprite)), H(rig.crest.pivot), R * hood,
                         (headAngle + flick) * kRadToDeg, rigTint_, ext, 1.0f);
        }
    }

    // Eyes: expression from gameplay state (read only) or forced by the Graphics Preview.
    if (rig.eyeOpen.Valid()) {
        PetExpression expr = PetExpression::Open;
        const float cycle = 3.6f + 1.2f * std::sin(static_cast<float>(rig.petId.size() + rig.variant[0]));
        const float blinkT = std::fmod(pet.animTime + 0.7f, std::max(2.5f, cycle));
        if (pet.levelUpGlow > 0.0f) expr = PetExpression::Happy;
        else if (pet.attackAnim > 0.05f || pet.castAnim > 0.05f || pet.Charging()) expr = PetExpression::Focus;
        else if (blinkT < 0.13f || (blinkT > 0.32f && blinkT < 0.42f && static_cast<int>(pet.animTime / cycle) % 3 == 0)) {
            expr = PetExpression::Closed;  // occasional double blink
        }
        if (st.forceExpression != PetExpression::Auto) expr = st.forceExpression;
        const RigPart* eye = &rig.eyeOpen;
        if (expr == PetExpression::Closed && rig.eyeClosed.Valid()) eye = &rig.eyeClosed;
        if (expr == PetExpression::Happy && rig.eyeHappy.Valid()) eye = &rig.eyeHappy;
        if (expr == PetExpression::Focus && rig.eyeFocus.Valid()) eye = &rig.eyeFocus;
        const Sprite& eyeSprite = assets_->Get(assets_->Find(eye->sprite));
        DrawSpriteEx(eyeSprite, H(rig.eyeOpen.pivot), R * hood, headAngle * kRadToDeg, rigTint_, 1.0f, 1.0f, false);
        DrawSpriteEx(eyeSprite, H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R * hood, headAngle * kRadToDeg, rigTint_, 1.0f,
                     1.0f, true);
        if (mo.mythic) {  // the eyes burn: a glow that flares when attacking or charging
            const float flare = expr == PetExpression::Focus ? 0.95f : 0.65f;
            if (glacial) {  // ice-blue
                GlacialEyeGlow(H(rig.eyeOpen.pivot), R * 0.17f, flare, time);
                GlacialEyeGlow(H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R * 0.17f, flare, time + 0.5f);
            } else if (tidal) {  // abyssal blue / amber (Kraken) / turquoise (Hippocampus)
                const int tone = rig.petId == "kraken" ? 1 : rig.petId == "hippocampus" ? 2 : 0;
                TidalEyeGlow(H(rig.eyeOpen.pivot), R * 0.17f, flare, time, tone);
                TidalEyeGlow(H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R * 0.17f, flare, time + 0.5f, tone);
            } else if (thunder) {  // blazing: storm blue (Thunderbird), gold (Raiju), pale blue (Pegasus)
                const int tone = rig.petId == "raiju" ? 1 : rig.petId == "storm_pegasus" ? 2 : 0;
                ThunderEyeGlow(H(rig.eyeOpen.pivot), R * 0.17f, flare, time, tone);
                ThunderEyeGlow(H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R * 0.17f, flare, time + 0.37f, tone);
            } else if (quake) {  // molten-ore amber (Behemoth), mineral teal (World Turtle), orange (Gargoyle)
                const int tone = rig.petId == "world_turtle" ? 1 : rig.petId == "gargoyle" ? 2 : 0;
                QuakeEyeGlow(H(rig.eyeOpen.pivot), R * 0.17f, flare, time, tone);
                QuakeEyeGlow(H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R * 0.17f, flare, time + 0.41f, tone);
            } else if (venom) {  // toxic green (Basilisk), blood red (Manticore)
                const int tone = rig.petId == "basilisk" ? 1 : rig.petId == "manticore" ? 2 : 0;
                VenomEyeGlow(H(rig.eyeOpen.pivot), R * 0.15f, flare, time, tone);
                VenomEyeGlow(H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R * 0.15f, flare, time + 0.43f, tone);
            } else {
                MythicEyeGlow(H(rig.eyeOpen.pivot), R * 0.17f, flare, time);
                MythicEyeGlow(H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R * 0.17f, flare, time + 0.5f);
            }
        }
    }

    }  // !headHidden

    // --- Manticore: the scorpion tail arched over the back from the rump, the stinger over the head; it never
    // stops searching, cocks back in the wind-up and whips forward to sting on a strike or a cast.
    if (rig.tail.Valid() && mo.tailOver) {
        const int n = std::clamp(rig.tailSegments, 1, 6);
        const float stab = std::max(strike, castPush);
        float segs[6] = {};
        for (int i = 0; i < n; ++i) {
            const float fi = static_cast<float>(i);
            float target = 0.2f + std::sin(time * (1.3f + 0.4f * moving) - fi * 0.6f) * 0.09f + std::sin(time * 3.1f + fi) * 0.025f;
            if (i == 0) target += -st.turnRate * mo.tailLag;
            target += (st.windup + coil) * (i < 3 ? -0.08f : 0.12f);  // cocked back, ready
            target *= 1.0f - 0.75f * stab;                              // the sting straightens it
            st.tail[i].Step(target, mo.tailSpring, 8.0f, dt);
            segs[i] = st.tail[i].x;
        }
        const float len = 0.88f + 0.3f * stab - 0.1f * (st.windup + coil);
        const Sprite& tailSprite = assets_->Get(assets_->Find(rig.tail.sprite));
        DrawSpriteBent(tailSprite, B(rig.tail.pivot), R * len * (1.0f - 0.45f * tuck), body + kPi, segs, n, rigTint_);
        float tipAngle = body;
        const Vector2 tip = BentTip(tailSprite, B(rig.tail.pivot), R * len, body + kPi, segs, n, &tipAngle);
        BeginBlendMode(BLEND_ADDITIVE);  // the venom glowing in the stinger
        const float pulse = 0.8f + 0.2f * std::sin(time * 4.0f);
        DrawVfxSprite(VfxSprite::SoftGlow, Add(tip, Scale(FromAngle(tipAngle), R * 0.1f)), R * 0.55f * pulse, 0.0f,
                      gfx::WithAlpha(Color{176, 96, 236, 255}, 0.4f + 0.4f * stab));
        EndBlendMode();
    }
    if (pet.dashing && !mo.mythic) {  // Mythical dashes have their own trails (MythicVfx)
        for (int i = 1; i <= 3; ++i) {
            const Vector2 back = Sub(bodyPos, Scale(fwd, R * 0.8f * static_cast<float>(i)));
            FillCircleAlpha(back, R * (0.7f - 0.15f * static_cast<float>(i)), CombatSystem::ElementColor(pet.Data()->element), 0.25f);
        }
    }
    DrawStatusVisuals(pet.status, pet.position, R, time, false, pet.Data()->element);
}

}  // namespace elymon
