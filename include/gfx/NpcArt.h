#pragma once

#include <string>

#include "core/AssetManager.h"
#include "core/Quests.h"
#include "world/Biome.h"
#include "raylib.h"

// NPC art (2026-12-16, tools/gen_npc_svg.py -> assets/svg/npcs/<id>/): each quest giver is four SVG layers
// drawn upright (front view, like crystals and trees): `back` (cape, wings, tail, pack: sways round its own
// pivot), `body`, `blink` (closed eyes) and `mouth` (open mouth). Shared by the world and the dialogue portrait.
namespace elymon {

void RegisterNpcArt(AssetManager& assets, const std::string& assetRoot);
void BindNpcArt(const AssetManager& assets);  // after AssetManager::LoadAllSprites

struct NpcPose {
    float time = 0.0f;
    bool talking = false;     // mouth flaps, livelier sway
    float wave = 0.0f;        // greeting hop (seconds left, 0.9 -> 0)
    float cheer = 0.0f;       // reward jump (seconds left, 1.3 -> 0)
    bool questBounce = false; // a quest waits: a small hop now and then
    bool facingLeft = false;
};

// Feet on `feet`; scale 1 = world size.
void DrawNpcFigure(int npc, Vector2 feet, float scale, const NpcPose& pose, Color tint = WHITE);
float NpcArtHeight(int npc);      // world units at scale 1 (feet to the top of the art)
Vector2 NpcFaceOffset(int npc);   // face centre relative to the feet, world units at scale 1
bool NpcArtReady();

Color NpcBiomeColor(Biome biome);  // frame / plate colour of each biome (concept sheet)
// Quest marker: Available gold "!", Active gold diamond, Ready blue "?", Finished green tick; Locked draws nothing.
// `size` = glyph height in pixels / world units. `font` null: shapes only.
void DrawQuestMark(QuestState state, Vector2 center, float size, float time, const Font* font);

}  // namespace elymon
