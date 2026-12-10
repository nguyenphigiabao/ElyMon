#pragma once

#include <array>
#include <string>
#include <unordered_map>

#include "core/AssetManager.h"
#include "core/GameSession.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;

// Phase 4F: Pet Collection (P / `). Species cards, the details of the selected pet and the Equip
// button. Only reads the session; Game performs the swap.
// 2026-12-09: two tabs under the cards, Base (the 30 Base Pets, opened by default) and Mythical (the
// Mythical forms: unlocked once their Base Pet has evolved; in the Pet Test every form can be picked).
class PetCollectionScreen {
public:
    enum class Action { None, Close, Equip };
    enum class Tab { Base, Mythical };

    void Init(const AssetManager& assets) { assets_ = &assets; }
    void Reset(const GameSession& session, bool lab = false);  // opens on the Base tab, on the active pet
    void Select(const std::string& petId);
    void SetTab(Tab tab) { tab_ = tab; }
    Tab CurrentTab() const { return tab_; }
    Action Draw(ui::Context& ctx, const InputManager& input, const GameSession& session);
    const std::string& SelectedPetId() const { return selected_; }
    void Refused() { refusedFlash_ = 1.0f; }  // the reason line blinks

private:
    void DrawCard(ui::Context& ctx, const GameSession& session, const PetData& data, int index, Rectangle r);
    void DrawMythicCard(ui::Context& ctx, const GameSession& session, const PetData& data, int index, Rectangle r);
    bool DrawTabs(ui::Context& ctx, const GameSession& session, int mythicCount);
    void DrawOwned(ui::Context& ctx, const GameSession& session, const PetData& data,
                   const GameSession::OwnedPetRecord& record, const Pet& pet, Rectangle r);
    void DrawSkills(ui::Context& ctx, const GameSession& session, const PetData& data, const Pet* pet, float kitY, Rectangle r);
    void DrawLockedMythic(ui::Context& ctx, const GameSession& session, const PetData& data, Rectangle r);
    // Whether a Mythical form can be shown as owned here (evolved, or any owned species in the Pet Test).
    bool MythicUnlocked(const GameSession& session, const PetData& data) const;
    PetSwapBlock EquipBlock(const GameSession& session, const std::string& petId) const;
    void DrawUnowned(ui::Context& ctx, const GameSession& session, const PetData& data, Rectangle r);
    SpriteHandle Lookup(const std::string& id);

    const AssetManager* assets_ = nullptr;
    std::unordered_map<std::string, SpriteHandle> cache_;
    std::string selected_;
    std::string selectedBase_;    // each tab remembers its own pick
    std::string selectedMythic_;
    std::string pendingSelect_;  // Select(): resolved in Draw (needs the pet database)
    Tab tab_ = Tab::Base;
    bool lab_ = false;
    std::array<float, 32> cardAnim_{};
    std::array<float, 18> mythicAnim_{};  // one per Mythical form (18 planned)
    std::array<float, 2> tabAnim_{};
    std::array<ui::ButtonAnim, 2> buttons_{};
    float appear_ = 0.0f;
    float refusedFlash_ = 0.0f;
};

}  // namespace elymon
