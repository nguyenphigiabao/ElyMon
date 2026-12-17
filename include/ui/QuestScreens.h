#pragma once

#include <string>

#include "core/InputManager.h"
#include "ui/UI.h"

// NPCs & Quests (2026-12-16, docs/NPC_QUEST_DESIGN.md): the dialogue panel (portrait, name, lines, quest details,
// Accept / Decline / Turn In), the Quest Journal (J: Active / Completed / History) and the HUD Quest Tracker.
namespace elymon {

class GameSession;

void DrawNpcPortrait(int npc, Rectangle box, float time, bool talking);

class DialogueScreen {
public:
    enum class Action { None, Close, Accept, TurnIn, Abandon };
    void Open(int npc, int page = 0);
    int Npc() const { return npc_; }
    void AfterTurnIn(const std::string& thanks);  // shows the NPC's thanks before the next quest
    Action Draw(ui::Context& ctx, const InputManager& input, const GameSession& session);

private:
    int npc_ = -1;
    int page_ = 0;           // 0 talk, 1 quest details, 2 thanks after a turn-in
    float textTime_ = 0.0f;  // typewriter
    std::string thanks_;
    ui::ButtonAnim anims_[2]{};
};

class JournalScreen {
public:
    struct Result {
        enum class Kind { None, Close, Abandon } kind = Kind::None;
        int npc = -1;
    };
    void Reset() { tab_ = 0; }
    void SetTab(int tab) { tab_ = tab; }
    Result Draw(ui::Context& ctx, const InputManager& input, const GameSession& session);

private:
    int tab_ = 0;  // 0 Active, 1 Completed, 2 History
    ui::ButtonAnim tabs_[3]{};
    ui::ButtonAnim abandon_[12]{};
    ui::ButtonAnim close_{};
};

// Top-left corner of the tracker (right edge of the screen below the minimap); nothing when no quest is active.
void DrawQuestTracker(ui::Context& ctx, const GameSession& session, Vector2 topRight);

}  // namespace elymon
