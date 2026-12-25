#pragma once

#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "raylib.h"
#include "systems/VfxField.h"

namespace elymon {

// ---------------------------------------------------------------------------------------------
// VFX v2 (Phase 3.5H-D): textured particles, decals and shockwaves.
// Gameplay code only *describes* effects through these structs; the renderer owns the
// textures (render/VfxAtlas). Everything here is visual-only and uses its own RNG.
// ---------------------------------------------------------------------------------------------

// Particle textures, baked once into one atlas (assets/svg/vfx/*.svg or procedural).
// None = the Phase 2 flat circle/square kept for the old effects.
enum class VfxSprite : std::uint8_t {
    None = 0,
    SoftGlow,  // radial glow, for additive light
    Ring,      // thin soft ring, for shockwaves
    Spark,     // tapered streak, stretched along velocity
    Star4,     // four-point twinkle
    Smoke,     // cartoon smoke puff
    Dust,      // flat dust puff
    Debris,    // solid rock chip with ink outline
    Droplet,   // liquid drop
    // Fire (Red Fox, D3) - full-colour sprites, drawn with a white tint
    Flame1,    // flame tongue pointing +X, flicker frames 1..3 (flipbook)
    Flame2,
    Flame3,
    FireBurst, // eight-petal explosion peak
    Scorch,    // burnt ground decal
    // Poison (Cobra, D4) - full-colour liquid sprites (violet rim, lime venom), white tint
    VenomBlob,   // glob of venom pointing +X (basic attack, flying slime)
    Stream1,     // curving venom stream pointing +X, flow frames 1..3 (flipbook)
    Stream2,
    Stream3,
    Splash,      // lopsided venom splat (impact peak)
    Bubble1,     // toxic bubble: small, swollen, pop (played once over a fixed life)
    Bubble2,
    BubblePop,
    Mist,        // flat toxic mist wisp (alpha, tinted)
    Puddle,      // venom puddle (decal / Toxic Pool surface)
    CurseEye,    // Venom Curse slit-eye sigil
    // Stone (Petrify) - solid group, cel shading + ink
    PetrifyShell,
    PetrifyCracks,
    Crystal,     // stone crystal shard pointing up
    // Ice (Snowy Owl, D5-A).
    IceShard,
    IceFeather,
    IceCluster1,
    IceCluster2,
    IceCluster3,
    IceSnow,
    IceMist,
    IceWind,
    IceFrost,
    IceShell,
    WaterOrb, WaterJet, WaterWave, WaterSplash, WaterRipple, WaterShield,
    EarthRock, EarthPillar, EarthCracks, ElectricArc, ElectricFlash,
    Heart, WoodChip, Leaf, VenomSkull,
    // Base Pet signatures (2026-12-07, assets/svg/vfx/beast, tools/gen_beast_vfx_svg.py)
    StormFeather, Plasma, SilkWrap, FrogDrop, FrogSplat,
    // Base Pet hit signatures (one personal mark per pet, 2026-12-07 review 2)
    ClawMarks, BiteMarks, PawPrint, HoofPrint, RoundPrint, Rosette, Aurora, Sucker, Tusk, ManeFlare, HexShell,
    Pincer, PincerLeft, Stinger,
    // Skill shapes (2026-12-08): the fire tiger spirit, burning claw rakes, tiger-stripe scorch
    TigerSpirit, FlameClaw, StripeScorch,
    // 2026-12-08 round 4: Komodo Primal Frenzy jaws, Tarantula Hair Flick tufts
    KomodoJaw, HairTuft,
    // 2026-12-08 round 5: Ultimates of the Golden Eagle, Peregrine Falcon, Jaguar and Fire Salamander
    StormEagle, FalconStoop, JaguarSpirit, SalamanderSpirit, FireWhirl,
    // 2026-12-08 round 6: Ultimates of the other Fire, Ice, Water, Earth and Poison Base Pets
    FrostSpike, StoneSpike, Geyser, DeathSkull, FireHound, SunLion, IceBear, Tentacle,
    // Mythical Pets, Magma (2026-12-09, assets/svg/vfx/mythic, tools/gen_mythic_vfx_svg.py)
    LavaPillar, VolcanoCone, MagmaCrack, LavaPool, LavaBlob, VolcanicRock, MagmaFeather, PhoenixSpirit, HellMaw, MagmaFang,
    MoltenClaw,
    // Mythical Pets, Glacial (2026-12-10, assets/svg/vfx/glacial, tools/gen_glacial_vfx_svg.py)
    GlacialPillar, GlacialBlock, GlacialLance, FrostCrack, FrozenGround, GlacialTomb, GlacialCrystals, YetiSpirit, QilinSpirit, WyrmSpirit,
    FrostBeam, BlizzardCurl,
    // 2026-12-10: Magma Chimera Serpent Lash redone
    MagmaSerpent,
    // Mythical Pets, Tidal (2026-12-10, assets/svg/vfx/tidal, tools/gen_tidal_vfx_svg.py)
    TidalWave, WaterSpout, Whirlpool, KrakenArm, TideSpear, PressureBurst, WetGround, LeviathanSpirit, KrakenSpirit,
    HippocampusSpirit, SeaCrystal,
    KrakenMaelstrom,  // 2026-12-11: the giant pit of Kraken's Wrath
    // Mythical Pets, Thunder (2026-12-10, assets/svg/vfx/thunder, tools/gen_thunder_vfx_svg.py)
    StormCloud, LightningScorch, ThunderBurst, ThunderClaw, ThunderQuill, StormCyclone, ThunderbirdSpirit, RaijuSpirit,
    PegasusSpirit, StormCrystal,
    // Mythical Pets, Quake (2026-12-11, assets/svg/vfx/quake, tools/gen_quake_vfx_svg.py)
    QuakeBoulder, StonePillar, StrataPlate, SeismicCrack, QuakeFissure, Rubble, StoneWall,
    StoneTalon, RockShard, DustCloud, QuakeCrystal, BehemothSpirit, TurtleSpirit, GargoyleSpirit,
    // Mythical Pets, Venom (2026-12-13, assets/svg/vfx/venom, tools/gen_venom_vfx_svg.py)
    ToxicCloud, AcidPool, CorrodeMark, VenomSplash, VenomDrop, VenomGlob, VenomSpike, PlagueSpike,
    FangMark, VenomRake, SerpentHead, MantiStinger, GazeEye, HydraSpirit, BasiliskSpirit, ManticoreSpirit,
    // Celestials (2026-12-13, assets/svg/vfx/celestial, tools/gen_celestial_svg.py): one per biome, in Biome order
    CelestialShardVerdant, CelestialShardGlacial, CelestialShardShadow, CelestialShardSolar, CelestialShardTidal,
    CelestialShardMagma,
    CelestialSpireVerdant, CelestialSpireGlacial, CelestialSpireShadow, CelestialSpireSolar, CelestialSpireTidal,
    CelestialSpireMagma,
    Count
};
const char* VfxSpriteName(VfxSprite sprite);

enum class VfxBlend : std::uint8_t { Alpha, Additive };
// Ground: decals under everything; Under: below units/pet/player; Over: above them;
// Top: above tree canopies (big flashes, Ultimates).
enum class VfxLayer : std::uint8_t { Ground, Under, Over, Top, Count };

// One kind of particle. Curves are 3 keys over the lifetime (birth, middle, death).
struct VfxSpec {
    VfxSprite sprite = VfxSprite::SoftGlow;
    VfxBlend blend = VfxBlend::Alpha;
    VfxLayer layer = VfxLayer::Over;
    Color color0{255, 255, 255, 255};
    Color color1{255, 255, 255, 255};
    Color color2{255, 255, 255, 255};
    float alpha0 = 1.0f;
    float alpha1 = 1.0f;
    float alpha2 = 0.0f;
    float sizeMin = 6.0f;   // radius, world units
    float sizeMax = 10.0f;
    float sizeEnd = 1.0f;   // size multiplier at death
    float popIn = 0.0f;     // fraction of the life spent growing in (easeOutBack), 0 = none
    float speedMin = 40.0f;
    float speedMax = 120.0f;
    float direction = 0.0f;   // radians
    float spread = 6.2831853f;
    float lifeMin = 0.4f;
    float lifeMax = 0.7f;
    float gravity = 0.0f;     // +down, -up (rising embers / bubbles)
    float drag = 2.0f;
    float spinMin = 0.0f;     // radians per second
    float spinMax = 0.0f;
    bool randomAngle = true;
    float angle = 0.0f;       // starting sprite rotation (radians) when randomAngle is false (Tidal, 2026-12-10)
    bool mirror = false;      // drawn flipped left-right (a side-view spirit charging toward -X stays upright)
    bool alignToVelocity = false;
    float stretch = 0.0f;     // extra length per (world unit / s) of speed, for streaks
    float spawnRadius = 0.0f;
    bool essential = false;   // still emitted at VFX Quality Low (main shapes of a skill)
    // Animated / varied textures: `frames` consecutive sprites starting at `sprite`.
    int frames = 1;
    float frameRate = 0.0f;   // >0: flipbook (frames per second); 0: one random frame per particle
    bool playOnce = false;    // flipbook starts at the first frame and plays once over the life (bubble pop)
    float delay = 0.0f;       // seconds hidden and still before it starts (staggered skill beats, 2026-12-08)
    // Thrown matter (2026-12-22): with fall > 0 the particle has a height of its own over the ground, a shadow, and
    // lands. bounce > 0 keeps that part of its speed (stones, ice); bounce = 0 bursts where it lands (drops).
    float liftMin = 0.0f, liftMax = 0.0f;  // upward speed at birth
    float fall = 0.0f;
    float bounce = 0.0f;
    float height = 0.0f;                   // where it starts above the ground
};

struct Particle {
    Vector2 position{0.0f, 0.0f};
    Vector2 velocity{0.0f, 0.0f};
    float life = 0.0f;
    float maxLife = 1.0f;
    float size = 4.0f;
    float drag = 4.0f;
    Color color{255, 255, 255, 255};
    bool square = false;  // legacy: wood chips are squares, dust is round
    float spin = 0.0f;
    float angle = 0.0f;
    bool alive = false;
    // v2
    VfxSprite sprite = VfxSprite::None;
    VfxBlend blend = VfxBlend::Alpha;
    VfxLayer layer = VfxLayer::Over;
    Color color1{255, 255, 255, 255};
    Color color2{255, 255, 255, 255};
    float alpha0 = 1.0f, alpha1 = 1.0f, alpha2 = 0.0f;
    float sizeEnd = 1.0f;
    float popIn = 0.0f;
    float gravity = 0.0f;
    float stretch = 0.0f;
    bool alignToVelocity = false;
    std::uint8_t frames = 1;     // flipbook length (consecutive sprites)
    std::uint8_t frame0 = 0;     // starting frame
    float frameRate = 0.0f;
    float delay = 0.0f;          // not drawn or moved until this runs out
    bool mirror = false;         // flipped left-right
    float z = 0.0f, vz = 0.0f, fall = 0.0f, bounce = 0.0f;  // thrown matter: height over the ground
    bool landed = false;
};

// A sound to play with an effect (name in the AudioSystem bank). Gameplay systems queue it
// next to the visuals; GameSession hands the queue to the mixer every frame.
struct SoundCue {
    const char* name = "";
    Vector2 position{0.0f, 0.0f};
    int priority = 4;         // SoundPriority value (Basic 1 .. Ultimate 5)
    float volume = 1.0f;
    float minInterval = 0.0f;
    float loopSeconds = 0.0f;  // >0: looping bed kept alive for this long, then faded out (zones, auras)
    float pitch = 1.0f;        // base pitch (wild animal voices)
};

// Long-lived mark on the ground (scorch, frost, puddle, crack, venom).
struct VfxDecal {
    VfxSprite sprite = VfxSprite::SoftGlow;
    VfxBlend blend = VfxBlend::Alpha;
    Vector2 position{0.0f, 0.0f};
    float size = 40.0f;       // radius
    float rotation = 0.0f;    // radians
    Color color{255, 255, 255, 255};
    float alpha = 1.0f;
    float life = 1.0f;
    float maxLife = 1.0f;
    float fadeIn = 0.08f;     // seconds
    float delay = 0.0f;       // seconds before it appears (staggered skill beats)
};

// Expanding ring (impact, ground slam, Ultimate edge).
struct VfxShockwave {
    Vector2 position{0.0f, 0.0f};
    float radiusStart = 10.0f;
    float radiusEnd = 100.0f;
    float thickness = 14.0f;  // at birth, thins out over the life
    Color color{255, 255, 255, 255};
    float alpha = 1.0f;
    VfxBlend blend = VfxBlend::Alpha;
    VfxLayer layer = VfxLayer::Under;
    float life = 0.4f;
    float maxLife = 0.4f;
    float arcCenter = 0.0f;   // radians; with arcSpread > 0 only that arc is drawn (sound waves in a fan)
    float arcSpread = 0.0f;   // radians, 0 = full ring
};

// ---------------------------------------------------------------------------------------------
// Legacy (Phase 2-3) effects, still used until each skill gets its own preset.
// ---------------------------------------------------------------------------------------------
struct FloatingText {
    std::string text;
    Vector2 position{0.0f, 0.0f};
    Color color{255, 255, 255, 255};
    float size = 22.0f;
    float life = 0.0f;
    float maxLife = 1.0f;
};

struct RingPulse {
    Vector2 position{0.0f, 0.0f};
    Color color{255, 255, 255, 255};
    float maxRadius = 80.0f;
    float life = 0.0f;
    float maxLife = 0.6f;
};

struct ConeFlash {
    Vector2 origin{0.0f, 0.0f};
    float angle = 0.0f;   // centre direction (radians)
    float spread = 1.0f;  // full width (radians)
    float range = 100.0f;
    Color color{255, 255, 255, 255};
    float life = 0.0f;
    float maxLife = 0.3f;
};

struct LightningBolt {
    std::vector<Vector2> points;
    Color color{255, 240, 140, 255};
    float width = 4.0f;
    float life = 0.0f;
    float maxLife = 0.25f;
    float delay = 0.0f;  // seconds before it strikes (EffectsSystem::SetEmitDelay); not drawn while > 0
    Color core{0, 0, 0, 0};  // a > 0: a white-hot core line down the middle (Mythical Thunder branching bolts)
};

struct BurstStyle {
    Color colorA{255, 255, 255, 255};
    Color colorB{255, 255, 255, 255};
    float speedMin = 60.0f;
    float speedMax = 180.0f;
    float sizeMin = 2.5f;
    float sizeMax = 5.0f;
    float life = 0.6f;
    float spread = 6.2831853f;  // radians; full circle by default
    float direction = 0.0f;
    bool squares = false;
};

// Pooled particles, decals, shockwaves, floating numbers and legacy pulses.
// Logic only; drawn by WorldRenderer.
class EffectsSystem {
public:
    explicit EffectsSystem(std::size_t maxParticles = 3000);

    void Update(float dt);
    void Clear();

    // --- v2 ---
    void Emit(const VfxSpec& spec, Vector2 position, int count);
    void Emit(const VfxSpec& spec, Vector2 position, int count, float direction);  // overrides spec.direction
    // Continuous emission: `perSecond` particles, frame-rate independent (keep `accumulator` per emitter).
    void EmitRate(const VfxSpec& spec, Vector2 position, float perSecond, float dt, float& accumulator);
    void Decal(const VfxDecal& decal);
    void Shockwave(const VfxShockwave& wave);
    void Field(const VfxField& field);
    void Break(const VfxBreak& scar);
    // Screen shake request (0..1); the game reads it and feeds the camera (visual only).
    void Shake(float trauma) {
        if (emitDelay_ > 0.0f) delayedShakes_.push_back({emitDelay_, trauma});  // a later beat of a staged skill
        else pendingTrauma_ += trauma;
    }
    // Everything emitted while this is > 0 (particles, decals, plain sounds) starts that many seconds later:
    // a skill builds its beats in one call (Komodo Primal Frenzy, 2026-12-08). Reset it to 0 afterwards.
    void SetEmitDelay(float seconds) { emitDelay_ = std::max(0.0f, seconds); }
    float EmitDelay() const { return emitDelay_; }
    void Sound(const char* name, Vector2 position, int priority = 4, float volume = 1.0f, float minInterval = 0.0f) {
        if (emitDelay_ > 0.0f) {
            SoundLater(name, position, emitDelay_, priority, volume);
            return;
        }
        if (sounds_.size() < 64) sounds_.push_back(SoundCue{name, position, priority, volume, minInterval, 0.0f});
    }
    // Looping sound bed for `seconds` of game time (follows slow motion / pause in the VFX Lab).
    void SoundPitched(const char* name, Vector2 position, float pitch, int priority = 4, float volume = 1.0f,
                      float minInterval = 0.0f) {
        if (sounds_.size() < 64) sounds_.push_back(SoundCue{name, position, priority, volume, minInterval, 0.0f, pitch});
    }
    void SoundLoop(const char* name, Vector2 position, float seconds, int priority = 4, float volume = 1.0f) {
        if (sounds_.size() < 64) sounds_.push_back(SoundCue{name, position, priority, volume, 0.0f, seconds});
    }
    // The same, played `delay` seconds of game time later (beats of a staggered skill).
    void SoundLater(const char* name, Vector2 position, float delay, int priority = 4, float volume = 1.0f) {
        if (delayedSounds_.size() < 64) delayedSounds_.push_back(DelayedSound{SoundCue{name, position, priority, volume, 0.0f, 0.0f}, delay});
    }
    std::vector<SoundCue> TakeSounds() { std::vector<SoundCue> s; s.swap(sounds_); return s; }
    float TakeShake();

    // Visual-only random number in [0, 1) (own RNG, never touches gameplay randomness).
    float RandomUnit() { return Random(0.0f, 1.0f); }

    // VFX Quality: 0 Low, 1 Medium, 2 High, 3 Ultra. Only counts/extra layers change.
    void SetQuality(int level);
    int Quality() const { return quality_; }
    bool Extras() const { return quality_ >= 2; }   // optional decoration layers (High+)
    bool UltraExtras() const { return quality_ >= 3; }

    // --- legacy ---
    void Burst(Vector2 position, int count, const BurstStyle& style);
    void Text(Vector2 position, std::string text, Color color, float size = 22.0f, float life = 1.1f);
    void Ring(Vector2 position, float maxRadius, Color color, float life = 0.6f);
    void Cone(Vector2 origin, float angle, float spread, float range, Color color, float life = 0.3f);
    void Bolt(Vector2 from, Vector2 to, Color color, float width = 4.0f, float life = 0.25f);
    // A bolt along given points (natural branching lightning, Mythical Thunder 2026-12-10); `core` with alpha > 0
    // draws a thinner bright core line inside it.
    void BoltPath(std::vector<Vector2> points, Color color, float width, float life, Color core = Color{0, 0, 0, 0});

    void SetDensity(float density) { density_ = density; }  // kept for compatibility; SetQuality sets it

    const std::vector<Particle>& Particles() const { return particles_; }
    const std::vector<VfxDecal>& Decals() const { return decals_; }
    const std::vector<VfxShockwave>& Shockwaves() const { return shockwaves_; }
    const std::vector<VfxField>& Fields() const { return fields_; }
    const std::vector<VfxBreak>& Breaks() const { return breaks_; }
    const std::vector<FloatingText>& Texts() const { return texts_; }
    const std::vector<RingPulse>& Rings() const { return rings_; }
    const std::vector<ConeFlash>& Cones() const { return cones_; }
    const std::vector<LightningBolt>& Bolts() const { return bolts_; }
    int AliveParticles() const { return alive_; }
    int Capacity() const { return static_cast<int>(particles_.size()); }
    // Live particles replaced by new ones since the start (0 = the pool never ran short).
    long long OverwrittenAlive() const { return overwritten_; }

private:
    float Random(float lo, float hi);
    Particle& NextSlot();

    std::vector<Particle> particles_;
    std::vector<VfxDecal> decals_;
    std::vector<VfxShockwave> shockwaves_;
    std::vector<VfxField> fields_;
    int thinned_ = 0;  // counts later-beat fields at Low / Medium
    std::vector<VfxBreak> breaks_;
    std::vector<FloatingText> texts_;
    std::vector<RingPulse> rings_;
    std::vector<ConeFlash> cones_;
    std::vector<LightningBolt> bolts_;
    std::size_t cursor_ = 0;
    int alive_ = 0;  // exact between calls: NextSlot counts new ones, Update counts again
    long long overwritten_ = 0;
    float density_ = 1.0f;
    int quality_ = 2;
    float pendingTrauma_ = 0.0f;
    std::vector<SoundCue> sounds_;
    struct DelayedSound {
        SoundCue cue;
        float delay = 0.0f;
    };
    std::vector<DelayedSound> delayedSounds_;
    std::vector<std::pair<float, float>> delayedShakes_;  // (seconds left, trauma)
    float emitDelay_ = 0.0f;
    std::mt19937 rng_{1337u};
};

}  // namespace elymon
