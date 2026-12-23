#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/BeastArt.h"

// Fire Base Pets. Five fires that never look alike: the fox's is thin and gone at once (until its one great explosion), the wild dog's is coals and
// running hounds, the tiger's is torn open by claws, the lion's is sunlight in heavy waves, the salamander's is spat out.
namespace elymon::vfx::art {
using namespace math;
using namespace kit;
using S = VfxSprite;
using R = VfxRamp;

// ---- Red Fox: quick. Thin, sharp tongues of flame that are gone before the next one starts. ----------------------------
void RedFox(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::FoxFire;
    const float s = c.size;
    const auto needles = [&](Vector2 at, int count, float reach, float angle, float spread, float life) {
        for (int i = 0; i < count; ++i) {
            const float a = angle + ((static_cast<float>(i) + 0.5f) / static_cast<float>(count) - 0.5f) * spread + Rnd(fx, -0.12f, 0.12f);
            Beat beat(fx, Rnd(fx, 0.0f, 0.05f));
            Jet(fx, At(at, a, reach * 0.12f), a, reach * Rnd(fx, 0.7f, 1.1f), reach * Rnd(fx, 0.07f, 0.11f), ramp, {life * Rnd(fx, 0.8f, 1.15f), 0.7f, 1.0f, 0.4f, 0.7f, 2}, 0.35f);
        }
    };
    switch (c.act) {
        case Act::Shot:
            Streak(fx, At(c.at, c.angle, -8.0f), At(c.at, c.angle, 40.0f), 8.0f, ramp, {0.18f, 0.75f, 1.0f, 0.4f, 0.6f, 2});
            Motes(fx, c.at, 5.0f, 3, ramp, 2.4f, 30.0f);
            break;
        case Act::Hit:
            Blast(fx, c.at, 24.0f, ramp, {0.26f, 0.65f, 1.0f, 0.6f, 0.7f, 2}, 0.9f);
            needles(c.at, 4, 34.0f, 0.0f, kTau, 0.26f);
            Throw(fx, c.at, 6, Matter::Ember, ramp, {3.2f, 130.0f, 160.0f, 0.0f, kTau, 3.0f, 0.55f});
            break;
        case Act::Fly:
            if (Chance(fx, c, c.power > 1.0f ? 34.0f : 20.0f)) Motes(fx, c.at, s * 0.5f, 1, ramp, c.power > 1.0f ? 3.4f : 2.4f, 40.0f);
            if (c.power > 1.0f && Chance(fx, c, 11.0f)) Jet(fx, At(c.at, c.angle + kPi, s * 0.5f), c.angle + kPi + Rnd(fx, -0.7f, 0.7f), s * Rnd(fx, 1.6f, 2.4f), s * 0.3f, ramp, {0.26f, 0.65f, 0.9f, 0.2f, 0.7f, 1});
            if (c.power > 1.4f && Chance(fx, c, 12.0f)) Cloud(fx, At(c.at, c.angle + kPi, s), s * 0.7f, R::Smoke, {0.8f, 0.0f, 0.35f, 0.0f, 0.6f, 1}, {0.0f, -24.0f});
            break;
        case Act::Cast:
            needles(c.at, c.ult ? 7 : 4, c.ult ? 96.0f : 58.0f, c.angle, c.ult ? 1.5f : 1.0f, 0.28f);
            Flash(fx, c.at, c.ult ? 80.0f : 44.0f, ramp, 0.16f);
            Throw(fx, c.at, c.ult ? 16 : 8, Matter::Ember, ramp, {3.6f, 190.0f, 130.0f, c.angle, 1.3f, 4.0f, 0.6f});
            break;
        case Act::Launch:  // Blazing Dash
            Blast(fx, At(c.at, c.angle + kPi, 12.0f), 46.0f, ramp, {0.3f, 0.65f, 1.0f, 0.7f, 0.7f, 1}, 0.8f);
            needles(c.at, 5, 82.0f, c.angle + kPi, 1.5f, 0.3f);
            break;
        case Act::Dash:
            if (Chance(fx, c, 34.0f)) {
                const Vector2 p = At(c.at, c.angle + kPi * 0.5f, Rnd(fx, -12.0f, 12.0f));
                Streak(fx, At(p, c.angle, 24.0f), At(p, c.angle + kPi, Rnd(fx, 60.0f, 100.0f)), Rnd(fx, 6.0f, 12.0f), ramp, {0.24f, 0.75f, 1.0f, 0.5f, 0.6f, 1});
            }
            Motes(fx, c.at, 14.0f, 2, ramp, 3.0f);
            break;
        case Act::Land:
            if (c.style == "dash") {
                Front(fx, c.at, 66.0f, ramp, {0.3f, 0.6f, 0.95f, 0.6f, 0.6f, 1}, 0.0f, 0.0f, 0.4f);
                needles(c.at, 7, 58.0f, 0.0f, kTau, 0.3f);
                Throw(fx, c.at, 10, Matter::Ember, ramp, {3.6f, 190.0f, 190.0f, 0.0f, kTau, 5.0f, 0.65f});
                break;
            }
            // Fireball: one crack, then three smaller ones that chase it outwards.
            Flash(fx, c.at, s * 1.2f, ramp, 0.18f);
            Trace(fx, c.at, s * 0.8f, ramp, 2.8f);
            Blast(fx, c.at, s * 0.82f, ramp, {0.42f, 0.6f, 1.0f, 1.0f, 0.75f, 2}, 0.9f);
            Front(fx, c.at, s * 1.08f, ramp, {0.38f, 0.6f, 0.9f, 0.7f, 0.7f, 1}, 0.0f, 0.0f, 0.38f);
            needles(c.at, 9, s * 1.05f, 0.0f, kTau, 0.36f);
            for (int i = 0; i < 3; ++i) {
                Beat beat(fx, 0.07f + 0.05f * static_cast<float>(i));
                const Vector2 p = At(c.at, kTau * static_cast<float>(i) / 3.0f + Rnd(fx, 0.0f, 1.0f), s * 0.55f);
                Blast(fx, p, s * 0.32f, ramp, {0.32f, 0.6f, 1.0f, 0.5f, 0.7f, 2}, 0.9f);
                Motes(fx, p, 10.0f, 5, ramp, 3.4f);
            }
            Throw(fx, c.at, 28, Matter::Ember, ramp, {4.0f, s * 2.4f, 270.0f, 0.0f, kTau, 8.0f, 0.85f, true});
            {
                Beat smoke(fx, 0.16f);
                for (int i = 0; i < 3; ++i) Cloud(fx, Around(fx, c.at, s * 0.4f), s * Rnd(fx, 0.3f, 0.42f), R::Smoke, {1.0f, 0.0f, 0.45f, 0.0f, 0.7f, 2}, {0.0f, -40.0f});
            }
            break;
        case Act::Cone:  // Flame Wave: a fan of blades that runs out from the middle to both sides
            Breath(fx, c.at, c.angle, c.spread, s, ramp, {0.42f, 0.6f, 0.95f, 0.8f, 0.7f, 1});
            for (int i = 0; i < 7; ++i) {
                const float side = i % 2 == 0 ? 1.0f : -1.0f, rel = static_cast<float>((i + 1) / 2) / 3.0f * 0.45f;
                Beat beat(fx, 0.035f * static_cast<float>((i + 1) / 2));
                const float a = c.angle + side * rel * c.spread;
                Jet(fx, At(c.at, a, 10.0f), a, s * Rnd(fx, 0.88f, 1.02f), s * 0.085f, ramp, {0.4f, 0.7f, 1.0f, 0.5f, 0.6f, 2}, 0.25f);
            }
            {
                Beat beat(fx, 0.09f);
                Front(fx, c.at, s * 1.02f, ramp, {0.34f, 0.65f, 1.0f, 0.7f, 0.7f, 2}, c.angle, c.spread, 0.34f);
                Throw(fx, At(c.at, c.angle, s * 0.5f), 18, Matter::Ember, ramp, {3.8f, s * 1.2f, 180.0f, c.angle, c.spread, s * 0.25f, 0.75f});
            }
            for (float rel : {-0.3f, 0.0f, 0.3f}) Decal(fx, S::Scorch, At(c.at, c.angle + rel * c.spread, s * 0.7f), s * 0.17f, Rnd(fx, 0.0f, kTau), WHITE, 2.4f, 0.55f);
            break;
        case Act::Nova: {  // Inferno: ONE great explosion, and a wide field of burnt ground (drawn from the zone) after it
            Flash(fx, c.at, s * 1.35f, ramp, 0.22f);
            Front(fx, c.at, s * 1.32f, ramp, {0.5f, 0.55f, 0.75f, 0.9f, 0.7f, 1}, 0.0f, 0.0f, 0.3f);
            needles(c.at, 16, s * 1.36f, 0.0f, kTau, 0.5f);
            // The fireball: a rolling body, billows boiling out of its sides, the white heart last to go.
            Blast(fx, c.at, s * 1.12f, ramp, {0.85f, 0.5f, 1.0f, 1.0f, 0.5f, 2}, 0.3f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 11; ++i) {
                const float a = turn + 2.4f * static_cast<float>(i);
                Beat beat(fx, 0.02f + 0.016f * static_cast<float>(i));
                Blast(fx, At(c.at, a, s * Rnd(fx, 0.5f, 0.78f)), s * Rnd(fx, 0.36f, 0.5f), ramp, {Rnd(fx, 0.55f, 0.8f), 0.5f, 1.0f, 0.4f, 0.45f, 2}, 0.25f);
            }
            {
                Beat heart(fx, 0.07f);
                Blast(fx, c.at, s * 0.62f, R::LionSun, {0.5f, 0.75f, 0.95f, 0.8f, 0.4f, 2}, 0.3f);
            }
            Throw(fx, c.at, 70, Matter::Ember, ramp, {5.0f, s * 2.2f, 430.0f, 0.0f, kTau, 14.0f, 1.3f, true});
            Motes(fx, c.at, s * 0.8f, 34, ramp, 4.6f, 170.0f);
            {
                Beat after(fx, 0.2f);  // the flames it threw over the grass stand up where they fell
                for (int i = 0; i < 12; ++i) {
                    Beat beat(fx, 0.02f * static_cast<float>(i));
                    Geyser(fx, At(c.at, turn + 1.7f * static_cast<float>(i), s * Rnd(fx, 0.45f, 1.0f)), s * Rnd(fx, 0.34f, 0.52f), ramp, 2, 0.6f, {0.6f, 0.65f, 1.0f, 0.4f, 0.7f, 2});
                }
            }
            Beat smoke(fx, 0.34f);
            for (int i = 0; i < 7; ++i) {
                Beat beat(fx, 0.05f * static_cast<float>(i));
                Cloud(fx, Around(fx, c.at, s * 0.7f), s * Rnd(fx, 0.24f, 0.38f), R::Smoke, {1.7f, 0.0f, 0.5f, 0.0f, 0.65f, 2}, {Rnd(fx, -16.0f, 16.0f), -62.0f});
            }
            break;
        }
        case Act::Tick:
            if (c.style == "patch") {  // the burning trail of the dash
                if (Chance(fx, c, 5.0f)) Jet(fx, Around(fx, c.at, s * 0.7f), -kPi * 0.5f + Rnd(fx, -0.3f, 0.3f), s * Rnd(fx, 0.9f, 1.4f), s * 0.2f, ramp, {0.4f, 0.7f, 0.95f, 0.2f, 0.7f, 1});
                if (Chance(fx, c, 5.0f)) Motes(fx, c.at, s * 0.6f, 1, ramp, 2.6f);
                break;
            }
            if (Chance(fx, c, 34.0f)) {  // half of them stand along the edge: the danger stays easy to read
                const bool rim = fx.RandomUnit() < 0.5f;
                const Vector2 p = At(c.at, Rnd(fx, 0.0f, kTau), s * (rim ? Rnd(fx, 0.86f, 0.98f) : 0.85f * std::sqrt(fx.RandomUnit())));
                const float tall = Rnd(fx, 40.0f, rim ? 62.0f : 84.0f);
                Jet(fx, p, -kPi * 0.5f + Rnd(fx, -0.25f, 0.25f), tall, tall * Rnd(fx, 0.2f, 0.27f), ramp, {Rnd(fx, 0.5f, 0.7f), 0.65f, 1.0f, 0.3f, 0.65f, 1}, 0.45f);
            }
            if (Chance(fx, c, 12.0f)) Motes(fx, Around(fx, c.at, s * 0.9f), 8.0f, 2, ramp, 3.2f, 110.0f);
            if (Chance(fx, c, 0.9f)) Cloud(fx, Around(fx, c.at, s * 0.7f), s * 0.2f, R::Smoke, {1.3f, 0.0f, 0.4f, 0.0f, 0.7f, 2}, {0.0f, -46.0f});
            break;
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Ember);
            needles(c.at, 6, 60.0f, -kPi * 0.5f, 2.4f, 0.4f);
            Motes(fx, c.at, 40.0f, 10, ramp, 3.6f, 130.0f);
            break;
        default: break;
    }
}

// ---- African Wild Dog: the pack. Low, fast, coal-red; hounds of flame run in from every side. --------------------------
void WildDog(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::HoundEmber;
    const float s = c.size;
    const auto paws = [&](Vector2 from, Vector2 to, int steps) {
        const float a = std::atan2(to.y - from.y, to.x - from.x);
        for (int i = 1; i <= steps; ++i) {
            const Vector2 p = Lerp(from, to, static_cast<float>(i) / static_cast<float>(steps + 1));
            Decal(fx, S::PawPrint, At(p, a + kPi * 0.5f, i % 2 == 0 ? 8.0f : -8.0f), 9.0f, a + kPi * 0.5f, Color{58, 24, 14, 255}, 2.4f, 0.6f);
        }
    };
    const auto hound = [&](Vector2 from, Vector2 to, float size, float seconds) {
        const float a = std::atan2(to.y - from.y, to.x - from.x), v = Distance(from, to) / seconds;
        Travel(fx, S::SoftGlow, from, size * 1.5f, a, v, 0.0f, seconds, false, RampTone(ramp, 1), VfxLayer::Under, VfxBlend::Additive, 0.5f, 1.0f);
        Travel(fx, S::FireHound, from, size, a, v, 0.0f, seconds, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 0.95f, 1.0f);
        Streak(fx, from, to, size * 0.5f, ramp, {seconds + 0.16f, 0.7f, 0.8f, 0.5f, 0.7f, 1});
    };
    switch (c.act) {
        case Act::Hit:
            Jaws(fx, c.at, c.angle, s * 1.25f * c.power, ramp, {0.24f, 0.6f, 1.0f, 0.5f, 0.6f, 2});
            Throw(fx, c.at, 7, Matter::Ember, ramp, {3.2f, 130.0f, 150.0f, c.angle, 2.2f, 4.0f, 0.55f});
            if (c.power > 1.1f) Blast(fx, c.at, s * 0.8f, ramp, {0.3f, 0.55f, 0.9f, 0.5f, 0.8f, 1}, 0.6f);
            Decal(fx, S::Scorch, c.at, s * 0.5f, Rnd(fx, 0.0f, kTau), WHITE, 1.8f, 0.45f);
            break;
        case Act::Launch:  // Pack Lunge: two hounds spring off with it
            for (float side : {-1.0f, 1.0f}) {
                const Vector2 p = At(c.at, c.angle + side * 1.9f, 38.0f);
                hound(p, At(p, c.angle - side * 0.1f, 210.0f), 21.0f, 0.24f);
            }
            Blast(fx, At(c.at, c.angle + kPi, 16.0f), 44.0f, ramp, {0.32f, 0.5f, 0.9f, 0.5f, 0.8f, 1}, 0.5f);
            Throw(fx, c.at, 10, Matter::Ember, ramp, {3.4f, 150.0f, 150.0f, c.angle + kPi, 1.4f, 6.0f, 0.7f});
            break;
        case Act::Dash:
            if (Chance(fx, c, 30.0f)) Streak(fx, At(c.at, c.angle, 26.0f), At(c.at, c.angle + kPi, 62.0f), Rnd(fx, 10.0f, 17.0f), ramp, {0.26f, 0.7f, 0.9f, 0.4f, 0.8f, 1});
            Motes(fx, c.at, 14.0f, 2, ramp, 2.6f);
            break;
        case Act::RunDown: Blast(fx, c.at, 38.0f, ramp, {0.3f, 0.6f, 1.0f, 0.5f, 0.8f, 2}, 0.6f); break;
        case Act::Land:
            Jaws(fx, c.at, c.angle, std::min(60.0f, s * 0.6f), ramp, {0.3f, 0.65f, 1.0f, 0.6f, 0.6f, 2});
            Blast(fx, c.at, s * 0.62f, ramp, {0.4f, 0.55f, 1.0f, 0.7f, 0.8f, 1}, 0.55f);
            Trace(fx, c.at, s * 0.6f, ramp, 2.4f);
            Throw(fx, c.at, 14, Matter::Ember, ramp, {3.6f, s * 1.8f, 190.0f, 0.0f, kTau, 8.0f, 0.7f});
            break;
        case Act::Bite: {  // Hamstring: a low dash past the legs, one long burning cut
            const float a = std::atan2(c.at.y - c.from.y, c.at.x - c.from.x);
            hound(c.from, At(c.at, a, 40.0f), 20.0f, 0.16f);
            Beat beat(fx, 0.08f);
            Claws(fx, At(c.at, a + kPi * 0.5f, s * 1.1f), a - kPi * 0.5f, 1.9f, s * 1.9f, ramp, 2, false, {0.34f, 0.7f, 1.0f, 0.7f, 0.6f, 2}, 0.6f);
            Jaws(fx, c.at, a, s * 1.1f, ramp, {0.26f, 0.6f, 1.0f, 0.5f, 0.6f, 2});
            Throw(fx, c.at, 14, Matter::Ember, ramp, {3.4f, 170.0f, 120.0f, a, 1.6f, 6.0f, 0.7f});
            Decal(fx, S::Scorch, c.at, s * 1.1f, a, WHITE, 2.4f, 0.55f);
            break;
        }
        case Act::Buff:  // Rally Howl: the howl goes up in coals, the pack answers from all round
            Swirl(fx, c.at, s * 0.95f, ramp, {0.7f, 0.6f, 0.85f, 0.6f, 0.7f, 1}, 0.55f, 3, 0.35f);
            for (int i = 0; i < 3; ++i) {
                const float a = kTau * static_cast<float>(i) / 3.0f + 0.5f;
                Beat beat(fx, 0.1f + 0.08f * static_cast<float>(i));
                const Vector2 out = At(c.at, a, s * 1.9f);
                hound(out, At(c.at, a + 0.5f, s * 0.55f), 22.0f, 0.3f);
                paws(out, c.at, 4);
            }
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.13f * static_cast<float>(w));
                Breath(fx, At(c.at, -kPi * 0.5f, 12.0f), -kPi * 0.5f, 0.75f, s * (0.8f + 0.2f * static_cast<float>(w)), ramp, {0.4f, 0.7f, 0.55f, 0.3f, 0.8f, 2});
                Motes(fx, c.at, s * 0.5f, 9, ramp, 3.4f, 130.0f);
            }
            break;
        case Act::Gather:
            Gather(fx, c.at, 80.0f, ramp, Matter::Ember);
            for (int i = 0; i < 4; ++i) {
                const float a = kTau * static_cast<float>(i) / 4.0f + 0.4f;
                hound(At(c.at, a, 120.0f), At(c.at, a + 0.9f, 60.0f), 20.0f, 0.32f);
            }
            break;
        case Act::Chain: {  // Pack Blitz: a hound for every leg; the whole pack on the last one
            hound(c.from, c.at, 32.0f, 0.16f);
            paws(c.from, c.at, 5);
            {
                Beat beat(fx, 0.15f);
                const float a = std::atan2(c.at.y - c.from.y, c.at.x - c.from.x);
                Jaws(fx, c.at, a, 46.0f, ramp, {0.32f, 0.65f, 1.0f, 0.7f, 0.6f, 2});
                Blast(fx, c.at, 54.0f, ramp, {0.36f, 0.6f, 1.0f, 0.7f, 0.85f, 1}, 0.6f);
                Throw(fx, c.at, 12, Matter::Ember, ramp, {3.6f, 190.0f, 200.0f, a, 3.0f, 6.0f, 0.7f});
                Decal(fx, S::Scorch, c.at, 40.0f, Rnd(fx, 0.0f, kTau), WHITE, 2.8f, 0.65f);
                fx.Shake(0.05f);
                fx.Sound("beast/bite", c.at, 3, 0.6f, 0.0f);
                fx.Sound("fire/flame_shot_hit", c.at, 2, 0.5f, 0.0f);
            }
            if (!c.last) break;
            Beat beat(fx, 0.26f);
            for (int i = 0; i < 6; ++i) {
                const float a = kTau * static_cast<float>(i) / 6.0f + Rnd(fx, -0.2f, 0.2f);
                Beat run(fx, 0.03f * static_cast<float>(i));
                const Vector2 out = At(c.at, a, 170.0f);
                hound(out, At(c.at, a, 18.0f), 30.0f, 0.22f);
                paws(out, c.at, 3);
            }
            Beat crash(fx, 0.24f);
            Flash(fx, c.at, 170.0f, ramp, 0.22f);
            Trace(fx, c.at, 135.0f, ramp, 4.4f);
            Blast(fx, c.at, 125.0f, ramp, {0.55f, 0.6f, 1.0f, 1.0f, 0.85f, 2}, 0.65f);
            Front(fx, c.at, 165.0f, ramp, {0.45f, 0.6f, 0.9f, 0.6f, 0.7f, 1}, 0.0f, 0.0f, 0.42f);
            Throw(fx, c.at, 40, Matter::Ember, ramp, {4.2f, 270.0f, 330.0f, 0.0f, kTau, 10.0f, 0.95f, true});
            Motes(fx, c.at, 80.0f, 18, ramp, 4.0f, 150.0f);
            fx.Shake(0.24f);
            fx.Sound("beast/howl", c.at, 5, 0.8f, 0.0f);
            fx.Sound("fire/inferno_burst", c.at, 5, 0.9f, 0.0f);
            for (int i = 0; i < 5; ++i) {
                Beat late(fx, 0.08f + 0.06f * static_cast<float>(i));
                const Vector2 p = At(c.at, 2.4f * static_cast<float>(i), Rnd(fx, 55.0f, 105.0f));
                Geyser(fx, p, Rnd(fx, 70.0f, 105.0f), ramp, 2, 0.7f, {0.42f, 0.7f, 1.0f, 0.6f, 0.7f, 2});
                Motes(fx, p, 14.0f, 5, ramp, 3.2f);
            }
            Beat smoke(fx, 0.3f);
            for (int i = 0; i < 4; ++i) Cloud(fx, Around(fx, c.at, 70.0f), Rnd(fx, 48.0f, 72.0f), R::Smoke, {1.2f, 0.0f, 0.5f, 0.0f, 0.7f, 2}, {Rnd(fx, -14.0f, 14.0f), -42.0f});
            break;
        }
        default: break;
    }
}

// ---- Bengal Tiger: explosive pounces; every claw leaves the air and the ground burning in stripes. ----------------------
void Tiger(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::TigerFlame;
    const float s = c.size;
    const Color sear{44, 18, 10, 255};
    // Claws tear through, and a moment later the wound in the air catches fire.
    const auto rake = [&](Vector2 pivot, float a, float spread, float reach, bool mirror, float life) {
        Claws(fx, pivot, a, spread, reach, ramp, 3, mirror, {life, 0.65f, 1.0f, 0.8f, 0.6f, 2}, 0.62f);
        Decal(fx, S::StripeScorch, At(pivot, a, reach * 0.72f), reach * 0.36f, a, WHITE, 2.6f, 0.7f);
        for (int i = 0; i < 5; ++i) {
            const float rel = static_cast<float>(i) / 4.0f - 0.5f;
            Beat beat(fx, 0.05f + 0.025f * static_cast<float>(mirror ? 4 - i : i));
            const Vector2 p = At(pivot, a + rel * spread * 0.85f, reach * 0.8f);
            Jet(fx, p, a + rel * spread * 0.6f, reach * Rnd(fx, 0.34f, 0.5f), reach * 0.09f, ramp, {life * 0.95f, 0.7f, 0.95f, 0.4f, 0.75f, 2}, 0.3f);
            Motes(fx, p, 6.0f, 2, ramp, 2.8f);
        }
    };
    switch (c.act) {
        case Act::Hit: {
            const float r = s * 1.9f * c.power;
            Claws(fx, At(c.at, c.angle, -r * 0.72f), c.angle, 1.5f, r, ramp, 3, fx.RandomUnit() < 0.5f, {0.28f, 0.65f, 1.0f, 0.6f, 0.55f, 2}, 0.6f);
            Throw(fx, c.at, 7, Matter::Ember, ramp, {3.6f, 150.0f, 170.0f, c.angle, 2.0f, 4.0f, 0.6f});
            Decal(fx, S::ClawMarks, c.at, r * 0.45f, c.angle + 0.6f, sear, 1.8f, 0.6f);
            break;
        }
        case Act::Launch:  // fire kicks out from under its hind legs
            Trace(fx, c.at, 46.0f, ramp, 1.8f);
            Blast(fx, At(c.at, c.angle + kPi, 22.0f), 62.0f, ramp, {0.36f, 0.6f, 1.0f, 0.8f, 0.8f, 1}, 0.6f);
            for (int i = 0; i < 3; ++i) Jet(fx, c.at, c.angle + kPi + (static_cast<float>(i) - 1.0f) * 0.5f, Rnd(fx, 80.0f, 115.0f), 17.0f, ramp, {0.34f, 0.7f, 0.95f, 0.4f, 0.7f, 1});
            Throw(fx, c.at, 12, Matter::Ember, ramp, {3.8f, 180.0f, 190.0f, c.angle + kPi, 1.5f, 8.0f, 0.8f});
            break;
        case Act::Dash:  // four burning paw trails through the air
            for (float side : {-1.0f, 1.0f}) {
                if (Chance(fx, c, 26.0f)) {
                    const Vector2 p = At(c.at, c.angle + kPi * 0.5f, side * Rnd(fx, 8.0f, 22.0f));
                    Streak(fx, At(p, c.angle, 20.0f), At(p, c.angle + kPi, Rnd(fx, 60.0f, 95.0f)), Rnd(fx, 7.0f, 12.0f), ramp, {0.3f, 0.7f, 1.0f, 0.5f, 0.6f, 1});
                }
            }
            Motes(fx, c.at, 16.0f, 2, ramp, 3.4f);
            break;
        case Act::Land:  // both paws at once: a burning cross branded into the ground
            Trace(fx, c.at, s * 0.8f, ramp, 3.0f);
            Flash(fx, c.at, s * 1.0f, ramp, 0.18f);
            Blast(fx, c.at, s * 0.78f, ramp, {0.42f, 0.6f, 0.95f, 0.9f, 0.85f, 1}, 0.6f);
            for (float side : {-1.0f, 1.0f}) Claws(fx, At(c.at, c.angle + side * 0.8f, -s * 0.75f), c.angle + side * 0.8f, 1.35f, s * 1.45f, ramp, 3, side < 0.0f, {0.42f, 0.65f, 1.0f, 0.7f, 0.6f, 2}, 0.55f);
            Throw(fx, c.at, 24, Matter::Ember, ramp, {4.0f, s * 2.4f, 250.0f, 0.0f, kTau, 8.0f, 0.8f});
            break;
        case Act::Cone:
            if (!c.ult) {  // Rending Swipe: one enormous rake across the whole fan
                rake(c.at, c.angle, c.spread, s, fx.RandomUnit() < 0.5f, 0.46f);
                Throw(fx, At(c.at, c.angle, s * 0.6f), 18, Matter::Ember, ramp, {3.8f, s * 1.3f, 170.0f, c.angle, c.spread, s * 0.3f, 0.7f});
                break;
            }
            // Infernal Maul: the fire tiger rears up and brings both burning paws down; the fan is torn open.
            Travel(fx, S::SoftGlow, At(c.at, c.angle, s * 0.2f), s * 0.4f, c.angle, s * 2.2f, 3.4f, 0.6f, false, RampTone(ramp, 1), VfxLayer::Over, VfxBlend::Additive, 0.5f, 1.3f);
            Travel(fx, S::TigerSpirit, At(c.at, c.angle, s * 0.2f), s * 0.32f, c.angle, s * 2.2f, 3.4f, 0.7f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.95f, 1.22f);
            for (int i = 0; i < 5; ++i) {  // the whole fan is burnt black
                Beat beat(fx, 0.03f * static_cast<float>(i));
                const float far = i < 2 ? 0.36f : 0.72f, rel = i < 2 ? static_cast<float>(i) - 0.5f : (static_cast<float>(i) - 3.0f) * 0.66f;
                Trace(fx, At(c.at, c.angle + rel * c.spread * 0.5f, s * far), s * (i < 2 ? 0.24f : 0.3f), ramp, Rnd(fx, 4.2f, 5.0f));
            }
            rake(At(c.at, c.angle + kPi * 0.5f, s * 0.12f), c.angle, c.spread * 0.95f, s * 0.98f, false, 0.55f);
            {
                Beat second(fx, 0.12f);
                rake(At(c.at, c.angle + kPi * 0.5f, -s * 0.12f), c.angle, c.spread * 0.95f, s * 0.86f, true, 0.6f);
                Front(fx, c.at, s * 1.05f, ramp, {0.4f, 0.65f, 0.9f, 0.7f, 0.7f, 1}, c.angle, c.spread, 0.4f);
                fx.Shake(0.16f);
            }
            for (int i = 0; i < 9; ++i) {  // the stripes go up in flame, one after another, away from the tiger
                const float rel = std::fmod(static_cast<float>(i) * 0.618f + 0.2f, 1.0f) - 0.5f, far = 0.32f + 0.6f * static_cast<float>(i) / 8.0f;
                Beat beat(fx, 0.16f + 0.045f * static_cast<float>(i));
                const Vector2 p = At(c.at, c.angle + rel * c.spread * 0.85f, s * far);
                Geyser(fx, p, s * Rnd(fx, 0.3f, 0.42f), ramp, 3, 0.8f, {0.48f, 0.7f, 1.0f, 0.7f, 0.75f, 2});
                Decal(fx, S::StripeScorch, p, s * 0.13f, c.angle, WHITE, 3.4f, 0.75f);
                Throw(fx, p, 6, Matter::Ember, ramp, {4.0f, 130.0f, 260.0f, c.angle, 3.0f, 6.0f, 0.8f});
            }
            Throw(fx, At(c.at, c.angle, s * 0.4f), 34, Matter::Ember, ramp, {4.6f, s * 1.3f, 340.0f, c.angle, c.spread, s * 0.2f, 1.0f, true});
            {
                Beat smoke(fx, 0.4f);
                for (int i = 0; i < 4; ++i) Cloud(fx, At(c.at, c.angle + Rnd(fx, -0.4f, 0.4f) * c.spread, s * Rnd(fx, 0.4f, 0.85f)), s * Rnd(fx, 0.17f, 0.25f), R::Smoke, {1.3f, 0.0f, 0.5f, 0.0f, 0.7f, 2}, {0.0f, -40.0f});
            }
            break;
        case Act::Pulse: {  // Tiger Roar: hot breath bursts out in ragged tongues; no ring, a roar has gaps
            Travel(fx, S::SoftGlow, Add(c.at, {0.0f, -34.0f}), 72.0f, -kPi * 0.5f, 60.0f, 1.0f, 0.6f, false, RampTone(ramp, 1), VfxLayer::Over, VfxBlend::Additive, 0.5f, 1.3f);
            Travel(fx, S::TigerSpirit, Add(c.at, {0.0f, -34.0f}), 58.0f, -kPi * 0.5f, 60.0f, 1.0f, 0.75f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.95f, 1.25f);
            Blast(fx, c.at, s * 0.6f, ramp, {0.36f, 0.55f, 0.9f, 0.8f, 0.9f, 1}, 0.7f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 9; ++i) {
                const float a = turn + kTau * static_cast<float>(i) / 9.0f + Rnd(fx, -0.18f, 0.18f);
                Beat beat(fx, 0.02f * static_cast<float>(i % 3));
                Jet(fx, At(c.at, a, 24.0f), a, s * Rnd(fx, 0.6f, 0.95f), s * Rnd(fx, 0.09f, 0.14f), ramp, {Rnd(fx, 0.4f, 0.55f), 0.65f, 0.95f, 0.4f, 0.8f, 1}, 0.25f);
                Decal(fx, S::StripeScorch, At(c.at, a, s * 0.62f), s * 0.11f, a, WHITE, 2.2f, 0.6f);
            }
            for (int w = 0; w < 2; ++w) {
                Beat beat(fx, 0.1f * static_cast<float>(w));
                Front(fx, c.at, s * (0.8f + 0.22f * static_cast<float>(w)), ramp, {0.42f, 0.45f, 0.55f, 0.3f, 0.9f, 1}, 0.0f, 0.0f, 0.3f);
            }
            Throw(fx, c.at, 24, Matter::Ember, ramp, {3.8f, s * 1.5f, 180.0f, 0.0f, kTau, 20.0f, 0.7f});
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 92.0f, ramp, Matter::Ember);
            Travel(fx, S::TigerSpirit, Add(c.at, {0.0f, -40.0f}), 46.0f, -kPi * 0.5f, 50.0f, 1.0f, 0.5f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.8f, 1.3f);
            Geyser(fx, c.at, 74.0f, ramp, 3, 1.5f, {0.4f, 0.7f, 0.9f, 0.6f, 0.7f, 1});
            break;
        default: break;
    }
}

// ---- Lion: the sun. Slow, broad, golden waves and beams from above; a mane of light instead of a flame. -----------------
void Lion(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::LionSun;
    const float s = c.size;
    const Color gold = RampTone(ramp, 1);
    // The mane: long soft locks of light standing out all round.
    const auto mane = [&](Vector2 at, float r, int locks, float life, int layer) {
        const float turn = Rnd(fx, 0.0f, kTau);
        for (int i = 0; i < locks; ++i) {
            const float a = turn + kTau * static_cast<float>(i) / static_cast<float>(locks);
            Beat beat(fx, 0.012f * static_cast<float>(i % 4));
            Jet(fx, At(at, a, r * 0.2f), a + (i % 2 == 0 ? 0.12f : -0.12f), r * (i % 2 == 0 ? 0.98f : 0.74f), r * 0.16f, ramp, {life * Rnd(fx, 0.85f, 1.1f), 0.7f, 0.9f, 0.4f, 0.35f, layer}, 0.35f);
        }
    };
    const auto beam = [&](Vector2 at, float size, float power) {  // sunlight coming down like a weight
        Jet(fx, Add(at, {Rnd(fx, 40.0f, 90.0f), -330.0f}), kPi * 0.5f + 0.18f, 345.0f, size * 0.36f, ramp, {0.34f, 0.95f, 0.85f, 0.9f, 0.15f, 3}, 0.75f);
        Flash(fx, at, size * 1.3f, ramp, 0.2f);
        Blast(fx, at, size * 0.85f, ramp, {0.42f, 0.65f, 1.0f, 0.9f, 0.6f, 2}, 0.5f);
        Decal(fx, S::Scorch, at, size * 0.7f, Rnd(fx, 0.0f, kTau), WHITE, 2.8f, 0.65f);
        Throw(fx, at, 8, Matter::Ember, ramp, {4.0f, size * 3.2f, 230.0f * power, 0.0f, kTau, 5.0f, 0.8f});
        Motes(fx, at, size * 0.5f, 4, ramp, 3.6f, 110.0f);
    };
    switch (c.act) {
        case Act::Hit:
            Mark(fx, S::ManeFlare, c.at, s * 0.95f * c.power, c.angle, WHITE, 0.4f, VfxLayer::Under, 1.4f);
            Front(fx, At(c.at, c.angle, -s * 0.5f), s * 1.7f * c.power, ramp, {0.3f, 0.6f, 1.0f, 0.7f, 0.4f, 2}, c.angle, 1.7f, 0.6f);
            Throw(fx, c.at, 6, Matter::Ember, ramp, {3.8f, 130.0f, 180.0f, c.angle, 2.4f, 4.0f, 0.7f});
            break;
        case Act::Launch:
            mane(c.at, 78.0f, 10, 0.36f, 1);
            Front(fx, c.at, 88.0f, ramp, {0.34f, 0.5f, 0.8f, 0.5f, 0.5f, 1}, c.angle + kPi, 2.2f, 0.5f);
            Throw(fx, c.at, 10, Matter::Ember, ramp, {4.0f, 160.0f, 170.0f, c.angle + kPi, 1.6f, 8.0f, 0.8f});
            break;
        case Act::Dash:  // Royal Charge: a broad golden wake
            if (Chance(fx, c, 26.0f)) Streak(fx, At(c.at, c.angle, 34.0f), At(c.at, c.angle + kPi, 92.0f), Rnd(fx, 24.0f, 34.0f), ramp, {0.34f, 0.7f, 0.8f, 0.6f, 0.4f, 1});
            if (Chance(fx, c, 26.0f)) Throw(fx, c.at, 1, Matter::Ember, ramp, {3.6f, 90.0f, 160.0f, c.angle + kPi, 2.0f, 12.0f, 0.7f});
            Motes(fx, c.at, 20.0f, 1, ramp, 3.4f);
            break;
        case Act::RunDown:
            Front(fx, At(c.at, c.angle, -20.0f), 72.0f, ramp, {0.34f, 0.6f, 1.0f, 0.7f, 0.4f, 2}, c.angle, 2.0f, 0.55f);
            break;
        case Act::Land:
            Trace(fx, c.at, s * 0.7f, ramp, 2.6f);
            Blast(fx, c.at, s * 0.6f, ramp, {0.42f, 0.6f, 1.0f, 0.9f, 0.4f, 1}, 0.4f);
            Front(fx, c.at, s * 1.0f, ramp, {0.45f, 0.55f, 0.9f, 0.7f, 0.4f, 1}, 0.0f, 0.0f, 0.5f);
            Throw(fx, c.at, 12, Matter::Ember, ramp, {4.0f, s * 1.9f, 230.0f, 0.0f, kTau, 8.0f, 0.8f});
            break;
        case Act::Cone:  // Sun Roar: three heavy waves of sunlight, each wider than the last
            Travel(fx, S::SunLion, At(c.at, c.angle, s * 0.12f), s * 0.2f, c.angle, s * 2.0f, 3.4f, 0.6f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.9f, 1.4f);
            Breath(fx, c.at, c.angle, c.spread, s, ramp, {0.6f, 0.6f, 0.75f, 0.9f, 0.35f, 1});
            for (int w = 0; w < 3; ++w) {
                Beat beat(fx, 0.1f * static_cast<float>(w));
                const float far = s * (0.74f + 0.15f * static_cast<float>(w));
                Front(fx, c.at, far, ramp, {0.42f, 0.65f, 1.0f, 0.8f, 0.35f, 2}, c.angle, c.spread * (0.75f + 0.12f * static_cast<float>(w)), 0.55f - 0.08f * static_cast<float>(w));
                Throw(fx, At(c.at, c.angle, far * 0.5f), 9, Matter::Ember, ramp, {4.0f, s * 1.2f, 150.0f, c.angle, c.spread, s * 0.2f, 0.8f});
                fx.Shake(0.04f);
            }
            for (float rel : {-0.32f, 0.0f, 0.32f}) Decal(fx, S::Scorch, At(c.at, c.angle + rel * c.spread, s * 0.7f), s * 0.17f, Rnd(fx, 0.0f, kTau), WHITE, 2.2f, 0.5f);
            break;
        case Act::Buff:  // Lion's Guard: the mane blazes up behind it and closes into a shell of sunlight
            mane(c.at, s * 1.15f, 14, 0.8f, 1);
            Dome(fx, c.at, s * 0.82f, ramp, {0.85f, 0.75f, 0.55f, 0.7f, 0.3f, 2});
            Mark(fx, S::ManeFlare, c.at, s * 0.8f, Rnd(fx, 0.0f, kTau), WHITE, 0.8f, VfxLayer::Under, 1.25f);
            Motes(fx, c.at, s * 0.6f, 18, ramp, 3.8f, 70.0f);
            break;
        case Act::Nova: {  // Pride Sunfall: the lion becomes a small sun; its beams fall one after another
            Travel(fx, S::SoftGlow, Add(c.at, {0.0f, -s * 0.22f}), s * 0.62f, -kPi * 0.5f, 46.0f, 1.0f, 0.95f, false, gold, VfxLayer::Over, VfxBlend::Additive, 0.4f, 1.2f);
            Travel(fx, S::SunLion, Add(c.at, {0.0f, -s * 0.22f}), s * 0.4f, -kPi * 0.5f, 46.0f, 1.0f, 1.05f, false, WHITE, VfxLayer::Top, VfxBlend::Alpha, 0.95f, 1.15f);
            mane(c.at, s * 0.85f, 18, 0.75f, 1);
            Front(fx, c.at, s * 0.95f, ramp, {0.5f, 0.6f, 0.95f, 1.0f, 0.3f, 1}, 0.0f, 0.0f, 0.55f);
            Throw(fx, c.at, 30, Matter::Ember, ramp, {4.6f, s * 1.3f, 330.0f, 0.0f, kTau, 14.0f, 1.0f, true});
            Motes(fx, c.at, s * 0.5f, 22, ramp, 4.4f, 160.0f);
            fx.Shake(0.24f);
            fx.Sound("beast/roar", c.at, 5, 0.9f, 0.0f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 12; ++i) {
                Beat beat(fx, 0.14f + 0.055f * static_cast<float>(i));
                const Vector2 p = At(c.at, turn + 2.4f * static_cast<float>(i), s * (0.34f + 0.58f * std::sqrt(static_cast<float>(i) / 11.0f)));
                beam(p, s * 0.19f, 1.0f);
                fx.Shake(0.03f);
                if (i % 3 == 0) fx.Sound("fire/flame_shot_hit", p, 2, 0.5f, 0.0f);
            }
            Beat last(fx, 0.88f);  // the last wave of the day
            Front(fx, c.at, s * 1.08f, ramp, {0.6f, 0.55f, 0.9f, 0.9f, 0.3f, 1}, 0.0f, 0.0f, 0.42f);
            Blast(fx, c.at, s * 0.55f, ramp, {0.55f, 0.6f, 0.95f, 1.0f, 0.4f, 2}, 0.5f);
            Motes(fx, c.at, s * 0.8f, 34, ramp, 4.2f, 110.0f);
            fx.Shake(0.14f);
            fx.Sound("fire/inferno_burst", c.at, 5, 0.9f, 0.0f);
            break;
        }
        case Act::Gather:
            Gather(fx, c.at, 100.0f, ramp, Matter::Ember);
            mane(c.at, 86.0f, 12, 0.42f, 1);
            break;
        default: break;
    }
}

// ---- Fire Salamander: it spits. Sticky globs, streams of heat out of the mouth, ground that goes on smouldering. --------
void Salamander(EffectsSystem& fx, const Cue& c) {
    constexpr R ramp = R::MoltenSkin;
    const float s = c.size;
    const auto spatter = [&](Vector2 at, float size, int drops) {
        Blast(fx, at, size, ramp, {0.38f, 0.45f, 1.0f, 0.6f, 0.3f, 1}, 0.8f);  // round lobes: a splat, not a flame
        Throw(fx, at, drops, Matter::Slime, ramp, {size * 0.12f, size * 3.0f, 190.0f, 0.0f, kTau, 3.0f, 0.7f});
        Decal(fx, S::Scorch, at, size * 0.8f, Rnd(fx, 0.0f, kTau), Color{120, 46, 30, 255}, 2.4f, 0.6f);
    };
    const auto pillar = [&](Vector2 at, float height, float scorch) {
        Geyser(fx, at, height, ramp, 3, 0.55f, {0.55f, 0.65f, 1.0f, 0.8f, 0.7f, 2});
        Blast(fx, at, height * 0.42f, ramp, {0.4f, 0.55f, 1.0f, 0.5f, 0.6f, 1}, 0.6f);
        Throw(fx, at, 5, Matter::Ember, ramp, {4.0f, 90.0f, 320.0f, 0.0f, kTau, 5.0f, 0.9f});
        if (scorch > 0.0f) Decal(fx, S::Scorch, at, height * 0.38f, Rnd(fx, 0.0f, kTau), WHITE, scorch, 0.75f);
    };
    switch (c.act) {
        case Act::Hit:
            spatter(c.at, s * 0.8f * c.power, 8);
            Haze(fx, c.at, s, 2, R::Smoke, 0.35f);
            break;
        case Act::Shot:
            Breath(fx, c.at, c.angle, 0.7f, 34.0f, ramp, {0.2f, 0.7f, 0.9f, 0.3f, 0.6f, 2});
            break;
        case Act::Cast:  // Magma Glob and Ember Spray leave on a gush of heat
            Breath(fx, c.at, c.angle, 0.9f, 92.0f, ramp, {0.32f, 0.65f, 1.0f, 0.6f, 0.65f, 2});
            Streak(fx, c.at, At(c.at, c.angle, 100.0f), 14.0f, ramp, {0.28f, 0.7f, 0.9f, 0.4f, 0.6f, 2});
            Throw(fx, c.at, 10, Matter::Slime, ramp, {3.6f, 210.0f, 100.0f, c.angle, 0.9f, 4.0f, 0.55f});
            break;
        case Act::Buff:  // Molten Regrowth: the skin melts and closes again, heat runs round the body
            Swirl(fx, c.at, s * 0.95f, ramp, {0.9f, 0.6f, 0.9f, 0.6f, 0.5f, 1}, 0.8f, 2, 0.3f);
            for (int i = 0; i < 6; ++i) {
                Beat beat(fx, 0.09f * static_cast<float>(i));
                Geyser(fx, Around(fx, c.at, s * 0.55f, 0.3f), s * Rnd(fx, 0.45f, 0.65f), ramp, 1, 0.0f, {0.5f, 0.7f, 0.9f, 0.3f, 0.6f, 2});
                Motes(fx, c.at, s * 0.45f, 4, ramp, 3.2f, 110.0f);
            }
            Decal(fx, S::Scorch, c.at, s * 0.9f, Rnd(fx, 0.0f, kTau), Color{120, 50, 26, 255}, 2.2f, 0.5f);
            break;
        case Act::Zone: {  // Firestorm: the flame spirit bursts out, pillars run outwards on a spiral
            Travel(fx, S::SalamanderSpirit, c.at, s * 0.62f, Rnd(fx, 0.0f, kTau), 40.0f, 1.0f, 0.7f, true, WHITE, VfxLayer::Over, VfxBlend::Alpha, 1.0f, 1.12f);
            Flash(fx, c.at, s * 0.95f, ramp, 0.2f);
            Blast(fx, c.at, s * 0.72f, ramp, {0.55f, 0.6f, 1.0f, 1.0f, 0.75f, 1}, 0.7f);
            Front(fx, c.at, s * 1.02f, ramp, {0.46f, 0.55f, 0.85f, 0.8f, 0.7f, 1}, 0.0f, 0.0f, 0.4f);
            Throw(fx, c.at, 36, Matter::Ember, ramp, {4.4f, s * 1.7f, 330.0f, 0.0f, kTau, 10.0f, 1.0f, true});
            Throw(fx, c.at, 14, Matter::Slime, ramp, {6.0f, s * 1.1f, 310.0f, 0.0f, kTau, 12.0f, 1.2f});
            fx.Shake(0.22f);
            fx.Sound("fire/inferno_burst", c.at, 5, 0.9f, 0.1f);
            fx.Sound("fire/fireball_explode", c.at, 4, 0.7f, 0.1f);
            const float turn = Rnd(fx, 0.0f, kTau);
            for (int i = 0; i < 11; ++i) {
                Beat beat(fx, 0.08f + 0.055f * static_cast<float>(i));
                const Vector2 p = At(c.at, turn + 2.4f * static_cast<float>(i), s * (0.2f + 0.68f * std::sqrt(static_cast<float>(i) / 10.0f)));
                pillar(p, s * Rnd(fx, 0.44f, 0.6f), c.time);
                fx.Shake(0.03f);
                fx.Sound("fire/flame_shot_hit", p, 2, 0.45f, 0.0f);
            }
            Beat smoke(fx, 0.4f);
            for (int i = 0; i < 4; ++i) Cloud(fx, Around(fx, c.at, s * 0.6f), s * Rnd(fx, 0.2f, 0.3f), R::Smoke, {1.4f, 0.0f, 0.45f, 0.0f, 0.7f, 2}, {Rnd(fx, -16.0f, 16.0f), -46.0f});
            break;
        }
        case Act::Fly:  // it drips and smokes as it goes
            if (Chance(fx, c, 26.0f)) Throw(fx, c.at, 1, Matter::Slime, ramp, {3.4f, 30.0f, 40.0f, c.angle + kPi, 1.6f, s * 0.4f, 0.55f});
            if (Chance(fx, c, 9.0f)) Cloud(fx, At(c.at, c.angle + kPi, s), s * 0.9f, R::Smoke, {0.7f, 0.0f, 0.35f, 0.0f, 0.6f, 1}, {0.0f, -26.0f});
            break;
        case Act::Land:  // Magma Glob bursts: one fat splat and what it spits on
            Flash(fx, c.at, s * 0.9f, ramp, 0.16f);
            spatter(c.at, s * 0.8f, 26);
            Front(fx, c.at, s * 1.05f, ramp, {0.4f, 0.5f, 0.9f, 0.6f, 0.45f, 1}, 0.0f, 0.0f, 0.4f);
            Trace(fx, c.at, s * 0.8f, ramp, 2.8f);
            for (int i = 0; i < 5; ++i) {
                Beat beat(fx, 0.14f + 0.03f * static_cast<float>(i));
                spatter(At(c.at, kTau * static_cast<float>(i) / 5.0f + Rnd(fx, -0.3f, 0.3f), s * Rnd(fx, 0.65f, 1.0f)), s * 0.2f, 4);
            }
            break;
        case Act::Tick:  // the ground goes on burning: licks and pillars
            if (Chance(fx, c, 20.0f)) Geyser(fx, Around(fx, c.at, s * 0.92f), s * Rnd(fx, 0.16f, 0.27f), ramp, 1, 0.0f, {0.5f, 0.65f, 0.95f, 0.35f, 0.65f, 2});
            if (Chance(fx, c, 16.0f)) Motes(fx, Around(fx, c.at, s * 0.9f), 8.0f, 2, ramp, 3.4f, 110.0f);
            if (Chance(fx, c, 1.5f)) pillar(Around(fx, c.at, s * 0.85f, 0.2f), s * 0.4f, 0.0f);
            if (Chance(fx, c, 1.2f)) Cloud(fx, Around(fx, c.at, s * 0.8f), s * 0.2f, R::Smoke, {1.4f, 0.0f, 0.4f, 0.0f, 0.7f, 2}, {0.0f, -46.0f});
            break;
        case Act::Gather:
            Gather(fx, c.at, 84.0f, ramp, Matter::Ember);
            for (int i = 0; i < 3; ++i) Geyser(fx, Around(fx, c.at, 44.0f), 62.0f, ramp, 1, 0.0f, {0.42f, 0.7f, 0.9f, 0.4f, 0.7f, 1});
            break;
        default: break;
    }
}

}  // namespace elymon::vfx::art
