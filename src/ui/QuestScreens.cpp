#include "ui/QuestScreens.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/GameSession.h"
#include "gfx/NpcArt.h"

namespace elymon {

namespace {
using namespace ui::theme;
constexpr Color kInk{43, 29, 26, 255};
constexpr Color kQuestBlue{120, 210, 255, 255};

std::vector<std::string> Wrap(const Font& font, const std::string& text, float size, float width) {
    std::vector<std::string> lines;
    std::string line, word;
    auto flush = [&]() {
        if (word.empty()) return;
        const std::string tryLine = line.empty() ? word : line + " " + word;
        if (!line.empty() && ui::MeasureText(font, tryLine, size).x > width) {
            lines.push_back(line);
            line = word;
        } else {
            line = tryLine;
        }
        word.clear();
    };
    for (char c : text) {
        if (c == ' ') flush();
        else word += c;
    }
    flush();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

std::string Rewards(const QuestDef& q) {
    std::string out = std::to_string(q.gold) + " Gold";
    if (q.expPct > 0) out += "   " + std::to_string(q.expPct) + "% EXP";
    if (q.petExpPct > 0) out += "   " + std::to_string(q.petExpPct) + "% Pet EXP";
    if (q.rewardItem != ItemId::None && q.rewardCount > 0)
        out += "   " + std::to_string(q.rewardCount) + "x " + GetItemInfo(q.rewardItem).name;
    return out;
}

// "Defeat Wolves  4 / 8", or where to go next.
std::string ProgressLine(const GameSession& s, int npc, const QuestDef& q) {
    if (s.NpcState(npc) == QuestState::Ready) return "Return to the " + NpcTable()[static_cast<std::size_t>(npc)].name;
    if (q.type == QuestType::Exploration) {
        const NpcRecord& n = s.Quests().Npc(npc);
        const float d = std::sqrt((n.target.x - s.GetPlayer().Position().x) * (n.target.x - s.GetPlayer().Position().x) +
                                  (n.target.y - s.GetPlayer().Position().y) * (n.target.y - s.GetPlayer().Position().y));
        return q.objective + "  (" + std::to_string(std::lround(d / 50.0f)) + " m)";
    }
    return q.objective + "  " + std::to_string(s.QuestProgress(npc)) + " / " + std::to_string(q.count);
}

Color Dim(Color c, float k) {
    return Color{static_cast<unsigned char>(c.r * k), static_cast<unsigned char>(c.g * k), static_cast<unsigned char>(c.b * k), c.a};
}
}  // namespace

void DrawNpcPortrait(int npc, Rectangle box, float time, bool talking) {
    const Color tone = NpcBiomeColor(NpcTable()[static_cast<std::size_t>(npc)].biome);
    DrawRectangleRounded(box, 0.12f, 8, Dim(tone, 0.32f));
    DrawCircleV({box.x + box.width * 0.5f, box.y + box.height * 0.42f}, box.width * 0.42f, Dim(tone, 0.55f));
    if (NpcArtReady()) {
        // Head and shoulders: the face sits a little above the middle of the frame.
        const float s = box.height / (NpcArtHeight(npc) * 0.62f);
        const Vector2 face = NpcFaceOffset(npc);
        const Vector2 feet{box.x + box.width * 0.5f - face.x * s, box.y + box.height * 0.40f - face.y * s};
        BeginScissorMode(static_cast<int>(box.x), static_cast<int>(box.y), static_cast<int>(box.width), static_cast<int>(box.height));
        NpcPose pose;
        pose.time = time;
        pose.talking = talking;
        DrawNpcFigure(npc, feet, s, pose);
        EndScissorMode();
    }
    DrawRectangleRoundedLinesEx(box, 0.12f, 8, std::max(2.0f, box.width * 0.025f), tone);
}

void DialogueScreen::Open(int npc, int page) {
    npc_ = npc;
    page_ = page;
    textTime_ = 0.0f;
    thanks_.clear();
}

void DialogueScreen::AfterTurnIn(const std::string& thanks) {
    thanks_ = thanks;
    page_ = 2;
    textTime_ = 0.0f;
}

DialogueScreen::Action DialogueScreen::Draw(ui::Context& ctx, const InputManager& input, const GameSession& session) {
    if (npc_ < 0 || npc_ >= kNpcCount || ctx.font == nullptr) return Action::Close;
    const NpcDef& def = NpcTable()[static_cast<std::size_t>(npc_)];
    const Color tone = NpcBiomeColor(def.biome);
    const QuestState state = session.NpcState(npc_);
    const QuestDef* q = session.Quests().Current(npc_);
    if (page_ == 1 && state != QuestState::Available) page_ = 0;
    textTime_ += ctx.dt;

    ui::DimScreen(ctx, 0.25f);
    const float w = ctx.S(1240.0f), h = ctx.S(330.0f);
    const Rectangle panel{(static_cast<float>(ctx.screenWidth) - w) * 0.5f, static_cast<float>(ctx.screenHeight) - h - ctx.S(170.0f), w, h};
    ui::DrawPanel(panel, ctx.S(18.0f), ctx.S(3.0f), kPanelSolid, tone);
    const float pad = ctx.S(22.0f);
    const Rectangle portrait{panel.x + pad, panel.y + pad, h - pad * 2.0f, h - pad * 2.0f};
    const bool typing = textTime_ * 55.0f < 400.0f;
    DrawNpcPortrait(npc_, portrait, ctx.time, typing && page_ != 1);

    const float x = portrait.x + portrait.width + ctx.S(28.0f);
    const float textW = panel.x + panel.width - pad - x;
    float y = panel.y + pad;
    ui::DrawTextOutlined(*ctx.titleFont, def.name, {x, y}, ctx.S(40.0f), tone, kOutline, ctx.S(2.0f));
    const float nameW = ui::MeasureText(*ctx.titleFont, def.name, ctx.S(40.0f)).x;
    ui::DrawTextOutlined(*ctx.font, def.role + "  -  " + def.kind, {x + nameW + ctx.S(16.0f), y + ctx.S(12.0f)}, ctx.S(22.0f), kTextMuted, kOutline, 0.0f);
    y += ctx.S(54.0f);
    DrawLineEx({x, y}, {x + textW, y}, ctx.S(2.0f), Dim(tone, 0.6f));
    y += ctx.S(14.0f);

    // What the NPC says.
    std::string text;
    if (page_ == 2) text = thanks_;
    else if (page_ == 1 && q != nullptr) text = q->offer;
    else if (state == QuestState::Available) text = def.greeting;
    else if (state == QuestState::Active) text = def.busy;
    else if (state == QuestState::Ready) text = def.ready;
    else if (state == QuestState::Locked) text = def.locked;
    else text = def.done;
    const std::size_t shown = std::min(text.size(), static_cast<std::size_t>(textTime_ * 55.0f));
    const float size = ctx.S(25.0f);
    const auto lines = Wrap(*ctx.font, text, size, textW);
    std::size_t used = 0;
    for (const std::string& l : lines) {
        if (used >= shown) break;
        const std::string part = l.substr(0, std::min(l.size(), shown - used));
        ui::DrawTextOutlined(*ctx.font, part, {x, y}, size, kText, kOutline, 0.0f);
        used += l.size() + 1;
        y += size * 1.25f;
    }
    y += ctx.S(8.0f);

    // Quest details under the lines.
    if (q != nullptr && page_ != 2 && (page_ == 1 || state == QuestState::Active || state == QuestState::Ready)) {
        ui::DrawTextOutlined(*ctx.font, std::string(QuestTypeName(q->type)) + " Quest:  " + q->title, {x, y}, ctx.S(24.0f), kGold, kOutline, ctx.S(1.5f));
        y += ctx.S(32.0f);
        const std::string goal = state == QuestState::Available ? q->objective + "  0 / " + std::to_string(q->count) : ProgressLine(session, npc_, *q);
        ui::DrawTextOutlined(*ctx.font, goal, {x + ctx.S(14.0f), y}, ctx.S(22.0f), state == QuestState::Ready ? kGood : kQuestBlue, kOutline, 0.0f);
        y += ctx.S(30.0f);
        ui::DrawTextOutlined(*ctx.font, "Rewards:  " + Rewards(*q), {x + ctx.S(14.0f), y}, ctx.S(22.0f), kGoldLight, kOutline, 0.0f);
    } else if (q != nullptr && state == QuestState::Locked && page_ == 0) {
        ui::DrawTextOutlined(*ctx.font, "Next quest unlocks at Lv " + std::to_string(q->level), {x, y}, ctx.S(23.0f), kWarn, kOutline, 0.0f);
    }

    // Buttons, bottom right: [primary] [secondary].
    std::string primary, secondary = "Goodbye";
    bool primaryEnabled = true;
    const char* tip = nullptr;
    Action primaryAction = Action::None;
    if (page_ == 2) {
        primary = "Continue";
        secondary.clear();
    } else if (state == QuestState::Available && page_ == 0) {
        primary = "Quest Details";
    } else if (state == QuestState::Available && page_ == 1) {
        primary = "Accept";
        secondary = "Decline";
        primaryAction = Action::Accept;
        primaryEnabled = session.CanAcceptQuests();
        if (!primaryEnabled) tip = "The land is shifting. Wait until it settles.";
    } else if (state == QuestState::Ready) {
        primary = "Turn In";
        primaryAction = Action::TurnIn;
    } else if (state == QuestState::Active) {
        primary = "Abandon Quest";
        primaryAction = Action::Abandon;
    }
    const float bw = ctx.S(230.0f), bh = ctx.S(56.0f);
    const float by = panel.y + panel.height - pad - bh;
    float bx = panel.x + panel.width - pad - bw;
    bool secondaryClicked = false, primaryClicked = false;
    if (!secondary.empty()) {
        secondaryClicked = ui::Button(ctx, {bx, by, bw, bh}, secondary, anims_[1], primary.empty(), true, nullptr, ctx.S(26.0f));
        bx -= bw + ctx.S(16.0f);
    }
    if (!primary.empty()) {
        primaryClicked = ui::Button(ctx, {bx, by, bw, bh}, primary, anims_[0], true, primaryEnabled, tip, ctx.S(26.0f));
    }
    if (input.IsPressed(elymon::Action::MenuConfirm) && !primary.empty() && primaryEnabled) {
        primaryClicked = true;
        ctx.sound = ui::Sound::Click;
    }
    if (input.IsPressed(elymon::Action::MenuBack) || input.IsPressed(elymon::Action::Pause)) return Action::Close;
    if (primaryClicked && !primary.empty()) {
        if (textTime_ * 55.0f < static_cast<float>(text.size()) && primaryAction == Action::None && page_ != 1) {
            textTime_ = 1000.0f;  // first press finishes the line
            return Action::None;
        }
        if (page_ == 2) {
            page_ = 0;
            textTime_ = 0.0f;
            return session.NpcState(npc_) == QuestState::Available ? Action::None : Action::Close;
        }
        if (primaryAction == Action::None) {
            page_ = 1;
            textTime_ = 0.0f;
            return Action::None;
        }
        return primaryAction;
    }
    if (secondaryClicked) return Action::Close;
    return Action::None;
}

JournalScreen::Result JournalScreen::Draw(ui::Context& ctx, const InputManager& input, const GameSession& session) {
    Result result;
    if (ctx.font == nullptr) return result;
    ui::DimScreen(ctx, 0.45f);
    const float w = ctx.S(1120.0f), h = ctx.S(760.0f);
    const Rectangle panel{(static_cast<float>(ctx.screenWidth) - w) * 0.5f, (static_cast<float>(ctx.screenHeight) - h) * 0.5f, w, h};
    ui::DrawPanel(panel, ctx.S(20.0f), ctx.S(3.0f), kPanelSolid, kBorder);
    const float pad = ctx.S(28.0f);
    ui::DrawTextCentered(*ctx.titleFont, "QUEST JOURNAL", {panel.x + w * 0.5f, panel.y + ctx.S(42.0f)}, ctx.S(44.0f), kGold, kOutline, ctx.S(2.5f));
    const QuestBook& book = session.Quests();

    // Tabs.
    const std::string names[3] = {"Active (" + std::to_string(book.ActiveCount()) + ")", "Completed", "History"};
    const float tw = ctx.S(220.0f), th = ctx.S(50.0f);
    float tx = panel.x + pad;
    const float ty = panel.y + ctx.S(84.0f);
    for (int i = 0; i < 3; ++i) {
        if (ui::Button(ctx, {tx, ty, tw, th}, names[i], tabs_[i], tab_ == i, true, nullptr, ctx.S(24.0f))) tab_ = i;
        tx += tw + ctx.S(12.0f);
    }
    const int turn = (input.IsPressed(Action::MenuRight) ? 1 : 0) - (input.IsPressed(Action::MenuLeft) ? 1 : 0);
    if (turn != 0) {
        tab_ = (tab_ + turn + 3) % 3;
        ctx.sound = ui::Sound::Click;
    }
    const Rectangle list{panel.x + pad, ty + th + ctx.S(16.0f), w - pad * 2.0f, h - (ty + th + ctx.S(16.0f) - panel.y) - ctx.S(96.0f)};
    DrawRectangleRounded(list, 0.03f, 6, Color{10, 12, 16, 150});
    float y = list.y + ctx.S(12.0f);
    const float rowH = ctx.S(96.0f);
    auto empty = [&](const char* text) {
        ui::DrawTextCentered(*ctx.font, text, {list.x + list.width * 0.5f, list.y + list.height * 0.5f}, ctx.S(26.0f), kTextMuted, kOutline, 0.0f);
    };
    if (tab_ == 0) {
        int shown = 0;
        for (int i = 0; i < kNpcCount; ++i) {
            const NpcRecord& n = book.Npc(i);
            const QuestDef* q = book.Current(i);
            if (!n.active || q == nullptr || y + rowH > list.y + list.height) continue;
            ++shown;
            const Rectangle row{list.x + ctx.S(10.0f), y, list.width - ctx.S(20.0f), rowH - ctx.S(8.0f)};
            DrawRectangleRounded(row, 0.15f, 6, Color{30, 34, 42, 220});
            DrawNpcPortrait(i, {row.x + ctx.S(8.0f), row.y + ctx.S(6.0f), row.height - ctx.S(12.0f), row.height - ctx.S(12.0f)}, ctx.time, false);
            const float x = row.x + row.height + ctx.S(14.0f);
            const NpcDef& def = NpcTable()[static_cast<std::size_t>(i)];
            ui::DrawTextOutlined(*ctx.font, q->title, {x, row.y + ctx.S(8.0f)}, ctx.S(25.0f), kText, kOutline, ctx.S(1.5f));
            ui::DrawTextOutlined(*ctx.font, def.name + "  -  " + BiomeDisplayName(def.biome), {x, row.y + ctx.S(38.0f)}, ctx.S(19.0f), NpcBiomeColor(def.biome), kOutline, 0.0f);
            const QuestState st = session.NpcState(i);
            ui::DrawTextOutlined(*ctx.font, ProgressLine(session, i, *q), {x, row.y + ctx.S(62.0f)}, ctx.S(20.0f), st == QuestState::Ready ? kGood : kQuestBlue, kOutline, 0.0f);
            // Right: progress bar, rewards, Abandon.
            const float rx = row.x + row.width * 0.52f;
            if (q->type != QuestType::Exploration) {
                const float ratio = static_cast<float>(session.QuestProgress(i)) / static_cast<float>(std::max(1, q->count));
                ui::DrawBar(ctx, {rx, row.y + ctx.S(12.0f), ctx.S(220.0f), ctx.S(22.0f)}, ratio, kGood, kBarBack,
                            std::to_string(session.QuestProgress(i)) + " / " + std::to_string(q->count), ctx.S(17.0f));
            }
            ui::DrawTextOutlined(*ctx.font, Rewards(*q), {rx, row.y + ctx.S(48.0f)}, ctx.S(18.0f), kGoldLight, kOutline, 0.0f);
            DrawQuestMark(st, {rx + ctx.S(250.0f), row.y + ctx.S(23.0f)}, ctx.S(26.0f), ctx.time, ctx.font);
            const Rectangle ab{row.x + row.width - ctx.S(150.0f), row.y + row.height * 0.5f - ctx.S(22.0f), ctx.S(138.0f), ctx.S(44.0f)};
            if (ui::Button(ctx, ab, "Abandon", abandon_[i], false, true, "Give up this quest (no reward)", ctx.S(20.0f))) {
                result.kind = Result::Kind::Abandon;
                result.npc = i;
            }
            y += rowH;
        }
        if (shown == 0) empty("No active quests. Look for NPCs with a gold \"!\" above their heads.");
    } else if (tab_ == 1) {
        int shown = 0;
        float x = list.x + ctx.S(16.0f);
        for (int i = 0; i < kNpcCount; ++i) {
            const NpcDef& def = NpcTable()[static_cast<std::size_t>(i)];
            for (int k = 0; k < book.Npc(i).step && k < static_cast<int>(def.quests.size()); ++k) {
                if (y + ctx.S(36.0f) > list.y + list.height) {  // second column
                    if (x > list.x + list.width * 0.4f) break;
                    x = list.x + list.width * 0.5f + ctx.S(8.0f);
                    y = list.y + ctx.S(12.0f);
                }
                DrawQuestMark(QuestState::Finished, {x + ctx.S(12.0f), y + ctx.S(14.0f)}, ctx.S(22.0f), ctx.time, ctx.font);
                ui::DrawTextOutlined(*ctx.font, def.quests[static_cast<std::size_t>(k)].title, {x + ctx.S(34.0f), y}, ctx.S(22.0f), kText, kOutline, 0.0f);
                ui::DrawTextOutlined(*ctx.font, def.name, {x + ctx.S(330.0f), y + ctx.S(3.0f)}, ctx.S(18.0f), NpcBiomeColor(def.biome), kOutline, 0.0f);
                y += ctx.S(36.0f);
                ++shown;
            }
        }
        if (shown == 0) empty("No quests completed yet.");
    } else {
        const auto& log = book.Log();
        static const char* kKinds[3] = {"Accepted", "Abandoned", "Completed"};
        static const Color kColors[3] = {kQuestBlue, kBad, kGood};
        for (auto it = log.rbegin(); it != log.rend() && y + ctx.S(36.0f) < list.y + list.height; ++it) {
            const NpcDef& def = NpcTable()[static_cast<std::size_t>(std::clamp(it->npc, 0, kNpcCount - 1))];
            std::string title = it->quest;
            for (const QuestDef& q : def.quests) {
                if (q.id == it->quest) title = q.title;
            }
            const int k = std::clamp(it->kind, 0, 2);
            ui::DrawTextOutlined(*ctx.font, kKinds[k], {list.x + ctx.S(20.0f), y}, ctx.S(22.0f), kColors[k], kOutline, 0.0f);
            ui::DrawTextOutlined(*ctx.font, title, {list.x + ctx.S(190.0f), y}, ctx.S(22.0f), kText, kOutline, 0.0f);
            ui::DrawTextOutlined(*ctx.font, def.name, {list.x + ctx.S(620.0f), y + ctx.S(3.0f)}, ctx.S(18.0f), NpcBiomeColor(def.biome), kOutline, 0.0f);
            y += ctx.S(36.0f);
        }
        if (log.empty()) empty("Nothing here yet.");
    }
    // Footer: the Biome Shift hold, and Close.
    const float fy = panel.y + h - ctx.S(70.0f);
    const std::string hold = session.ShiftHeldByQuest() ? "Biome Shift on hold until every active quest is turned in"
                                                        : "Accepting a quest holds the Biome Shift until you turn it in";
    ui::DrawTextOutlined(*ctx.font, hold, {panel.x + pad, fy + ctx.S(12.0f)}, ctx.S(21.0f), session.ShiftHeldByQuest() ? kQuestBlue : kTextMuted, kOutline, 0.0f);
    if (ui::Button(ctx, {panel.x + w - pad - ctx.S(180.0f), fy, ctx.S(180.0f), ctx.S(50.0f)}, "Close", close_, false, true, nullptr, ctx.S(24.0f)))
        result.kind = Result::Kind::Close;
    if (input.IsPressed(Action::MenuBack) || input.IsPressed(Action::Pause)) result.kind = Result::Kind::Close;
    return result;
}

void DrawQuestTracker(ui::Context& ctx, const GameSession& session, Vector2 topRight) {
    if (ctx.font == nullptr) return;
    const QuestBook& book = session.Quests();
    if (book.ActiveCount() == 0) return;
    const float w = ctx.S(330.0f);
    const float lineH = ctx.S(52.0f);
    int rows = 0;
    for (int i = 0; i < kNpcCount; ++i) rows += book.Npc(i).active ? 1 : 0;
    rows = std::min(rows, 4);
    const Rectangle panel{topRight.x - w, topRight.y, w, ctx.S(40.0f) + lineH * static_cast<float>(rows) + ctx.S(30.0f)};
    ui::DrawPanel(panel, ctx.S(12.0f), ctx.S(2.0f), Color{16, 20, 26, 190}, Color{196, 154, 74, 200});
    ui::DrawTextOutlined(*ctx.font, "QUESTS", {panel.x + ctx.S(14.0f), panel.y + ctx.S(8.0f)}, ctx.S(22.0f), kGold, kOutline, ctx.S(1.5f));
    ui::DrawTextOutlined(*ctx.font, "J: Journal", {panel.x + w - ctx.S(104.0f), panel.y + ctx.S(11.0f)}, ctx.S(17.0f), kTextMuted, kOutline, 0.0f);
    float y = panel.y + ctx.S(40.0f);
    int shown = 0;
    for (int i = 0; i < kNpcCount && shown < 4; ++i) {
        const QuestDef* q = book.Current(i);
        if (!book.Npc(i).active || q == nullptr) continue;
        ++shown;
        const QuestState st = session.NpcState(i);
        DrawQuestMark(st, {panel.x + ctx.S(22.0f), y + ctx.S(14.0f)}, ctx.S(20.0f), ctx.time, ctx.font);
        std::string title = q->title;
        while (title.size() > 4 && ui::MeasureText(*ctx.font, title, ctx.S(20.0f)).x > w - ctx.S(56.0f)) title = title.substr(0, title.size() - 4) + "...";
        ui::DrawTextOutlined(*ctx.font, title, {panel.x + ctx.S(42.0f), y}, ctx.S(20.0f), kText, kOutline, 0.0f);
        std::string goal = ProgressLine(session, i, *q);
        while (goal.size() > 4 && ui::MeasureText(*ctx.font, goal, ctx.S(18.0f)).x > w - ctx.S(56.0f)) goal = goal.substr(0, goal.size() - 4) + "...";
        ui::DrawTextOutlined(*ctx.font, goal, {panel.x + ctx.S(42.0f), y + ctx.S(23.0f)}, ctx.S(18.0f), st == QuestState::Ready ? kGood : kQuestBlue, kOutline, 0.0f);
        y += lineH;
    }
    ui::DrawTextOutlined(*ctx.font, "Biome Shift on hold", {panel.x + ctx.S(14.0f), panel.y + panel.height - ctx.S(26.0f)}, ctx.S(17.0f), kQuestBlue, kOutline, 0.0f);
}

}  // namespace elymon
