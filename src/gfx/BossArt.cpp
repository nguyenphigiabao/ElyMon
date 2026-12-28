#include "gfx/BossArt.h"

#include <memory>
#include <vector>

#include "core/GameFiles.h"
#include "core/Inventory.h"
#include "gfx/ItemArt.h"
#include "gfx/PetArt.h"
#include "gfx/ProceduralArt.h"
#include "gfx/SvgLite.h"
#include "raylib.h"

namespace elymon {

namespace {
void RegisterPart(AssetManager& assets, const std::string& path, const std::string& id, float supersample, float baseRadius) {
    if (!files::Exists(path)) {
        TraceLog(LOG_WARNING, "BOSSES: missing art '%s'", path.c_str());
        return;
    }
    svg::Document doc = svg::Load(path);
    if (!doc.ok) {
        TraceLog(LOG_WARNING, "SVG: %s", doc.error.c_str());
        return;
    }
    const float units = doc.unitsPerWorld > 0.0f ? doc.unitsPerWorld : 4.0f;
    SpriteDefinition def;
    def.id = id;
    def.worldWidth = doc.viewBox.width / units;
    def.worldHeight = doc.viewBox.height / units;
    def.baseRadius = baseRadius;
    def.supersample = supersample;
    def.pivot = {(doc.pivot.x - doc.viewBox.x) / doc.viewBox.width, (doc.pivot.y - doc.viewBox.y) / doc.viewBox.height};
    auto shared = std::make_shared<svg::Document>(std::move(doc));
    def.painter = [shared, units](const BakeCanvas& c) {
        const float ppu = c.scale / units;
        svg::Rasterize(*shared, {c.center.x - shared->viewBox.width * ppu * 0.5f, c.center.y - shared->viewBox.height * ppu * 0.5f}, ppu);
    };
    assets.Register(std::move(def));
}
}  // namespace

std::string BossSpriteId(const std::string& set, const std::string& part) { return "bosses/" + set + "/" + part; }

void RegisterBossArt(AssetManager& assets, const std::string& assetRoot) {
    std::string root = assetRoot;
    if (!root.empty() && root.back() != '/') root += '/';
    struct Set {
        const char* name;
        std::vector<const char*> parts;
        float supersample;
    };
    // Bosses are drawn 3-5 times larger than pets, so their parts bake at a higher resolution.
    const std::vector<Set> sets = {
        {"brambleback", {"body", "mane", "head", "ear", "hoof", "tail"}, 8.0f},
        {"ancient_treant", {"body", "core", "pad", "arm", "fist", "head", "antler", "root", "node", "node_broken"}, 9.0f},
        {"verdant", {"bramble", "root_spike", "log", "leaf_blade", "shrine"}, 6.0f},
        {"rimefang", {"body", "crest", "mane", "head", "ear", "hoof", "tail"}, 8.0f},
        {"frostwing_dragon", {"body", "crest", "core", "neck", "head", "wing", "tail", "tail_tip", "leg"}, 8.0f},
        {"tundra", {"ice_spike", "frost_patch", "snowball", "icicle", "shrine"}, 6.0f},
        {"sandscar_scorpion", {"body", "leg", "claw", "tail"}, 8.0f},
        {"thorn_colossus", {"body", "arm", "foot", "mask", "cactus", "core", "shutter"}, 9.0f},
        {"dunes", {"shrine"}, 6.0f},
        {"duskweaver", {"body", "crest", "mane", "head", "ear", "hoof", "tail"}, 8.0f},
        {"mycelium_king", {"cap", "crown", "gills", "face", "tendril", "base"}, 8.0f},
        {"reefbreaker", {"body", "wing", "tail"}, 8.0f},
        {"abyssal_kraken", {"mantle", "face", "eye"}, 9.0f},
        {"coast", {"shrine", "coral", "ink_pool", "ink_blob"}, 6.0f},
        {"cindermaw", {"body", "spikes", "head", "leg", "tail", "tail_tip"}, 8.0f},
        {"infernal_dragon", {"body", "spines", "core", "plate", "neck", "head", "wing", "leg", "tail", "tail_tip"}, 8.0f},
        {"inferno", {"shrine", "coal", "meteor", "magma_rock", "crack"}, 6.0f},
        {"shadow", {"nest", "nest_broken", "sporeling", "sporeling_light", "sporeling_cap", "sporeling_arm", "sporeling_foot", "spore_pod", "mushroom", "shrine", "web"}, 6.0f},
    };
    for (const Set& s : sets) {
        for (const char* part : s.parts) {
            RegisterPart(assets, root + "svg/bosses/" + s.name + "/" + part + ".svg", BossSpriteId(s.name, part), s.supersample,
                         sprites::kPetArtRadius);
        }
    }
    RegisterPart(assets, root + "svg/bosses/verdant/heartseed.svg", ItemSpriteId(ItemId::Heartseed), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/bosses/tundra/rime_crystal.svg", ItemSpriteId(ItemId::RimeCrystal), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/bosses/dunes/sunscar_relic.svg", ItemSpriteId(ItemId::SunscarRelic), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/bosses/dunes/sub_boss_core.svg", ItemSpriteId(ItemId::SubBossCore), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/bosses/shadow/dusk_spore.svg", ItemSpriteId(ItemId::DuskSpore), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/bosses/coast/abyssal_conch.svg", ItemSpriteId(ItemId::AbyssalConch), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/bosses/inferno/inferno_heart.svg", ItemSpriteId(ItemId::InfernoHeart), 6.0f, 16.0f);
    // Celestial Crystal System art (tools/gen_celestial_svg.py): 18 crystals, 12 bodies, 6 shards.
    {
        const char* biomes[6] = {"verdant", "glacial", "shadow", "solar", "tidal", "magma"};
        const char* tiers[3] = {"small", "large", "ancient"};
        const float crystalSs[3] = {6.0f, 4.0f, 3.0f};  // big crystals bake at a lower density (they are drawn ~1.1x)
        for (const char* b : biomes) {
            for (int t = 0; t < 3; ++t) {
                const std::string name = std::string(b) + "_" + tiers[t];
                RegisterPart(assets, root + "svg/celestial/crystals/" + name + ".svg", "celestial/crystal/" + name, crystalSs[t] * 1.6f,
                             sprites::kPetArtRadius);
            }
            RegisterPart(assets, root + "svg/celestial/shards/" + std::string(b) + ".svg", std::string("celestial/shard/") + b, 6.0f,
                         sprites::kPetArtRadius);
            for (const char* build : {"_s", "_h"}) {
                for (const char* part : {"body", "head", "arm", "leg", "crown", "core"}) {
                    const std::string set = std::string(b) + build;
                    RegisterPart(assets, root + "svg/celestial/" + set + "/" + part + ".svg", "celestial/" + set + "/" + part, 8.0f,
                                 sprites::kPetArtRadius);
                }
            }
        }
    }
    // Celestial drops (tools/gen_celestial_svg.py).
    RegisterPart(assets, root + "svg/items/celestial_shard.svg", ItemSpriteId(ItemId::CelestialShard), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/items/elemental_core.svg", ItemSpriteId(ItemId::ElementalCore), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/items/crystal_essence.svg", ItemSpriteId(ItemId::CrystalEssence), 6.0f, 16.0f);
    // Equipment (tools/gen_gear_svg.py).
    RegisterPart(assets, root + "svg/items/duckfeed_boots.svg", ItemSpriteId(ItemId::DuckFeedBoots), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/items/pet_float.svg", ItemSpriteId(ItemId::PetFloat), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/items/saddle.svg", ItemSpriteId(ItemId::Saddle), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/items/serpent_fang.svg", ItemSpriteId(ItemId::SerpentFang), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/items/serpent_fang_held.svg", "serpent_fang_held", 4.0f, 40.0f);
    RegisterPart(assets, root + "svg/items/execution_cleaver.svg", ItemSpriteId(ItemId::ExecutionCleaver), 6.0f, 16.0f);
    RegisterPart(assets, root + "svg/items/execution_cleaver_held.svg", "execution_cleaver_held", 4.0f, 40.0f);
}

}  // namespace elymon
