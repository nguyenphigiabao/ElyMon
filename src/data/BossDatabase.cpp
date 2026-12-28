#include "data/BossDatabase.h"

#include <nlohmann/json.hpp>

#include "core/GameFiles.h"

namespace elymon {

namespace {
using json = nlohmann::json;

std::string Str(const json& n, const char* key, const std::string& fallback = {}) {
    return n.contains(key) && n.at(key).is_string() ? n.at(key).get<std::string>() : fallback;
}
float Num(const json& n, const char* key, float fallback) {
    return n.contains(key) && n.at(key).is_number() ? n.at(key).get<float>() : fallback;
}
int Int(const json& n, const char* key, int fallback) { return static_cast<int>(Num(n, key, static_cast<float>(fallback))); }

Biome ParseBiome(const std::string& s) {
    if (s == "FrozenTundra") return Biome::FrozenTundra;
    if (s == "ShadowWoods") return Biome::ShadowWoods;
    if (s == "GoldenDunes") return Biome::GoldenDunes;
    if (s == "AzureCoast") return Biome::AzureCoast;
    if (s == "InfernoHighlands") return Biome::InfernoHighlands;
    return Biome::VerdantForest;
}
}  // namespace

const BossMove* BossDef::Move(const std::string& moveId) const {
    for (const BossMove& m : moves) {
        if (m.id == moveId) return &m;
    }
    return nullptr;
}

int BossDatabase::IndexOf(const std::string& id) const {
    for (std::size_t i = 0; i < bosses_.size(); ++i) {
        if (bosses_[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

bool BossDatabase::Load(const std::string& path) {
    bosses_.clear();
    errors_.clear();
    return Append(path);
}

bool BossDatabase::Append(const std::string& path) {
    const std::size_t before = bosses_.size();
    std::string text;
    if (!files::ReadText(path, text)) {
        errors_.push_back("Could not open " + path);
        return false;
    }
    try {
        const json root = json::parse(text);
        if (root.contains("rules")) {
            const json& r = root.at("rules");
            rules_.subRespawn = Num(r, "subRespawn", rules_.subRespawn);
            rules_.subCampDistance = Num(r, "subCampDistance", rules_.subCampDistance);
            rules_.subSpawnDistance = Num(r, "subSpawnDistance", rules_.subSpawnDistance);
            rules_.arenaRadius = Num(r, "arenaRadius", rules_.arenaRadius);
            rules_.leaveSeconds = Num(r, "leaveSeconds", rules_.leaveSeconds);
            rules_.offerRange = Num(r, "offerRange", rules_.offerRange);
            rules_.subExpPct = Int(r, "subExpPct", rules_.subExpPct);
            rules_.mainExpPct = Int(r, "mainExpPct", rules_.mainExpPct);
        }
        for (const json& n : root.at("bosses")) {
            BossDef d;
            d.id = Str(n, "id");
            if (d.id.empty()) {
                errors_.push_back("boss without an id");
                continue;
            }
            d.name = Str(n, "name", d.id);
            d.title = Str(n, "title");
            d.description = Str(n, "description");
            d.biome = ParseBiome(Str(n, "biome"));
            const std::string tier = Str(n, "tier");
            d.tier = tier == "main" ? BossTier::Main : tier == "celestial" ? BossTier::Celestial : BossTier::Sub;
            const std::string crystal = Str(n, "crystal", "small");
            d.crystalTier = crystal == "ancient" ? 2 : crystal == "large" ? 1 : 0;
            d.build = Str(n, "build", "s") == "h" ? 'h' : 's';
            d.levelMin = Int(n, "levelMin", Int(n, "level", d.level));
            d.levelMax = Int(n, "levelMax", d.levelMin);
            d.expMin = Int(n, "expMin", Int(n, "exp", d.exp));
            d.expMax = Int(n, "expMax", d.expMin);
            d.level = Int(n, "level", d.level);
            d.hp = Num(n, "hp", d.hp);
            d.defense = Num(n, "defense", d.defense);
            d.speed = Num(n, "speed", d.speed);
            d.radius = Num(n, "radius", d.radius);
            d.artRadius = Num(n, "artRadius", d.radius);
            d.detect = Num(n, "detect", d.detect);
            d.leash = Num(n, "leash", d.leash);
            d.enrageAt = Num(n, "enrageAt", d.enrageAt);
            d.exp = Int(n, "exp", d.exp);
            d.petExp = Int(n, "petExp", d.petExp);
            d.gold = Int(n, "gold", d.gold);
            d.shards = Int(n, "shards", d.shards);
            d.summonLevel = Int(n, "summonLevel", 0);
            d.bossCores = Int(n, "bossCores", d.bossCores);
            d.nodes = Int(n, "nodes", 0);
            d.nodeHp = Num(n, "nodeHp", d.nodeHp);
            d.armor = Num(n, "armor", 0.0f);
            d.exposedSeconds = Num(n, "exposedSeconds", d.exposedSeconds);
            d.exposedBonus = Num(n, "exposedBonus", d.exposedBonus);
            d.airborneTaken = Num(n, "airborneTaken", d.airborneTaken);
            d.nodeRing = Num(n, "nodeRing", 0.0f);
            d.severs = Int(n, "tentacles", 0);
            d.regen = Num(n, "regen", 0.0f);
            d.enrageShield = Num(n, "enrageShield", 0.0f);
            d.scaleArmor = Num(n, "scaleArmor", 0.0f);
            d.aquatic = n.contains("aquatic") && n.at("aquatic").is_boolean() && n.at("aquatic").get<bool>();
            if (n.contains("summon")) {
                d.summonItem = ItemFromKey(Str(n, "summon"));
                if (d.summonItem == ItemId::None) errors_.push_back(d.id + ": unknown summon item '" + Str(n, "summon") + "'");
            }
            d.shrineName = Str(n, "shrine", d.shrineName);
            d.openText = Str(n, "openText", d.openText);
            d.exposedLabel = Str(n, "exposedLabel", d.exposedLabel);
            d.exposedMessage = Str(n, "exposedMessage", d.exposedMessage);
            d.nodeLabel = Str(n, "nodeLabel", d.nodeLabel);
            d.nodeMessage = Str(n, "nodeMessage", d.nodeMessage);
            d.roarSound = Str(n, "roarSound", "boss/boar_roar");
            d.hurtSound = Str(n, "hurtSound", "boss/boar_hurt");
            d.dieSound = Str(n, "dieSound", "boss/boar_die");
            if (n.contains("drops")) {
                for (const json& x : n.at("drops")) {
                    BossDrop drop{ItemFromKey(Str(x, "item")), Int(x, "count", 1)};
                    if (drop.item == ItemId::None) errors_.push_back(d.id + ": unknown drop '" + Str(x, "item") + "'");
                    else d.drops.push_back(drop);
                }
            }
            for (const json& x : n.at("moves")) {
                BossMove m;
                m.id = Str(x, "id");
                m.kind = Str(x, "kind", m.id);
                m.damage = Num(x, "damage", m.damage);
                m.windup = Num(x, "windup", m.windup);
                m.recover = Num(x, "recover", m.recover);
                m.cooldown = Num(x, "cooldown", m.cooldown);
                m.range = Num(x, "range", m.range);
                m.radius = Num(x, "radius", m.radius);
                m.width = Num(x, "width", m.width);
                m.spread = Num(x, "spread", m.spread);
                m.speed = Num(x, "speed", m.speed);
                m.duration = Num(x, "duration", m.duration);
                m.slow = Num(x, "slow", m.slow);
                m.root = Num(x, "root", m.root);
                m.count = Int(x, "count", m.count);
                m.poison = Num(x, "poison", 0.0f);
                m.stun = Num(x, "stun", 0.0f);
                m.frost = Int(x, "frost", 0);
                m.bind = Num(x, "bind", 0.0f);
                m.burn = Num(x, "burn", 0.0f);
                d.moves.push_back(m);
            }
            bosses_.push_back(std::move(d));
        }
    } catch (const json::exception& e) {
        errors_.push_back(path + ": " + e.what());
        bosses_.resize(before);
        return false;
    }
    return bosses_.size() > before;
}

}  // namespace elymon
