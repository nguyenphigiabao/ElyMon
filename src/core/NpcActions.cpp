// NPCs & Quests (2026-12-16): where the twelve quest givers stand, talking, accepting and turning in quests.
// docs/NPC_QUEST_DESIGN.md. The quest data itself lives in core/Quests.cpp.
#include <algorithm>
#include <cmath>
#include <random>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kQuestGold{255, 214, 92, 255};
constexpr Color kQuestBlue{150, 220, 255, 255};
constexpr Color kQuestGood{190, 255, 170, 255};
constexpr float kPairMin = 260.0f;   // the two NPCs of a biome stand near each other ...
constexpr float kPairMax = 560.0f;
constexpr float kNpcSpacing = 220.0f;  // ... but never on top of anyone

int RegionShowing(const Terrain& t, Biome biome) {
    for (int r = 0; r < kRegionCount; ++r) {
        if (t.Assignment()[static_cast<std::size_t>(r)] == biome) return r;
    }
    return -1;
}

struct KeepOut {
    std::vector<ClearCircle> hard;  // bosses, arenas, camp, landmarks, buildings: never relaxed
    std::vector<ClearCircle> soft;  // dangerous nests, crystals: shrunk when nothing else fits
};

bool Inside(const std::vector<ClearCircle>& list, Vector2 p, float scale) {
    return std::any_of(list.begin(), list.end(), [&](const ClearCircle& c) { return Distance(p, c.center) < c.radius * scale; });
}

// Dry walkable land of the region with open room round it (the player walks up from any side).
bool Standable(const World& world, int region, Vector2 p, float minWeight) {
    const Terrain& t = world.GetTerrain();
    const Rectangle b = world.Bounds();
    constexpr float kMargin = 700.0f;
    if (p.x < b.x + kMargin || p.y < b.y + kMargin || p.x > b.x + b.width - kMargin || p.y > b.y + b.height - kMargin) return false;
    if (t.RegionWeight(p, region) < minWeight) return false;
    if (t.Edge(p) < 600.0f || t.Water(p) > -80.0f || t.MoveFree(p) < 70.0f) return false;
    for (int i = 0; i < 8; ++i) {
        const Vector2 dir = FromAngle(kTau * static_cast<float>(i) / 8.0f);
        const Vector2 q = Add(p, Scale(dir, 150.0f));
        if (t.MoveFree(q) < 30.0f || t.Water(q) > -20.0f) return false;
        // Deep inside the biome, not on a blend with the next one (a Desert Merchant on snow).
        if (t.RegionWeight(Add(p, Scale(dir, 700.0f)), region) < minWeight - 0.05f) return false;
    }
    std::vector<int> near;
    world.QueryColliders(p, 320.0f, near);
    for (int id : near) {  // clear of trunks, rocks and tree canopies (an NPC is never hidden under leaves)
        const WorldProp& prop = world.Props()[static_cast<std::size_t>(id)];
        if (prop.active && prop.colliderRadius > 0.0f &&
            Distance(prop.position, p) < std::max(prop.colliderRadius + 80.0f, prop.radius * 0.85f + 50.0f)) return false;
    }
    return true;
}
}  // namespace

std::vector<ClearCircle> GameSession::NpcKeepOut(const World& world, Biome biome) const {
    const Terrain& t = world.GetTerrain();
    std::vector<ClearCircle> out = world.ProtectedAreas();  // camp, Training Ground, landmarks, buildings
    for (ClearCircle& c : out) c.radius += 160.0f;
    for (int r = 0; r < kRegionCount; ++r) {
        if (t.HasBossSite(r)) out.push_back({t.BossSite(r), kNpcArenaClear});
    }
    if (t.HasSeaLair()) out.push_back({t.SeaLair(), kNpcArenaClear});
    if (const BossDatabase* db = bosses_.Database()) {
        for (int i = 0; i < static_cast<int>(db->Bosses().size()); ++i) {
            const BossDef& d = db->Bosses()[static_cast<std::size_t>(i)];
            Vector2 lair;
            if (d.tier == BossTier::Sub && d.biome == biome && bosses_.Lair(world, i, lair)) out.push_back({lair, kNpcSubBossClear});
        }
    }
    for (const Boss& b : bosses_.Bosses()) {
        const BossDef* d = bosses_.Def(b.def);
        if (d == nullptr || b.def < 0) continue;
        const float clear = d->tier == BossTier::Sub ? kNpcSubBossClear : kNpcArenaClear;
        out.push_back({b.home, clear});
        if (const Unit* u = units_.Get(b.unit); u != nullptr && u->alive) out.push_back({u->position, clear});
    }
    return out;
}

bool GameSession::NpcSpotOk(const World& world, Biome biome, Vector2 p, bool relaxed, bool nests) const {
    const int region = RegionShowing(world.GetTerrain(), biome);
    if (region < 0 || !Standable(world, region, p, relaxed ? 0.85f : 0.97f)) return false;
    if (Inside(NpcKeepOut(world, biome), p, 1.0f)) return false;
    // Soft limits: aggressive nests and crystals (only full size when not relaxed).
    const float soft = relaxed ? 0.55f : 1.0f;
    for (const WildlifeSystem::Nest& n : wildlife_.Nests()) {
        const WildSpecies* s = wildlife_.Species(n.species);
        if (nests && !n.retired && s != nullptr && (s->behavior == WildBehavior::Aggressive || s->elite) && Distance(p, n.center) < 750.0f * soft)
            return false;
    }
    for (const auto& c : celestials_.Crystals()) {
        if (Distance(p, c.position) < 850.0f * soft) return false;
    }
    return true;
}

void GameSession::PlaceNpcs(const World& world, NpcPlace which) {
    const Terrain& t = world.GetTerrain();
    const std::vector<NpcDef>& table = NpcTable();
    auto keeps = [&](const NpcRecord& n) {
        return which == NpcPlace::Missing ? n.placed : which == NpcPlace::Free && n.placed && n.active;
    };
    std::vector<Vector2> taken;  // NPCs that keep their spot, then each one placed
    for (int i = 0; i < kNpcCount; ++i) {
        if (keeps(quests_.Npc(i))) taken.push_back(quests_.Npc(i).position);
    }
    for (int bi = 0; bi < static_cast<int>(Biome::Count); ++bi) {
        const Biome biome = static_cast<Biome>(bi);
        const int region = RegionShowing(t, biome);
        if (region < 0) continue;
        std::vector<int> mine;
        for (int i = 0; i < kNpcCount; ++i) {
            if (table[static_cast<std::size_t>(i)].biome == biome) mine.push_back(i);
        }
        KeepOut keep;
        keep.hard = NpcKeepOut(world, biome);
        for (const WildlifeSystem::Nest& n : wildlife_.Nests()) {
            const WildSpecies* s = wildlife_.Species(n.species);
            if (!n.retired && s != nullptr && (s->behavior == WildBehavior::Aggressive || s->elite)) keep.soft.push_back({n.center, 750.0f});
        }
        for (const auto& c : celestials_.Crystals()) keep.soft.push_back({c.position, 850.0f});

        std::mt19937 rng(t.Seed() ^ (static_cast<std::uint32_t>(rotationIndex_) * 2654435761u) ^ static_cast<std::uint32_t>(bi * 977 + 31));
        const Rectangle rb = t.RegionBounds(region);
        std::uniform_real_distribution<float> ux(rb.x, rb.x + rb.width), uy(rb.y, rb.y + rb.height), u01(0.0f, 1.0f);
        auto clearOfNpcs = [&](Vector2 p) {
            return std::none_of(taken.begin(), taken.end(), [&](Vector2 q) { return Distance(p, q) < kNpcSpacing; });
        };
        auto ok = [&](Vector2 p, float soft, float weight) {
            return Standable(world, region, p, weight) && !Inside(keep.hard, p, 1.0f) && !Inside(keep.soft, p, soft) && clearOfNpcs(p);
        };
        Vector2 partner{0.0f, 0.0f};
        bool hasPartner = false;
        for (int npc : mine) {
            NpcRecord& rec = quests_.MutableNpc(npc);
            if (keeps(rec)) {  // a quest is under way (or a loaded spot): the NPC stays put
                partner = rec.position;
                hasPartner = true;
            }
        }
        for (int npc : mine) {
            NpcRecord& rec = quests_.MutableNpc(npc);
            if (keeps(rec)) continue;
            bool found = false;
            Vector2 spot{0.0f, 0.0f};
            // 1) beside the partner, 2) anywhere in the region, 3) the same with the soft limits shrunk.
            for (int attempt = 0; attempt < 900 && !found; ++attempt) {
                const float soft = attempt < 450 ? 1.0f : 0.55f;
                Vector2 p;
                if (hasPartner && attempt % 3 != 2) {
                    const float a = u01(rng) * kTau, d = kPairMin + u01(rng) * (kPairMax - kPairMin);
                    p = Add(partner, Scale(FromAngle(a), d));
                } else {
                    p = {ux(rng), uy(rng)};
                }
                if (ok(p, soft, 0.97f)) {
                    spot = p;
                    found = true;
                }
            }
            // 4) Fallback: a grid sweep of the region with every hard limit still in force.
            for (float y = rb.y + 300.0f; y < rb.y + rb.height && !found; y += 260.0f) {
                for (float x = rb.x + 300.0f; x < rb.x + rb.width && !found; x += 260.0f) {
                    if (ok({x, y}, 0.3f, 0.85f)) {
                        spot = {x, y};
                        found = true;
                    }
                }
            }
            if (!found) {  // never an unsafe spot: the NPC waits unseen until the next shift
                rec.placed = false;
                TraceLog(LOG_WARNING, "NPC %s: no valid spot in region %d", table[static_cast<std::size_t>(npc)].id.c_str(), region);
                continue;
            }
            rec.position = spot;
            rec.placed = true;
            taken.push_back(spot);
            if (!hasPartner) {
                partner = spot;
                hasPartner = true;
            }
        }
    }
    // A Sub-Boss that respawns later must not pick a lair next to a quest giver.
    std::vector<Vector2> spots;
    for (int i = 0; i < kNpcCount; ++i) {
        if (quests_.Npc(i).placed) spots.push_back(quests_.Npc(i).position);
    }
    bosses_.SetLairAvoid(std::move(spots), kNpcSubBossClear);
    npcLook_ = {};
}

int GameSession::NearbyNpc() const {
    if (dead_) return -1;
    int best = -1;
    float bestGap = kNpcTalkRange;
    for (int i = 0; i < kNpcCount; ++i) {
        const NpcRecord& n = quests_.Npc(i);
        if (!n.placed) continue;
        const float gap = Distance(n.position, player_.Position()) - player_.Radius() - kNpcRadius;
        if (gap <= bestGap) {
            bestGap = gap;
            best = i;
        }
    }
    return best;
}

bool GameSession::AcceptQuest(int npc, World& world) {
    if (npc < 0 || npc >= kNpcCount) return false;
    if (!CanAcceptQuests()) {
        Deny("The land is shifting. Wait until it settles.");
        return false;
    }
    const QuestDef* q = quests_.Current(npc);
    if (q == nullptr) return false;
    Vector2 target{0.0f, 0.0f};
    if (q->type == QuestType::Exploration) {
        const int region = RegionShowing(world.GetTerrain(), NpcTable()[static_cast<std::size_t>(npc)].biome);
        if (region < 0) return false;
        target = world.GetTerrain().RegionLandmark(region);
    }
    const bool wasHeld = quests_.HoldsShift();
    if (!quests_.Accept(npc, player_.Level(), target)) return false;
    if (q->type == QuestType::Exploration) SetWaypoint(target);
    npcSeen_[static_cast<std::size_t>(npc)] = QuestState::Active;
    notifications_.Push("Quest accepted: " + q->title, kQuestGold, 3.5f);
    if (!wasHeld) notifications_.Push("Biome Shift on hold while a quest is active", kQuestBlue, 4.0f);
    PlaySfx("ui/equip", player_.Position(), SoundPriority::Ui, 0.7f);
    return true;
}

bool GameSession::AbandonQuest(int npc) {
    if (npc < 0 || npc >= kNpcCount) return false;
    const QuestDef* q = quests_.Current(npc);
    const NpcRecord before = quests_.Npc(npc);
    if (q == nullptr || !quests_.Abandon(npc)) return false;
    if (q->type == QuestType::Exploration && hasWaypoint_ && Distance(waypoint_, before.target) < 1.0f) ClearWaypoint();
    npcSeen_[static_cast<std::size_t>(npc)] = QuestState::Available;
    notifications_.Push("Quest abandoned: " + q->title, Color{255, 170, 120, 255}, 3.0f);
    if (!quests_.HoldsShift()) notifications_.Push("The Biome Shift timer runs again", kQuestBlue, 3.5f);
    return true;
}

bool GameSession::TurnInQuest(int npc) {
    if (npc < 0 || npc >= kNpcCount || dead_) return false;
    const NpcRecord before = quests_.Npc(npc);
    const QuestDef* q = quests_.TurnIn(npc, player_.Level(), player_.Items());
    if (q == nullptr) return false;
    RefreshHeld();  // a Gathering quest may have taken the held stack
    const Vector2 at = before.position;
    float y = at.y - 150.0f;
    auto line = [&](const std::string& text, Color color, float size) {
        effects_.Text({at.x, y}, text, color, size, 2.6f);
        y -= size + 6.0f;
    };
    line("QUEST COMPLETE", kQuestGood, 30.0f);
    if (q->gold > 0) {
        player_.Items().gold += q->gold;
        line("+" + std::to_string(q->gold) + " Gold", kQuestGold, 26.0f);
    }
    if (q->rewardItem != ItemId::None && q->rewardCount > 0) {
        GiveItem(q->rewardItem, q->rewardCount, player_.Position(), false);
        line("+" + std::to_string(q->rewardCount) + " " + GetItemInfo(q->rewardItem).name, Color{236, 214, 176, 255}, 24.0f);
    }
    const int exp = player_.ExperienceToNextLevel() * q->expPct / 100;
    if (exp > 0) {
        line("+" + std::to_string(exp) + " EXP", kQuestBlue, 24.0f);
        const int previousTier = CurrentTier();
        const int gained = player_.AddExperience(exp);
        if (gained > 0) OnLevelsGained(gained, previousTier);
    }
    if (pet_.Valid() && q->petExpPct > 0) {
        const int petExp = pet_.ExperienceToNextLevel() * q->petExpPct / 100;
        if (petExp > 0) {
            line("+" + std::to_string(petExp) + " " + pet_.Data()->name + " EXP", Color{170, 240, 200, 255}, 22.0f);
            const int pointsBefore = pet_.AvailableSkillPoints();
            const int gained = pet_.AddExperience(petExp);
            if (gained > 0) OnPetLevelsGained(gained, pointsBefore);
        }
    }
    if (q->type == QuestType::Exploration && hasWaypoint_ && Distance(waypoint_, before.target) < 1.0f) ClearWaypoint();
    npcLook_[static_cast<std::size_t>(npc)].cheer = 1.3f;
    npcSeen_[static_cast<std::size_t>(npc)] = quests_.State(npc, player_.Level(), player_.Items());
    BurstStyle sparkle;
    sparkle.colorA = Color{255, 236, 150, 255};
    sparkle.colorB = Color{255, 255, 255, 255};
    sparkle.speedMin = 80.0f;
    sparkle.speedMax = 240.0f;
    sparkle.life = 0.9f;
    effects_.Burst({at.x, at.y - 60.0f}, 26, sparkle);
    PlaySfx("ui/coin", at, SoundPriority::Ui, 0.9f);
    PlaySfx("ui/discover", at, SoundPriority::Ui, 0.7f);
    notifications_.Push("Quest complete: " + q->title, kQuestGood, 4.0f);
    if (!quests_.HoldsShift()) notifications_.Push("The Biome Shift timer runs again", kQuestBlue, 3.5f);
    return true;
}

void GameSession::UpdateNpcs(float dt, const World& world) {
    (void)world;
    quests_.OnReach(player_.Position());
    const std::vector<NpcDef>& table = NpcTable();
    for (int i = 0; i < kNpcCount; ++i) {
        NpcVisual& look = npcLook_[static_cast<std::size_t>(i)];
        look.wave = std::max(0.0f, look.wave - dt);
        look.cheer = std::max(0.0f, look.cheer - dt);
        const NpcRecord& n = quests_.Npc(i);
        if (!n.placed) continue;
        const QuestState state = NpcState(i);
        QuestState& seen = npcSeen_[static_cast<std::size_t>(i)];
        if (state == QuestState::Ready && seen == QuestState::Active) {
            const QuestDef* q = quests_.Current(i);
            notifications_.Push("Objective complete! Return to the " + table[static_cast<std::size_t>(i)].name +
                                    (q != nullptr ? " (" + q->title + ")" : std::string()),
                                kQuestGood, 4.5f);
            PlaySfx("ui/discover", player_.Position(), SoundPriority::Ui, 0.6f);
        }
        seen = state;
        const float d = Distance(n.position, player_.Position());
        const bool near = d < 460.0f;
        if (near && !look.near) look.wave = 0.9f;
        look.near = near;
        if (d < 900.0f && std::fabs(player_.Position().x - n.position.x) > 12.0f) look.facingLeft = player_.Position().x < n.position.x;
    }
}

void GameSession::DevMeetNpc(int npc, World& world) {
    if (npc < 0 || npc >= kNpcCount) return;
    if (!quests_.Npc(npc).placed) PlaceNpcs(world);
    const NpcRecord& n = quests_.Npc(npc);
    if (!n.placed) return;
    DevTeleport({n.position.x + 110.0f, n.position.y + 70.0f}, world);
}

}  // namespace elymon

namespace elymon {

void GameSession::DevQuestDemo(World& world) {
    player_.SetLevel(std::max(player_.Level(), 20));
    const int ranger = NpcIndex("forest_ranger"), herbalist = NpcIndex("herbalist"), explorer = NpcIndex("arctic_explorer");
    if (AcceptQuest(ranger, world)) quests_.MutableNpc(ranger).progress = 4;
    if (AcceptQuest(herbalist, world)) {
        const QuestDef* q = quests_.Current(herbalist);
        if (q != nullptr && q->item != ItemId::None) player_.Items().Add(q->item, q->count);
    }
    AcceptQuest(explorer, world);
    notifications_.Clear();
}

}  // namespace elymon
