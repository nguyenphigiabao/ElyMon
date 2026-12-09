#include "ui/PetCollectionScreen.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "data/WildlifeDatabase.h"
#include "gfx/PetArt.h"
#include "gfx/PetRig.h"
#include "gfx/Shapes.h"
#include "gfx/SkillIcons.h"
#include "render/PetPortrait.h"
#include "systems/CombatSystem.h"
#include "ui/SkillSlot.h"
#include "world/Biome.h"

namespace elymon {

using namespace elymon::math;
namespace theme = ui::theme;

namespace {
constexpr int kCols = 5;
constexpr float kCardW = 184.0f;
constexpr float kCardH = 98.0f;
constexpr float kCardGap = 9.0f;
constexpr float kLeftX = 66.0f;
constexpr float kTopY = 168.0f;
constexpr Color kActive{255, 200, 70, 255};
constexpr Color kReserve{136, 176, 214, 255};
constexpr Color kKnockedOut{236, 92, 78, 255};
constexpr Color kPetHp{110, 220, 100, 255};

std::string Seconds(float s) { return std::to_string(static_cast<int>(std::ceil(std::max(0.0f, s)))) + " s"; }

std::vector<std::string> Wrap(const Font& font, const std::string& text, float size, float width) {
    std::vector<std::string> lines;
    std::string line, word;
    const auto flush = [&]() {
        if (word.empty()) return;
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && ui::MeasureText(font, candidate, size).x > width) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
        word.clear();
    };
    for (char c : text) {
        if (c == ' ') flush();
        else word.push_back(c);
    }
    flush();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

void Pill(ui::Context& ctx, const std::string& text, Vector2 center, float size, Color fill) {
    const Vector2 m = ui::MeasureText(*ctx.font, text, ctx.S(size));
    const Rectangle r{center.x - m.x * 0.5f - ctx.S(11.0f), center.y - ctx.S(size * 0.72f), m.x + ctx.S(22.0f), ctx.S(size * 1.44f)};
    DrawRectangleRounded(r, 1.0f, 10, fill);
    ui::DrawRoundedBorder(r, r.height * 0.5f, ctx.S(1.5f), theme::kOutline);
    ui::DrawTextCentered(*ctx.font, text, center, ctx.S(size), WHITE, theme::kOutline, ctx.S(1.5f));
}

void PetFigure(const AssetManager& assets, const std::string& petId, Vector2 center, float radius, float angle, float time,
               float run, Color tint) {
    if (const PetRig* rig = ApprovedPetRig(petId)) {
        DrawPetRigStill(assets, *rig, Add(center, Scale(FromAngle(angle), radius * 0.25f)), radius * 0.92f, angle, time, run,
                        false, tint);
    }
}

// Where its wild form lives and what it likes to eat.
std::string HintFor(const GameSession& session, const std::string& petId, bool food) {
    const WildlifeDatabase* db = session.Wildlife().Database();
    if (db == nullptr) return {};
    for (const WildSpecies& s : db->Species()) {
        if (s.tame != petId) continue;
        std::string out;
        if (!food) {
            for (Biome b : s.biomes) out += (out.empty() ? "" : " / ") + std::string(BiomeDisplayName(b));
            return out;
        }
        for (ItemId id : s.tameFoods) out += (out.empty() ? "" : " or ") + GetItemInfo(id).name;
        return out;
    }
    return {};
}

bool IsActive(const GameSession& session, const std::string& petId) {
    return session.HasPet() && session.ActivePet().Data()->id == petId;
}
}  // namespace

void PetCollectionScreen::Reset(const GameSession& session) {
    selected_.clear();
    if (session.HasPet()) selected_ = session.ActivePet().Data()->id;
    if (selected_.empty() && session.PetDb() != nullptr && !session.PetDb()->Pets().empty()) selected_ = session.PetDb()->Pets().front().id;
    appear_ = 0.0f;
    refusedFlash_ = 0.0f;
    cardAnim_.fill(0.0f);
}

SpriteHandle PetCollectionScreen::Lookup(const std::string& id) {
    const auto it = cache_.find(id);
    if (it != cache_.end()) return it->second;
    const SpriteHandle h = assets_->Find(id);
    cache_.emplace(id, h);
    return h;
}

void PetCollectionScreen::DrawCard(ui::Context& ctx, const GameSession& session, const PetData& data, int index, Rectangle r) {
    // Base Pet Expansion: 30 compact cards (six element rows of five) instead of six large ones.
    const GameSession::OwnedPetRecord* record = session.PetRecord(data.id);
    const bool owned = record != nullptr;
    const bool active = owned && IsActive(session, data.id);
    const bool ko = owned && record->knockedOutFor > 0.0f;
    const bool selected = data.id == selected_;
    const bool hovered = CheckCollisionPointRec(ctx.mouse, r);
    float& anim = cardAnim_[static_cast<std::size_t>(index)];
    anim = Approach(anim, selected ? 1.0f : (hovered ? 0.45f : 0.0f), ctx.dt * 8.0f);

    const Color elem = CombatSystem::ElementColor(data.element);
    r.y -= ctx.S(3.0f) * anim;
    DrawRectangleRounded({r.x, r.y + ctx.S(5.0f), r.width, r.height}, ui::Roundness(r, ctx.S(14.0f)), 10, Color{0, 0, 0, 80});
    const Color fill = owned ? gfx::Mix(Color{18, 22, 28, 232}, gfx::Shade(elem, 0.35f), 0.3f + 0.4f * anim) : Color{16, 18, 22, 226};
    ui::DrawPanel(r, ctx.S(14.0f), ctx.S(selected ? 3.0f : 1.5f), fill,
                  selected ? theme::kGoldLight : (active ? kActive : (hovered ? theme::kBorderHover : Color{80, 84, 94, 255})));

    const Vector2 spot{r.x + ctx.S(46.0f), r.y + r.height * 0.5f};
    if (!owned) {
        DrawCircleV(spot, ctx.S(36.0f), Color{60, 66, 76, 110});
        PetFigure(*assets_, data.id, {spot.x + ctx.S(8.0f), spot.y}, ctx.S(23.0f), 0.0f, 0.0f, 0.0f, Color{4, 5, 8, 255});
    } else {
        DrawCircleV(spot, ctx.S(36.0f), gfx::WithAlpha(elem, (0.2f + 0.18f * anim) * (ko ? 0.4f : 1.0f)));
        PetFigure(*assets_, data.id, {spot.x + ctx.S(8.0f), spot.y}, ctx.S(23.0f) * (1.0f + 0.06f * anim), 0.0f,
                  ko ? 0.0f : ctx.time + static_cast<float>(index) * 0.7f, active && !ko ? 0.4f : 0.0f,
                  ko ? Color{120, 116, 126, 255} : WHITE);
    }
    const float tx = r.x + ctx.S(90.0f);
    const float tw = r.x + r.width - ctx.S(8.0f) - tx;
    float size = 18.0f;
    while (size > 12.0f && ui::MeasureText(*ctx.font, data.name, ctx.S(size)).x > tw) size -= 1.0f;
    ui::DrawTextOutlined(*ctx.font, data.name, {tx, r.y + ctx.S(16.0f)}, ctx.S(size), owned ? (active ? theme::kGold : theme::kText) : theme::kTextMuted,
                         theme::kOutline, ctx.S(1.5f));
    if (!owned) {
        ui::DrawTextOutlined(*ctx.font, "Not owned", {tx, r.y + ctx.S(44.0f)}, ctx.S(15.0f), theme::kTextMuted, theme::kOutline, 0.0f);
    } else {
        const Pet pet = session.BuildPet(*record);
        const std::string line = "Lv " + std::to_string(record->level) + (active ? (ko ? "  KO" : "  ACTIVE") : (ko ? "  KO " + Seconds(record->knockedOutFor) : ""));
        ui::DrawTextOutlined(*ctx.font, line, {tx, r.y + ctx.S(42.0f)}, ctx.S(16.0f), active ? kActive : (ko ? kKnockedOut : gfx::Mix(elem, WHITE, 0.45f)),
                             theme::kOutline, ctx.S(1.0f));
        const Rectangle bar{tx, r.y + ctx.S(68.0f), tw, ctx.S(10.0f)};
        ui::DrawBar(ctx, bar, ko ? 0.0f : pet.Hp() / std::max(1.0f, pet.MaxHp()), kPetHp, theme::kHpBack, "", 1.0f);
        if (pet.AvailableSkillPoints() > 0) {
            gfx::FillCircleOutlined({r.x + r.width - ctx.S(14.0f), r.y + ctx.S(14.0f)}, ctx.S(7.0f), ctx.S(1.5f), Color{236, 176, 52, 255}, theme::kOutline);
        }
    }
    if (hovered) {
        ctx.wantsHandCursor = true;
        if (ctx.mousePressed) selected_ = data.id;
    }
}

void PetCollectionScreen::DrawUnowned(ui::Context& ctx, const GameSession& session, const PetData& data, Rectangle r) {
    const Vector2 pc{r.x + r.width * 0.5f, r.y + ctx.S(190.0f)};
    DrawCircleV(pc, ctx.S(120.0f), Color{60, 66, 76, 110});
    PetFigure(*assets_, data.id, {pc.x + ctx.S(24.0f), pc.y}, ctx.S(84.0f), 0.0f, 0.0f, 0.0f, Color{4, 5, 8, 255});
    ui::DrawTextCentered(*ctx.titleFont, "Unknown Spirit", {pc.x, r.y + ctx.S(350.0f)}, ctx.S(42.0f), theme::kTextMuted, theme::kOutline, ctx.S(3.0f));
    ui::DrawTextCentered(*ctx.font, "Its wild form lives in " + HintFor(session, data.id, false) + ".", {pc.x, r.y + ctx.S(408.0f)},
                         ctx.S(24.0f), theme::kGoldLight, theme::kOutline, ctx.S(1.5f));
    const std::string food = HintFor(session, data.id, true);
    if (!food.empty()) {
        ui::DrawTextCentered(*ctx.font, "Offer it " + food + " to earn its trust.", {pc.x, r.y + ctx.S(446.0f)}, ctx.S(22.0f),
                             theme::kText, theme::kOutline, ctx.S(1.0f));
    }
    if (data.shopPrice > 0) {
        const bool open = session.PetShopUnlocked(data.element);
        const std::string shop = open ? "Or buy it at the Advanced Pet Shop (Shop > Pets)."
                                      : "Or buy it at the Advanced Pet Shop once a " + std::string(ElementName(data.element)) + " pet reaches Lv " +
                                            std::to_string(GameSession::kPetShopUnlockLevel) + ".";
        ui::DrawTextCentered(*ctx.font, shop, {pc.x, r.y + ctx.S(484.0f)}, ctx.S(20.0f), open ? theme::kGood : theme::kTextMuted, theme::kOutline, ctx.S(1.0f));
    }
}

void PetCollectionScreen::DrawOwned(ui::Context& ctx, const GameSession& session, const PetData& data,
                                    const GameSession::OwnedPetRecord& record, Rectangle r) {
    const Pet pet = session.BuildPet(record);
    const bool ko = record.knockedOutFor > 0.0f;
    const Color elem = CombatSystem::ElementColor(data.element);

    const Vector2 pc{r.x + ctx.S(100.0f), r.y + ctx.S(100.0f)};
    DrawCircleV(pc, ctx.S(78.0f), gfx::WithAlpha(elem, 0.22f));
    gfx::FillCircleOutlined(pc, ctx.S(66.0f), ctx.S(3.0f), gfx::Shade(elem, 0.45f), theme::kOutline);
    PetFigure(*assets_, data.id, {pc.x + ctx.S(8.0f), pc.y + ctx.S(8.0f)}, ctx.S(44.0f), -0.7f + 0.12f * std::sin(ctx.time * 1.2f),
              ko ? 0.0f : ctx.time, 0.0f, ko ? Color{120, 116, 126, 255} : WHITE);

    const float tx = r.x + ctx.S(196.0f);
    ui::DrawTextOutlined(*ctx.titleFont, data.name, {tx, r.y + ctx.S(20.0f)}, ctx.S(44.0f), theme::kGold, theme::kOutline, ctx.S(3.0f));
    const Vector2 nm = ui::MeasureText(*ctx.titleFont, data.name, ctx.S(44.0f));
    Pill(ctx, ElementName(data.element), {tx + nm.x + ctx.S(58.0f), r.y + ctx.S(45.0f)}, 17.0f, gfx::Shade(elem, 0.85f));
    std::string sub = data.role + "   |   " + (record.origin == PetOrigin::Starter ? "Starter" : record.origin == PetOrigin::Purchased ? "Purchased" : "Tamed") + "   |   " +
                      (record.evolution == EvolutionStage::Basic ? "Basic form" : "Awakened form");
    ui::DrawTextOutlined(*ctx.font, sub, {tx, r.y + ctx.S(74.0f)}, ctx.S(19.0f), theme::kTextMuted, theme::kOutline, 0.0f);

    // Level / EXP and HP bars
    char text[64];
    const float barX = tx;
    const float barW = r.x + r.width - ctx.S(28.0f) - barX;
    if (pet.IsMaxLevel()) {
        std::snprintf(text, sizeof(text), "Level %d   MAX", pet.Level());
    } else {
        std::snprintf(text, sizeof(text), "Level %d   EXP %d / %d", pet.Level(), pet.Experience(), pet.ExperienceToNextLevel());
    }
    const float expRatio = pet.IsMaxLevel() ? 1.0f : static_cast<float>(pet.Experience()) / static_cast<float>(std::max(1, pet.ExperienceToNextLevel()));
    ui::DrawBar(ctx, {barX, r.y + ctx.S(106.0f), barW, ctx.S(26.0f)}, expRatio, Color{150, 200, 255, 255}, theme::kBarBack, text, ctx.S(18.0f));
    std::snprintf(text, sizeof(text), "HP %d / %d", static_cast<int>(std::lround(pet.Hp())), static_cast<int>(std::lround(pet.MaxHp())));
    ui::DrawBar(ctx, {barX, r.y + ctx.S(140.0f), barW, ctx.S(26.0f)}, pet.Hp() / std::max(1.0f, pet.MaxHp()), kPetHp, theme::kHpBack,
                ko ? "Knocked out - recovers in " + Seconds(record.knockedOutFor) : std::string(text), ctx.S(18.0f));

    // Stats of this pet at its level
    const struct { const char* label; float value; const char* fmt; } stats[5] = {
        {"Attack", pet.Attack(), "%.0f"}, {"Defense", pet.Defense(), "%.0f"}, {"Speed", pet.MoveSpeed(), "%.0f"},
        {"Attack Speed", pet.AttackSpeed(), "%.2f/s"}, {"Range", pet.AttackRange(), "%.0f"}};
    const float colW = (r.width - ctx.S(56.0f)) / 5.0f;
    for (int i = 0; i < 5; ++i) {
        const float x = r.x + ctx.S(28.0f) + colW * (static_cast<float>(i) + 0.5f);
        std::snprintf(text, sizeof(text), stats[i].fmt, stats[i].value);
        ui::DrawTextCentered(*ctx.font, stats[i].label, {x, r.y + ctx.S(200.0f)}, ctx.S(16.0f), theme::kTextMuted, theme::kOutline, 0.0f);
        ui::DrawTextCentered(*ctx.font, text, {x, r.y + ctx.S(224.0f)}, ctx.S(22.0f), theme::kText, theme::kOutline, ctx.S(1.0f));
    }

    // Skills with ranks and what is left of their cooldowns
    const float kitY = r.y + ctx.S(254.0f);
    ui::DrawTextOutlined(*ctx.font, "Skills", {r.x + ctx.S(28.0f), kitY}, ctx.S(20.0f), theme::kGold, theme::kOutline, ctx.S(1.0f));
    if (pet.AvailableSkillPoints() > 0) {
        const std::string sp = std::to_string(pet.AvailableSkillPoints()) + (pet.AvailableSkillPoints() == 1 ? " Skill Point to spend" : " Skill Points to spend");
        const Vector2 m = ui::MeasureText(*ctx.font, sp, ctx.S(18.0f));
        ui::DrawTextOutlined(*ctx.font, sp, {r.x + r.width - ctx.S(28.0f) - m.x, kitY}, ctx.S(18.0f), theme::kGoldLight, theme::kOutline, ctx.S(1.0f));
    }
    const char* slotNames[6] = {"Basic", "Passive", "Q", "E", "F", "R"};
    const std::string ids[6] = {data.basicAttack, data.passive, data.skills[0], data.skills[1], data.skills[2], data.skills[3]};
    const float rowH = ctx.S(54.0f);
    for (int i = 0; i < 6; ++i) {
        const SkillData* skill = ids[i].empty() || session.PetDb() == nullptr ? nullptr : session.PetDb()->Skill(ids[i]);
        if (skill == nullptr) continue;
        const float y = kitY + ctx.S(30.0f) + rowH * static_cast<float>(i);
        const bool ranked = i >= 2;
        const SkillSlot slot = static_cast<SkillSlot>(std::max(0, i - 2));
        const int rank = ranked ? pet.SkillRank(slot) : 1;
        const float s = ctx.S(44.0f);
        const Sprite& icon = assets_->Get(Lookup(sprites::SkillIcon(skill->id)));
        ui::DrawSkillIconSprite(icon, {r.x + ctx.S(30.0f), y + ctx.S(3.0f), s, s}, IsAuthoredSkillIcon(skill->id), rank > 0 ? 0.0f : 0.85f, rank > 0 ? 1.0f : 0.55f);
        const float x = r.x + ctx.S(90.0f);
        const Vector2 sm = ui::MeasureText(*ctx.font, slotNames[i], ctx.S(15.0f));
        const Rectangle tag{x, y + ctx.S(2.0f), sm.x + ctx.S(14.0f), ctx.S(21.0f)};
        DrawRectangleRounded(tag, 1.0f, 8, Color{50, 54, 64, 255});
        ui::DrawTextCentered(*ctx.font, slotNames[i], {tag.x + tag.width * 0.5f, tag.y + tag.height * 0.5f}, ctx.S(15.0f), theme::kText, theme::kOutline, 0.0f);
        ui::DrawTextOutlined(*ctx.font, skill->name, {tag.x + tag.width + ctx.S(10.0f), y}, ctx.S(20.0f), rank > 0 ? theme::kText : theme::kTextMuted, theme::kOutline, ctx.S(1.0f));
        const auto lines = Wrap(*ctx.font, skill->description, ctx.S(15.0f), r.width - ctx.S(90.0f + 190.0f));
        if (!lines.empty()) {
            ui::DrawTextOutlined(*ctx.font, lines.size() > 1 ? lines[0] + " ..." : lines[0], {x, y + ctx.S(26.0f)}, ctx.S(15.0f), theme::kTextMuted, theme::kOutline, 0.0f);
        }
        if (!ranked) continue;
        const float right = r.x + r.width - ctx.S(28.0f);
        const int maxRank = pet.MaxRank(slot);
        for (int k = 0; k < maxRank; ++k) {  // rank pips
            const Vector2 c{right - ctx.S(8.0f) - ctx.S(20.0f) * static_cast<float>(maxRank - 1 - k), y + ctx.S(13.0f)};
            gfx::FillCircleOutlined(c, ctx.S(7.0f), ctx.S(1.5f), k < rank ? theme::kGold : Color{52, 54, 62, 255}, theme::kOutline);
        }
        std::string note = rank <= 0 ? "Not learned" : "Rank " + std::to_string(rank) + "/" + std::to_string(maxRank);
        Color color = theme::kTextMuted;
        const float cd = pet.CooldownRemaining(slot);
        if (rank > 0 && cd > 0.0f) {
            note = "Cooldown " + Seconds(cd);
            color = theme::kWarn;
        }
        const Vector2 m = ui::MeasureText(*ctx.font, note, ctx.S(16.0f));
        ui::DrawTextOutlined(*ctx.font, note, {right - m.x, y + ctx.S(26.0f)}, ctx.S(16.0f), color, theme::kOutline, 0.0f);
    }
}

PetCollectionScreen::Action PetCollectionScreen::Draw(ui::Context& ctx, const InputManager& input, const GameSession& session) {
    if (session.PetDb() == nullptr || session.PetDb()->Pets().empty()) return Action::Close;
    const std::vector<PetData>& all = session.PetDb()->Pets();
    // Six element rows, each in pets.json order (starter first).
    std::vector<const PetData*> sorted;
    for (int e = 0; e <= static_cast<int>(Element::Neutral); ++e) {
        for (const PetData& p : all) {
            if (static_cast<int>(p.element) == e) sorted.push_back(&p);
        }
    }
    const int count = std::min(static_cast<int>(sorted.size()), static_cast<int>(cardAnim_.size()));
    struct View {
        const std::vector<const PetData*>* list;
        const PetData& operator[](std::size_t i) const { return *(*list)[i]; }
    } pets{&sorted};
    appear_ = std::min(1.0f, appear_ + ctx.dt * 4.0f);
    refusedFlash_ = std::max(0.0f, refusedFlash_ - ctx.dt * 1.6f);
    int index = 0;
    for (int i = 0; i < count; ++i) {
        if (pets[static_cast<std::size_t>(i)].id == selected_) index = i;
    }
    if (input.IsPressed(elymon::Action::MenuLeft)) index = (index + count - 1) % count;
    if (input.IsPressed(elymon::Action::MenuRight)) index = (index + 1) % count;
    if (input.IsPressed(elymon::Action::MenuUp)) index = (index + count - kCols) % count;
    if (input.IsPressed(elymon::Action::MenuDown)) index = (index + kCols) % count;
    selected_ = pets[static_cast<std::size_t>(index)].id;

    Action result = Action::None;
    if (input.IsPressed(elymon::Action::MenuConfirm)) result = Action::Equip;

    ui::DimScreen(ctx, 0.74f * appear_);
    const float W = static_cast<float>(ctx.screenWidth);
    const float slide = std::pow(1.0f - appear_, 3.0f) * ctx.S(24.0f);
    ui::DrawTextCentered(*ctx.titleFont, "Pet Collection", {W * 0.5f, ctx.S(68.0f) - slide}, ctx.S(60.0f), theme::kGold, theme::kOutline, ctx.S(4.0f));
    ui::DrawTextCentered(*ctx.font, std::to_string(session.PetCollection().size()) + " / " + std::to_string(count) + " spirits bonded.  One travels with you; the others rest in reserve.",
                         {W * 0.5f, ctx.S(122.0f) - slide}, ctx.S(21.0f), theme::kText, theme::kOutline, ctx.S(1.5f));
    for (int row = 0; row * kCols < count; ++row) {  // element strip at the left of each row
        const Element e = pets[static_cast<std::size_t>(row * kCols)].element;
        const float y = kTopY + static_cast<float>(row) * (kCardH + kCardGap);
        DrawRectangleRounded({ctx.S(kLeftX - 18.0f), ctx.S(y + 6.0f), ctx.S(7.0f), ctx.S(kCardH - 12.0f)}, 1.0f, 6, CombatSystem::ElementColor(e));
    }
    for (int i = 0; i < count; ++i) {
        const float x = kLeftX + static_cast<float>(i % kCols) * (kCardW + kCardGap);
        const float y = kTopY + static_cast<float>(i / kCols) * (kCardH + kCardGap);
        DrawCard(ctx, session, pets[static_cast<std::size_t>(i)], i, {ctx.S(x), ctx.S(y), ctx.S(kCardW), ctx.S(kCardH)});
    }
    const PetData* data = session.PetDb()->Pet(selected_);  // a card click this frame may have changed it
    const GameSession::OwnedPetRecord* record = session.PetRecord(selected_);
    const Rectangle details{ctx.S(1040.0f), ctx.S(kTopY), ctx.S(800.0f), ctx.S(630.0f)};
    ui::DrawPanel(details, ctx.S(22.0f), ctx.S(2.5f), theme::kPanelSolid);
    if (record != nullptr) {
        DrawOwned(ctx, session, *data, *record, details);
    } else {
        DrawUnowned(ctx, session, *data, details);
    }

    // Swap: remaining time, the reason, the button.
    const PetSwapBlock block = session.CanEquipPet(selected_);
    const float cx = details.x + details.width * 0.5f;
    const float left = session.PetSwitchCooldown();
    std::string reason = session.PetSwapMessage(block, selected_);
    if (block == PetSwapBlock::None) reason = "Ready: " + data->name + " takes over at once.";
    if (block == PetSwapBlock::Cooldown) reason += " (the timer runs while you play)";
    const Color reasonColor = block == PetSwapBlock::None ? theme::kGood : (block == PetSwapBlock::AlreadyActive ? theme::kGoldLight : theme::kWarn);
    ui::DrawTextCentered(*ctx.font, reason, {cx, ctx.S(824.0f)}, ctx.S(21.0f + 2.0f * refusedFlash_), gfx::Mix(reasonColor, theme::kBad, refusedFlash_),
                         theme::kOutline, ctx.S(1.5f));
    if (left > 0.0f) {
        ui::DrawBar(ctx, {details.x + ctx.S(120.0f), ctx.S(846.0f), details.width - ctx.S(240.0f), ctx.S(20.0f)},
                    1.0f - left / GameSession::kPetSwitchCooldown, Color{136, 176, 214, 255}, theme::kBarBack, "Swap cooldown " + Seconds(left), ctx.S(16.0f));
    }
    const float by = ctx.S(884.0f), bw = ctx.S(300.0f), bh = ctx.S(74.0f);
    if (ui::Button(ctx, {cx - bw - ctx.S(14.0f), by, bw, bh}, "Close", buttons_[0], false)) result = Action::Close;
    const bool can = block == PetSwapBlock::None;
    const char* label = block == PetSwapBlock::AlreadyActive ? "Equipped" : "Equip Pet";
    if (ui::Button(ctx, {cx + ctx.S(14.0f), by, bw, bh}, label, buttons_[1], can, can)) result = Action::Equip;
    ui::DrawTextCentered(*ctx.font, "Arrows  Select     Enter  Equip Pet     P / ` / Esc  Close", {W * 0.5f, ctx.S(1010.0f)}, ctx.S(18.0f),
                         theme::kTextMuted, theme::kOutline, ctx.S(1.0f));
    return result;
}

}  // namespace elymon
