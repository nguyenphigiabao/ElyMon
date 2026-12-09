#pragma once

#include <array>
#include <string>
#include <unordered_map>

#include "core/AssetManager.h"
#include "core/GameSession.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;

// Phase 4F: Pet Collection (P / `). Six species cards, the details of the selected pet and the Equip
// button. Only reads the session; Game performs the swap.
class PetCollectionScreen {
public:
    enum class Action { None, Close, Equip };

    void Init(const AssetManager& assets) { assets_ = &assets; }
    void Reset(const GameSession& session);  // opens on the active pet
    void Select(const std::string& petId) { selected_ = petId; }
    Action Draw(ui::Context& ctx, const InputManager& input, const GameSession& session);
    const std::string& SelectedPetId() const { return selected_; }
    void Refused() { refusedFlash_ = 1.0f; }  // the reason line blinks

private:
    void DrawCard(ui::Context& ctx, const GameSession& session, const PetData& data, int index, Rectangle r);
    void DrawOwned(ui::Context& ctx, const GameSession& session, const PetData& data,
                   const GameSession::OwnedPetRecord& record, Rectangle r);
    void DrawUnowned(ui::Context& ctx, const GameSession& session, const PetData& data, Rectangle r);
    SpriteHandle Lookup(const std::string& id);

    const AssetManager* assets_ = nullptr;
    std::unordered_map<std::string, SpriteHandle> cache_;
    std::string selected_;
    std::array<float, 32> cardAnim_{};
    std::array<ui::ButtonAnim, 2> buttons_{};
    float appear_ = 0.0f;
    float refusedFlash_ = 0.0f;
};

}  // namespace elymon
