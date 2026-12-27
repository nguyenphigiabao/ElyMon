#pragma once

#include <array>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/Bestiary.h"
#include "ui/UI.h"

namespace elymon {

class AssetManager;
class GameSession;
class InputManager;
class WorldRenderer;

// Bestiary (L, 2026-12-27, docs/BESTIARY_WORLD_EVENTS_PLAN.md): five groups on the left, a searchable grid of
// creatures, the page of the selected one on the right. Only reads the session.
class BestiaryScreen {
public:
    static constexpr int kGroups = 5;  // BestiaryGroup

    BestiaryScreen() = default;
    ~BestiaryScreen();
    BestiaryScreen(const BestiaryScreen&) = delete;
    BestiaryScreen& operator=(const BestiaryScreen&) = delete;

    void StartRun(const GameSession& session);  // a run begins or is loaded: what it knows already is not new
    void Open(BestiaryGroup group);
    void OpenEvents() { events_ = true; }  // the World Events page
    void Search(const std::string& text) { query_ = text; }
    bool Typing() const { return typing_; }  // the search box has the keyboard
    bool IsNew(const BestiaryEntry& entry) const;  // found, its page not opened yet
    // Returns true when the player closes it.
    bool Draw(ui::Context& ctx, const InputManager& input, const GameSession& session, const AssetManager& assets, WorldRenderer& renderer);

    // Layout: drawing and clicking share these.
    static Rectangle PanelRect(const ui::Context& ctx);
    static Rectangle GroupRect(const ui::Context& ctx, int group);  // kGroups = World Events, under the others
    static Rectangle SearchRect(const ui::Context& ctx);
    static Rectangle GridView(const ui::Context& ctx);
    static Rectangle CardRect(const ui::Context& ctx, int index, float scroll);
    static Rectangle DetailRect(const ui::Context& ctx);
    static Rectangle CloseRect(const ui::Context& ctx);

private:
    using Key = std::pair<BestiaryGroup, std::string>;
    static Key KeyOf(const BestiaryEntry& e) { return {e.group, e.Id()}; }
    void HandleTyping(const InputManager& input);
    // Where the body lies in a test picture of it, so every creature fills its frame and none sticks out.
    struct Portrait {
        Vector2 center{0.0f, 0.0f};  // from the middle of the test picture, pixels
        float size = 0.0f;
        Texture2D texture{};  // bosses and Celestials: the picture itself (premultiplied alpha); pets and animals are drawn live
    };
    static Portrait Paint(const BestiaryEntry& e, const GameSession& session, const AssetManager& assets, WorldRenderer& renderer);
    void PaintNext(const std::vector<BestiaryEntry>& all, const GameSession& session, const AssetManager& assets, WorldRenderer& renderer);
    void DrawFigure(const AssetManager& assets, const BestiaryEntry& e, Vector2 center, float radius, float time) const;
    void DrawGroups(ui::Context& ctx, const std::vector<BestiaryEntry>& all, const GameSession& session);
    bool GroupButton(ui::Context& ctx, int index, const char* name, int found, int total, bool current);  // clicked
    void DrawEvents(ui::Context& ctx, const GameSession& session) const;
    void DrawCard(ui::Context& ctx, const AssetManager& assets, const BestiaryEntry& e, Rectangle r, bool hovered) const;
    void DrawDetail(ui::Context& ctx, const AssetManager& assets, const GameSession& session, const BestiaryEntry* e) const;

    BestiaryGroup group_ = BestiaryGroup::BasePets;
    bool events_ = false;  // the World Events page instead of a group
    Key selected_;
    std::set<Key> viewed_;
    std::string query_;
    bool typing_ = false;
    std::string list_;  // the group or search the grid showed last
    ui::Scroll scroll_;
    std::map<std::string, Portrait> portraits_;  // by art, painted once
    std::array<float, kGroups + 1> groupAnim_{};
    ui::ButtonAnim close_;
};

}  // namespace elymon
