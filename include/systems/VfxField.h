#pragma once

#include <cstdint>

#include "raylib.h"

namespace elymon {

// VFX Overhaul (2026-12-22): the two big building blocks every skill can use next to particles.
//  * VfxField: a body of energy (blast, pressure front, breath, claw arc, plume...) drawn by one shader from noise,
//    in four flat tones of a colour ramp, torn apart as it ages (render/FieldRenderer).
//  * VfxBreak: the real ground breaking into plates with walls, shadows and a crater (render/ScarRenderer), the look
//    of Starfall Nova made available to everyone.
// Pictures only: gameplay never reads them. Pooled and capped in EffectsSystem, scaled by VFX Quality.

enum class FieldShape : std::uint8_t {
    Blast,   // an explosion: grows fast, hollows out, falls apart. a = spiky edge, b = lumpiness
    Front,   // a torn pressure front running outwards. a = thickness, b = start radius, c = half arc / pi (0 = all round)
    Breath,  // matter blown from the origin along +X. a = half angle / pi, b = how much it holds together
    Claw,    // crescent slashes round a pivot, swept from one side to the other. a = half arc / pi, b = thickness, c = gashes / 8
    Streak,  // a tapering trail, head at +X. b = raggedness
    Plume,   // a jet from its foot along +X, widening. a = width at the foot, b = raggedness
    Rays,    // an impact star of uneven rays. a = rays / 32, b = ray width
    Swirl,   // spiral arms turning. a = twist, b = arms / 8, c = hole in the middle
    Cloud,   // slow smoke, mist or dust. b = lumpiness
    Stain,   // a mark on ground that stays whole: one soft tone, still. a = ragged, b = 0 charred .. 1 pale, c = grain
    Comet,   // the body of a projectile: round head at +X, tail burning off behind it. a = tail length
    Dome,    // a shell of energy seen from above: bright rim, thin inside
    Lava,    // lava: black crust in plates, fire in the cracks (owner's picture, 2026-12-23); only for the Magma Mythicals. a = part of its life it spreads, b = part it cools, c = size / 600
    Ice,     // a sheet of ice: great slabs, white cracks, a rim of rime; only for Frostwing's Glacial Dominion (owner, 2026-12-24). a = part of its life it spreads, b = part it breaks up, c = size / 1200
};

// Four tones each: dark rim, body, bright, core. One ramp per pet, so two pets of an element never share a fire.
enum class VfxRamp : std::uint8_t {
    // Fire
    FoxFire, HoundEmber, TigerFlame, LionSun, MoltenSkin,
    // Ice
    OwlFrost, FoxSnow, BearGlacier, LeopardSilver, Aurora,
    // Water
    OtterBubble, TurtleSea, CrocMurk, OctoInk, CrabDeep,
    // Earth
    BoarMud, RhinoStone, ElephantSand, PangolinOre, DilloClay,
    // Lightning
    CheetahVolt, JaguarStorm, EagleGold, EelPlasma, FalconCyan,
    // Poison
    CobraViolet, ScorpionSting, TarantulaLime, FrogAzure, KomodoRot,
    // Mythical Pets, three to an element: Magma, Glacial, Tidal, Thunder, Quake, Venom
    PhoenixGold, ChimeraMagma, CerberusBlood,
    YetiAvalanche, QilinCrystal, WyrmStorm,
    LeviathanDeep, KrakenAbyss, HippoSurf,
    ThunderbirdAmber, RaijuFlare, PegasusSilver,
    BehemothDust, TurtleMoss, GargoyleGranite,
    HydraAcid, BasiliskGaze, ManticorePlague,
    // Weapons: the seven ElemenStaff elements in the owner's colours, the Warhammer's gold
    StaffNature, StaffFire, StaffIce, StaffWater, StaffEarth, StaffVolt, StaffPoison, HammerGold,
    // Biome bosses: Sub-Boss and Main Boss of each biome (Verdant, Tundra, Shadow, Dunes, Coast, Inferno)
    BossBriar, BossTreant, BossRime, BossFrostwing, BossDusk, BossSpore, BossSandscar, BossColossus, BossReef, BossKraken, BossCinder, BossDragon,
    // Celestials, in the order of their biomes
    CelVerdant, CelGlacial, CelShadow, CelSolar, CelTidal, CelMagma,
    // Shared matter
    Smoke, Steam, Dust, Snow, Foam, White, Sunlight,
    Count
};
Color RampTone(VfxRamp ramp, int tone);  // tone 0 (dark rim) .. 3 (core)

struct VfxField {
    FieldShape shape = FieldShape::Blast;
    VfxRamp ramp = VfxRamp::White;
    Vector2 position{0.0f, 0.0f};
    float size = 80.0f;      // half the height of its square (a radius)
    float aspect = 1.0f;     // width / height
    float sizeEnd = 1.0f;    // size multiplier at death
    float rotation = 0.0f;   // radians, +X of the shape
    float a = 0.5f, b = 0.5f, c = 0.0f;  // 0..1, see FieldShape
    float alpha = 1.0f;
    float glow = 0.5f;       // 0 solid matter .. 1 light (added to what is behind it)
    float light = 0.0f;      // how much it lights the world round it, 0..1
    Vector2 velocity{0.0f, 0.0f};
    float drag = 3.0f;
    float life = 0.5f;       // seconds
    float delay = 0.0f;
    std::uint8_t layer = 1;  // VfxLayer (Under)
    bool mirror = false;     // flipped across its own axis (a claw swept the other way)
    // runtime
    float age = 0.0f;
    float seed = 0.0f;
};

struct VfxBreak {
    Vector2 position{0.0f, 0.0f};
    float radius = 100.0f;   // the ground breaks this far (cracks run on to 1.5 x)
    float force = 1.0f;      // how high the plates fly and how deep the hole is
    float life = 3.5f;       // closed again at the end
    float delay = 0.0f;
    Color light{0, 0, 0, 0};   // energy glowing in the hole (alpha = strength)
    Color coat{0, 0, 0, 0};    // what covers the plates: frost, soot, slime (alpha = amount)
    Color soil{0, 0, 0, 0};    // alpha 0: the biome's own earth
    float arcCenter = 0.0f, arcSpread = 0.0f;  // radians; > 0: only this fan breaks
    Vector2 to{0.0f, 0.0f};    // with `line`: a furrow of half width `radius` from position to here
    bool line = false;
    // runtime
    float age = 0.0f;
    float seed = 0.0f;
};

}  // namespace elymon
