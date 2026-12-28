#include "gfx/NpcArt.h"

#include <array>
#include <algorithm>
#include <cmath>
#include <memory>

#include "core/GameFiles.h"
#include "core/Quests.h"
#include "gfx/SvgLite.h"
#include "ui/UI.h"

namespace elymon {

namespace {
constexpr int kParts = 4;  // back, body, blink, mouth
const char* const kPartNames[kParts] = {"back", "body", "blink", "mouth"};
constexpr float kBake = 3.0f;      // texture pixels per world unit
constexpr int kOversample = 2;     // rasterised larger, filtered down = anti-aliasing
constexpr Vector2 kFeetSvg{80.0f, 194.0f};

struct NpcArtInfo {
    std::array<const Sprite*, kParts> sprite{};
    Vector2 backPivot{0.0f, 0.0f};  // back layer's swing point, relative to the feet (world units)
    Vector2 face{0.0f, -90.0f};
    float height = 130.0f;
};
std::array<NpcArtInfo, kNpcCount> gArt{};
bool gReady = false;

std::string PartId(int npc, int part) {
    return "npc/" + NpcTable()[static_cast<std::size_t>(npc)].id + "/" + kPartNames[part];
}

// One textured quad with its pivot on `at`, optional left-right mirror.
void DrawPart(const Sprite& s, Vector2 at, float scale, float sx, float sy, float rotation, bool flip, Color tint) {
    if (s.texture.id == 0) return;
    const float w = s.worldWidth * scale * sx, h = s.worldHeight * scale * sy;
    const float tw = static_cast<float>(s.texture.width), th = static_cast<float>(s.texture.height);
    const float px = flip ? 1.0f - s.pivot.x : s.pivot.x;
    DrawTexturePro(s.texture, {0.0f, 0.0f, flip ? -tw : tw, th}, {at.x, at.y, w, h}, {w * px, h * s.pivot.y}, rotation, tint);
}
}  // namespace

void RegisterNpcArt(AssetManager& assets, const std::string& assetRoot) {
    std::string root = assetRoot;
    if (!root.empty() && root.back() != '/') root += '/';
    for (int npc = 0; npc < kNpcCount; ++npc) {
        NpcArtInfo& info = gArt[static_cast<std::size_t>(npc)];
        for (int part = 0; part < kParts; ++part) {
            const std::string path = root + "svg/npcs/" + NpcTable()[static_cast<std::size_t>(npc)].id + "/" + kPartNames[part] + ".svg";
            if (!files::Exists(path)) {
                TraceLog(LOG_WARNING, "NPC: missing art '%s'", path.c_str());
                continue;
            }
            auto doc = std::make_shared<svg::Document>(svg::Load(path));
            if (!doc->ok) {
                TraceLog(LOG_WARNING, "SVG: %s", doc->error.c_str());
                continue;
            }
            const float units = doc->unitsPerWorld > 0.0f ? doc->unitsPerWorld : 1.5f;
            const Rectangle vb = doc->viewBox;
            if (part == 0) info.backPivot = {(doc->pivot.x - kFeetSvg.x) / units, (doc->pivot.y - kFeetSvg.y) / units};
            if (part == 1) info.height = (kFeetSvg.y - vb.y) / units;
            if (part == 2) info.face = {(vb.x + vb.width * 0.5f - kFeetSvg.x) / units, (vb.y + vb.height * 0.5f - kFeetSvg.y) / units};
            SpriteDefinition def;
            def.id = PartId(npc, part);
            def.worldWidth = vb.width / units;
            def.worldHeight = vb.height / units;
            def.baseRadius = 1.0f;
            def.pivot = {(doc->pivot.x - vb.x) / vb.width, (doc->pivot.y - vb.y) / vb.height};
            const int w = std::max(4, static_cast<int>(std::ceil(def.worldWidth * kBake)));
            const int h = std::max(4, static_cast<int>(std::ceil(def.worldHeight * kBake)));
            def.imageGenerator = [doc, w, h]() {
                return [layers = svg::RasterizeLayers(*doc, w * kOversample, h * kOversample), w, h]() {
                    Image image = svg::MergeLayers(layers);
                    ImageResize(&image, w, h);
                    return image;
                };
            };
            assets.Register(std::move(def));
        }
    }
}

void BindNpcArt(const AssetManager& assets) {
    gReady = true;
    for (int npc = 0; npc < kNpcCount; ++npc) {
        for (int part = 0; part < kParts; ++part) {
            const std::string id = PartId(npc, part);
            const Sprite* s = assets.Has(id) ? &assets.Get(assets.Find(id)) : nullptr;
            gArt[static_cast<std::size_t>(npc)].sprite[static_cast<std::size_t>(part)] = s;
            if (part == 1 && s == nullptr) gReady = false;
        }
    }
}

bool NpcArtReady() { return gReady; }
float NpcArtHeight(int npc) { return gArt[static_cast<std::size_t>(npc)].height; }
Vector2 NpcFaceOffset(int npc) { return gArt[static_cast<std::size_t>(npc)].face; }

void DrawNpcFigure(int npc, Vector2 feet, float scale, const NpcPose& pose, Color tint) {
    if (npc < 0 || npc >= kNpcCount) return;
    const NpcArtInfo& art = gArt[static_cast<std::size_t>(npc)];
    if (art.sprite[1] == nullptr) return;
    const float t = pose.time + static_cast<float>(npc) * 0.73f;  // each NPC on its own rhythm
    // Idle: breathing, a slow lean; talking makes both livelier.
    float sy = 1.0f + 0.018f * std::sin(t * 2.2f);
    float sx = 1.0f - 0.008f * std::sin(t * 2.2f);
    float lean = 1.2f * std::sin(t * 1.3f);
    float swing = 4.0f * std::sin(t * 1.7f + 0.6f);
    float hop = 0.0f;
    if (pose.talking) {
        sy += 0.022f * std::sin(t * 8.5f);
        lean += 1.5f * std::sin(t * 3.1f);
        swing *= 1.8f;
    }
    if (pose.wave > 0.0f) {  // two little hops when the player walks up
        const float u = (0.9f - pose.wave) / 0.9f;
        hop = std::fabs(std::sin(u * 6.2831853f)) * 9.0f;
        swing += 6.0f * std::sin(u * 12.0f);
    }
    if (pose.cheer > 0.0f) {  // the reward jump: squash, leap, land
        const float u = (1.3f - pose.cheer) / 1.3f;
        hop = std::fabs(std::sin(u * 3.14159265f * 2.0f)) * 24.0f;
        const float land = std::cos(u * 3.14159265f * 4.0f);
        sy *= 1.0f + 0.07f * land;
        sx *= 1.0f - 0.05f * land;
        swing += 10.0f * std::sin(u * 18.0f);
    } else if (pose.questBounce) {
        const float u = std::fmod(t, 2.8f);
        if (u < 0.36f) hop = std::max(hop, std::sin(u / 0.36f * 3.14159265f) * 5.0f);
    }
    const bool flip = pose.facingLeft;
    const float dir = flip ? -1.0f : 1.0f;
    lean *= dir;
    const Vector2 base{feet.x, feet.y - hop * scale};
    // Back layer: its pivot follows the body (scaled, mirrored, leaned), then it swings round it.
    if (const Sprite* back = art.sprite[0]) {
        const Vector2 o{art.backPivot.x * scale * sx * dir, art.backPivot.y * scale * sy};
        const float a = lean * 3.14159265f / 180.0f;
        const Vector2 r{o.x * std::cos(a) - o.y * std::sin(a), o.x * std::sin(a) + o.y * std::cos(a)};
        DrawPart(*back, {base.x + r.x, base.y + r.y}, scale, sx, sy, lean + swing * dir, flip, tint);
    }
    DrawPart(*art.sprite[1], base, scale, sx, sy, lean, flip, tint);
    const bool blink = pose.cheer <= 0.0f && std::fmod(t * 1.07f, 3.7f) < 0.13f;
    if (blink && art.sprite[2] != nullptr) DrawPart(*art.sprite[2], base, scale, sx, sy, lean, flip, tint);
    const bool mouthOpen = (pose.talking && std::fmod(pose.time, 0.24f) < 0.12f) || pose.cheer > 0.0f;
    if (mouthOpen && art.sprite[3] != nullptr) DrawPart(*art.sprite[3], base, scale, sx, sy, lean, flip, tint);
}

Color NpcBiomeColor(Biome biome) {
    switch (biome) {
        case Biome::FrozenTundra: return {120, 200, 245, 255};
        case Biome::ShadowWoods: return {170, 110, 235, 255};
        case Biome::GoldenDunes: return {235, 175, 70, 255};
        case Biome::AzureCoast: return {70, 200, 225, 255};
        case Biome::InfernoHighlands: return {240, 110, 60, 255};
        default: return {110, 200, 90, 255};
    }
}

void DrawQuestMark(QuestState state, Vector2 c, float size, float time, const Font* font) {
    constexpr Color kInk{43, 29, 26, 255};
    const float pulse = 0.5f + 0.5f * std::sin(time * 4.0f);
    auto glow = [&](Color col) {
        for (int i = 3; i >= 1; --i) {
            const float r = size * (0.42f + 0.16f * static_cast<float>(i)) * (0.95f + 0.08f * pulse);
            DrawCircleV(c, r, Color{col.r, col.g, col.b, static_cast<unsigned char>(28 + 10 * (3 - i))});
        }
    };
    switch (state) {
        case QuestState::Available: {
            const Color gold{255, 208, 64, 255};
            glow(gold);
            if (font != nullptr) {
                ui::DrawTextCentered(*font, "!", c, size * 1.15f, gold, kInk, std::max(2.0f, size * 0.09f));
            } else {
                DrawRectangleRounded({c.x - size * 0.12f, c.y - size * 0.5f, size * 0.24f, size * 0.62f}, 0.6f, 6, gold);
                DrawCircleV({c.x, c.y + size * 0.36f}, size * 0.13f, gold);
            }
            break;
        }
        case QuestState::Active: {
            const Color gold{255, 200, 70, 255};
            glow(Color{255, 200, 70, 120});
            DrawPoly(c, 4, size * 0.48f, 0.0f, kInk);
            DrawPoly(c, 4, size * 0.38f, 0.0f, gold);
            DrawPoly({c.x - size * 0.06f, c.y - size * 0.08f}, 4, size * 0.16f, 0.0f, Color{255, 246, 190, 255});
            break;
        }
        case QuestState::Ready: {
            const Color blue{90, 190, 255, 255};
            glow(blue);
            if (font != nullptr) {
                ui::DrawTextCentered(*font, "?", c, size * 1.15f, Color{120, 210, 255, 255}, kInk, std::max(2.0f, size * 0.09f));
            } else {
                DrawRing(c, size * 0.22f, size * 0.36f, 180.0f, 450.0f, 18, blue);
                DrawCircleV({c.x, c.y + size * 0.42f}, size * 0.11f, blue);
            }
            break;
        }
        case QuestState::Finished: {
            const Color green{110, 220, 110, 255};
            DrawCircleV(c, size * 0.5f, kInk);
            DrawCircleV(c, size * 0.42f, green);
            const Vector2 a{c.x - size * 0.2f, c.y}, b{c.x - size * 0.04f, c.y + size * 0.16f}, d{c.x + size * 0.22f, c.y - size * 0.18f};
            DrawLineEx(a, b, size * 0.1f, WHITE);
            DrawLineEx(b, d, size * 0.1f, WHITE);
            break;
        }
        default: break;
    }
}

}  // namespace elymon
