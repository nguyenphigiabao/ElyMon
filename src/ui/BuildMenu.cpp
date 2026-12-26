#include "core/Game.h"

#include <cmath>
#include "render/BuildingArt.h"
#include "ui/ItemIcon.h"

namespace elymon {
Vector2 Game::BuildPoint() const {
    const Vector2 p = camera_.ScreenToWorld(input_.MouseScreen());
    const float grid = world_.BuildingRules().placement.snapGrid;
    return {std::round(p.x / grid) * grid, std::round(p.y / grid) * grid};
}

void Game::DrawBuildingUI(ui::Context& ctx) {
    using namespace ui::theme;
    const float cx = ctx.screenWidth * 0.5f, cy = ctx.screenHeight * 0.5f;
    auto label = [&](const std::string& text, float x, float y, float size, Color color) {
        ui::DrawTextCentered(*ctx.font, text, {x,y}, ctx.S(size), color, kOutline, ctx.S(1.5f));
    };
    auto banner = [&](const std::string& text, Color color) {
        const float w = ui::MeasureText(*ctx.font, text, ctx.S(21)).x + ctx.S(45);
        const Rectangle r{cx - w/2, ctx.S(48), w, ctx.S(44)};
        ui::DrawPanel(r, ctx.S(12), ctx.S(2), kPanelSolid);
        label(text, cx, r.y+r.height/2, 21, color);
    };
    // Owner 2026-12-18: the Feed Meat hint shows 5 s, then stays hidden until it stops applying (pet healed,
    // out of reach, knocked out, no Meat): in a boss fight it used to cover the boss health bar for good.
    const bool feedable = session_.HasPet() && session_.PetWithinMeatReach() && !session_.ActivePet().IsKnockedOut() &&
                          session_.ActivePet().Hp() < session_.ActivePet().MaxHp() && session_.GetPlayer().Items().Has(ItemId::Meat);
    if (!feedable) feedPromptSince_ = -1.0f;
    else if (feedPromptSince_ < 0.0f) feedPromptSince_ = time_;
    if (buildMode_ == BuildMode::Closed) {
        if (!inventoryOpen_ && session_.NearbyChest(world_) >= 0) banner("G   Open chest", kGold);
        else if (const int shrine = inventoryOpen_ ? -1 : session_.NearbyShrine(world_); shrine >= 0) {  // Phase 4G
            const BossDef& boss = *session_.Bosses().Def(shrine);
            const ItemId offering = BossSystem::SummonItem(boss);
            const std::string item = GetItemInfo(offering).name;
            if (session_.GetPlayer().Level() < boss.summonLevel) {
                banner(boss.shrineName + "   /   Requires player Lv " + std::to_string(boss.summonLevel), kTextMuted);
            } else if (session_.GetPlayer().Items().Has(offering)) {
                banner("G   Offer " + item + "   /   " + boss.name + "   Lv " + std::to_string(boss.level) + "+", kGold);
            } else {
                banner("The " + boss.name + " sleeps here   /   Needs a " + item, kTextMuted);
            }
        }
        else if (!inventoryOpen_) {
            if (const Unit* u = session_.NearbyTameable(GameSession::kTameInteractRange)) {
                const WildSpecies* s = session_.Wildlife().SpeciesOf(*u);
                const ItemId held = (session_.SelectedSlot() >= 0 && session_.SelectedSlot() < Inventory::kSlots)
                                        ? session_.GetPlayer().Items().Slot(session_.SelectedSlot()).id
                                        : ItemId::None;
                const bool calm = u->wildState == WildState::Idle || u->wildState == WildState::Wander ||
                                  u->wildState == WildState::Rest;
                if (s != nullptr && !session_.OwnsPetSpecies(s->tame) && calm && s->AcceptsFood(held)) {
                    banner("Click " + s->name + " to feed " + GetItemInfo(held).name, kGold);
                }
            } else if (feedable && time_ - feedPromptSince_ < kFeedPromptSeconds) {
                // Owner 2026-12-09: Meat heals the pet (only shown when it is hurt, the pet is always close).
                banner("G   Feed Meat to " + session_.ActivePet().Data()->name + "   (+" +
                           std::to_string(session_.Items().petMeatHeal) + " HP)", kGold);
            }
        }
        return;
    }
    if (buildMode_ == BuildMode::Place || buildMode_ == BuildMode::Remove) {
        if (buildMode_ == BuildMode::Remove) {
            banner("Click a building to remove it   /   RMB or Esc to finish", kGold);
            return;
        }
        const Vector2 p = BuildPoint();
        const auto& s = world_.BuildingSpecOf(buildKind_);
        const char* reason = session_.PlacementIssue(world_, buildKind_, p);
        const bool onHud = HUD::IsOverHud(ctx, ctx.mouse, session_.HasPet());
        const Color tint = reason || onHud ? kBad : kGood;
        if (!onHud) {
            BeginMode2D(camera_.RenderCamera());
            DrawCircleV(p, s.radius, Fade(tint, 0.38f));
            DrawBuildingArt(buildKind_, p, 1, time_);
            DrawRing(p, s.radius, s.radius+2, 0, 360, 48, tint);
            EndMode2D();
        }
        banner(std::string(s.name) + "   /   " + (reason ? reason : "Click to place") + "   /   RMB or Esc to finish", tint);
        return;
    }

    const bool chest = buildMode_ == BuildMode::Chest;
    const float w = ctx.S(1040), h = ctx.S(chest ? 585 : 365);
    const Rectangle panel{cx-w/2, cy-h/2, w, h};
    ui::DimScreen(ctx, 0.38f);
    ui::DrawPanel(panel,ctx.S(20),ctx.S(2.5f),kPanelSolid);
    label(chest ? "Storage Chest" : "Build", cx, panel.y+ctx.S(40), 37, kGold);
    auto action = [&](Rectangle r,const std::string& text) {
        const bool hover = CheckCollisionPointRec(ctx.mouse,r);
        ui::DrawPanel(r,ctx.S(9),ctx.S(2),hover?kPanelHover:kPanel,hover?kGold:kBorder);
        label(text,r.x+r.width/2,r.y+r.height/2,20,kText);
        if (hover) ctx.wantsHandCursor = true;
        if (hover && ctx.mousePressed) ctx.sound = ui::Sound::Click;
        return hover && ctx.mousePressed;
    };
    if (action({panel.x+w-ctx.S(79),panel.y+ctx.S(16),ctx.S(60),ctx.S(36)},"Close")) {
        buildMode_ = BuildMode::Closed;
        ctx.sound = ui::Sound::Back;
        return;
    }
    if (!chest) {
        const auto& inv = session_.GetPlayer().Items();
        label(TextFormat("%d Wood     %d Stone     %d Gold", inv.Count(ItemId::Wood),inv.Count(ItemId::Stone),inv.gold),
              cx,panel.y+ctx.S(80),21,kText);
        for (int i=0;i<kBuildingKindCount;++i) {
            const auto kind = static_cast<BuildingKind>(i);
            const auto& s = world_.BuildingSpecOf(kind);
            Rectangle card{panel.x+ctx.S(25+i*251),panel.y+ctx.S(110),ctx.S(236),ctx.S(175)};
            const bool hover = CheckCollisionPointRec(ctx.mouse,card);
            ui::DrawPanel(card,ctx.S(12),ctx.S(2),hover?kPanelHover:kPanel,hover?kGold:kBorder);
            const float x = card.x+card.width/2;
            DrawBuildingArt(kind,{x,card.y+ctx.S(64)},ctx.S(0.74f),time_);
            label(s.name,x,card.y+ctx.S(93),24,kGoldLight);
            label(s.description,x,card.y+ctx.S(124),18,kText);
            std::string cost = std::to_string(s.wood)+" Wood";
            if (s.stone) cost += "  "+std::to_string(s.stone)+" Stone";
            if (s.gold) cost += "  "+std::to_string(s.gold)+" Gold";
            const bool affordable = inv.Has(ItemId::Wood,s.wood) && inv.Has(ItemId::Stone,s.stone) && inv.gold >= s.gold;
            label(cost,x,card.y+ctx.S(151),17,affordable?kGood:kTextMuted);
            if (hover) {
                ctx.wantsHandCursor = true;
                ctx.tooltip = TextFormat("%d HP   /   Limit %d",s.hp,s.limit);
                if (ctx.mousePressed) { buildKind_ = kind; buildMode_ = BuildMode::Place; ctx.sound = ui::Sound::Click; }
            }
        }
        if (action({cx-ctx.S(152),panel.y+ctx.S(303),ctx.S(304),ctx.S(40)},TextFormat("Remove   /   %.0f%% refund",world_.BuildingRules().placement.refundRatio * 100)))
            buildMode_ = BuildMode::Remove;
        return;
    }

    const Building* b = world_.FindBuilding(chestId_);
    if (!b) { buildMode_ = BuildMode::Closed; return; }
    label("Click a stack to transfer it", cx, panel.y+ctx.S(80), 20, kTextMuted);
    const float pitch = ctx.S(67), size = ctx.S(60);
    constexpr int kBagCols = 9;
    constexpr float kBagContent = 67.0f * ((Inventory::kSlots + kBagCols - 1) / kBagCols);
    // The bag shows five rows and scrolls; the chest always fits.
    const Rectangle view{panel.x+ctx.S(41),panel.y+ctx.S(162),ctx.S(67*kBagCols),ctx.S(67*5)};
    const bool overView = ui::UpdateScroll(ctx,view,chestScroll_,kBagContent,67);
    auto grid = [&](bool deposit,int count,int cols,float x,float y) {
        for (int i=0;i<count;++i) {
            const auto& stack = deposit ? session_.GetPlayer().Items().Slot(i) : b->contents[i];
            Rectangle r{x+(i%cols)*pitch,y+(i/cols)*pitch,size,size};
            if (deposit && !CheckCollisionRecs(r,view)) continue;
            const bool hover = CheckCollisionPointRec(ctx.mouse,r) && (!deposit || overView);
            ui::DrawPanel(r,ctx.S(8),ctx.S(1.5f),hover?kPanelHover:kPanel,hover?kGold:kBorder);
            if (stack.Empty()) continue;
            DrawItemIcon(assets_,stack.id,session_.CurrentTier(),{r.x+size/2,r.y+size/2},size,WHITE);
            if (stack.count>1) label(std::to_string(stack.count),r.x+size*0.75f,r.y+size*0.80f,17,kText);
            if (hover) {
                ctx.wantsHandCursor = true;
                ctx.tooltip = GetItemInfo(stack.id).name;
                if (ctx.mousePressed) session_.TransferChest(world_,chestId_,deposit,i);
            }
        }
    };
    const float left = panel.x+ctx.S(44), right = panel.x+ctx.S(734);
    label("Inventory",left+4.5f*pitch,panel.y+ctx.S(130),25,kGold);
    label("Chest",right+2*pitch,panel.y+ctx.S(130),25,kGold);
    BeginScissorMode(static_cast<int>(view.x),static_cast<int>(view.y),static_cast<int>(view.width),static_cast<int>(view.height));
    grid(true,Inventory::kSlots,kBagCols,left,panel.y+ctx.S(164-chestScroll_.pos));
    EndScissorMode();
    ui::DrawScrollbar({view.x+view.width+ctx.S(8),view.y,ctx.S(6),view.height},chestScroll_,kBagContent,view.height/ctx.scale);
    grid(false,world_.BuildingSpecOf(b->kind).storageSlots,4,right,panel.y+ctx.S(164));
}
}  // namespace elymon
