#include "systems/VfxKit.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/MathUtils.h"

namespace elymon::vfx::kit {

using namespace elymon::math;

namespace {
VfxField Base(FieldShape shape, Vector2 at, float size, VfxRamp ramp, const Look& look) {
    VfxField f;
    f.shape = shape;
    f.ramp = ramp;
    f.position = at;
    f.size = size;
    f.life = look.life;
    f.glow = look.glow;
    f.alpha = look.alpha;
    f.light = look.light;
    f.b = look.rough;
    f.layer = static_cast<std::uint8_t>(look.layer);
    return f;
}
float Part(float spread) { return Clamp(spread * 0.5f / kPi, 0.0f, 1.0f); }  // half angle as a part of a half turn
}  // namespace

Color Alpha(VfxRamp ramp, int tone, float amount) {
    Color c = RampTone(ramp, tone);
    c.a = static_cast<unsigned char>(Clamp(amount, 0.0f, 1.0f) * 255.0f);
    return c;
}

void Flash(EffectsSystem& fx, Vector2 at, float size, VfxRamp ramp, float life) {
    VfxField f = Base(FieldShape::Rays, at, size, ramp, {life, 0.9f, 0.95f, 1.0f, 0.35f, 2});
    f.a = 0.22f + 0.2f * fx.RandomUnit();
    f.rotation = fx.RandomUnit() * kTau;
    fx.Field(f);
}

void Blast(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look, float spikes) {
    VfxField f = Base(FieldShape::Blast, at, radius, ramp, look);
    f.a = spikes;
    f.sizeEnd = 1.12f;
    f.rotation = fx.RandomUnit() * kTau;
    fx.Field(f);
}

void Front(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look, float angle, float spread, float thick, float start) {
    VfxField f = Base(FieldShape::Front, at, radius, ramp, look);
    f.a = thick;
    f.b = start;
    f.c = spread > 0.0f && spread < kTau - 0.01f ? Part(spread) : 0.0f;
    f.rotation = f.c > 0.0f ? angle : fx.RandomUnit() * kTau;
    fx.Field(f);
}

void Breath(EffectsSystem& fx, Vector2 from, float angle, float spread, float range, VfxRamp ramp, const Look& look) {
    VfxField f = Base(FieldShape::Breath, from, range, ramp, look);
    f.a = Part(spread);
    f.b = 1.0f - look.rough;
    f.rotation = angle;
    fx.Field(f);
}

void Claws(EffectsSystem& fx, Vector2 pivot, float angle, float spread, float size, VfxRamp ramp, int cuts, bool mirror, const Look& look, float thick) {
    VfxField f = Base(FieldShape::Claw, pivot, size, ramp, look);
    f.a = Part(spread);
    f.b = thick;
    f.c = static_cast<float>(std::clamp(cuts, 1, 8)) / 8.0f;
    f.rotation = angle;
    f.mirror = mirror;
    fx.Field(f);
}

void Streak(EffectsSystem& fx, Vector2 from, Vector2 to, float width, VfxRamp ramp, const Look& look) {
    const Vector2 d = Sub(to, from);
    const float len = std::max(20.0f, Length(d));
    VfxField f = Base(FieldShape::Streak, Scale(Add(from, to), 0.5f), width, ramp, look);
    f.aspect = len * 0.56f / std::max(1.0f, width);
    f.rotation = std::atan2(d.y, d.x);
    fx.Field(f);
}

void Jet(EffectsSystem& fx, Vector2 foot, float direction, float length, float width, VfxRamp ramp, const Look& look, float foot01) {
    VfxField f = Base(FieldShape::Plume, Add(foot, Scale(FromAngle(direction), length * 0.5f)), width, ramp, look);
    f.aspect = length * 0.5f / std::max(1.0f, width);
    f.a = foot01;
    f.rotation = direction;
    fx.Field(f);
}

void Swirl(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look, float twist, int arms, float hole) {
    VfxField f = Base(FieldShape::Swirl, at, radius, ramp, look);
    f.a = twist;
    f.b = static_cast<float>(std::clamp(arms, 1, 8)) / 8.0f;
    f.c = hole;
    f.rotation = fx.RandomUnit() * kTau;
    fx.Field(f);
}

void Cloud(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look, Vector2 drift) {
    VfxField f = Base(FieldShape::Cloud, at, radius, ramp, look);
    f.light = 0.0f;
    f.velocity = drift;
    f.sizeEnd = 1.35f;
    f.rotation = fx.RandomUnit() * kTau;
    fx.Field(f);
}

void Dome(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, const Look& look) {
    fx.Field(Base(FieldShape::Dome, at, radius, ramp, look));
}

namespace {
enum class Kin { Fire, Ice, Water, Ink, Earth, Volt, Poison, Leaf, Sun };
Kin KinOf(VfxRamp r) {
    using R = VfxRamp;
    if (r >= R::PhoenixGold && r <= R::ManticorePlague) {
        if (r == R::KrakenAbyss) return Kin::Ink;
        constexpr Kin kMythical[] = {Kin::Fire, Kin::Ice, Kin::Water, Kin::Volt, Kin::Earth, Kin::Poison};
        return kMythical[(static_cast<int>(r) - static_cast<int>(R::PhoenixGold)) / 3];
    }
    if (r >= R::BossBriar && r <= R::BossDragon) {
        if (r == R::BossDusk) return Kin::Ink;
        constexpr Kin kBiome[] = {Kin::Leaf, Kin::Ice, Kin::Poison, Kin::Earth, Kin::Water, Kin::Fire};
        return kBiome[(static_cast<int>(r) - static_cast<int>(R::BossBriar)) / 2];
    }
    if (r >= R::CelVerdant && r <= R::CelMagma) {
        constexpr Kin kCelestial[] = {Kin::Leaf, Kin::Ice, Kin::Ink, Kin::Sun, Kin::Water, Kin::Fire};
        return kCelestial[static_cast<int>(r) - static_cast<int>(R::CelVerdant)];
    }
    if (r <= R::MoltenSkin || r == R::StaffFire) return Kin::Fire;
    if (r <= R::Aurora || r == R::StaffIce || r == R::Snow) return Kin::Ice;
    if (r == R::OctoInk) return Kin::Ink;
    if (r <= R::CrabDeep || r == R::StaffWater || r == R::Foam) return Kin::Water;
    if (r <= R::DilloClay || r == R::StaffEarth || r == R::Dust) return Kin::Earth;
    if (r <= R::FalconCyan || r == R::StaffVolt) return Kin::Volt;
    return r == R::StaffNature ? Kin::Leaf : Kin::Poison;
}
}  // namespace

VfxField Stain(VfxRamp ramp, Vector2 at, float radius) {
    struct Mark { float pale, grain, alpha; };
    static constexpr Mark kMarks[] = {
        {0.05f, 0.50f, 0.66f},  // Fire: char and ash
        {0.86f, 0.75f, 0.62f},  // Ice: rime, a dusting the grass shows through
        {0.10f, 0.45f, 0.40f},  // Water: damp
        {0.22f, 0.15f, 0.62f},  // Ink
        {0.36f, 0.55f, 0.60f},  // Earth: loose dirt
        {0.08f, 0.50f, 0.36f},  // Lightning: singed
        {0.26f, 0.35f, 0.52f},  // Poison: grass gone bad
        {0.30f, 0.40f, 0.34f},  // Nature: moss
        {0.62f, 0.45f, 0.44f},  // Sunlight: warm, pale
    };
    Mark m = kMarks[static_cast<int>(KinOf(ramp))];
    if (ramp == VfxRamp::LeviathanDeep) ramp = VfxRamp::HippoSurf;  // wet ground, not soot: the deep navy is for the water itself
    if (ramp == VfxRamp::KrakenAbyss) m.pale = 0.42f, m.alpha = 0.5f;
    VfxField f = Base(FieldShape::Stain, at, radius / 0.80f, ramp, {1.0f, 0.0f, m.alpha, 0.0f, m.pale, static_cast<int>(VfxLayer::Ground)});
    f.a = 0.45f;  // a zone's mark has to show where the zone really is
    f.c = m.grain;
    return f;
}

VfxField LavaPool(VfxRamp ramp, Vector2 at, float radius, float life) {
    VfxField f = Base(FieldShape::Lava, at, radius / 0.76f, ramp, {life, 0.55f, 1.0f, 0.55f, 0.0f, static_cast<int>(VfxLayer::Ground)});
    f.a = Clamp(0.34f / life, 0.0f, 0.5f);
    f.b = Clamp(0.8f / life, 0.0f, 0.5f);
    f.c = f.size / 600.0f;
    return f;
}

VfxField IceSheet(VfxRamp ramp, Vector2 at, float radius, float life, float grow) {
    VfxField f = Base(FieldShape::Ice, at, radius / 0.80f, ramp, {life, 0.0f, 1.0f, 0.0f, 0.0f, static_cast<int>(VfxLayer::Ground)});
    f.a = Clamp(grow / life, 0.0f, 0.5f);
    f.b = Clamp(1.1f / life, 0.0f, 0.5f);
    f.c = f.size / 1200.0f;
    return f;
}

void Trace(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, float life) {
    VfxField f = Stain(ramp, at, radius);
    f.life = life;
    f.a = 0.9f;
    f.rotation = fx.RandomUnit() * kTau;
    fx.Field(f);
    const int bits = std::clamp(static_cast<int>(radius / 16.0f), 2, 9);
    for (int i = 0; i < bits; ++i) {
        const Vector2 p = Around(fx, at, radius * 0.85f);
        Beat beat(fx, 0.08f + life * 0.55f * static_cast<float>(i) / static_cast<float>(bits));
        switch (KinOf(ramp)) {
            case Kin::Fire: {
                const float tall = Rnd(fx, 20.0f, 36.0f);
                Jet(fx, p, -kPi * 0.5f + Rnd(fx, -0.2f, 0.2f), tall, tall * 0.24f, ramp, {Rnd(fx, 0.5f, 0.8f), 0.65f, 1.0f, 0.2f, 0.65f, 1}, 0.45f);
                Motes(fx, p, 5.0f, 1, ramp, 2.6f, 90.0f);
                break;
            }
            case Kin::Ice:
                Drift(fx, VfxSprite::Star4, p, 1, {9.0f, 3.0f, 0.0f, kTau, 0.0f, 1.0f, 0.6f, 0.0f, 0.4f, RampTone(ramp, 3), true, 1});
                Drift(fx, VfxSprite::IceSnow, p, 1, {4.6f, 9.0f, 0.0f, kTau, -10.0f, 1.0f, 1.1f, 6.0f, 1.6f});
                break;
            case Kin::Water:
            case Kin::Ink:
            case Kin::Poison:
                Drift(fx, VfxSprite::Bubble1, p, 1, {5.4f, 6.0f, -kPi * 0.5f, 1.0f, -26.0f, 0.6f, 0.8f, 3.0f, 0.0f, RampTone(ramp, KinOf(ramp) == Kin::Ink ? 2 : 3), false, 1});
                break;
            case Kin::Earth: Throw(fx, p, 1, Matter::Clod, ramp, {4.4f, 30.0f, 120.0f, 0.0f, kTau, 2.0f, 1.2f}); break;
            case Kin::Volt: {
                const Vector2 q = At(p, Rnd(fx, 0.0f, kTau), Rnd(fx, 18.0f, 34.0f));
                Arc(fx, p, q, 2.4f, ramp, 0.16f, Rnd(fx, -0.2f, 0.2f));
                Motes(fx, q, 3.0f, 1, ramp, 2.4f, 40.0f);
                break;
            }
            case Kin::Leaf: Drift(fx, VfxSprite::Leaf, p, 1, {7.0f, 14.0f, -kPi * 0.5f, 2.4f, -16.0f, 1.0f, 1.0f, 4.0f, 3.0f}); break;
            case Kin::Sun:
                Motes(fx, p, 5.0f, 2, ramp, 3.4f, 80.0f);
                Drift(fx, VfxSprite::Star4, p, 1, {10.0f, 4.0f, 0.0f, kTau, -20.0f, 1.0f, 0.6f, 0.0f, 0.4f, RampTone(ramp, 3), true, 1});
                break;
        }
    }
}

void TraceLine(EffectsSystem& fx, Vector2 from, Vector2 to, float halfWidth, VfxRamp ramp, float life) {
    const int n = std::clamp(static_cast<int>(Distance(from, to) / (halfWidth * 1.1f)), 1, 8);
    for (int i = 0; i <= n; ++i) {
        Beat beat(fx, 0.02f * static_cast<float>(i));
        Trace(fx, Lerp(from, to, static_cast<float>(i) / static_cast<float>(n)), halfWidth * Rnd(fx, 0.9f, 1.2f), ramp, life * Rnd(fx, 0.85f, 1.1f));
    }
}

void Shatter(EffectsSystem& fx, Vector2 at, float radius, const Ground& how) {
    VfxBreak b;
    b.position = at;
    b.radius = radius;
    b.force = how.force;
    b.life = how.life;
    b.light = how.light;
    b.coat = how.coat;
    b.arcCenter = how.angle;
    b.arcSpread = how.spread;
    fx.Break(b);
}

void Furrow(EffectsSystem& fx, Vector2 from, Vector2 to, float halfWidth, const Ground& how) {
    if (Distance(from, to) < halfWidth * 1.5f) return Shatter(fx, to, halfWidth * 1.3f, how);
    VfxBreak b;
    b.position = from;
    b.to = to;
    b.line = true;
    b.radius = halfWidth;
    b.force = how.force;
    b.life = how.life;
    b.light = how.light;
    b.coat = how.coat;
    fx.Break(b);
}

void Throw(EffectsSystem& fx, Vector2 at, int count, Matter matter, VfxRamp ramp, const Toss& toss) {
    VfxSpec s;
    s.spawnRadius = toss.from;
    s.speedMin = toss.speed * 0.25f;
    s.speedMax = toss.speed * 1.25f;
    s.liftMin = toss.lift * 0.35f;
    s.liftMax = toss.lift * 1.2f;
    s.fall = 640.0f;
    s.height = 4.0f;
    s.drag = 0.7f;
    s.sizeMin = toss.size * 0.45f;
    s.sizeMax = toss.size * 1.5f;
    s.lifeMin = toss.life * 0.7f;
    s.lifeMax = toss.life * 1.2f;
    s.spinMin = 3.0f;
    s.spinMax = 14.0f;
    s.alpha0 = 1.0f;
    s.alpha1 = toss.life > 4.0f ? toss.life : 1.0f;  // clamped when drawn: what lies long goes in its last half second
    s.essential = toss.essential;
    s.bounce = 0.3f;
    switch (matter) {
        case Matter::Stone:
        case Matter::Clod:
            s.sprite = matter == Matter::Stone ? VfxSprite::EarthRock : VfxSprite::Debris;
            s.color0 = s.color1 = RampTone(ramp, 2);
            s.color2 = RampTone(ramp, 1);
            s.bounce = matter == Matter::Stone ? 0.38f : 0.16f;
            break;
        case Matter::Ice:
            s.sprite = VfxSprite::IceShard;
            s.color0 = s.color1 = s.color2 = WHITE;
            s.bounce = 0.42f;
            break;
        case Matter::Snow:
            s.sprite = VfxSprite::IceSnow;
            s.fall = 260.0f;
            s.drag = 2.0f;
            s.color0 = s.color1 = s.color2 = RampTone(ramp, 3);
            s.bounce = 0.0f;
            break;
        case Matter::Water:
        case Matter::Slime:
        case Matter::Ember: {
            s.sprite = matter == Matter::Ember ? VfxSprite::Spark : VfxSprite::Droplet;
            s.alignToVelocity = true;
            s.stretch = 0.0028f;
            s.bounce = 0.0f;
            s.spinMin = s.spinMax = 0.0f;
            s.color0 = RampTone(ramp, 3);
            s.color1 = RampTone(ramp, 2);
            s.color2 = RampTone(ramp, 1);
            if (matter == Matter::Ember) {  // drawn, not added: light added to grass turns green
                s.stretch = 0.0018f;
                s.sizeMin *= 1.25f;
                s.sizeMax *= 1.25f;
                s.fall = 420.0f;
                s.bounce = 0.35f;
            }
            break;
        }
    }
    if (toss.sprite != VfxSprite::None) {
        s.sprite = toss.sprite;
        s.color0 = s.color1 = s.color2 = WHITE;
    }
    s.spread = toss.spread;
    fx.Emit(s, at, count, toss.angle);
}

float Rnd(EffectsSystem& fx, float lo, float hi) { return lo + (hi - lo) * fx.RandomUnit(); }
Vector2 At(Vector2 from, float angle, float distance) { return Add(from, Scale(FromAngle(angle), distance)); }
Vector2 Around(EffectsSystem& fx, Vector2 at, float radius, float inner) {
    return At(at, Rnd(fx, 0.0f, kTau), radius * std::sqrt(Rnd(fx, inner * inner, 1.0f)));
}

void Mark(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, Color c, float life, VfxLayer layer,
          float sizeEnd, VfxBlend blend, float alpha) {
    VfxSpec s;
    s.sprite = sprite;
    s.blend = blend;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.9f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = 0.2f;
    s.speedMin = s.speedMax = 1.5f;  // creeping velocity = rotation (alignToVelocity), no visible motion
    s.direction = angle;
    s.spread = 0.0f;
    s.drag = 0.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

void StandAll(EffectsSystem& fx, VfxSprite sprite, std::vector<Post> posts, float life, float rise) {
    std::sort(posts.begin(), posts.end(), [](const Post& a, const Post& b) { return a.at.y < b.at.y; });
    for (const Post& p : posts) {
        Beat beat(fx, p.delay);
        Stand(fx, sprite, p.at, p.size, p.tilt, life, rise);
    }
}

void Stand(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float tilt, float life, float rise, Color tint, VfxLayer layer) {
    Mark(fx, VfxSprite::SoftGlow, at, size * 0.75f, 0.0f, Color{16, 14, 22, 255}, life, VfxLayer::Under, 1.0f, VfxBlend::Alpha, 0.5f);  // its shadow
    VfxSpec s;
    s.sprite = sprite;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = tint;
    s.alpha0 = 1.0f;
    s.alpha1 = std::max(1.0f, life * 1.1f);  // clamped when drawn: it stands whole and goes in its last half second
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 0.97f;
    s.popIn = Clamp(rise / life, 0.02f, 0.5f);
    s.speedMin = s.speedMax = 1.5f;  // creeping velocity = rotation, as in Mark
    s.direction = tilt;
    s.spread = 0.0f;
    s.drag = 0.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

Vector2 Planted(Vector2 at, float size, float lean, float reach) { return At(at, kPi * 0.5f + lean, -size * reach); }

void Plant(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float lean, float life, float reach, Color earth) {
    const float down = kPi * 0.5f + lean;
    Mark(fx, VfxSprite::SoftGlow, at, size * 1.1f, 0.0f, Color{16, 14, 22, 255}, life, VfxLayer::Under, 1.0f, VfxBlend::Alpha, 0.7f);  // its shadow
    VfxSpec s;
    s.sprite = sprite;
    s.layer = VfxLayer::Under;  // nobody disappears behind a forest of them
    s.alpha1 = std::max(1.0f, life * 1.1f);
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 0.98f;
    s.speedMin = s.speedMax = 0.0f;
    s.randomAngle = false;
    s.angle = down;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, Planted(at, size, lean, reach), 1);
    Mark(fx, VfxSprite::Rubble, at, size * 0.8f, Rnd(fx, 0.0f, kTau), earth, life, VfxLayer::Under, 1.0f);  // the earth it threw up hides the point
}

void Decal(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float angle, Color c, float life, float alpha) {
    VfxDecal d;
    d.sprite = sprite;
    d.position = at;
    d.size = size;
    d.rotation = angle;
    d.color = c;
    d.life = life;
    d.alpha = alpha;
    fx.Decal(d);
}

void Travel(EffectsSystem& fx, VfxSprite sprite, Vector2 at, float size, float dir, float speed, float drag, float life, bool align,
            Color c, VfxLayer layer, VfxBlend blend, float alpha, float sizeEnd) {
    VfxSpec s;
    s.sprite = sprite;
    s.blend = blend;
    s.layer = layer;
    s.color0 = s.color1 = s.color2 = c;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.85f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = sizeEnd;
    s.popIn = 0.18f;
    s.speedMin = s.speedMax = std::max(1.5f, speed);
    s.direction = dir;
    s.spread = 0.0f;
    s.drag = drag;
    s.alignToVelocity = align;
    s.randomAngle = false;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    fx.Emit(s, at, 1);
}

void Drift(EffectsSystem& fx, VfxSprite sprite, Vector2 at, int count, const Blow& blow) {
    VfxSpec s;
    s.sprite = sprite;
    s.blend = blow.light ? VfxBlend::Additive : VfxBlend::Alpha;
    s.layer = static_cast<VfxLayer>(blow.layer);
    s.color0 = s.color1 = s.color2 = blow.tint;
    s.alpha0 = blow.tint.a / 255.0f;
    s.alpha1 = s.alpha0 * 0.9f;
    s.alpha2 = 0.0f;
    s.sizeMin = blow.size * 0.65f;
    s.sizeMax = blow.size * 1.35f;
    s.sizeEnd = 0.8f;
    s.spawnRadius = blow.from;
    s.speedMin = blow.speed * 0.4f;
    s.speedMax = blow.speed * 1.3f;
    s.direction = blow.angle;
    s.spread = blow.spread;
    s.gravity = blow.gravity;
    s.drag = blow.drag;
    s.lifeMin = blow.life * 0.7f;
    s.lifeMax = blow.life * 1.3f;
    s.alignToVelocity = blow.spin == 0.0f;
    s.spinMin = blow.spin * 0.4f;
    s.spinMax = blow.spin;
    if (sprite == VfxSprite::Bubble1 || sprite == VfxSprite::Flame1) {
        s.frames = 3;
        s.playOnce = sprite == VfxSprite::Bubble1;
        s.frameRate = 14.0f;
        if (sprite == VfxSprite::Bubble1) { s.alignToVelocity = false; s.randomAngle = false; }
    }
    fx.Emit(s, at, count);
}

void Motes(EffectsSystem& fx, Vector2 at, float from, int count, VfxRamp ramp, float size, float rise) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.color0 = RampTone(ramp, 3);
    s.color1 = RampTone(ramp, 2);
    s.color2 = RampTone(ramp, 1);
    s.alpha0 = 0.95f;
    s.alpha1 = 0.75f;
    s.alpha2 = 0.0f;
    s.sizeMin = size * 0.6f;
    s.sizeMax = size * 1.5f;
    s.sizeEnd = 0.4f;
    s.spawnRadius = from;
    s.speedMin = 8.0f;
    s.speedMax = 60.0f;
    s.gravity = -rise;
    s.drag = 1.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 1.2f;
    fx.Emit(s, at, count);
}

void Haze(EffectsSystem& fx, Vector2 at, float radius, int count, VfxRamp ramp, float alpha) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.layer = VfxLayer::Under;
    s.color0 = RampTone(ramp, 2);
    s.color1 = RampTone(ramp, 1);
    s.color2 = RampTone(ramp, 0);
    s.alpha0 = alpha * 0.8f;
    s.alpha1 = alpha * 0.45f;
    s.alpha2 = 0.0f;
    s.sizeMin = radius * 0.26f;
    s.sizeMax = radius * 0.46f;
    s.sizeEnd = 1.5f;
    s.spawnRadius = radius * 0.6f;
    s.speedMin = radius * 0.05f;
    s.speedMax = radius * 0.35f;
    s.drag = 1.6f;
    s.lifeMin = 0.8f;
    s.lifeMax = 1.6f;
    fx.Emit(s, at, count);
}

void Jaws(EffectsSystem& fx, Vector2 at, float angle, float size, VfxRamp ramp, const Look& look) {
    for (float side : {-1.0f, 1.0f}) {
        Claws(fx, At(at, angle + side * kPi * 0.5f, -size * 0.35f), angle + side * kPi * 0.5f, 2.2f, size * 1.15f, ramp, 1, side < 0.0f, look, 0.75f);
    }
    Mark(fx, VfxSprite::BiteMarks, at, size * 0.72f, angle + kPi * 0.5f, RampTone(ramp, 3), look.life + 0.12f);
}

void Geyser(EffectsSystem& fx, Vector2 foot, float height, VfxRamp ramp, int jets, float fan, const Look& look) {
    for (int i = 0; i < jets; ++i) {
        const float rel = jets == 1 ? 0.0f : static_cast<float>(i) / static_cast<float>(jets - 1) - 0.5f;
        Look one = look;
        one.life *= Rnd(fx, 0.8f, 1.15f);
        Beat beat(fx, Rnd(fx, 0.0f, 0.05f));
        Jet(fx, foot, -kPi * 0.5f + rel * fan + Rnd(fx, -0.1f, 0.1f), height * Rnd(fx, 0.75f, 1.1f) * (1.0f - 0.35f * std::fabs(rel)),
            height * Rnd(fx, 0.17f, 0.24f), ramp, one, 0.3f);
    }
}

// One jagged bolt with a hot core; the renderer re-draws its joints ~25 times a second, so it lives and crackles.
void Arc(EffectsSystem& fx, Vector2 from, Vector2 to, float width, VfxRamp ramp, float life, float bend) {
    const Vector2 d = Sub(to, from);
    const float len = Length(d);
    if (len < 2.0f) return;
    const Vector2 side{-d.y / len, d.x / len};
    const int joints = std::clamp(static_cast<int>(len / 22.0f), 2, 18);
    std::vector<Vector2> path;
    path.reserve(static_cast<std::size_t>(joints) + 1);
    for (int i = 0; i <= joints; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(joints);
        const bool end = i == 0 || i == joints;
        path.push_back(Add(Add(from, Scale(d, t)), Scale(side, bend * len * std::sin(t * kPi) + (end ? 0.0f : Rnd(fx, -1.0f, 1.0f) * std::min(15.0f, len * 0.11f)))));
    }
    fx.BoltPath(std::move(path), RampTone(ramp, 1), width, life, RampTone(ramp, 3));
}

void Forks(EffectsSystem& fx, Vector2 at, int count, float reach, float width, VfxRamp ramp, float life, float angle, float spread) {
    const bool ring = spread > kTau - 0.01f;
    const float turn = ring ? Rnd(fx, 0.0f, kTau) : angle - spread * 0.5f;
    for (int i = 0; i < count; ++i) {
        const float a = turn + spread * (static_cast<float>(i) + (ring ? 0.0f : 0.5f)) / static_cast<float>(count) + Rnd(fx, -0.2f, 0.2f);
        const float len = reach * Rnd(fx, 0.6f, 1.05f);
        const Vector2 knee = At(at, a, len * 0.45f);
        const float on = a + Rnd(fx, -0.5f, 0.5f);
        Arc(fx, at, knee, width, ramp, life * Rnd(fx, 0.85f, 1.1f), 0.08f);
        Arc(fx, knee, At(knee, on, len * 0.6f), width * 0.7f, ramp, life * Rnd(fx, 0.7f, 1.0f), Rnd(fx, -0.12f, 0.12f));
        if (fx.RandomUnit() < 0.6f) Arc(fx, knee, At(knee, on + (fx.RandomUnit() < 0.5f ? -0.9f : 0.9f), len * 0.34f), width * 0.45f, ramp, life * 0.6f, 0.0f);
    }
}

void Current(EffectsSystem& fx, Vector2 from, Vector2 to, float width, VfxRamp ramp, float life, float sway) {
    Arc(fx, from, to, width, ramp, life, 0.0f);
    Arc(fx, from, to, width * 0.5f, ramp, life * 0.8f, sway * Rnd(fx, 0.6f, 1.3f));
    Arc(fx, from, to, width * 0.5f, ramp, life * 0.9f, -sway * Rnd(fx, 0.6f, 1.3f));
}

void SkyBolt(EffectsSystem& fx, Vector2 at, float size, VfxRamp ramp, float power) {
    const Vector2 sky{at.x + Rnd(fx, -60.0f, 60.0f), at.y - Rnd(fx, 300.0f, 400.0f)};
    const Vector2 mid = Add(Lerp(sky, at, Rnd(fx, 0.4f, 0.6f)), Vector2{Rnd(fx, -26.0f, 26.0f), 0.0f});
    Arc(fx, sky, mid, 7.0f * power, ramp, 0.26f);
    Arc(fx, mid, at, 9.0f * power, ramp, 0.3f);
    Arc(fx, mid, Add(mid, Vector2{Rnd(fx, -90.0f, 90.0f), Rnd(fx, 40.0f, 110.0f)}), 3.2f * power, ramp, 0.2f);
    Flash(fx, at, size * 1.5f, ramp, 0.2f);
    Blast(fx, at, size * 0.75f, ramp, {0.3f, 0.8f, 1.0f, 0.9f, 0.6f, 2}, 0.7f);
    Forks(fx, at, 4, size * 1.5f, 2.4f * power, ramp, 0.22f);
    Trace(fx, at, size * 0.7f, ramp, 2.0f);
    Throw(fx, at, 4 + static_cast<int>(3.0f * power), Matter::Ember, ramp, {3.0f, size * 3.0f, 170.0f, 0.0f, kTau, 4.0f, 0.5f});
}

void Gather(EffectsSystem& fx, Vector2 at, float radius, VfxRamp ramp, Matter matter) {
    if (KinOf(ramp) == Kin::Fire && ramp != VfxRamp::StaffFire) {  // fire is sucked in, it does not turn (owner, 2026-12-23: no whirls of flame)
        for (int i = 0; i < 9; ++i) {
            const float a = kTau * static_cast<float>(i) / 9.0f + Rnd(fx, -0.2f, 0.2f);
            Beat beat(fx, Rnd(fx, 0.0f, 0.16f));
            Jet(fx, At(at, a, radius * Rnd(fx, 0.85f, 1.1f)), a + kPi, radius * Rnd(fx, 0.55f, 0.8f), radius * 0.12f, ramp, {0.26f, 0.7f, 0.9f, 0.3f, 0.7f, 1}, 0.75f);
        }
    } else {
        Swirl(fx, at, radius, ramp, {0.42f, 0.7f, 0.85f, 0.5f, 0.6f, 1}, 0.9f, 4, 0.3f);
    }
    VfxSpec s;  // drawn in from all round
    s.sprite = VfxSprite::Spark;
    s.blend = VfxBlend::Additive;
    s.color0 = RampTone(ramp, 2);
    s.color1 = s.color2 = RampTone(ramp, 3);
    s.alpha0 = 0.4f;
    s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.stretch = 0.02f;
    s.sizeMin = 2.0f;
    s.sizeMax = 3.4f;
    s.lifeMin = 0.24f;
    s.lifeMax = 0.34f;
    s.spread = 0.2f;
    for (int i = 0; i < 18; ++i) {
        const float a = kTau * static_cast<float>(i) / 18.0f + Rnd(fx, -0.2f, 0.2f);
        const float d = radius * Rnd(fx, 0.8f, 1.35f);
        s.speedMin = s.speedMax = d / 0.32f;
        Beat beat(fx, Rnd(fx, 0.0f, 0.12f));
        fx.Emit(s, At(at, a, d), 1, a + kPi);
    }
    Throw(fx, at, 8, matter, ramp, {3.5f, radius * 0.7f, 150.0f, 0.0f, kTau, radius * 0.5f, 0.8f});
}

}  // namespace elymon::vfx::kit
