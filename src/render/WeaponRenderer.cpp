// Weapon Expansion (2026-12-15): the seven Shop weapons in the explorer's hands - their poses and attack motions
// (WorldRenderer::PoseWeapon), blade trails and the weapon itself (DrawHeldWeapon), the charge ring under the
// player, and the projectiles in flight (DrawWeaponShots). Read-only on GameSession state.
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "gfx/Shapes.h"
#include "gfx/WeaponArt.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "rlgl.h"
#include "systems/WeaponVfx.h"

namespace elymon {

using namespace elymon::math;

namespace {

float Seg(float t, float a, float b) { return Clamp((t - a) / (b - a), 0.0f, 1.0f); }
float EaseOut(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
float EaseIn(float t) { return t * t; }
float Smooth(float t) { return t * t * (3.0f - 2.0f * t); }

// A filled band along an arc round `c` from angle a0 to a1 between radii r0 and r1 (blade trails).
void ArcBand(Vector2 c, float a0, float a1, float r0, float r1, Color color, float alpha0, float alpha1, int steps = 14) {
    for (int i = 0; i < steps; ++i) {
        const float u0 = static_cast<float>(i) / static_cast<float>(steps);
        const float u1 = static_cast<float>(i + 1) / static_cast<float>(steps);
        const float b0 = Lerp(a0, a1, u0), b1 = Lerp(a0, a1, u1);
        const Color c0 = gfx::WithAlpha(color, Lerp(alpha0, alpha1, u0));
        const Color c1 = gfx::WithAlpha(color, Lerp(alpha0, alpha1, u1));
        const Vector2 i0 = Add(c, Scale(FromAngle(b0), r0)), o0 = Add(c, Scale(FromAngle(b0), r1));
        const Vector2 i1 = Add(c, Scale(FromAngle(b1), r0)), o1 = Add(c, Scale(FromAngle(b1), r1));
        // Two triangles per step, both windings drawn (raylib culls one of them).
        DrawTriangle(i0, o0, o1, c0);
        DrawTriangle(i0, o1, o0, c0);
        DrawTriangle(i0, o1, i1, c1);
        DrawTriangle(i0, i1, o1, c1);
    }
}

void Glow(Vector2 at, float r, Color c, float alpha) {
    DrawCircleGradient(at, r, gfx::WithAlpha(c, alpha), gfx::WithAlpha(c, 0.0f));
}

// A small crystal diamond (ElemenStaff's floating ring): dark half, lit half, ink rim.
void Diamond(Vector2 c, Vector2 along, float rx, float ry, const weaponvfx::Palette& p) {
    const Vector2 side{-along.y, along.x};
    const Vector2 top = Add(c, Scale(side, -ry)), bot = Add(c, Scale(side, ry));
    const Vector2 l = Add(c, Scale(along, -rx)), r = Add(c, Scale(along, rx));
    auto tri = [](Vector2 a, Vector2 b, Vector2 d, Color col) {
        DrawTriangle(a, b, d, col);
        DrawTriangle(a, d, b, col);
    };
    tri(top, r, bot, p.dark);
    tri(top, l, bot, p.mid);
    tri(top, l, c, p.light);
    DrawLineEx(top, r, 1.4f, palette::kInk);
    DrawLineEx(r, bot, 1.4f, palette::kInk);
    DrawLineEx(bot, l, 1.4f, palette::kInk);
    DrawLineEx(l, top, 1.4f, palette::kInk);
}

}  // namespace

WorldRenderer::WeaponPose WorldRenderer::PoseWeapon(const GameSession& session, float R, float idle, float walk) const {
    const GameSession::WeaponAnim& a = session.Weapon();
    WeaponPose pose;
    pose.kind = a.weapon;
    const float t = a.duration > 0.0f ? Clamp(a.time / a.duration, 0.0f, 1.0f) : 1.0f;
    const bool attacking = a.time < a.duration;
    const float charge = a.charging ? a.charge : 0.0f;
    pose.left = {R * 0.62f + walk + idle, -R * 0.84f};
    pose.right = {R * 0.62f - walk + idle, R * 0.84f};
    switch (a.weapon) {
        case WeaponKind::Greatsword: {
            // Two hands on the grip. Rest: blade forward-right. Swing: wind up to the right, sweep across to the left.
            float ang = 0.55f - charge * 0.9f;  // charging lifts it back over the right shoulder
            if (attacking) {
                const float wind = a.charged ? 2.0f : 1.6f;
                if (t < 0.3f) ang = Lerp(0.55f, wind, EaseOut(Seg(t, 0.0f, 0.3f)));
                else if (t < 0.58f) ang = Lerp(wind, -1.45f, EaseIn(Seg(t, 0.3f, 0.58f)));
                else ang = Lerp(-1.45f, 0.55f, Smooth(Seg(t, 0.58f, 1.0f)));
                pose.trail = t > 0.28f && t < 0.75f;
                pose.trailFrom = wind;
                pose.trailTo = ang;
                pose.trailFade = 1.0f - Seg(t, 0.58f, 0.75f);
            }
            if (a.charging) ang = Lerp(0.55f, 1.9f, charge);
            pose.angle = ang;
            pose.grip = Scale(FromAngle(0.42f + ang * 0.42f), R * 0.98f);
            pose.right = pose.grip;
            pose.left = Sub(pose.grip, Scale(FromAngle(ang), R * 0.34f));
            pose.scale = 1.0f + 0.06f * charge;
            break;
        }
        case WeaponKind::DualDaggers: {
            pose.dual = true;
            pose.right = {R * 0.78f - walk * 0.5f + idle, R * 0.66f};
            pose.left = {R * 0.78f + walk * 0.5f + idle, -R * 0.66f};
            pose.angle = 0.45f;
            pose.angle2 = -0.45f;
            if (a.dash > 0.0f || (attacking && a.charged)) {
                // Shadow Dash: both blades forward, crossed.
                pose.right = {R * 1.05f, R * 0.22f};
                pose.left = {R * 1.05f, -R * 0.22f};
                pose.angle = -0.35f;
                pose.angle2 = 0.35f;
            } else if (attacking) {
                // Two slashes, one per hand; the combo decides which hand leads.
                const bool rightFirst = (a.combo % 2) == 0;
                const float t1 = Seg(t, 0.0f, 0.6f), t2 = Seg(t, 0.35f, 1.0f);
                auto slash = [&](Vector2& hand, float& angle, float side, float u) {
                    const float ext = std::sin(kPi * u);
                    hand.x += R * 0.62f * ext;
                    hand.y *= 1.0f - 0.5f * ext;
                    angle = Lerp(side * 1.0f, -side * 0.7f, EaseOut(u));
                };
                slash(rightFirst ? pose.right : pose.left, rightFirst ? pose.angle : pose.angle2, rightFirst ? 1.0f : -1.0f, t1);
                slash(rightFirst ? pose.left : pose.right, rightFirst ? pose.angle2 : pose.angle, rightFirst ? -1.0f : 1.0f, t2);
                pose.trail = true;
                pose.trailFade = 1.0f - Seg(t, 0.8f, 1.0f);
                pose.trailFrom = t1;  // reused as the two slash phases
                pose.trailTo = t2;
                pose.rightFirst = rightFirst;
            }
            pose.grip = pose.right;
            break;
        }
        case WeaponKind::Warhammer: {
            float ang = 0.95f, lift = 0.0f;
            Vector2 grip{R * 0.62f, R * 0.62f};
            if (attacking) {
                const float up = a.charged ? 0.56f : 0.5f;
                if (t < up) {  // heave it up and back
                    const float u = EaseOut(Seg(t, 0.0f, up));
                    ang = Lerp(0.95f, 2.9f, u);
                    lift = u;
                    grip = Lerp(grip, Vector2{R * 0.35f, R * 0.35f}, u);
                } else if (t < up + 0.12f) {  // bring it down
                    const float u = EaseIn(Seg(t, up, up + 0.12f));
                    ang = Lerp(2.9f, 0.0f, u);
                    lift = 1.0f - u;
                    grip = Lerp(Vector2{R * 0.35f, R * 0.35f}, Vector2{R * 0.95f, R * 0.08f}, u);
                    pose.trail = true;
                    pose.trailFrom = 2.9f;
                    pose.trailTo = ang;
                    pose.trailFade = 1.0f;
                } else {  // planted, then back on the shoulder
                    const float u = Smooth(Seg(t, up + 0.25f, 1.0f));
                    ang = Lerp(0.0f, 0.95f, u);
                    grip = Lerp(Vector2{R * 0.95f, R * 0.08f}, Vector2{R * 0.62f, R * 0.62f}, u);
                }
            } else if (a.charging) {
                ang = Lerp(0.95f, 2.6f, charge);
                lift = charge;
                grip = Lerp(grip, Vector2{R * 0.35f, R * 0.35f}, charge);
            }
            pose.angle = ang;
            pose.grip = grip;
            pose.scale = 1.0f + 0.18f * lift;  // lifted high = closer to the camera
            pose.right = grip;
            pose.left = Add(grip, Scale(FromAngle(ang), R * 0.42f));
            break;
        }
        case WeaponKind::Spear: {
            Vector2 grip{R * 0.3f + idle, R * 0.5f};
            float push = 0.0f;
            if (a.dash > 0.0f) push = 1.0f;
            else if (attacking) push = t < 0.35f ? EaseOut(Seg(t, 0.0f, 0.35f)) : 1.0f - Smooth(Seg(t, 0.45f, 1.0f));
            else if (a.charging) push = -0.35f * charge;  // drawn back, ready to lunge
            grip.x += R * 1.1f * push;
            grip.y *= 1.0f - 0.55f * std::max(0.0f, push);
            pose.angle = 0.04f - 0.06f * std::max(0.0f, push);
            pose.grip = grip;
            pose.right = grip;
            pose.left = Add(grip, Scale(FromAngle(pose.angle), R * 0.95f));
            pose.trail = attacking && t < 0.6f;
            pose.trailFade = 1.0f - Seg(t, 0.35f, 0.6f);
            break;
        }
        case WeaponKind::HeavyCrossbow: {
            const float kick = attacking ? std::sin(kPi * t) * R * 0.24f : 0.0f;
            pose.grip = {R * 0.7f - kick + idle, R * 0.22f};
            pose.angle = 0.0f;
            pose.right = pose.grip;
            pose.left = {pose.grip.x + R * 0.62f, R * 0.08f};
            pose.loaded = a.cooldown <= a.interval * 0.2f;
            // Cranking the string back: the right hand winds the wheel at the back of the stock.
            if (!pose.loaded) {
                const float spin = a.time * 12.0f;
                pose.right = Add(Vector2{pose.grip.x - R * 0.42f, pose.grip.y}, Scale(FromAngle(spin), R * 0.14f));
                pose.crank = spin;
            }
            break;
        }
        case WeaponKind::ArcaneStaff:
        case WeaponKind::ElemenStaff: {
            float push = attacking ? std::sin(kPi * Seg(t, 0.0f, 0.8f)) : 0.0f;
            pose.grip = {R * 0.62f + R * 0.45f * push + idle, R * 0.62f - R * 0.25f * push};
            pose.angle = -0.38f + 0.3f * push - 0.35f * charge;
            pose.right = pose.grip;
            pose.left = {R * 0.62f + walk + idle, -R * 0.84f};
            if (a.charging) pose.left = {R * 1.05f, -R * 0.3f};  // the other hand feeds the crystal
            pose.glow = 0.25f + 0.75f * std::max(charge, attacking ? 1.0f - t : 0.0f);
            break;
        }
        case WeaponKind::CrystalLauncher: {
            const float kick = attacking ? std::sin(kPi * t) * R * (a.charged ? 0.5f : 0.36f) : 0.0f;
            pose.grip = {R * 0.42f - kick + idle, R * 0.42f};
            pose.angle = 0.0f;
            pose.right = pose.grip;
            pose.left = {pose.grip.x + R * 0.78f, R * 0.32f};
            pose.glow = 0.3f + 0.7f * std::max(charge, attacking ? 1.0f - t : 0.0f);
            break;
        }
        default: break;
    }
    return pose;
}

void WorldRenderer::DrawHeldWeapon(const WeaponPose& pose, const GameSession& session, Vector2 pos, float R, float facing,
                                   float k) const {
    const GameSession::WeaponAnim& a = session.Weapon();
    if (pose.kind == WeaponKind::None) return;
    const std::size_t wi = static_cast<std::size_t>(pose.kind);
    const int element = session.StaffElement();
    const SpriteHandle held = pose.kind == WeaponKind::ElemenStaff ? elemenHeld_[static_cast<std::size_t>(element)] : weaponHeld_[wi];
    if (held == kInvalidSprite) return;
    const Sprite& sprite = assets_->Get(held);
    const weaponvfx::Palette pal = weaponvfx::Of(pose.kind, element);
    auto W = [&](Vector2 local) { return Add(pos, Rotate(local, facing)); };
    const Vector2 grip = W(pose.grip);
    const float rot = facing + pose.angle;
    // Per-weapon draw size (the reference sheet shows big, readable weapons).
    static constexpr float kSize[kWeaponCount + 1] = {1.0f, 1.35f, 1.15f, 1.25f, 1.12f, 1.2f, 1.1f, 1.0f, 1.2f};
    const float length = (pose.kind == WeaponKind::Spear ? 172.0f : pose.kind == WeaponKind::Warhammer ? 112.0f : 110.0f) * k * kSize[wi];

    // Blade trails behind the weapon (flat colour, no ink), then additive light on top.
    if (pose.trail) {
        switch (pose.kind) {
            case WeaponKind::Greatsword: {
                const float boost = a.charged ? 1.25f : 1.0f;
                ArcBand(grip, facing + pose.trailFrom, facing + pose.trailTo, length * 0.25f, length * 1.02f * boost, pal.mid, 0.0f,
                        0.6f * pose.trailFade);
                ArcBand(grip, facing + Lerp(pose.trailFrom, pose.trailTo, 0.55f), facing + pose.trailTo, length * 0.7f,
                        length * 0.98f * boost, pal.light, 0.0f, 0.7f * pose.trailFade);
                break;
            }
            case WeaponKind::Warhammer:
                ArcBand(grip, facing + pose.trailFrom, facing + pose.trailTo, length * 0.65f, length * 1.05f, pal.glow, 0.0f, 0.5f);
                break;
            case WeaponKind::DualDaggers: {
                for (int h = 0; h < 2; ++h) {
                    const float u = h == 0 ? pose.trailFrom : pose.trailTo;
                    if (u <= 0.05f || u >= 0.95f) continue;
                    const bool right = (h == 0) == pose.rightFirst;
                    const float side = right ? 1.0f : -1.0f;
                    const Vector2 c = W({R * 0.5f, side * R * 0.2f});
                    const Color col = right ? pal.glow : pal.mid;
                    ArcBand(c, facing + side * 1.0f, facing + Lerp(side * 1.0f, -side * 0.7f, EaseOut(u)), R * 0.9f, R * 1.9f, col,
                            0.0f, 0.75f * (1.0f - u) * pose.trailFade);
                }
                break;
            }
            case WeaponKind::Spear: {
                const Vector2 tip = W(Add(pose.grip, Scale(FromAngle(pose.angle), length * 0.98f)));
                const Vector2 d = FromAngle(rot);
                for (int i = 0; i < 3; ++i) {
                    const float w = 12.0f - 3.5f * static_cast<float>(i);
                    DrawLineEx(Sub(tip, Scale(d, R * (1.8f - 0.4f * static_cast<float>(i)))), tip, w,
                               gfx::WithAlpha(i == 2 ? pal.light : pal.mid, 0.35f * pose.trailFade));
                }
                break;
            }
            default: break;
        }
    }
    BeginBlendMode(BLEND_ADDITIVE);
    // Charged energy on the weapon itself.
    const float charge = a.charging ? a.charge : 0.0f;
    if (charge > 0.0f) {
        const Vector2 head = W(Add(pose.grip, Scale(FromAngle(pose.angle), length * (pose.kind == WeaponKind::HeavyCrossbow ? 0.5f : 0.75f))));
        const float pulse = 0.85f + 0.15f * std::sin(a.time * 18.0f);
        Glow(head, (18.0f + 26.0f * charge) * pulse, pal.glow, 0.35f + 0.45f * charge);
    }
    if (pose.glow > 0.0f) {
        const float reach = pose.kind == WeaponKind::ElemenStaff ? 116.0f : pose.kind == WeaponKind::ArcaneStaff ? 100.0f : 30.0f;
        Glow(W(Add(pose.grip, Scale(FromAngle(pose.angle), reach * k))), (16.0f + 22.0f * pose.glow) * k, pal.glow, 0.25f + 0.4f * pose.glow);
    }
    EndBlendMode();

    const float scale = pose.scale * kSize[wi];
    if (pose.kind == WeaponKind::ElemenStaff) {  // the element's light round the gem, always a little on
        BeginBlendMode(BLEND_ADDITIVE);
        const float pulse = 0.8f + 0.2f * std::sin(a.time * 4.0f);
        Glow(W(Add(pose.grip, Scale(FromAngle(pose.angle), 100.0f * k * scale / 1.2f))), 26.0f * k * pulse, pal.glow, 0.35f);
        EndBlendMode();
    }
    DrawSprite(sprite, grip, sprite.baseRadius * k * scale, rot * kRadToDeg, WHITE);
    if (pose.kind == WeaponKind::ElemenStaff) {
        // Three diamond crystals floating in a ring above the head (owner's picture), turning slowly.
        const float u = k * scale;
        const Vector2 along = FromAngle(rot);
        const float spin = a.time * 2.2f;
        for (int i = 0; i < 3; ++i) {
            const float t = spin + static_cast<float>(i) * 2.0944f;
            const Vector2 local = Add(pose.grip, Rotate(Vector2{(132.0f + std::cos(t) * 8.0f) * u, std::sin(t) * 19.0f * u}, pose.angle));
            const Vector2 c = W(local);
            BeginBlendMode(BLEND_ADDITIVE);
            Glow(c, 11.0f * u, pal.glow, 0.45f);
            EndBlendMode();
            Diamond(c, along, 6.0f * u, 8.5f * u * (0.75f + 0.25f * std::fabs(std::sin(t))), pal);
        }
    }
    if (pose.dual) {
        // The second dagger in the left hand, mirrored.
        DrawSpriteEx(sprite, W(pose.left), sprite.baseRadius * k * kSize[wi], (facing + pose.angle2) * kRadToDeg, WHITE, 1.0f, 1.0f, true);
    }
    if (pose.kind == WeaponKind::HeavyCrossbow && pose.loaded && weaponBolt_ != kInvalidSprite) {
        const Sprite& bolt = assets_->Get(weaponBolt_);
        DrawSprite(bolt, W(Add(pose.grip, Vector2{36.0f * k * scale, 0.0f})), bolt.baseRadius * k * 0.78f * scale, rot * kRadToDeg, WHITE);
    }
    if (pose.kind == WeaponKind::HeavyCrossbow && !pose.loaded) {
        // The crank handle turning on its wheel.
        const Vector2 wheel = W(Add(pose.grip, Vector2{-14.0f * k * scale, 0.0f}));
        const Vector2 arm = Add(wheel, Scale(FromAngle(facing + pose.crank), 9.0f * k));
        DrawLineEx(wheel, arm, 5.0f * k, palette::kInk);
        DrawLineEx(wheel, arm, 3.0f * k, Color{225, 178, 74, 255});
    }
}

void WorldRenderer::DrawWeaponCharge(const GameSession& session) const {
    const GameSession::WeaponAnim& a = session.Weapon();
    if (a.weapon == WeaponKind::None || !a.charging || a.charge <= 0.0f) return;
    const Player& p = session.GetPlayer();
    const weaponvfx::Palette pal = weaponvfx::Of(a.weapon);
    const float r = p.Radius() * 1.55f;
    const bool full = a.charge >= 1.0f;
    const float pulse = full ? 0.75f + 0.25f * std::sin(a.time * 14.0f) : 1.0f;
    DrawRing(p.Position(), r - 4.0f, r + 4.0f, 0.0f, 360.0f, 48, Color{0, 0, 0, 70});
    DrawRing(p.Position(), r - 3.0f, r + 3.0f, -90.0f, -90.0f + 360.0f * a.charge, 48, gfx::WithAlpha(full ? pal.light : pal.mid, 0.9f * pulse));
    if (full) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawRing(p.Position(), r - 7.0f, r + 7.0f, 0.0f, 360.0f, 48, gfx::WithAlpha(pal.glow, 0.25f * pulse));
        EndBlendMode();
    }
}

void WorldRenderer::DrawWeaponShots(const GameSession& session, Rectangle near, bool cull) const {
    for (const GameSession::WeaponShot& s : session.WeaponShots()) {
        if (cull && !CheckCollisionPointRec(s.position, near)) continue;
        const weaponvfx::Palette pal = weaponvfx::Of(s.weapon);
        const float ang = std::atan2(s.velocity.y, s.velocity.x);
        const Vector2 d = FromAngle(ang);
        switch (s.kind) {
            case GameSession::ShotKind::Bolt: {
                BeginBlendMode(BLEND_ADDITIVE);
                const float len = s.charged ? 120.0f : 80.0f;
                DrawLineEx(Sub(s.position, Scale(d, len)), s.position, s.charged ? 14.0f : 9.0f, gfx::WithAlpha(pal.mid, 0.45f));
                DrawLineEx(Sub(s.position, Scale(d, len * 0.6f)), s.position, s.charged ? 6.0f : 4.0f, gfx::WithAlpha(pal.light, 0.8f));
                Glow(s.position, s.charged ? 30.0f : 20.0f, pal.glow, 0.55f);
                EndBlendMode();
                if (weaponBolt_ != kInvalidSprite) {
                    const Sprite& bolt = assets_->Get(weaponBolt_);
                    DrawSprite(bolt, s.position, bolt.baseRadius * (s.charged ? 1.25f : 1.0f), ang * kRadToDeg, WHITE);
                }
                break;
            }
            case GameSession::ShotKind::Orb: {
                const float r = s.radius;
                const weaponvfx::Palette op = weaponvfx::Of(s.weapon, s.element);
                const Color inner = s.weapon == WeaponKind::ElemenStaff ? op.light : Color{214, 180, 255, 255};
                BeginBlendMode(BLEND_ADDITIVE);
                for (int i = 1; i <= 5; ++i) {  // tail of fading orbs
                    Glow(Sub(s.position, Scale(d, r * 0.9f * static_cast<float>(i))), r * (1.6f - 0.2f * static_cast<float>(i)), op.mid,
                         0.32f - 0.055f * static_cast<float>(i));
                }
                Glow(s.position, r * 2.8f, op.glow, 0.55f);
                // Rune ring turning round the orb (polish 2026-12-21): three arcs of light.
                for (int m = 0; m < 3; ++m) {
                    const float a0 = s.age * 420.0f + static_cast<float>(m) * 120.0f;
                    DrawRing(s.position, r * 1.55f, r * 1.75f, a0, a0 + 70.0f, 10, gfx::WithAlpha(op.light, 0.7f));
                }
                EndBlendMode();
                DrawCircleV(s.position, r, op.mid);
                DrawCircleV(s.position, r * 0.72f, inner);
                DrawCircleV(s.position, r * 0.38f, WHITE);
                for (int m = 0; m < 3; ++m) {  // motes orbiting the orb
                    const float a2 = s.age * 9.0f + static_cast<float>(m) * 2.094f;
                    DrawCircleV(Add(s.position, Scale(FromAngle(a2), r * 1.45f)), r * 0.2f, op.light);
                }
                break;
            }
            case GameSession::ShotKind::Shell: {
                BeginBlendMode(BLEND_ADDITIVE);
                Glow(s.position, s.radius * 2.8f, pal.glow, 0.45f);
                Glow(Sub(s.position, Scale(d, s.radius * 1.4f)), s.radius * 1.8f, pal.mid, 0.3f);
                EndBlendMode();
                if (crystalShell_ != kInvalidSprite) {
                    const Sprite& sh = assets_->Get(crystalShell_);
                    DrawSprite(sh, s.position, sh.baseRadius * (s.radius / 22.0f) * 1.2f, (ang + std::sin(s.age * 8.0f) * 0.25f) * kRadToDeg, WHITE);
                }
                break;
            }
            case GameSession::ShotKind::Shard: {
                // A crystal spark (2026-12-21): a tiny glowing crystal, brighter as its fuse runs out.
                static constexpr Color kSpark[4] = {{140, 230, 255, 255}, {200, 150, 255, 255}, {255, 170, 230, 255}, {235, 250, 255, 255}};
                const Color c = kSpark[s.color & 3];
                BeginBlendMode(BLEND_ADDITIVE);
                Glow(s.position, 18.0f + 10.0f * std::sin(s.age * 30.0f) * 0.5f, c, 0.75f);
                Glow(Sub(s.position, Scale(d, 10.0f)), 10.0f, c, 0.4f);
                EndBlendMode();
                if (weaponShard_ != kInvalidSprite) {
                    const Sprite& sh = assets_->Get(weaponShard_);
                    DrawSprite(sh, s.position, sh.baseRadius * 0.6f, (ang + s.age * 14.0f) * kRadToDeg, WHITE);
                }
                break;
            }
            case GameSession::ShotKind::Wave: {
                // A crescent of force facing its flight, fading as it travels.
                const float fade = 1.0f - Clamp(s.travelled / std::max(1.0f, s.range), 0.0f, 1.0f) * 0.7f;
                const float r = s.radius * 1.5f;
                const Vector2 back = Sub(s.position, Scale(d, r * 0.9f));
                ArcBand(back, ang - 1.05f, ang + 1.05f, r * 0.5f, r * 1.15f, pal.dark, 0.0f, 0.0f, 16);  // (keeps the order)
                ArcBand(back, ang - 1.05f, ang + 1.05f, r * 0.6f, r * 1.2f, pal.mid, 0.75f * fade, 0.75f * fade, 16);
                ArcBand(back, ang - 0.85f, ang + 0.85f, r * 0.9f, r * 1.14f, pal.light, 0.9f * fade, 0.9f * fade, 16);
                BeginBlendMode(BLEND_ADDITIVE);
                Glow(s.position, r * 1.3f, pal.glow, 0.35f * fade);
                EndBlendMode();
                break;
            }
            case GameSession::ShotKind::Field: {
                const float fade = Clamp(s.life / 0.4f, 0.0f, 1.0f);
                const weaponvfx::Palette pal = weaponvfx::Of(s.weapon, s.element);
                DrawCircleV(s.position, s.radius, gfx::WithAlpha(pal.dark, 0.18f * fade));
                BeginBlendMode(BLEND_ADDITIVE);
                const float spin = s.age * 60.0f;
                for (int i = 0; i < 6; ++i) {
                    const float a0 = spin + static_cast<float>(i) * 60.0f;
                    DrawRing(s.position, s.radius * 0.86f, s.radius * 0.92f, a0, a0 + 34.0f, 12, gfx::WithAlpha(pal.glow, 0.5f * fade));
                    DrawRing(s.position, s.radius * 0.5f, s.radius * 0.54f, -a0 * 1.3f, -a0 * 1.3f + 24.0f, 8, gfx::WithAlpha(pal.light, 0.45f * fade));
                }
                Glow(s.position, s.radius, pal.mid, 0.22f * fade);
                EndBlendMode();
                break;
            }
        }
    }
}

}  // namespace elymon
