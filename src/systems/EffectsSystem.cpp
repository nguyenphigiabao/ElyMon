#include "systems/EffectsSystem.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/MathUtils.h"

namespace elymon {

using namespace elymon::math;

namespace {
Color MixColor(Color a, Color b, float t) {
    auto lerp = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(std::lround(static_cast<float>(x) + (static_cast<float>(y) - x) * t));
    };
    return Color{lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b), lerp(a.a, b.a)};
}
}  // namespace

Color RampTone(VfxRamp ramp, int tone) {
    static constexpr unsigned int kTones[static_cast<std::size_t>(VfxRamp::Count)][4] = {
        // Fire: a sharp orange fox, coals under ash, tiger orange, sunlight, red-hot skin
        {0x9C2410, 0xFF6A1C, 0xFFC03A, 0xFFF6CC}, {0x4A1810, 0xCC3C14, 0xFF8C2C, 0xFFE394}, {0x64140A, 0xF4560E, 0xFFA420, 0xFFF1B4},
        {0x96500A, 0xF79C16, 0xFFDA50, 0xFFFCE0}, {0x5E0E2C, 0xE2322C, 0xFF7E2C, 0xFFE684},
        // Ice: feather frost, powder snow, deep glacier, moonlit silver, northern lights
        {0x3C80C8, 0x8ED6FF, 0xD6F5FF, 0xFFFFFF}, {0x74AADE, 0xC2E7FF, 0xF0FAFF, 0xFFFFFF}, {0x1C5CA0, 0x4CAEF0, 0xA6E4FF, 0xF4FFFF},
        {0x4E70A4, 0x9EC6F2, 0xDEEFFF, 0xFFFFFF}, {0x3A3E9E, 0x2FCFB4, 0x9CF6CE, 0xF2FFF8},
        // Water: clear bubbles, old green sea, river mud, ink, deep blue
        {0x2A7CCE, 0x60BCFF, 0xB2EBFF, 0xFFFFFF}, {0x0C6474, 0x1FB0B2, 0x8AEFDA, 0xF4FFF8}, {0x26462E, 0x5A8A62, 0xAACB98, 0xF0F8D8},
        {0x12142E, 0x32387A, 0x7C7ACC, 0xDCD4FF}, {0x0E3C8A, 0x2A84E8, 0x82D3FF, 0xF4FCFF},
        // Earth: wet mud, grey stone, savanna sand, iron ore, red clay
        {0x3C2816, 0x7A5630, 0xB28C56, 0xE2C896}, {0x46423C, 0x8A8074, 0xC2B6A0, 0xF0E8D6}, {0x6A4C2A, 0xB28A52, 0xDEBE88, 0xF9EAC8},
        {0x5A3A1E, 0xB67A3E, 0xEAB66A, 0xFFEDBE}, {0x5E3220, 0xAA663E, 0xDC9C68, 0xF9DAB4},
        // Lightning: blue-white sprint, storm blue and gold, thunder gold, violet plasma, sky cyan
        {0x1C4CB6, 0x48A6FF, 0xC6EFFF, 0xFFFFFF}, {0x12389A, 0x2C8AF2, 0xFFDA64, 0xFFFFFF}, {0x9C5C0A, 0xFFBA20, 0xFFEA8E, 0xFFFFFF},
        {0x4A1CB6, 0x7C6CFF, 0x8EF1FF, 0xFFFFFF}, {0x0C5A98, 0x34C6F0, 0xBEFAFF, 0xFFFFFF},
        // Poison: violet and lime, magenta sting, spider lime, frog azure and gold, septic yellow
        {0x3C1466, 0x8A3CD2, 0xB6EE58, 0xF6FFD4}, {0x4A0E50, 0xAE30B4, 0xF07CE2, 0xFFE6FA}, {0x284A0C, 0x76B61C, 0xC8F050, 0xFCFFE4},
        {0x0C1C58, 0x2E6EE0, 0x78E0FF, 0xFFE24C}, {0x2C380C, 0x76862A, 0xCACE52, 0xF8F6BC},
        // Magma: rebirth gold, black-crusted lava, blood-red hellfire
        {0xC24A08, 0xFF9A22, 0xFFDE6E, 0xFFFDEE}, {0x2A0E0A, 0xAE2A0E, 0xFF7418, 0xFFDC82}, {0x36040F, 0xC4122E, 0xFF4E3A, 0xFFC27C},
        // Glacial: packed snow, cut crystal, the blue of a winter storm
        {0x2C649C, 0x86C2EA, 0xDCF2FF, 0xFFFFFF}, {0x1674B4, 0x58DCF4, 0xCCFFFC, 0xFFFFFF}, {0x122A7A, 0x3672E2, 0x96D2FF, 0xF2FBFF},
        // Tidal: the deep, ink and violet, bright surf
        {0x07184A, 0x164EAE, 0x4CB0F2, 0xE6FAFF}, {0x160A32, 0x3E2C80, 0x7E76E2, 0xCCEEFF}, {0x0A6A7C, 0x1EC2BE, 0x94F6E0, 0xFFFFFF},
        // Thunder, all gold (owner, 2026-12-11): amber storm, white-hot yellow, pale silver gold
        {0x874004, 0xF29A10, 0xFFDC68, 0xFFFFF0}, {0xB47C00, 0xFFD414, 0xFFF592, 0xFFFFFF}, {0x8E7C58, 0xDCC68A, 0xFFF1C2, 0xFFFFFF},
        // Quake: savanna dust, moss and jade strata, granite with a hot core
        {0x483220, 0x9A7244, 0xD8B278, 0xFCE8C2}, {0x2C4632, 0x6C8A58, 0xB2C88E, 0xF0F8CE}, {0x2A2A32, 0x6A6870, 0xB6ACA2, 0xFFC468},
        // Venom: acid green, the yellow-green stare, violet plague
        {0x103A08, 0x3CA41C, 0xA2EA38, 0xF6FFC6}, {0x344604, 0x98B012, 0xE2EC46, 0xFFFFD8}, {0x2A0A46, 0x8226B6, 0xCC6AF2, 0xEAFFAE},
        // ElemenStaff: leaf green, fire red, pale ice, deep blue, stone, gold, dark green venom; Warhammer gold
        {0x1E5C22, 0x4FB63C, 0x9BE35C, 0xDDF7A6}, {0x8A1410, 0xEE4420, 0xFFA838, 0xFFF2BC}, {0x4680C2, 0x92D6FC, 0xDCF5FF, 0xFFFFFF}, {0x123A8E, 0x2C74E6, 0x86C6FF, 0xF2FBFF},
        {0x45423E, 0x87827A, 0xC4BEB2, 0xF4EFE4}, {0x8E5A06, 0xF8B71E, 0xFFE884, 0xFFFFFF}, {0x0E3A1E, 0x23803C, 0x7FDB4C, 0xEBFFC0}, {0x7E400A, 0xFFA326, 0xFFDC76, 0xFFFFF0},
        // Bosses: thorny olive, spirit green with resin; violet-white powder, glacier cyan; night violet, spore light on purple;
        // warm dune, sunlit amber; clear reef, black-teal trench; coals under crust, dragon fire
        {0x32300E, 0x748026, 0xC2D45A, 0xF8FFC4}, {0x1A4824, 0x4E9C38, 0xB8E858, 0xFFF4AE}, {0x4C5C9A, 0xA8BEEA, 0xE6EEFF, 0xFFFFFF}, {0x0C3A88, 0x2C98E8, 0x96ECFF, 0xFFFFFF},
        {0x120720, 0x40215E, 0x8E50C6, 0xE8C6FF}, {0x260E4C, 0x7236BC, 0xCC8CFF, 0xF0FFBE}, {0x6A3C16, 0xC2803A, 0xF0C47C, 0xFFF2D0}, {0x7C3206, 0xEA8A1C, 0xFFD058, 0xFFFCE2},
        {0x08466C, 0x1C92CC, 0x82E2F4, 0xFFFFFF}, {0x0A1C46, 0x2560A4, 0x62C4E0, 0xE4FFFA}, {0x2C0C08, 0xC6340C, 0xFF8826, 0xFFE8A0}, {0x3C0606, 0xE02608, 0xFFA222, 0xFFF8D0},
        // Celestials: jade, starlit periwinkle, void with a pink core, high noon, royal blue to cyan, white-hot from oxblood
        {0x0F4A34, 0x2BB366, 0x8EEA6C, 0xE8FFB8}, {0x24407E, 0x6FA8F0, 0xC4E2FF, 0xFFFFFF}, {0x1A0838, 0x5B2BB4, 0xB46BFF, 0xFFD6FF}, {0xA8560A, 0xFFB52E, 0xFFE58A, 0xFFF9DC},
        {0x0C2E7A, 0x1E86E6, 0x6FE0F6, 0xF6FFFF}, {0x4A0A10, 0xF0440E, 0xFFB02E, 0xFFF6C8},
        // Shared
        {0x1E1A1A, 0x3E3836, 0x66605C, 0x96908A}, {0x8CA4B4, 0xC4D6E0, 0xEAF4F8, 0xFFFFFF}, {0x7A6446, 0xB49A70, 0xDCC8A0, 0xF8EED8},
        {0x9CC4E4, 0xD6ECFA, 0xF6FCFF, 0xFFFFFF}, {0x5AA0DC, 0xB6E4FA, 0xECFAFF, 0xFFFFFF}, {0xB4B4BE, 0xE4E4EA, 0xFFFFFF, 0xFFFFFF}, {0xF2BC50, 0xFFDC82, 0xFFF0B4, 0xFFF6D2},
    };
    const unsigned int c = kTones[static_cast<std::size_t>(ramp)][std::clamp(tone, 0, 3)];
    return Color{static_cast<unsigned char>(c >> 16), static_cast<unsigned char>((c >> 8) & 255u), static_cast<unsigned char>(c & 255u), 255};
}

const char* VfxSpriteName(VfxSprite sprite) {
    switch (sprite) {
        case VfxSprite::None: return "none";
        case VfxSprite::SoftGlow: return "common/soft_glow";
        case VfxSprite::Ring: return "common/ring";
        case VfxSprite::Spark: return "common/spark";
        case VfxSprite::Star4: return "common/star4";
        case VfxSprite::Smoke: return "common/smoke";
        case VfxSprite::Dust: return "common/dust";
        case VfxSprite::VenomSkull: return "poison/skull";
        case VfxSprite::Heart: return "common/heart";
        case VfxSprite::WoodChip: return "common/wood_chip";
        case VfxSprite::Leaf: return "common/leaf";
        case VfxSprite::Debris: return "common/debris";
        case VfxSprite::Droplet: return "common/droplet";
        case VfxSprite::Flame1: return "fire/flame_1";
        case VfxSprite::Flame2: return "fire/flame_2";
        case VfxSprite::Flame3: return "fire/flame_3";
        case VfxSprite::FireBurst: return "fire/fire_burst";
        case VfxSprite::Scorch: return "fire/scorch";
        case VfxSprite::VenomBlob: return "poison/venom_blob";
        case VfxSprite::Stream1: return "poison/stream_1";
        case VfxSprite::Stream2: return "poison/stream_2";
        case VfxSprite::Stream3: return "poison/stream_3";
        case VfxSprite::Splash: return "poison/splash";
        case VfxSprite::Bubble1: return "poison/bubble_1";
        case VfxSprite::Bubble2: return "poison/bubble_2";
        case VfxSprite::BubblePop: return "poison/bubble_pop";
        case VfxSprite::Mist: return "poison/mist";
        case VfxSprite::Puddle: return "poison/puddle";
        case VfxSprite::CurseEye: return "poison/curse_eye";
        case VfxSprite::PetrifyShell: return "stone/petrify_shell";
        case VfxSprite::PetrifyCracks: return "stone/petrify_cracks";
        case VfxSprite::Crystal: return "stone/crystal";
        case VfxSprite::IceShard: return "ice/shard";
        case VfxSprite::IceFeather: return "ice/feather";
        case VfxSprite::IceCluster1: return "ice/cluster_1";
        case VfxSprite::IceCluster2: return "ice/cluster_2";
        case VfxSprite::IceCluster3: return "ice/cluster_3";
        case VfxSprite::IceSnow: return "ice/snow";
        case VfxSprite::IceMist: return "ice/mist";
        case VfxSprite::IceWind: return "ice/wind";
        case VfxSprite::IceFrost: return "ice/frost";
        case VfxSprite::IceShell: return "ice/shell";
        case VfxSprite::Count: break;
        case VfxSprite::WaterOrb: return "water/orb";
        case VfxSprite::WaterJet: return "water/jet";
        case VfxSprite::WaterWave: return "water/wave";
        case VfxSprite::WaterSplash: return "water/splash";
        case VfxSprite::WaterRipple: return "water/ripple";
        case VfxSprite::WaterShield: return "water/shield";
        case VfxSprite::EarthRock: return "earth/rock";
        case VfxSprite::EarthPillar: return "earth/pillar";
        case VfxSprite::EarthCracks: return "earth/cracks";
        case VfxSprite::ElectricArc: return "lightning/arc";
        case VfxSprite::ElectricFlash: return "lightning/flash";
        case VfxSprite::StormFeather: return "beast/storm_feather";
        case VfxSprite::Plasma: return "beast/plasma";
        case VfxSprite::SilkWrap: return "beast/silk_wrap";
        case VfxSprite::FrogDrop: return "beast/frog_drop";
        case VfxSprite::FrogSplat: return "beast/frog_splat";
        case VfxSprite::ClawMarks: return "beast/claw_marks";
        case VfxSprite::BiteMarks: return "beast/bite_marks";
        case VfxSprite::PawPrint: return "beast/paw_print";
        case VfxSprite::HoofPrint: return "beast/hoof_print";
        case VfxSprite::RoundPrint: return "beast/round_print";
        case VfxSprite::Rosette: return "beast/rosette";
        case VfxSprite::Aurora: return "beast/aurora";
        case VfxSprite::Sucker: return "beast/sucker";
        case VfxSprite::Tusk: return "beast/tusk";
        case VfxSprite::ManeFlare: return "beast/mane_flare";
        case VfxSprite::HexShell: return "beast/hex_shell";
        case VfxSprite::Pincer: return "beast/pincer";
        case VfxSprite::PincerLeft: return "beast/pincer_left";
        case VfxSprite::Stinger: return "beast/stinger";
        case VfxSprite::TigerSpirit: return "beast/tiger_spirit";
        case VfxSprite::FlameClaw: return "beast/flame_claw";
        case VfxSprite::StripeScorch: return "beast/stripe_scorch";
        case VfxSprite::KomodoJaw: return "beast/komodo_jaw";
        case VfxSprite::HairTuft: return "beast/hair_tuft";
        case VfxSprite::StormEagle: return "beast/storm_eagle";
        case VfxSprite::FalconStoop: return "beast/falcon_stoop";
        case VfxSprite::JaguarSpirit: return "beast/jaguar_spirit";
        case VfxSprite::SalamanderSpirit: return "beast/salamander_spirit";
        case VfxSprite::FireWhirl: return "beast/fire_whirl";
        case VfxSprite::FrostSpike: return "beast/frost_spike";
        case VfxSprite::StoneSpike: return "beast/stone_spike";
        case VfxSprite::Geyser: return "beast/geyser";
        case VfxSprite::DeathSkull: return "beast/death_skull";
        case VfxSprite::FireHound: return "beast/fire_hound";
        case VfxSprite::SunLion: return "beast/sun_lion";
        case VfxSprite::IceBear: return "beast/ice_bear";
        case VfxSprite::Tentacle: return "beast/tentacle";
        case VfxSprite::LavaPillar: return "mythic/lava_pillar";
        case VfxSprite::VolcanoCone: return "mythic/volcano_cone";
        case VfxSprite::MagmaCrack: return "mythic/magma_crack";
        case VfxSprite::LavaPool: return "mythic/lava_pool";
        case VfxSprite::LavaBlob: return "mythic/lava_blob";
        case VfxSprite::VolcanicRock: return "mythic/volcanic_rock";
        case VfxSprite::MagmaFeather: return "mythic/magma_feather";
        case VfxSprite::PhoenixSpirit: return "mythic/phoenix_spirit";
        case VfxSprite::HellMaw: return "mythic/hell_maw";
        case VfxSprite::MagmaFang: return "mythic/magma_fang";
        case VfxSprite::MoltenClaw: return "mythic/molten_claw";
        case VfxSprite::MagmaSerpent: return "mythic/magma_serpent";
        case VfxSprite::GlacialPillar: return "glacial/ice_pillar";
        case VfxSprite::GlacialBlock: return "glacial/ice_block";
        case VfxSprite::GlacialLance: return "glacial/ice_lance";
        case VfxSprite::FrostCrack: return "glacial/frost_crack";
        case VfxSprite::FrozenGround: return "glacial/frozen_ground";
        case VfxSprite::GlacialTomb: return "glacial/ice_tomb";
        case VfxSprite::GlacialCrystals: return "glacial/ice_crystals";
        case VfxSprite::YetiSpirit: return "glacial/yeti_spirit";
        case VfxSprite::QilinSpirit: return "glacial/qilin_spirit";
        case VfxSprite::WyrmSpirit: return "glacial/wyrm_spirit";
        case VfxSprite::FrostBeam: return "glacial/frost_beam";
        case VfxSprite::BlizzardCurl: return "glacial/blizzard_curl";
        case VfxSprite::TidalWave: return "tidal/tidal_wave";
        case VfxSprite::WaterSpout: return "tidal/water_spout";
        case VfxSprite::Whirlpool: return "tidal/whirlpool";
        case VfxSprite::KrakenArm: return "tidal/kraken_arm";
        case VfxSprite::TideSpear: return "tidal/tide_spear";
        case VfxSprite::PressureBurst: return "tidal/pressure_burst";
        case VfxSprite::WetGround: return "tidal/wet_ground";
        case VfxSprite::LeviathanSpirit: return "tidal/leviathan_spirit";
        case VfxSprite::KrakenSpirit: return "tidal/kraken_spirit";
        case VfxSprite::HippocampusSpirit: return "tidal/hippocampus_spirit";
        case VfxSprite::SeaCrystal: return "tidal/sea_crystal";
        case VfxSprite::KrakenMaelstrom: return "tidal/kraken_maelstrom";
        case VfxSprite::StormCloud: return "thunder/storm_cloud";
        case VfxSprite::LightningScorch: return "thunder/lightning_scorch";
        case VfxSprite::ThunderBurst: return "thunder/thunder_burst";
        case VfxSprite::ThunderClaw: return "thunder/thunder_claw";
        case VfxSprite::ThunderQuill: return "thunder/thunder_quill";
        case VfxSprite::StormCyclone: return "thunder/storm_cyclone";
        case VfxSprite::ThunderbirdSpirit: return "thunder/thunderbird_spirit";
        case VfxSprite::RaijuSpirit: return "thunder/raiju_spirit";
        case VfxSprite::PegasusSpirit: return "thunder/pegasus_spirit";
        case VfxSprite::StormCrystal: return "thunder/storm_crystal";
        case VfxSprite::QuakeBoulder: return "quake/boulder";
        case VfxSprite::StonePillar: return "quake/stone_pillar";
        case VfxSprite::StrataPlate: return "quake/strata_plate";
        case VfxSprite::SeismicCrack: return "quake/seismic_crack";
        case VfxSprite::QuakeFissure: return "quake/quake_fissure";
        case VfxSprite::Rubble: return "quake/rubble";
        case VfxSprite::StoneWall: return "quake/stone_wall";
        case VfxSprite::StoneTalon: return "quake/stone_talon";
        case VfxSprite::RockShard: return "quake/rock_shard";
        case VfxSprite::DustCloud: return "quake/dust_cloud";
        case VfxSprite::QuakeCrystal: return "quake/quake_crystal";
        case VfxSprite::BehemothSpirit: return "quake/behemoth_spirit";
        case VfxSprite::TurtleSpirit: return "quake/turtle_spirit";
        case VfxSprite::GargoyleSpirit: return "quake/gargoyle_spirit";
        case VfxSprite::ToxicCloud: return "venom/toxic_cloud";
        case VfxSprite::AcidPool: return "venom/acid_pool";
        case VfxSprite::CorrodeMark: return "venom/corrode_mark";
        case VfxSprite::VenomSplash: return "venom/venom_splash";
        case VfxSprite::VenomDrop: return "venom/venom_drop";
        case VfxSprite::VenomGlob: return "venom/venom_glob";
        case VfxSprite::VenomSpike: return "venom/venom_spike";
        case VfxSprite::PlagueSpike: return "venom/plague_spike";
        case VfxSprite::FangMark: return "venom/fang_mark";
        case VfxSprite::VenomRake: return "venom/venom_rake";
        case VfxSprite::SerpentHead: return "venom/serpent_head";
        case VfxSprite::MantiStinger: return "venom/stinger";
        case VfxSprite::GazeEye: return "venom/gaze_eye";
        case VfxSprite::HydraSpirit: return "venom/hydra_spirit";
        case VfxSprite::BasiliskSpirit: return "venom/basilisk_spirit";
        case VfxSprite::ManticoreSpirit: return "venom/manticore_spirit";
        case VfxSprite::CelestialShardVerdant: return "celestial/shard_verdant";
        case VfxSprite::CelestialShardGlacial: return "celestial/shard_glacial";
        case VfxSprite::CelestialShardShadow: return "celestial/shard_shadow";
        case VfxSprite::CelestialShardSolar: return "celestial/shard_solar";
        case VfxSprite::CelestialShardTidal: return "celestial/shard_tidal";
        case VfxSprite::CelestialShardMagma: return "celestial/shard_magma";
        case VfxSprite::CelestialSpireVerdant: return "celestial/spire_verdant";
        case VfxSprite::CelestialSpireGlacial: return "celestial/spire_glacial";
        case VfxSprite::CelestialSpireShadow: return "celestial/spire_shadow";
        case VfxSprite::CelestialSpireSolar: return "celestial/spire_solar";
        case VfxSprite::CelestialSpireTidal: return "celestial/spire_tidal";
        case VfxSprite::CelestialSpireMagma: return "celestial/spire_magma";
    }
    return "none";
}

namespace {
constexpr std::size_t kMaxDecals = 64;
constexpr std::size_t kMaxShockwaves = 32;
constexpr float kQualityDensity[4] = {0.35f, 0.65f, 1.0f, 1.3f};
// Bodies of energy and broken ground alive at once, per VFX Quality.
constexpr std::size_t kMaxFields[4] = {56, 90, 150, 220};
constexpr std::size_t kMaxBreaks[4] = {1, 3, 6, 9};
}  // namespace

EffectsSystem::EffectsSystem(std::size_t maxParticles) : particles_(std::max<std::size_t>(16, maxParticles)) {}

float EffectsSystem::Random(float lo, float hi) {
    if (hi <= lo) return lo;
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng_);
}

void EffectsSystem::SetQuality(int level) {
    quality_ = std::clamp(level, 0, 3);
    density_ = kQualityDensity[quality_];
}

float EffectsSystem::TakeShake() {
    const float t = pendingTrauma_;
    pendingTrauma_ = 0.0f;
    return t;
}

Particle& EffectsSystem::NextSlot() {
    // Pool: the next free slot. Only a full pool cuts a live particle short (about the oldest one).
    if (alive_ < static_cast<int>(particles_.size())) {
        while (particles_[cursor_].alive) cursor_ = (cursor_ + 1) % particles_.size();
        ++alive_;
    } else {
        ++overwritten_;
    }
    Particle& p = particles_[cursor_];
    cursor_ = (cursor_ + 1) % particles_.size();
    return p;
}

void EffectsSystem::Emit(const VfxSpec& spec, Vector2 position, int count) { Emit(spec, position, count, spec.direction); }

void EffectsSystem::Emit(const VfxSpec& spec, Vector2 position, int count, float direction) {
    // Quality scales the count; essential particles never drop below one per call.
    int n = static_cast<int>(std::lround(static_cast<float>(count) * density_));
    if (spec.essential) n = std::max(n, std::min(count, std::max(1, static_cast<int>(std::lround(count * 0.5f)))));
    for (int i = 0; i < n; ++i) {
        Particle& p = NextSlot();
        p = Particle{};
        const float a = direction + Random(-0.5f, 0.5f) * spec.spread;
        const float speed = Random(spec.speedMin, spec.speedMax);
        const float r = spec.spawnRadius > 0.0f ? spec.spawnRadius * std::sqrt(Random(0.0f, 1.0f)) : 0.0f;
        const float ra = Random(0.0f, kTau);
        p.position = {position.x + std::cos(ra) * r, position.y + std::sin(ra) * r};
        p.velocity = Scale(FromAngle(a), speed);
        p.maxLife = Random(spec.lifeMin, std::max(spec.lifeMin, spec.lifeMax));
        p.life = p.maxLife;
        p.size = Random(spec.sizeMin, std::max(spec.sizeMin, spec.sizeMax));
        p.drag = spec.drag;
        p.color = spec.color0;
        p.color1 = spec.color1;
        p.color2 = spec.color2;
        p.alpha0 = spec.alpha0;
        p.alpha1 = spec.alpha1;
        p.alpha2 = spec.alpha2;
        p.sizeEnd = spec.sizeEnd;
        p.popIn = spec.popIn;
        p.gravity = spec.gravity;
        p.stretch = spec.stretch;
        p.alignToVelocity = spec.alignToVelocity;
        p.spin = Random(spec.spinMin, spec.spinMax) * (Random(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f);
        p.angle = spec.randomAngle ? Random(0.0f, kTau) : spec.angle;
        p.sprite = spec.sprite == VfxSprite::None ? VfxSprite::SoftGlow : spec.sprite;
        p.blend = spec.blend;
        p.layer = spec.layer;
        p.frames = static_cast<std::uint8_t>(std::clamp(spec.frames, 1, 8));
        p.frameRate = spec.frameRate;
        p.frame0 = static_cast<std::uint8_t>(p.frames > 1 ? static_cast<int>(Random(0.0f, static_cast<float>(p.frames) - 0.001f)) : 0);
        if (spec.playOnce && p.frames > 1) {  // first frame to last, once, over this particle's life
            p.frame0 = 0;
            p.frameRate = static_cast<float>(p.frames) / std::max(0.01f, p.maxLife);
        }
        p.delay = std::max(0.0f, spec.delay) + emitDelay_;
        p.mirror = spec.mirror;
        if (spec.fall > 0.0f) {
            p.fall = spec.fall;
            p.vz = Random(spec.liftMin, std::max(spec.liftMin, spec.liftMax));
            p.z = std::max(0.5f, spec.height);
            p.bounce = spec.bounce;
        }
        p.alive = true;
    }
}

void EffectsSystem::EmitRate(const VfxSpec& spec, Vector2 position, float perSecond, float dt, float& accumulator) {
    accumulator += perSecond * dt * density_;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        const float saved = density_;
        density_ = 1.0f;  // already scaled above
        Emit(spec, position, 1);
        density_ = saved;
    }
}

void EffectsSystem::Decal(const VfxDecal& decal) {
    if (decals_.size() >= kMaxDecals) decals_.erase(decals_.begin());  // oldest goes first
    decals_.push_back(decal);
    decals_.back().delay += emitDelay_;
}

void EffectsSystem::Shockwave(const VfxShockwave& wave) {
    if (shockwaves_.size() >= kMaxShockwaves) shockwaves_.erase(shockwaves_.begin());
    shockwaves_.push_back(wave);
}

void EffectsSystem::Field(const VfxField& field) {
    // Low and Medium thin out the later beats of a skill; the blow itself is always drawn whole.
    if (quality_ < 2 && emitDelay_ > 0.02f && ++thinned_ % (quality_ == 0 ? 2 : 4) == 0) return;
    if (fields_.size() >= kMaxFields[quality_]) {  // full: the one nearest its end goes
        fields_.erase(std::min_element(fields_.begin(), fields_.end(),
                                       [](const VfxField& a, const VfxField& b) { return a.life - a.age + a.delay < b.life - b.age + b.delay; }));
    }
    fields_.push_back(field);
    VfxField& f = fields_.back();
    f.delay += emitDelay_;
    f.age = 0.0f;
    f.seed = Random(0.0f, 1.0f);
}

void EffectsSystem::Break(const VfxBreak& scar) {
    // Too many: the one nearest its end is already closing, it goes. A small new one never closes a great crater that outlives it.
    if (breaks_.size() >= kMaxBreaks[quality_]) {
        const auto oldest = std::min_element(breaks_.begin(), breaks_.end(),
                                             [](const VfxBreak& a, const VfxBreak& b) { return a.life - a.age < b.life - b.age; });
        if (scar.radius < oldest->radius && scar.life < oldest->life - oldest->age) return;
        breaks_.erase(oldest);
    }
    breaks_.push_back(scar);
    VfxBreak& b = breaks_.back();
    b.delay += emitDelay_;
    b.age = 0.0f;
    b.seed = Random(1.0f, 900.0f);
}

void EffectsSystem::Clear() {
    for (Particle& p : particles_) p.alive = false;
    fields_.clear();
    breaks_.clear();
    decals_.clear();
    shockwaves_.clear();
    texts_.clear();
    rings_.clear();
    cones_.clear();
    bolts_.clear();
    delayedShakes_.clear();
    alive_ = 0;
    pendingTrauma_ = 0.0f;
    sounds_.clear();
    delayedSounds_.clear();
    emitDelay_ = 0.0f;
}

void EffectsSystem::Update(float dt) {
    alive_ = 0;
    for (Particle& p : particles_) {
        if (!p.alive) continue;
        if (p.delay > 0.0f) {  // waiting for its beat
            p.delay -= dt;
            ++alive_;
            continue;
        }
        p.life -= dt;
        if (p.life <= 0.0f) {
            p.alive = false;
            continue;
        }
        p.velocity.y += p.gravity * dt;
        p.position = Add(p.position, Scale(p.velocity, dt));
        p.velocity = Scale(p.velocity, std::exp(-p.drag * dt));
        p.angle += p.spin * dt;
        if (p.fall > 0.0f && !p.landed) {
            p.vz -= p.fall * dt;
            p.z += p.vz * dt;
            if (p.z <= 0.0f) {
                p.z = 0.0f;
                const float hit = -p.vz;
                p.vz = hit * p.bounce;
                p.velocity = Scale(p.velocity, 0.55f);
                p.spin *= 0.5f;
                if (p.bounce <= 0.0f) p.life = std::min(p.life, 0.10f);  // a drop: gone where it lands
                if (p.vz < 26.0f) {                                      // a stone: lies still
                    p.landed = true;
                    p.vz = 0.0f;
                    p.velocity = {0.0f, 0.0f};
                    p.spin = 0.0f;
                }
            }
        }
        ++alive_;
    }
    for (VfxField& f : fields_) {
        if (f.delay > 0.0f) { f.delay -= dt; continue; }
        f.age += dt;
        f.position = Add(f.position, Scale(f.velocity, dt));
        f.velocity = Scale(f.velocity, std::exp(-f.drag * dt));
    }
    fields_.erase(std::remove_if(fields_.begin(), fields_.end(), [](const VfxField& f) { return f.age >= f.life; }), fields_.end());
    for (VfxBreak& b : breaks_) {
        if (b.delay > 0.0f) b.delay -= dt;
        else b.age += dt;
    }
    breaks_.erase(std::remove_if(breaks_.begin(), breaks_.end(), [](const VfxBreak& b) { return b.age >= b.life; }), breaks_.end());
    for (VfxDecal& d : decals_) {
        if (d.delay > 0.0f) d.delay -= dt;
        else d.life -= dt;
    }
    // Delayed sounds (staggered skill beats) join the queue when their time comes.
    for (DelayedSound& s : delayedSounds_) {
        s.delay -= dt;
        if (s.delay <= 0.0f && sounds_.size() < 64) sounds_.push_back(s.cue);
    }
    delayedSounds_.erase(std::remove_if(delayedSounds_.begin(), delayedSounds_.end(), [](const DelayedSound& s) { return s.delay <= 0.0f; }),
                         delayedSounds_.end());
    decals_.erase(std::remove_if(decals_.begin(), decals_.end(), [](const VfxDecal& d) { return d.life <= 0.0f; }),
                  decals_.end());
    for (VfxShockwave& w : shockwaves_) w.life -= dt;
    shockwaves_.erase(std::remove_if(shockwaves_.begin(), shockwaves_.end(), [](const VfxShockwave& w) { return w.life <= 0.0f; }),
                      shockwaves_.end());
    for (FloatingText& t : texts_) {
        t.life -= dt;
        t.position.y -= 46.0f * dt;
    }
    texts_.erase(std::remove_if(texts_.begin(), texts_.end(), [](const FloatingText& t) { return t.life <= 0.0f; }),
                 texts_.end());
    for (ConeFlash& c : cones_) c.life -= dt;
    cones_.erase(std::remove_if(cones_.begin(), cones_.end(), [](const ConeFlash& c) { return c.life <= 0.0f; }),
                 cones_.end());
    for (LightningBolt& b : bolts_) {
        if (b.delay > 0.0f) { b.delay -= dt; continue; }  // waiting for its beat
        b.life -= dt;
    }
    for (auto& sh : delayedShakes_) {
        sh.first -= dt;
        if (sh.first <= 0.0f) pendingTrauma_ += sh.second;
    }
    delayedShakes_.erase(std::remove_if(delayedShakes_.begin(), delayedShakes_.end(),
                                        [](const std::pair<float, float>& sh) { return sh.first <= 0.0f; }),
                         delayedShakes_.end());
    bolts_.erase(std::remove_if(bolts_.begin(), bolts_.end(), [](const LightningBolt& b) { return b.life <= 0.0f; }),
                 bolts_.end());
    for (RingPulse& r : rings_) r.life -= dt;
    rings_.erase(std::remove_if(rings_.begin(), rings_.end(), [](const RingPulse& r) { return r.life <= 0.0f; }),
                 rings_.end());
}

void EffectsSystem::Burst(Vector2 position, int count, const BurstStyle& style) {
    const int n = static_cast<int>(std::lround(static_cast<float>(count) * density_));
    for (int i = 0; i < n; ++i) {
        Particle& p = NextSlot();
        p = Particle{};  // legacy look: sprite None (flat circle / square)
        const float angle = style.direction + Random(-0.5f, 0.5f) * style.spread;
        const float speed = Random(style.speedMin, style.speedMax);
        p.position = position;
        p.velocity = Scale(FromAngle(angle), speed);
        p.maxLife = style.life * Random(0.7f, 1.2f);
        p.life = p.maxLife;
        p.size = Random(style.sizeMin, style.sizeMax);
        p.drag = 3.5f;
        p.color = MixColor(style.colorA, style.colorB, Random(0.0f, 1.0f));
        p.square = style.squares;
        p.spin = Random(-8.0f, 8.0f);
        p.angle = Random(0.0f, kTau);
        p.alive = true;
    }
}

void EffectsSystem::Text(Vector2 position, std::string text, Color color, float size, float life) {
    if (texts_.size() > 48) texts_.erase(texts_.begin());
    FloatingText t;
    t.text = std::move(text);
    t.position = {position.x + Random(-8.0f, 8.0f), position.y};
    t.color = color;
    t.size = size;
    t.life = life;
    t.maxLife = life;
    texts_.push_back(std::move(t));
}

void EffectsSystem::Cone(Vector2 origin, float angle, float spread, float range, Color color, float life) {
    cones_.push_back(ConeFlash{origin, angle, spread, range, color, life, life});
}

void EffectsSystem::Bolt(Vector2 from, Vector2 to, Color color, float width, float life) {
    LightningBolt bolt;
    bolt.color = color;
    bolt.width = width;
    bolt.life = life;
    bolt.maxLife = life;
    bolt.delay = emitDelay_;
    const Vector2 d = Sub(to, from);
    const float len = Length(d);
    const Vector2 n = len > 0.0f ? Vector2{-d.y / len, d.x / len} : Vector2{0.0f, 0.0f};
    const int segments = std::max(3, static_cast<int>(len / 22.0f));
    bolt.points.push_back(from);
    for (int i = 1; i < segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float jitter = Random(-1.0f, 1.0f) * std::min(18.0f, len * 0.12f);
        bolt.points.push_back(Add(Add(from, Scale(d, t)), Scale(n, jitter)));
    }
    bolt.points.push_back(to);
    bolts_.push_back(std::move(bolt));
}

void EffectsSystem::BoltPath(std::vector<Vector2> points, Color color, float width, float life, Color core) {
    if (points.size() < 2 || bolts_.size() >= 400) return;  // a storm of bolts is capped
    LightningBolt bolt;
    bolt.points = std::move(points);
    bolt.color = color;
    bolt.width = width;
    bolt.life = life;
    bolt.maxLife = life;
    bolt.delay = emitDelay_;
    bolt.core = core;
    bolts_.push_back(std::move(bolt));
}

void EffectsSystem::Ring(Vector2 position, float maxRadius, Color color, float life) {
    rings_.push_back(RingPulse{position, color, maxRadius, life, life});
}

}  // namespace elymon
