// NPCs & Quests (2026-12-16): quest givers in the world, their head markers, name plates and the "E Talk" prompt.
#include <cmath>
#include <string>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/NpcArt.h"
#include "render/WorldRenderer.h"
#include "ui/UI.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr float kNpcScale = 1.1f;  // art -> world: a little taller than the player
constexpr Color kInk{43, 29, 26, 255};

bool OnScreen(Rectangle view, Vector2 p) {
    return p.x > view.x - 200.0f && p.x < view.x + view.width + 200.0f && p.y > view.y - 120.0f && p.y < view.y + view.height + 320.0f;
}
}  // namespace

void WorldRenderer::DrawNpcs(const GameSession& session, float time, bool front) {
    if (!NpcArtReady()) return;
    const float playerY = session.GetPlayer().Position().y;
    const QuestBook& book = session.Quests();
    for (int i = 0; i < kNpcCount; ++i) {
        const NpcRecord& n = book.Npc(i);
        if (!n.placed || !OnScreen(view_, n.position) || (n.position.y > playerY) != front) continue;
        DrawShadow({n.position.x + 5.0f, n.position.y + 2.0f}, 34.0f, 0.32f);
        const GameSession::NpcVisual& look = session.NpcLook(i);
        NpcPose pose;
        pose.time = time;
        pose.talking = session.TalkingNpc() == i;
        pose.wave = look.wave;
        pose.cheer = look.cheer;
        pose.facingLeft = look.facingLeft;
        const QuestState state = session.NpcState(i);
        pose.questBounce = state == QuestState::Available || state == QuestState::Ready;
        DrawNpcFigure(i, n.position, kNpcScale, pose);
    }
}

void WorldRenderer::DrawNpcOverheads(const GameSession& session, const Font* font, float time) {
    if (!NpcArtReady()) return;
    const QuestBook& book = session.Quests();
    const int nearby = session.NearbyNpc();
    for (int i = 0; i < kNpcCount; ++i) {
        const NpcRecord& n = book.Npc(i);
        if (!n.placed || !OnScreen(view_, n.position)) continue;
        const NpcDef& def = NpcTable()[static_cast<std::size_t>(i)];
        const GameSession::NpcVisual& look = session.NpcLook(i);
        const float top = n.position.y - NpcArtHeight(i) * kNpcScale;
        // Head marker: bobs gently, never over the face.
        const QuestState state = session.NpcState(i);
        const float bob = std::sin(time * 2.6f + static_cast<float>(i)) * 4.0f;
        const bool plate = (look.near || nearby == i) && font != nullptr && session.TalkingNpc() != i;
        const float markY = top - (plate ? 54.0f : 22.0f) + bob;
        if (state != QuestState::Locked && state != QuestState::Finished) DrawQuestMark(state, {n.position.x, markY}, 34.0f, time, font);
        if (!plate) continue;
        // Name plate just above the head, in the biome's colour.
        const Color tone = NpcBiomeColor(def.biome);
        const Vector2 nameSize = ui::MeasureText(*font, def.name, 20.0f);
        const Rectangle r{n.position.x - nameSize.x * 0.5f - 12.0f, top - 26.0f, nameSize.x + 24.0f, 28.0f};
        DrawRectangleRounded(r, 0.5f, 8, Color{24, 20, 26, 215});
        DrawRectangleRoundedLinesEx(r, 0.5f, 8, 2.0f, tone);
        ui::DrawTextCentered(*font, def.name, {n.position.x, r.y + r.height * 0.5f}, 20.0f, Color{255, 246, 226, 255}, kInk, 0.0f);
        if (nearby != i) continue;
        // "E  Talk" under the feet, like the concept sheet.
        const float y = n.position.y + 30.0f;
        const Rectangle key{n.position.x - 52.0f, y, 30.0f, 30.0f};
        DrawRectangleRounded({key.x - 2.0f, key.y - 2.0f, key.width + 64.0f + 4.0f, key.height + 4.0f}, 0.4f, 8, Color{24, 20, 26, 200});
        DrawRectangleRounded(key, 0.3f, 6, Color{255, 236, 190, 255});
        DrawRectangleRoundedLinesEx(key, 0.3f, 6, 2.0f, kInk);
        ui::DrawTextCentered(*font, "E", {key.x + key.width * 0.5f, key.y + key.height * 0.5f}, 21.0f, kInk, kInk, 0.0f);
        ui::DrawTextCentered(*font, "Talk", {key.x + key.width + 34.0f, key.y + key.height * 0.5f}, 21.0f, Color{255, 246, 226, 255}, kInk, 2.0f);
    }
}

}  // namespace elymon
