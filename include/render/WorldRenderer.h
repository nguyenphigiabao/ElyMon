#pragma once

#include <array>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "core/GameTypes.h"
#include "core/Weapons.h"
#include "entities/Pet.h"
#include "gfx/PetRig.h"
#include "render/FieldRenderer.h"
#include "render/NovaScar.h"
#include "render/TerrainRenderer.h"
#include "render/WorldPost.h"
#include "render/VfxAtlas.h"
#include "systems/EffectsSystem.h"
#include "world/World.h"

namespace elymon {

class CameraController;
class EffectsSystem;
class GameSession;
class Pet;
class Player;
class ResourceSystem;
class StatusEffects;
struct Unit;
struct Boss;
struct BossDef;
struct BossStrike;
struct BossPose;
struct BossPatch;
struct BossShot;
struct WildSpecies;
struct Projectile;
struct GroundZone;

struct WorldRenderStats {
    int candidates = 0;  // props returned by the spatial grid
    int drawn = 0;       // props actually drawn
};

// What to draw on top of the static world. Every pointer may be null
// (the main menu background shows the forest only).
struct RenderScene {
    const Player* player = nullptr;
    const ResourceSystem* resources = nullptr;
    const EffectsSystem* effects = nullptr;
    const Font* font = nullptr;
    const GameSession* session = nullptr;  // pet, training targets, projectiles, aiming
    HeldItem item = HeldItem::Hands;
    int toolTier = 0;
};

// Draws the world from the camera's point of view. Reads gameplay state only;
// the per-tree canopy fade is purely visual state kept here.
class WorldRenderer {
public:
    void Init(const AssetManager& assets, const GreenForestConfig& forest);

    void Render(const World& world, const CameraController& camera, const RenderScene& scene, float time, float dt);
    // After Render (and after world anti-aliasing): health bars, NPC labels, floating texts, the F3
    // debug shapes, then the screen-space atmosphere. Kept apart so FXAA never softens text.
    void RenderOverlays(const World& world, const CameraController& camera, const RenderScene& scene, float time,
                        bool debug);

    const WorldRenderStats& Stats() const { return stats_; }

    // Day & night, weather and the graphics switches of this frame (2026-12-22). Call before Render. `lit`: WorldPost
    // follows, so light, fog and the biome washes are its job; otherwise RenderOverlays only tints the picture.
    void SetEnvironment(const EnvironmentState& env, const GraphicsOptions& options, bool lit) {
        env_ = env;
        gfx_ = options;
        lit_ = lit;
    }
    // After Render: the lights on screen and everything else WorldPost needs (render/WorldLights.cpp).
    PostFrame MakePostFrame(const World& world, const CameraController& camera, const RenderScene& scene, float time);

    // Graphics Preview (GalleryScene): single pieces drawn through the same code paths as the world.
    // Call inside BeginMode2D.
    void PreviewProp(const WorldProp& prop, float time, bool withShadow = true);
    void PreviewPlayer(const Player& player, HeldItem item, int tier, float time);
    void PreviewPet(const Pet& pet, float time, PetAnimState* anim = nullptr, float scaleMul = 1.0f);

    // Which art a pet uses: "classic" (Phase 3.5 procedural) or an SVG rig variant ("a", "b", "c").
    void SetPetVariant(const std::string& petId, const std::string& variant);
    std::string PetVariant(const std::string& petId) const;
    void PreviewUnit(const Unit& unit, float time);
    // Celestial Crystal System gallery: a crystal (state 0 dormant, 1 glowing, 2 broken, 3 spent) and a Celestial body.
    void PreviewCrystal(Biome biome, int tier, Vector2 at, int state, float time);
    void PreviewCelestial(Biome biome, bool heavy, Vector2 at, float radius, float time, float walk);
    void PreviewShadow(Vector2 position, float radius, float alpha) { DrawShadow(position, radius, alpha); }

    // Phase 4A: ground shader for the generated terrain (call once after World::Generate).
    void InitTerrain(const World& world, const TerrainConfig& config) { ground_.Init(world.GetTerrain(), config); }
    void UnloadTerrain() { ground_.Unload(); }
    const TerrainRenderer& Ground() const { return ground_; }

private:
    void DrawGroundProp(const WorldProp& prop, float time);
    // Weather (render/WeatherRenderer.cpp): endless fields of drops and flakes anchored to the world, so nothing is
    // spawned, stored or left behind; their number follows the weather.
    void UpdateWeather(float dt);
    void DrawWeatherGround(const World& world, float time);  // raindrops breaking on the ground, under every body
    void DrawWeatherAir(float time);                         // rain, snow, ash, sunlit dust, over everything
    float Amount() const { return kAmount[static_cast<std::size_t>(gfx_.quality)]; }
    static constexpr std::array<float, 4> kAmount{0.35f, 0.65f, 1.0f, 1.45f};  // particles, by graphics quality
    void AddLight(Vector2 at, float radius, Color color, float strength, float flicker, float time, float seed = 0.0f);
    EnvironmentState env_;
    GraphicsOptions gfx_;
    bool lit_ = false;
    float wind_ = 1.0f;                       // sway of plants, 1 = the usual breeze
    std::array<Vector2, 6> weatherDrift_{};   // how far each layer has fallen (wraps with its tile)
    Vector2 fogDrift_{0.0f, 0.0f};
    std::vector<WorldLight> lights_;
    void DrawShadow(Vector2 position, float radius, float alpha);
    // Props drawn in layers: shadow -> object (rocks, logs, bushes, trunks) -> canopy.
    void DrawPropShadow(const WorldProp& prop, float grow);
    void DrawObjectProp(const WorldProp& prop, Vector2 position, float grow, float time);
    void DrawCanopy(const WorldProp& prop, Vector2 position, float grow, float alpha, float time, float shake);
    void DrawPlayer(const Player& player, HeldItem item, int tier, const GameSession* session);
    // DuckFeed Boots / Pet Float on open water: ripples under the walker, the float ring round the pet.
    void DrawWaterGear(const World& world, const GameSession& session, float time);
    void DrawSaddle(const GameSession& session, float time);  // on a Mythical pet wearing it (2026-12-19)
    void DrawWaterPlatforms(const GameSession& session, float time);  // obsidian / ice / earth under Mythicals on water
    // Swimming (2026-12-05): water over the swimmer's body, a foam line at the waterline, the pet's air bubbles.
    void DrawImmersion(const World& world, Vector2 at, float radius, float time, float seed);
    void DrawPetBreath(const GameSession& session, float time);
    void DrawEffectsBelowCanopy(const EffectsSystem& effects);
    // VFX v2 (VfxRenderer.cpp): decals, shockwaves and textured particles of one layer,
    // alpha-blended first, then additive.
    void DrawVfx(const EffectsSystem& effects, VfxLayer layer);
    // Fire (Red Fox, D3): layered fireballs, hot ground under fire zones, burning targets,
    // Ultimate charge telegraph.
    void DrawVfxSprite(VfxSprite sprite, Vector2 position, float height, float rotationDeg, Color tint,
                       Vector2 origin = {0.5f, 0.5f}) const;
    void DrawElementProjectile(const Projectile& projectile, float time);
    void DrawStormZone(const GroundZone& zone, float fade, float time);
    void DrawElementStatus(const StatusEffects& status, Vector2 position, float radius, float time, Element element);
    void DrawIceProjectile(const Projectile& projectile, float time);
    void DrawIceZone(const GroundZone& zone, float fade, float time);
    void DrawIced(Vector2 position, float radius, float time, bool frozen, float remaining);
    void DrawFireProjectile(const Projectile& projectile, float time);
    void DrawFireZone(const GroundZone& zone, float fade, float time);
    void DrawIgnitedProps(const GameSession& session, const World& world);
    void DrawBurning(Vector2 position, float radius, float time, bool inferno);
    void DrawChargeTelegraph(const GameSession& session, float time);
    // Poison (Cobra, D4): venom globs and orb, Toxic Pool surface, poisoned / cursed targets,
    // Petrify stone shell (solid, inked).
    void DrawVenomProjectile(const Projectile& projectile, float time);
    void DrawPoisonZone(const GroundZone& zone, float fade, float time);
    // Base Pet signatures (BeastRenderer.cpp, owner review 2026-12-07): storm feathers / plasma pulse,
    // the tarantula silk ball, its orb web (GroundZone::style 1) and the dart frog toxin rain (style 2).
    void DrawStormProjectile(const Projectile& projectile, float time);
    void DrawWebBall(const Projectile& projectile, float time);
    void DrawWebZone(const GroundZone& zone, float fade, float time);
    void DrawFrogRainZone(const GroundZone& zone, float fade, float time);
    // Crocodile river (style 3), boar quake (4), scorpion venom (5): a living patch, no flat disc (2026-12-08).
    void DrawBeastZone(const GroundZone& zone, float fade, float time);
    void DrawElemenOrb(int element, Vector2 at, float angle, float r, float age) const;
    void DrawElemenField(int element, Vector2 at, float radius, float age, float total, float fade) const;
    void DrawBody(const VfxField& body, float time) const;  // one body of energy drawn from live state (a pool, a shield)
    void DrawStain(Vector2 at, float radius, VfxRamp ramp, float alpha) const;  // the soft mark under a zone; its live bits are effects
    void DrawShield(Vector2 at, float radius, VfxRamp ramp, float time) const;
    void DrawComet(Vector2 head, float angle, float radius, VfxRamp ramp, float time, float tail = 2.2f, float glow = 0.6f, float seed = 0.0f) const;
    void DrawPoisoned(Vector2 position, float radius, float time, int stacks);
    void DrawCursed(Vector2 position, float radius, float time);
    void DrawPetrified(Vector2 position, float radius, float time, float duration, float remaining);
    void DrawFloatingTexts(const EffectsSystem& effects, const Font& font);

    // Phase 3 (CombatRenderer.cpp)
    void InitCombatArt(const AssetManager& assets);
    void DrawTrainingGround(const World& world, const Font* font);
    void DrawZones(const GameSession& session, float time);
    void DrawIndicators(const GameSession& session, float time);
    void DrawUnits(const GameSession& session, const World& world, float time);
    // NPCs & Quests (2026-12-16, render/NpcRenderer.cpp): quest givers behind (front = false) or in front of the player.
    void DrawNpcs(const GameSession& session, float time, bool front);
    void DrawNpcOverheads(const GameSession& session, const Font* font, float time);
    void DrawUnit(const Unit& unit, float time);
    // Phase 4B wild animals: the SVG rig of their species through a proxy Pet (one per unit slot).
    void DrawWildUnit(const Unit& unit, const WildSpecies& species, const World& world, float time);
    void DrawWildTelegraph(const Unit& unit, const WildSpecies& species, float time);
    struct WildDraw {
        Pet proxy;
        PetAnimState anim;
        int generation = -1;
        const void* data = nullptr;
        float windupMax = 0.0f;
    };
    std::vector<WildDraw> wild_;
    // Phase 4G biome bosses (BossRenderer.cpp)
    void InitBossArt(const AssetManager& assets);
    void DrawBossGround(const GameSession& session, const World& world, float time);
    void DrawBossStrike(const BossStrike& strike, float time);
    void DrawRootSpike(Vector2 at, float size, float k, float seed, float alpha);
    void DrawBosses(const GameSession& session, float time);
    void DrawBrambleback(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawTreant(const Boss& boss, const BossDef& def, const Unit& unit, const GameSession& session, float time);
    void DrawRimefang(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawFrostwing(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawIceSpike(Vector2 at, float size, float k, float seed, float alpha);
    void DrawSnowHeap(Vector2 at, float facing, float size, float wobble, float time, float alpha);  // lumpy heap of snow
    void DrawDuskweaver(const Boss& boss, const BossDef& def, const Unit& unit, const GameSession& session, float time);
    // One Duskweaver body (the real one or a shade): pose, place, colour, how solid it is.
    void DrawDuskRig(const Boss& boss, const BossDef& def, const BossPose& pose, Vector2 at, float facing, Color tint,
                     float alpha, float hitFlash, float time, bool shade);
    void DrawMyceliumKing(const Boss& boss, const BossDef& def, const Unit& unit, const GameSession& session, float time);
    void DrawShadowExtras(const Boss& boss, const BossDef& def, const GameSession& session, float time);  // nests, sporelings
    void DrawGlowShroom(Vector2 at, float size, float k, float seed, float alpha, float time);  // upright, never rotated
    void DrawBossShots(const GameSession& session, float time);
    void DrawBossBars(const GameSession& session, const Font* font);
    void DrawSandscar(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawColossus(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawDunesWarning(const BossStrike& strike, float t, float in, float time);  // desert art over a red telegraph
    void DrawDunesAfter(const BossStrike& strike, float k, float age, float time);    // what an attack leaves behind
    void DrawDuneProp(SpriteHandle sprite, Vector2 at, float size, float k, float seed, float alpha);  // upright
    void DrawSandHeap(Vector2 at, float facing, float size, float alpha);  // a soft drift of sand, long along facing
    // Azure Coast (CoastBossRenderer.cpp)
    void DrawReefbreaker(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawKraken(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawCoastExtras(const Boss& boss, const BossDef& def, const GameSession& session, float time);  // tentacles
    void DrawCoastWarning(const BossStrike& strike, float t, float in, float time);  // sea art over a red telegraph
    void DrawCoastAfter(const BossStrike& strike, float k, float age, float time);
    void DrawKrakenPool(Vector2 at, float radius, float grow, float time);            // ground: the dark pool
    void DrawCoastArena(Vector2 home, float radius, float grow, float time);         // coral and rocks round the fight
    void DrawCoastPatch(const BossPatch& patch, float k, float fade, float time);    // an ink slick
    void DrawCoastShot(const BossShot& shot, float time);                             // a lobbed glob of ink
    // A tapered tentacle through `points` (base first): ink rim, navy flesh, a lit top, suckers, rune dots.
    void DrawTentacle(const Vector2* points, int count, float baseWidth, float tipWidth, Color tint, float glow, float time);
    struct RaySprites { SpriteHandle body = kInvalidSprite, wing = kInvalidSprite, tail = kInvalidSprite; } ray_;
    struct KrakenSprites { SpriteHandle mantle = kInvalidSprite, face = kInvalidSprite, eye = kInvalidSprite; } kraken_;
    SpriteHandle coastShrine_ = kInvalidSprite, coastCoral_ = kInvalidSprite, coastInkPool_ = kInvalidSprite,
                 coastInkBlob_ = kInvalidSprite;
    // Inferno Highlands (InfernoBossRenderer.cpp)
    void InitInfernoArt(const AssetManager& assets);
    void DrawCindermaw(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawInfernalDragon(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawInfernoWarning(const BossStrike& strike, float t, float in, float time);  // fire art over a red telegraph
    void DrawInfernoAfter(const BossStrike& strike, float k, float age, float time);
    void DrawInfernoArena(Vector2 home, float radius, float grow, float time);         // basalt and lava round the fight
    void DrawInfernoPatch(const BossPatch& patch, float k, float fade, float time);    // a lava pool
    void DrawInfernoShot(const BossShot& shot, float time);                             // a coal or a meteor
    struct CinderSprites { SpriteHandle body, spikes, head, leg, tail, tailTip; } cinder_{};
    struct InfernalSprites { SpriteHandle body, spines, core, plate, neck, head, wing, leg, tail, tailTip; } infernal_{};
    SpriteHandle infernoAltar_ = kInvalidSprite, infernoLava_ = kInvalidSprite, infernoCoal_ = kInvalidSprite,
                 infernoMeteor_ = kInvalidSprite, infernoRock_ = kInvalidSprite, infernoCrack_ = kInvalidSprite;
    struct ScorpionSprites { SpriteHandle body, leg, claw, tail; } scorpion_{};
    struct ColossusSprites { SpriteHandle body, arm, foot, mask, cactus, core, shutter; } colossus_{};
    // Celestial Crystal System (CelestialRenderer.cpp): biome crystals and crystal guardians.
    void InitCelestialArt(const AssetManager& assets);
    void DrawCrystals(const GameSession& session, float time);
    void DrawCrystal(Biome biome, int tier, Vector2 at, int state, float k, float seed, float time);
    void DrawCelestial(const Boss& boss, const BossDef& def, const Unit& unit, float time);
    void DrawCelestialBody(Biome biome, bool heavy, Vector2 position, float facing, float radius, const BossPose& pose,
                           float altitude, Color tint, float alpha, float time, bool fromGround = false);
    // Torn ground where a crystal broke open (crater) or where its Celestial climbed out; `age` seconds since it
    // woke, the cracks spread until `breach`, then the ground opens.
    void DrawCrystalGround(const GameSession& session, float time);
    void DrawTornGround(Vector2 at, float size, Biome biome, float age, float seed, float breach, bool crater);
    Camera2D renderCamera_{};  // the camera of the current world pass (a Celestial rising is clipped at the ground)
    bool haveCamera_ = false;
    void DrawCelestialShot(const BossShot& shot, Biome biome, float time);
    void DrawCelestialBar(const Boss& boss, const BossDef& def, const Unit& unit, const Font* font);
    struct CelestialSprites { SpriteHandle body, head, arm, leg, crown, core; };
    std::array<CelestialSprites, 12> celestial_{};    // biome * 2 + (massive ? 1 : 0)
    std::array<SpriteHandle, 18> crystalArt_{};       // biome * 3 + tier
    std::array<SpriteHandle, 6> crystalShard_{};
    SpriteHandle dunesAltar_ = kInvalidSprite, dunesWake_ = kInvalidSprite, dunesSlab_ = kInvalidSprite,
                 dunesShard_ = kInvalidSprite, dunesCrack_ = kInvalidSprite, dunesSpine_ = kInvalidSprite;
    struct BoarSprites {
        SpriteHandle body = kInvalidSprite, mane = kInvalidSprite, head = kInvalidSprite, ear = kInvalidSprite,
                     hoof = kInvalidSprite, tail = kInvalidSprite;
    } boar_;
    struct TreantSprites {
        SpriteHandle body = kInvalidSprite, core = kInvalidSprite, pad = kInvalidSprite, arm = kInvalidSprite,
                     fist = kInvalidSprite, head = kInvalidSprite, antler = kInvalidSprite, root = kInvalidSprite,
                     node = kInvalidSprite, nodeBroken = kInvalidSprite;
    } treant_;
    struct WolfSprites {
        SpriteHandle body = kInvalidSprite, crest = kInvalidSprite, mane = kInvalidSprite, head = kInvalidSprite,
                     ear = kInvalidSprite, paw = kInvalidSprite, tail = kInvalidSprite;
    } wolf_;
    struct DragonSprites {
        SpriteHandle body = kInvalidSprite, crest = kInvalidSprite, core = kInvalidSprite, neck = kInvalidSprite,
                     head = kInvalidSprite, wing = kInvalidSprite, tail = kInvalidSprite, tailTip = kInvalidSprite,
                     leg = kInvalidSprite;
    } dragon_;
    struct DuskSprites {
        SpriteHandle body = kInvalidSprite, crest = kInvalidSprite, mane = kInvalidSprite, head = kInvalidSprite,
                     ear = kInvalidSprite, paw = kInvalidSprite, tail = kInvalidSprite;
    } dusk_;
    struct KingSprites {
        SpriteHandle cap = kInvalidSprite, crown = kInvalidSprite, gills = kInvalidSprite, face = kInvalidSprite,
                     tendril = kInvalidSprite, base = kInvalidSprite;
    } king_;
    SpriteHandle bossNest_ = kInvalidSprite, bossNestBroken_ = kInvalidSprite, bossSporeling_ = kInvalidSprite,
                 bossPod_ = kInvalidSprite, bossShroom_ = kInvalidSprite, bossFungalRing_ = kInvalidSprite,
                 bossGloom_ = kInvalidSprite, bossCloud_ = kInvalidSprite, bossWeb_ = kInvalidSprite;
    SpriteHandle bossBramble_ = kInvalidSprite, bossSpike_ = kInvalidSprite, bossLog_ = kInvalidSprite,
                 bossLeaf_ = kInvalidSprite, bossShrine_ = kInvalidSprite;
    SpriteHandle bossIceSpike_ = kInvalidSprite, bossFrost_ = kInvalidSprite, bossSnowball_ = kInvalidSprite,
                 bossIcicle_ = kInvalidSprite, bossAltar_ = kInvalidSprite;
    Color rigTint_ = WHITE;   // multiplies every rig part (wild animals fading in / out, stone / ice tints)
    Rectangle view_{0.0f, 0.0f, 0.0f, 0.0f};
    // Phase 4F: the active pet, forming out of its element ring right after a swap, and the recalled one fading.
    void DrawActivePet(const GameSession& session, float time);
    static Element PlayerBuffElement(const GameSession& session);
    void DrawPet(const Pet& pet, float time, PetAnimState* anim = nullptr, float scaleMul = 1.0f);
    void DrawRiggedPet(const Pet& pet, const PetRig& rig, float time, PetAnimState& state, float scaleMul);
    void DrawPetAura(const Pet& pet, Vector2 ground, float radius, float time);
    // Mythical Pets (MythicRenderer.cpp, 2026-12-09): multi-layer aura that reacts to casts and charges,
    // burning eyes, magma ground zones and magma projectiles.
    void DrawMythicAura(const Pet& pet, Vector2 ground, float radius, float time, float windup, float coil);
    void MythicEyeGlow(Vector2 at, float size, float strength, float time);
    void DrawMagmaZone(const GroundZone& zone, float fade, float time);
    void DrawMagmaProjectile(const Projectile& projectile, float time);
    // GLACIAL batch (GlacialRenderer.cpp).
    void DrawGlacialAura(const Pet& pet, Vector2 ground, float radius, float time, float windup, float coil);
    void GlacialEyeGlow(Vector2 at, float size, float strength, float time);
    void DrawGlacialZone(const GroundZone& zone, float fade, float time);
    void DrawGlacialProjectile(const Projectile& projectile, float time);
    void DrawGlacialTomb(Vector2 position, float radius, float elapsed, float remaining);
    // TIDAL batch (TidalRenderer.cpp). Eye tone: 0 abyssal blue, 1 Kraken amber, 2 Hippocampus turquoise.
    void DrawTidalAura(const Pet& pet, Vector2 ground, float radius, float time, float windup, float coil);
    void TidalEyeGlow(Vector2 at, float size, float strength, float time, int tone);
    void DrawTidalZone(const GroundZone& zone, float fade, float time);
    void DrawTidalProjectile(const Projectile& projectile, float time);
    // THUNDER batch (ThunderRenderer.cpp). Eye tone: 0 storm blue, 1 Raiju gold, 2 Pegasus pale blue.
    void DrawThunderAura(const Pet& pet, Vector2 ground, float radius, float time, float windup, float coil);
    void ThunderEyeGlow(Vector2 at, float size, float strength, float time, int tone);
    void DrawThunderZone(const GroundZone& zone, float fade, float time);
    void DrawThunderProjectile(const Projectile& projectile, float time);
    void DrawRaijuFlash(const Pet& pet, float radius, float time);  // the Raiju as a bolt (Flashstep)
    void DrawRaijuBolt(const Pet& pet, float radius, float time);   // ridden over water at a gallop: a lightning beast
    // QUAKE batch (QuakeRenderer.cpp). Eye tone: 0 Behemoth earth-gold, 1 World Turtle amber-teal, 2 Gargoyle orange.
    void DrawQuakeAura(const Pet& pet, Vector2 ground, float radius, float time, float windup, float coil);
    void QuakeEyeGlow(Vector2 at, float size, float strength, float time, int tone);
    void DrawQuakeZone(const GroundZone& zone, float fade, float time);
    // VENOM batch (VenomRenderer.cpp). Eye tone: 0 Hydra yellow, 1 Basilisk toxic green, 2 Manticore blood red.
    void DrawVenomAura(const Pet& pet, Vector2 ground, float radius, float time, float windup, float coil);
    void VenomEyeGlow(Vector2 at, float size, float strength, float time, int tone);
    void DrawVenomZone(const GroundZone& zone, float fade, float time);
    void DrawVenomMythProjectile(const Projectile& projectile, float time);
    void DrawProjectiles(const GameSession& session, float time);
    void DrawCombatEffects(const EffectsSystem& effects);
    void DrawStatusVisuals(const StatusEffects& status, Vector2 position, float radius, float time, bool iceChill = false, Element element = Element::Neutral);
    void DrawOverheadBars(const GameSession& session, const Font* font, float time);
    void DrawMarkers(const GameSession& session, float time);
    SpriteHandle PropSprite(const WorldProp& prop) const;

    const AssetManager* assets_ = nullptr;
    GreenForestConfig forest_;
    std::array<std::array<SpriteHandle, 4>, static_cast<std::size_t>(PropKind::Count)> propSprites_{};
    std::array<std::array<SpriteHandle, kTierCount>, 3> toolSprites_{};
    SpriteHandle fangHeld_ = kInvalidSprite;  // Serpent Fang in the hand
    SpriteHandle cleaverHeld_ = kInvalidSprite;  // Execution Cleaver in the hand
    SpriteHandle saddle_ = kInvalidSprite;
    SpriteHandle petFloat_ = kInvalidSprite;  // the float ring round a swimming pet
    SpriteHandle shadow_ = kInvalidSprite;
    SpriteHandle softGlow_ = kInvalidSprite;
    SpriteHandle trunk_ = kInvalidSprite;
    SpriteHandle birchTrunk_ = kInvalidSprite;
    std::array<SpriteHandle, 2> fallingLeaf_{};
    std::array<SpriteHandle, 3> butterflyWing_{};
    SpriteHandle playerBody_ = kInvalidSprite;
    SpriteHandle playerHandLeft_ = kInvalidSprite;
    SpriteHandle playerHandRight_ = kInvalidSprite;
    // Player Equipment layers, by ArmorSet (index 0 = none).
    SpriteHandle playerHead_ = kInvalidSprite;
    struct ArmorSprites {
        SpriteHandle helmet = kInvalidSprite, torso = kInvalidSprite, tassets = kInvalidSprite, cape = kInvalidSprite,
                     boot = kInvalidSprite, hand = kInvalidSprite;
    };
    std::array<ArmorSprites, 6> armor_{};
    void DrawArmorGlow(const Player& player, float facing, float R, bool under) const;
    // Weapon Expansion (2026-12-15, render/WeaponRenderer.cpp): pose of the hands and the weapon (player-local
    // space: +X forward, +Y the right side), drawn weapon + trails, charge ring, projectiles.
    struct WeaponPose {
        WeaponKind kind = WeaponKind::None;
        Vector2 grip{0.0f, 0.0f};
        float angle = 0.0f;   // weapon direction relative to facing
        float angle2 = 0.0f;  // the second dagger (left hand)
        Vector2 left{0.0f, 0.0f}, right{0.0f, 0.0f};
        float scale = 1.0f;
        bool dual = false;
        bool trail = false;
        float trailFrom = 0.0f, trailTo = 0.0f, trailFade = 1.0f;
        bool rightFirst = true;
        float roll = 1.0f;    // glaive: 1 = edge to the left, -1 = turned over (edge to the right)
        bool loaded = true;   // crossbow: a bolt sits in the groove
        float crank = 0.0f;
        float glow = 0.0f;    // staff crystal / launcher core
    };
    WeaponPose PoseWeapon(const GameSession& session, float R, float idle, float walk) const;
    void DrawHeldWeapon(const WeaponPose& pose, const GameSession& session, Vector2 pos, float R, float facing, float k) const;
    void DrawWeaponCharge(const GameSession& session) const;
    void DrawNovaCircle(const GameSession& session) const;  // Starfall Glaive: the celestial circle on the ground
    // Broken ground (ScarRenderer.cpp): Starfall Nova and every VfxBreak.
    struct ScarLook {
        float age = 0.0f, broken = 211.2f;
        ScarForce how;
        Color light{}, lightHot{};
        float heat = 0.0f;
        Color soil{}, coat{0, 0, 0, 0};
        bool round = true;
    };
    void DrawScars(const World& world, const RenderScene& scene, float time, const GroundWeather& weather);
    void DrawScar(const NovaScar& scar, const ScarLook& look, float time, const GroundWeather& weather) const;
    void DrawNovaBlast(const GameSession& session, bool under) const;
    float GroundKeeps(Vector2 p) const;  // 0 where the ground is broken open: its grass and flowers are gone, 1 elsewhere
    struct OpenScar {
        Vector2 at, to;
        float edge = 0.0f, open = 0.0f, arcCenter = 0.0f, arcSpread = 0.0f;
        bool line = false;
    };
    std::vector<OpenScar> openScars_;  // this frame
    NovaScar novaScar_;                // built once per Nova
    std::vector<NovaScar> scars_;      // built once per VfxBreak (found by its seed)
    FieldRenderer fields_;             // bodies of energy (VfxField)
    float vfxTime_ = 0.0f;
    void DrawGlaiveCrystals(const GameSession& session, const WeaponPose& pose, Vector2 pos, float facing, float u) const;
    void DrawWeaponShots(const GameSession& session, Rectangle near, bool cull) const;
    std::array<SpriteHandle, kWeaponCount + 1> weaponHeld_{};
    std::array<SpriteHandle, kStaffElements> elemenHeld_{};  // ElemenStaff in hand, one per element
    SpriteHandle weaponBolt_ = kInvalidSprite;
    SpriteHandle crystalShell_ = kInvalidSprite;
    SpriteHandle weaponShard_ = kInvalidSprite;

    SpriteHandle dummy_ = kInvalidSprite;
    SpriteHandle sparringDummy_ = kInvalidSprite;
    SpriteHandle movingTarget_ = kInvalidSprite;
    SpriteHandle apple_ = kInvalidSprite;
    SpriteHandle feeder_ = kInvalidSprite;
    struct PetSprites {
        SpriteHandle body = kInvalidSprite;
        SpriteHandle tail = kInvalidSprite;
        SpriteHandle paw = kInvalidSprite;
        SpriteHandle wing = kInvalidSprite;
    };
    std::unordered_map<std::string, PetSprites> petSprites_;
    std::unordered_map<std::string, std::string> petVariants_;
    PetAnimState sessionPetAnim_;
    float sessionPetLift_ = 0.0f;  // how high the player's pet flies (screen up): the saddle and rider rise with it

    // Phase 4A ambient life (visual only, own RNG): leaves drifting down from canopies and
    // butterflies over the meadows. Spawned around the camera, never stored in the world.
    struct FallingLeaf {
        Vector2 position{0.0f, 0.0f};
        Vector2 drift{0.0f, 0.0f};
        float life = 0.0f, maxLife = 1.0f, spin = 0.0f, angle = 0.0f, size = 8.0f;
        int variant = 0;
    };
    struct Butterfly {
        Vector2 position{0.0f, 0.0f};
        Vector2 velocity{0.0f, 0.0f};
        float life = 0.0f, maxLife = 1.0f, phase = 0.0f, turn = 0.0f;
        int variant = 0;
    };
    // Phase 4A-2: outer-biome scenery (data-driven, world/Scenery) and biome ambient motes.
    struct ScenerySprites {
        std::array<SpriteHandle, 4> variants{};
        SpriteHandle trunk = kInvalidSprite;
    };
    std::vector<ScenerySprites> scenery_;
    SpriteHandle snowflake_ = kInvalidSprite;
    SpriteHandle seagull_ = kInvalidSprite;
    void DrawScenery(const WorldProp& p, float time, SceneryLayer layer, float alpha = 1.0f, bool depleted = false);
    void DrawSceneryGlow(const WorldProp& p, float time);
    enum class MoteKind : std::uint8_t { Snow, Firefly, Sand, Ember, Ash, Spore, Gull };
    struct Mote {
        Vector2 position{0.0f, 0.0f};
        Vector2 velocity{0.0f, 0.0f};
        float life = 0.0f, maxLife = 1.0f, size = 4.0f, phase = 0.0f;
        MoteKind kind = MoteKind::Snow;
    };
    std::vector<Mote> motes_;
    float drawAlpha_ = 1.0f;  // biome shift: fade of the prop being drawn (multiplies its alpha)
    float moteSpawn_ = 0.0f;
    void UpdateMotes(const World& world, Rectangle view, float dt);
    void DrawMotes(float time);
    void DrawAtmosphere(const World& world, const CameraController& camera);
    void UpdateAmbient(const World& world, Rectangle view, float dt);
    void DrawLeaves();
    void DrawButterflies(float time);
    std::vector<FallingLeaf> leaves_;
    std::vector<Butterfly> butterflies_;
    float leafSpawn_ = 0.0f;
    float butterflySpawn_ = 0.0f;
    std::uint32_t ambientRng_ = 0x5EEDu;
    TerrainRenderer ground_;

    std::vector<int> visible_;
    std::vector<float> canopyAlpha_;
    WorldRenderStats stats_;
    VfxAtlas vfxAtlas_;

public:
    const VfxAtlas& Vfx() const { return vfxAtlas_; }
};

}  // namespace elymon
