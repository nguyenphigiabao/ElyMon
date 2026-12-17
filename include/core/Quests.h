#pragma once

#include <array>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "core/Inventory.h"
#include "raylib.h"
#include "world/Biome.h"

namespace elymon {

// NPCs & Quests (2026-12-16, docs/NPC_QUEST_DESIGN.md). Twelve quest givers, two per biome, each with a short
// chain of quests handed out one at a time. The two NPCs of a biome never share a quest type. While any quest is
// accepted and not yet rewarded, the Biome Shift timer is held (GameSession::UpdateRotation).
enum class QuestType : std::uint8_t { Hunting, Gathering, Exploration, Boss };
const char* QuestTypeName(QuestType type);

struct QuestDef {
    std::string id;
    std::string title;      // "Defeat Forest Wolves"
    std::string objective;  // tracker line: "Defeat Wolves"
    QuestType type = QuestType::Hunting;
    std::vector<std::string> targets;  // Hunting / Boss: wild species ids or boss ids that count
    ItemId item = ItemId::None;        // Gathering: brought back and handed over
    int count = 1;
    int level = 1;           // player level before the NPC offers it
    int gold = 0;
    int expPct = 0;          // player EXP: % of what the player's current level needs
    int petExpPct = 0;       // the same for the active pet (0 = none)
    ItemId rewardItem = ItemId::None;
    int rewardCount = 0;
    std::string offer;       // the NPC explains the job
    std::string thanks;      // the NPC on turn-in
};

struct NpcDef {
    std::string id;          // art folder assets/svg/npcs/<id>
    std::string name;        // "Forest Ranger"
    std::string role;        // "Quest Giver"
    std::string kind;        // "Red Fox"
    Biome biome = Biome::VerdantForest;
    std::string greeting;    // a quest waits
    std::string busy;        // a quest is under way
    std::string ready;       // the objective is done
    std::string done;        // the chain is finished
    std::string locked;      // the next quest needs a higher level
    std::vector<QuestDef> quests;
};

const std::vector<NpcDef>& NpcTable();
constexpr int kNpcCount = 12;
int NpcIndex(const std::string& id);  // -1 = unknown

// What the head icon shows: Available "!", Active diamond, Ready "?", nothing for Locked / Finished.
enum class QuestState : std::uint8_t { Locked, Available, Active, Ready, Finished };

struct NpcRecord {
    Vector2 position{0.0f, 0.0f};
    bool placed = false;
    int step = 0;             // quests of the chain already turned in (and rewarded)
    bool active = false;      // the quest at `step` is accepted
    int progress = 0;         // Hunting / Boss kills, Exploration 0/1 (Gathering reads the inventory)
    Vector2 target{0.0f, 0.0f};  // Exploration: where to go
};

class QuestBook {
public:
    static constexpr float kReachRadius = 520.0f;  // Exploration: this close to the marked spot
    static constexpr int kLogSize = 40;

    void Reset();
    const NpcRecord& Npc(int npc) const { return npcs_[static_cast<std::size_t>(npc)]; }
    NpcRecord& MutableNpc(int npc) { return npcs_[static_cast<std::size_t>(npc)]; }
    const QuestDef* Current(int npc) const;  // quest at the NPC's step (null: chain finished)
    QuestState State(int npc, int playerLevel, const Inventory& items) const;
    int Progress(int npc, const Inventory& items) const;  // clamped to the quest's count
    bool Accept(int npc, int playerLevel, Vector2 target);
    bool Abandon(int npc);
    // Ready -> rewarded: the step moves on at once (a quest can never pay twice) and Gathering items are taken.
    // Returns the finished quest, null when it was not ready.
    const QuestDef* TurnIn(int npc, int playerLevel, Inventory& items);
    void OnKill(const std::string& id);   // wild species id or boss id
    void OnReach(Vector2 player);         // Exploration
    bool HoldsShift() const;              // a quest is accepted and not rewarded yet
    int ActiveCount() const;
    int CompletedCount() const;

    struct LogEntry {
        int kind = 0;        // 0 accepted, 1 abandoned, 2 completed
        int npc = 0;
        std::string quest;   // quest id
    };
    const std::vector<LogEntry>& Log() const { return log_; }

    nlohmann::json Save() const;
    // Validates first; on any error nothing changes and false is returned.
    bool Load(const nlohmann::json& data, std::string* error = nullptr);

private:
    void AddLog(int kind, int npc, const std::string& quest);
    std::array<NpcRecord, kNpcCount> npcs_{};
    std::vector<LogEntry> log_;
};

}  // namespace elymon
