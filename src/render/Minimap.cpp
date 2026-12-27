#include "gfx/NpcArt.h"
#include "render/Minimap.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "rlgl.h"
#include "ui/UI.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {

Color Lerp3(Color a, Color b, float t) { return gfx::Mix(a, b, Clamp(t, 0.0f, 1.0f)); }

}  // namespace

Minimap::~Minimap() { Unload(); }

void Minimap::Unload() {
    if (texture_.id != 0 && IsWindowReady()) UnloadTexture(texture_);
    if (fog_.id != 0 && IsWindowReady()) UnloadTexture(fog_);
    texture_ = {};
    fog_ = {};
    fogRevision_ = -1;
}

std::vector<Minimap::TreeDot> Minimap::TreesOf(const std::vector<WorldProp>& props) {
    std::vector<TreeDot> out;
    for (const WorldProp& p : props) {
        const bool canopy = p.kind == PropKind::Tree ||
                            (p.kind == PropKind::Scenery && Scenery(p.style).layer == SceneryLayer::Canopy);
        if (canopy && p.shift != PropShift::Withering) out.push_back({p.position, p.radius});
    }
    return out;
}

Minimap::Picture Minimap::Bake(const Terrain& t, Rectangle bounds, const TerrainConfig& c, const BiomeAssignment& assignment,
                               const std::vector<TreeDot>& trees) {
    Picture pic;
    if (!t.Valid()) return pic;
    const float upp = std::max(16.0f, bounds.width / 2550.0f);  // the picture stays ~2550^2 as the map grows
    pic.width = static_cast<int>(bounds.width / upp);
    pic.height = static_cast<int>(bounds.height / upp);
    pic.pixels.assign(static_cast<std::size_t>(pic.width * pic.height), c.frontier);
    // Per-biome map colours, blended by the biome weights of this layout.
    struct Tones {
        Color land, dense, path, liquid, deep, border;
    };
    const Tones tones[6] = {
        {c.meadow, c.groveFloor, c.dirt, c.waterMid, c.waterDeep, c.frontier},                                    // Verdant
        {{226, 236, 246, 255}, {150, 178, 176, 255}, {176, 190, 208, 255}, {190, 226, 240, 255}, {150, 204, 230, 255}, {120, 130, 150, 255}},  // Tundra
        {{48, 48, 66, 255}, {34, 40, 50, 255}, {92, 74, 72, 255}, {66, 92, 80, 255}, {40, 58, 56, 255}, {30, 26, 42, 255}},             // Shadow
        {{228, 192, 128, 255}, {204, 154, 100, 255}, {204, 164, 104, 255}, c.waterMid, c.waterDeep, {170, 116, 70, 255}},                 // Dunes
        {{238, 224, 182, 255}, {170, 186, 112, 255}, {214, 190, 140, 255}, {70, 196, 210, 255}, {28, 100, 170, 255}, {120, 134, 148, 255}},// Coast
        {{60, 52, 54, 255}, {40, 34, 36, 255}, {110, 100, 98, 255}, {255, 130, 40, 255}, {230, 90, 30, 255}, {50, 40, 42, 255}},          // Inferno
    };
    for (int y = 0; y < pic.height; ++y) {
        for (int x = 0; x < pic.width; ++x) {
            const Vector2 p{(static_cast<float>(x) + 0.5f) * upp, (static_cast<float>(y) + 0.5f) * upp};
            float r = 0.0f, g = 0.0f, bl = 0.0f;
            const float edge = t.Edge(p);
            const float water = t.Water(p);
            const bool trail = t.Path(p) < 0.0f;
            const float dense = Clamp(t.Forest(p) * 1.1f, 0.0f, 1.0f);
            for (int k = 0; k < 6; ++k) {
                const float wgt = t.BiomeWeightFor(p, static_cast<Biome>(k), assignment);
                if (wgt <= 0.0f) continue;
                const Tones& tn = tones[k];
                Color col = Lerp3(tn.land, tn.dense, dense);
                if (trail) col = tn.path;
                if (water > 0.0f) col = water > 60.0f ? tn.deep : tn.liquid;
                if (edge < 0.0f && water <= 0.0f) col = Lerp3(tn.border, gfx::Shade(tn.border, 0.7f), -edge / 900.0f);
                r += col.r * wgt;
                g += col.g * wgt;
                bl += col.b * wgt;
            }
            pic.pixels[static_cast<std::size_t>(y * pic.width + x)] =
                Color{static_cast<unsigned char>(Clamp(r, 0.0f, 255.0f)), static_cast<unsigned char>(Clamp(g, 0.0f, 255.0f)),
                      static_cast<unsigned char>(Clamp(bl, 0.0f, 255.0f)), 255};
        }
    }
    // Trees as small canopy dots, so woods read as woods.
    for (const TreeDot& tree : trees) {
        const int cx = static_cast<int>(tree.position.x / upp);
        const int cy = static_cast<int>(tree.position.y / upp);
        const int rr = std::max(2, static_cast<int>(tree.radius / upp * 0.75f));
        for (int dy = -rr; dy <= rr; ++dy) {
            for (int dx = -rr; dx <= rr; ++dx) {
                const int x = cx + dx, y = cy + dy;
                if (x < 0 || y < 0 || x >= pic.width || y >= pic.height || dx * dx + dy * dy > rr * rr) continue;
                Color& px = pic.pixels[static_cast<std::size_t>(y * pic.width + x)];
                const bool lit = (dx + 1) * (dx + 1) + (dy + 1) * (dy + 1) < (rr - 2) * (rr - 2);
                px = lit ? gfx::Mix(px, WHITE, 0.18f) : gfx::Shade(px, 0.78f);
            }
        }
    }
    return pic;
}

// The World Map shows the whole 2550-px picture in ~1000 px and the minimap zooms out to x0.5:
// mipmaps (rebuilt once per finished upload) stop the shrunk map from shimmering.
static void RefreshMinimapMips(Texture2D& texture) {
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
}

void Minimap::Upload(const Picture& picture) {
    if (picture.pixels.empty() || !IsWindowReady()) return;
    queued_ = {};  // an older picture still uploading in slices must not paint over this one
    queuedRow_ = 0;
    if (texture_.id != 0 && (texture_.width != picture.width || texture_.height != picture.height)) {
        UnloadTexture(texture_);
        texture_ = {};
    }
    if (texture_.id == 0) {
        Image img{const_cast<Color*>(picture.pixels.data()), picture.width, picture.height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        texture_ = LoadTextureFromImage(img);
    } else {
        UpdateTexture(texture_, picture.pixels.data());
    }
    RefreshMinimapMips(texture_);
}

void Minimap::UploadQueued(Picture picture) {
    if (texture_.id == 0 || texture_.width != picture.width || texture_.height != picture.height) {
        Upload(picture);
        return;
    }
    queued_ = std::move(picture);
    queuedRow_ = 0;
}

void Minimap::Pump() {
    if (queued_.pixels.empty() || texture_.id == 0) return;
    const int rows = std::min(256, queued_.height - queuedRow_);
    UpdateTextureRec(texture_, Rectangle{0.0f, static_cast<float>(queuedRow_), static_cast<float>(queued_.width), static_cast<float>(rows)},
                     queued_.pixels.data() + static_cast<std::size_t>(queuedRow_) * static_cast<std::size_t>(queued_.width));
    queuedRow_ += rows;
    if (queuedRow_ >= queued_.height) {
        RefreshMinimapMips(texture_);
        queued_ = {};
        queuedRow_ = 0;
    }
}

void Minimap::Init(const World& world, const TerrainConfig& c) {
    if (!world.GetTerrain().Valid() || !IsWindowReady()) return;
    unitsPerPixel_ = std::max(16.0f, world.Bounds().width / 2550.0f);
    Upload(Bake(world.GetTerrain(), world.Bounds(), c, world.GetTerrain().Assignment(), TreesOf(world.Props())));
}

namespace {
Color BossMapColor(Biome biome) {
    switch (biome) {
        case Biome::FrozenTundra: return {150, 228, 255, 255};
        case Biome::ShadowWoods: return {200, 140, 255, 255};
        case Biome::GoldenDunes: return {255, 196, 92, 255};
        case Biome::AzureCoast: return {110, 236, 255, 255};
        case Biome::InfernoHighlands: return {255, 140, 60, 255};
        default: return {150, 255, 120, 255};
    }
}
}  // namespace

void Minimap::AddBosses(Markers& m, const World& world, const GameSession& session) {
    for (int i = 0; i < kNpcCount; ++i) {  // NPCs & Quests: quest givers ride along with the boss markers
        const NpcRecord& n = session.Quests().Npc(i);
        const NpcDef& def = NpcTable()[static_cast<std::size_t>(i)];
        if (n.placed && session.Discovered(def.biome))
            m.npcs.push_back({n.position, static_cast<int>(session.NpcState(i)), NpcBiomeColor(def.biome), def.name});
    }
    for (const Building& b : world.Buildings())
        if (b.kind == BuildingKind::Chest) m.chests.push_back(b.position);
    if (const WorldEvent& e = session.Events().Now(); e.On() && e.phase != EventPhase::Ending) {
        const WorldEventDef& def = session.Events().NowDef();
        m.event = {true, e.at, def.radius, def.color, def.name, {}};
        for (const EventPiece& p : e.pieces) {
            if (p.state == EventPiece::State::Here && e.kind != WorldEventKind::CrystalSurge) m.event.pieces.push_back(p.at);
        }
    }
    if (!session.Bosses().Enabled()) return;
    std::array<bool, 6> mainUp{};
    for (const Boss& b : session.Bosses().Bosses()) {
        const BossDef* d = session.Bosses().DefOf(b);
        const Unit* u = session.Units().Get(b.unit);
        if (d == nullptr || u == nullptr || !u->alive || !session.Discovered(d->biome)) continue;
        const bool main = d->tier == BossTier::Main;
        if (main) mainUp[static_cast<std::size_t>(d->biome)] = true;
        // Duskweaver among its shades: the map only knows the middle of the ring.
        m.bosses.push_back({u->hiddenSince >= 0.0f ? b.orbit : u->position, BossMapColor(d->biome), main, main, d->name});
    }
    for (const BossDef& d : session.Bosses().Database()->Bosses()) {
        Vector2 at;
        if (d.tier == BossTier::Main && !mainUp[static_cast<std::size_t>(d.biome)] && session.Discovered(d.biome) &&
            session.Bosses().Shrine(world, d.biome, at)) {
            m.bosses.push_back({at, BossMapColor(d.biome), true, false,
                                (d.shrineName == "shrine" ? std::string("Shrine") : d.shrineName) + " of the " + d.name});
        }
    }
}

Vector2 Minimap::ScreenToWorld(Rectangle area, Vector2 player, float span, Vector2 screen) const {
    const float k = span / zoom_ / area.width;  // world units per screen pixel (square pixels on both axes)
    return {player.x + offset_.x + (screen.x - (area.x + area.width * 0.5f)) * k,
            player.y + offset_.y + (screen.y - (area.y + area.height * 0.5f)) * k};
}

Vector2 Minimap::WorldToScreen(Rectangle area, Vector2 player, float span, Vector2 world) const {
    const float k = area.width * zoom_ / span;
    return {area.x + area.width * 0.5f + (world.x - player.x - offset_.x) * k, area.y + area.height * 0.5f + (world.y - player.y - offset_.y) * k};
}

void Minimap::SetZoom(float zoom) {
    zoom_ = targetZoom_ = Clamp(zoom, kMinZoom, kMaxZoom);
    anchored_ = false;
}

void Minimap::UpdateView(Rectangle area, Vector2 player, float span, Vector2 mouse, float wheel, float dt) {
    const bool over = CheckCollisionPointRec(mouse, area);
    if (over && wheel != 0.0f) {
        targetZoom_ = Clamp(targetZoom_ * std::pow(1.25f, wheel), kMinZoom, kMaxZoom);
        anchor_ = mouse;
        anchored_ = true;
    }
    if (zoom_ != targetZoom_) {
        const Vector2 fixed = ScreenToWorld(area, player, span, anchor_);  // the world point under the cursor stays put
        zoom_ += (targetZoom_ - zoom_) * std::min(1.0f, dt * 12.0f);
        if (std::fabs(zoom_ - targetZoom_) < 0.002f) zoom_ = targetZoom_;
        if (anchored_) {
            const float k = span / zoom_ / area.width;
            offset_ = {fixed.x - player.x - (anchor_.x - (area.x + area.width * 0.5f)) * k,
                       fixed.y - player.y - (anchor_.y - (area.y + area.height * 0.5f)) * k};
        }
    } else {
        anchored_ = false;
    }
    if (!over) offset_ = Scale(offset_, std::max(0.0f, 1.0f - dt * 2.5f));  // back to the player
}

namespace {

// A little skull (Mini Boss / Boss markers, after the owner's reference sheet): bone-white or red cranium, dark
// eye sockets, a nose notch and a jaw. `crown` adds golden horns for a Main Boss.
void DrawSkull(Vector2 c, float s, Color bone, Color ink, bool crown) {
    if (crown) {
        const Color gold{255, 200, 70, 255};
        for (float side : {-1.0f, 1.0f}) {  // curled horns
            gfx::FillTriangle({c.x + side * s * 0.55f, c.y - s * 0.55f}, {c.x + side * s * 1.25f, c.y - s * 1.35f},
                              {c.x + side * s * 0.95f, c.y - s * 0.25f}, ink);
            gfx::FillTriangle({c.x + side * s * 0.6f, c.y - s * 0.5f}, {c.x + side * s * 1.1f, c.y - s * 1.15f},
                              {c.x + side * s * 0.88f, c.y - s * 0.32f}, gold);
        }
    }
    DrawCircleV({c.x, c.y - s * 0.12f}, s * 0.92f, ink);
    gfx::FillRounded({c.x - s * 0.62f, c.y + s * 0.2f, s * 1.24f, s * 0.78f}, 0.4f, 6, ink);
    DrawCircleV({c.x, c.y - s * 0.12f}, s * 0.74f, bone);
    gfx::FillRounded({c.x - s * 0.46f, c.y + s * 0.24f, s * 0.92f, s * 0.58f}, 0.4f, 6, bone);
    DrawCircleV({c.x - s * 0.3f, c.y - s * 0.08f}, s * 0.22f, ink);
    DrawCircleV({c.x + s * 0.3f, c.y - s * 0.08f}, s * 0.22f, ink);
    gfx::FillTriangle({c.x, c.y + s * 0.12f}, {c.x - s * 0.1f, c.y + s * 0.3f}, {c.x + s * 0.1f, c.y + s * 0.3f}, ink);
    for (float x : {-0.22f, 0.0f, 0.22f}) DrawLineEx({c.x + s * x, c.y + s * 0.5f}, {c.x + s * x, c.y + s * 0.78f}, std::max(1.0f, s * 0.08f), ink);
}

// A Main Boss's altar while it sleeps: a small gold-capped stone block in the biome's colour.
void DrawAltar(Vector2 p, float a, Color biome) {
    DrawCircleV(p, a + 2.5f, ui::theme::kOutline);
    DrawCircleV(p, a, gfx::Mix(biome, Color{255, 214, 120, 255}, 0.4f));
    gfx::FillTriangle({p.x, p.y - a * 0.7f}, {p.x - a * 0.45f, p.y + a * 0.5f}, {p.x + a * 0.45f, p.y + a * 0.5f}, ui::theme::kOutline);
}

// The waypoint pin (head + point), bobbing gently.
// A placed Storage Chest: a little wooden chest with a gold band and lock.
}  // namespace

// A burst with four long and four short rays.
void DrawEventIcon(Vector2 c, float s, Color color, float time) {
    for (int pass = 0; pass < 2; ++pass) {
        const float r = pass == 0 ? s * 1.42f : s;
        const Color ink = pass == 0 ? ui::theme::kOutline : color;
        for (int i = 0; i < 8; ++i) {
            const float a = kPi * 0.25f * static_cast<float>(i) + 0.12f * std::sin(time * 2.0f);
            const float len = i % 2 == 0 ? r * 1.25f : r * 0.8f;
            const Vector2 side = Scale(FromAngle(a + kPi * 0.5f), r * 0.34f);
            gfx::FillTriangle(Add(c, Scale(FromAngle(a), len)), Add(c, side), Sub(c, side), ink);
        }
        DrawCircleV(c, r * 0.5f, ink);
    }
    DrawCircleV(c, s * 0.3f, WHITE);
}

namespace {
void DrawChestIcon(Vector2 c, float s) {
    const Color ink = ui::theme::kOutline;
    gfx::FillRounded({c.x - s - 1.5f, c.y - s * 0.8f - 1.5f, s * 2.0f + 3.0f, s * 1.6f + 3.0f}, 0.3f, 4, ink);
    gfx::FillRounded({c.x - s, c.y - s * 0.8f, s * 2.0f, s * 1.6f}, 0.3f, 4, Color{150, 96, 50, 255});
    DrawRectangleRec({c.x - s, c.y - s * 0.8f, s * 2.0f, s * 0.55f}, Color{186, 124, 66, 255});  // lid
    DrawRectangleRec({c.x - s, c.y - s * 0.28f, s * 2.0f, s * 0.2f}, Color{240, 196, 80, 255});  // band
    DrawRectangleRec({c.x - s * 0.22f, c.y - s * 0.4f, s * 0.44f, s * 0.55f}, Color{255, 218, 110, 255});  // lock
}

void DrawPin(Vector2 w, float k, float time) {
    const Color wc{90, 230, 255, 255};
    const float bob = 2.0f * k * std::sin(time * 5.0f);
    const Vector2 head{w.x, w.y - 12.0f * k + bob};
    DrawCircleV(w, 3.0f * k, ui::theme::kOutline);
    gfx::FillTriangle({head.x - 5.5f * k, head.y + 2.0f * k}, {w.x, w.y + bob * 0.3f}, {head.x + 5.5f * k, head.y + 2.0f * k}, ui::theme::kOutline);
    DrawCircleV(head, 7.0f * k, ui::theme::kOutline);
    DrawCircleV(head, 5.2f * k, wc);
    DrawCircleV(head, 2.0f * k, WHITE);
}

// The player: a blue arrow (as in the owner's reference) with a soft halo.
void DrawPlayerArrow(Vector2 c, float facing, float a) {
    const Vector2 f = FromAngle(facing);
    const Vector2 side{-f.y, f.x};
    DrawCircleV(c, a * 1.1f, Color{120, 200, 255, 50});
    const Vector2 tip = Add(c, Scale(f, a));
    const Vector2 l = Add(Sub(c, Scale(f, a * 0.6f)), Scale(side, a * 0.68f));
    const Vector2 r = Sub(Sub(c, Scale(f, a * 0.6f)), Scale(side, a * 0.68f));
    const Vector2 notch = Sub(c, Scale(f, a * 0.25f));
    gfx::FillTriangle(Add(tip, Scale(f, a * 0.24f)), Add(l, Scale(Sub(l, c), 0.3f)), Add(r, Scale(Sub(r, c), 0.3f)), ui::theme::kOutline);
    gfx::FillTriangle(tip, l, notch, Color{140, 210, 255, 255});
    gfx::FillTriangle(tip, notch, r, Color{70, 140, 235, 255});
}

// The map picture inside a circle: a triangle fan with texture coordinates (no scissor can clip to a circle).
void DrawTextureDisc(const Texture2D& tex, Rectangle src, Rectangle area) {
    const Vector2 c{area.x + area.width * 0.5f, area.y + area.height * 0.5f};
    const float r = area.width * 0.5f;
    const float tw = static_cast<float>(tex.width), th = static_cast<float>(tex.height);
    auto uv = [&](Vector2 p) {
        return Vector2{(src.x + (p.x - area.x) / area.width * src.width) / tw, (src.y + (p.y - area.y) / area.height * src.height) / th};
    };
    constexpr int kSeg = 72;
    rlSetTexture(tex.id);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(255, 255, 255, 255);
    for (int i = 0; i < kSeg; ++i) {
        const float a0 = 2.0f * kPi * static_cast<float>(i) / kSeg, a1 = 2.0f * kPi * static_cast<float>(i + 1) / kSeg;
        const Vector2 p0{c.x + std::cos(a0) * r, c.y + std::sin(a0) * r}, p1{c.x + std::cos(a1) * r, c.y + std::sin(a1) * r};
        const Vector2 tc = uv(c), t0 = uv(p0), t1 = uv(p1);
        // Counter-clockwise on screen (raylib's front face): centre, p1, p0.
        rlTexCoord2f(tc.x, tc.y);
        rlVertex2f(c.x, c.y);
        rlTexCoord2f(t1.x, t1.y);
        rlVertex2f(p1.x, p1.y);
        rlTexCoord2f(t0.x, t0.y);
        rlVertex2f(p0.x, p0.y);
    }
    rlEnd();
    rlSetTexture(0);
}

}  // namespace

Vector2 Minimap::ZoomButton(Rectangle area, int which, float* radius) {
    const float r = area.width * 0.5f;
    const Vector2 c{area.x + r, area.y + r};
    const float a = which == 0 ? 0.42f : 0.82f;  // + above -, on the lower right of the rim
    if (radius != nullptr) *radius = std::max(9.0f, r * 0.115f);
    return {c.x + std::cos(a) * (r + 4.0f), c.y + std::sin(a) * (r + 4.0f)};
}

void Minimap::ZoomBy(float factor) {
    targetZoom_ = Clamp(targetZoom_ * factor, kMinZoom, kMaxZoom);
    anchored_ = false;
}

void Minimap::Draw(const ui::Context& ctx, Rectangle area, const Markers& m, float span) const {
    if (!Ready()) return;
    const float r = area.width * 0.5f;
    const Vector2 mc{area.x + r, area.y + r};
    // Frame: shadow, dark stone rim, gold ring, compass ticks.
    DrawCircleV({mc.x, mc.y + ctx.S(4.0f)}, r + ctx.S(11.0f), Color{0, 0, 0, 90});
    DrawCircleV(mc, r + ctx.S(10.0f), Color{38, 32, 44, 255});
    DrawRing(mc, r + ctx.S(4.0f), r + ctx.S(8.0f), 0.0f, 360.0f, 72, Color{214, 170, 84, 255});
    DrawRing(mc, r + ctx.S(7.0f), r + ctx.S(8.0f), 0.0f, 360.0f, 72, Color{255, 226, 150, 255});
    for (int i = 0; i < 36; ++i) {
        const float a = 2.0f * kPi * static_cast<float>(i) / 36.0f;
        const float len = (i % 9 == 0) ? ctx.S(7.0f) : ctx.S(3.5f);
        const Vector2 d{std::cos(a), std::sin(a)};
        DrawLineEx(Add(mc, Scale(d, r + ctx.S(1.0f))), Add(mc, Scale(d, r + ctx.S(1.0f) + len)), ctx.S(1.2f), Color{120, 96, 60, 255});
    }

    const float viewSpan = span / zoom_;
    const Vector2 centre = Add(m.player, offset_);
    const Rectangle src{(centre.x - viewSpan * 0.5f) / unitsPerPixel_, (centre.y - viewSpan * 0.5f) / unitsPerPixel_, viewSpan / unitsPerPixel_,
                        viewSpan / unitsPerPixel_};
    DrawTextureDisc(texture_, src, area);
    // Soft inner shade round the edge so the map reads as a lens.
    for (int i = 0; i < 6; ++i) {
        const float t = static_cast<float>(i) / 6.0f;
        DrawRing(mc, r - ctx.S(14.0f) * (1.0f - t), r, 0.0f, 360.0f, 72, Color{10, 14, 24, static_cast<unsigned char>(14 + i * 4)});
    }
    auto toScreen = [&](Vector2 w) { return WorldToScreen(area, m.player, span, w); };
    auto inside = [&](Vector2 p, float margin) { return Length(Sub(p, mc)) <= r - margin; };

    // Camp: a small tent; Training Ground: a target ring.
    const Vector2 camp = toScreen(m.camp);
    const float s = ctx.S(7.0f);
    if (inside(camp, s)) {
        gfx::FillTriangle({camp.x, camp.y - s * 1.1f}, {camp.x - s, camp.y + s * 0.7f}, {camp.x + s, camp.y + s * 0.7f}, ui::theme::kOutline);
        gfx::FillTriangle({camp.x, camp.y - s * 0.7f}, {camp.x - s * 0.62f, camp.y + s * 0.45f}, {camp.x + s * 0.62f, camp.y + s * 0.45f},
                          ui::theme::kGold);
    }
    if (m.hasTraining) {
        const Vector2 tg = toScreen(m.training);
        if (inside(tg, ctx.S(6.0f))) {
            DrawCircleV(tg, ctx.S(6.0f), ui::theme::kOutline);
            DrawCircleV(tg, ctx.S(4.5f), Color{236, 72, 72, 255});
            DrawCircleV(tg, ctx.S(2.2f), WHITE);
        }
    }
    // Bosses: a Main Boss that is up = a big red horned skull with a pulse; its shrine while it sleeps = a small gold
    // altar; a roaming Sub-Boss (Mini Boss) = a small red skull.
    for (const auto& b : m.bosses) {
        const Vector2 p = toScreen(b.position);
        if (!inside(p, ctx.S(6.0f))) continue;
        if (b.main && b.awake) {
            const float pulse = 0.5f + 0.5f * std::sin(ctx.time * 6.0f);
            DrawCircleV(p, ctx.S(14.0f + 5.0f * pulse), gfx::WithAlpha(Color{255, 70, 60, 255}, 0.35f * (1.0f - pulse * 0.6f)));
            DrawSkull(p, ctx.S(9.0f), Color{236, 64, 58, 255}, ui::theme::kOutline, true);
        } else if (b.main) {
            const float a = ctx.S(6.5f);
            DrawCircleV(p, a + ctx.S(2.5f), ui::theme::kOutline);
            DrawCircleV(p, a, gfx::Mix(b.color, Color{255, 214, 120, 255}, 0.4f));
            gfx::FillTriangle({p.x, p.y - a * 0.7f}, {p.x - a * 0.45f, p.y + a * 0.5f}, {p.x + a * 0.45f, p.y + a * 0.5f}, ui::theme::kOutline);
        } else {
            DrawSkull(p, ctx.S(6.5f), Color{226, 70, 64, 255}, ui::theme::kOutline, false);
        }
    }
    if (m.event.on) {  // a world event: its icon rides the rim while it is out of the picture
        const Vector2 at = toScreen(m.event.position);
        const float reach = m.event.radius * zoom_ * area.width / span;
        if (inside(at, 0.0f) && reach > ctx.S(9.0f)) DrawCircleV(at, std::min(reach, r - Length(Sub(at, mc))), gfx::WithAlpha(m.event.color, 0.16f));
        for (const Vector2& piece : m.event.pieces) {
            const Vector2 p = toScreen(piece);
            if (!inside(p, ctx.S(4.0f))) continue;
            DrawCircleV(p, ctx.S(4.2f), ui::theme::kOutline);
            DrawCircleV(p, ctx.S(2.8f), m.event.color);
        }
        const Vector2 d = Sub(at, mc);
        const bool in = inside(at, ctx.S(10.0f));
        if (m.event.radius > 0.0f) DrawEventIcon(in ? at : Add(mc, Scale(d, (r - ctx.S(10.0f)) / std::max(1.0f, Length(d)))), ctx.S(7.0f), m.event.color, ctx.time);
    }
    for (const auto& n : m.npcs) {  // NPCs & Quests: "!" / diamond / "?" like over their heads
        const Vector2 p = toScreen(n.position);
        if (!inside(p, ctx.S(6.0f))) continue;
        const QuestState st = static_cast<QuestState>(n.state);
        if (st == QuestState::Available || st == QuestState::Active || st == QuestState::Ready) {
            DrawQuestMark(st, p, ctx.S(15.0f), ctx.time, ctx.font);
        } else {
            DrawCircleV(p, ctx.S(4.5f), ui::theme::kOutline);
            DrawCircleV(p, ctx.S(3.2f), n.color);
        }
    }
    for (const Vector2& chest : m.chests) {
        const Vector2 p = toScreen(chest);
        if (inside(p, ctx.S(6.0f))) DrawChestIcon(p, ctx.S(5.0f));
    }
    if (m.hasPet) {
        const Vector2 pet = toScreen(m.pet);
        if (inside(pet, ctx.S(4.0f))) {
            DrawCircleV(pet, ctx.S(4.6f), ui::theme::kOutline);
            DrawCircleV(pet, ctx.S(3.2f), Color{120, 230, 120, 255});
        }
    }
    // Waypoint: a pin, or a chevron on the rim pointing at it; a dotted line from the player.
    const Vector2 c = toScreen(m.player);
    if (m.hasWaypoint) {
        const Vector2 w = toScreen(m.waypoint);
        const bool in = inside(w, ctx.S(10.0f));
        const Vector2 d0 = Sub(w, mc);
        const float dl = Length(d0);
        const Vector2 pin = in ? w : Add(mc, Scale(d0, (r - ctx.S(10.0f)) / std::max(1.0f, dl)));
        const Vector2 dir = Normalize(Sub(pin, c));
        const float len = Length(Sub(pin, c));
        for (float t = ctx.S(14.0f); t < len - ctx.S(8.0f); t += ctx.S(9.0f)) DrawCircleV(Add(c, Scale(dir, t)), ctx.S(1.6f), Color{120, 240, 255, 200});
        const Color wc{90, 230, 255, 255};
        if (in) {
            const float bob = ctx.S(2.0f) * std::sin(ctx.time * 5.0f);
            const Vector2 head{w.x, w.y - ctx.S(12.0f) + bob};
            DrawCircleV(w, ctx.S(3.0f), ui::theme::kOutline);
            gfx::FillTriangle({head.x - ctx.S(5.5f), head.y + ctx.S(2.0f)}, {w.x, w.y + bob * 0.3f}, {head.x + ctx.S(5.5f), head.y + ctx.S(2.0f)},
                              ui::theme::kOutline);
            DrawCircleV(head, ctx.S(7.0f), ui::theme::kOutline);
            DrawCircleV(head, ctx.S(5.2f), wc);
            DrawCircleV(head, ctx.S(2.0f), WHITE);
        } else {
            const Vector2 fw = Normalize(d0);
            const Vector2 sd{-fw.y, fw.x};
            const float k = ctx.S(8.0f);
            gfx::FillTriangle(Add(pin, Scale(fw, k * 1.2f)), Add(pin, Scale(sd, k)), Sub(pin, Scale(sd, k)), ui::theme::kOutline);
            gfx::FillTriangle(Add(pin, Scale(fw, k * 0.8f)), Add(pin, Scale(sd, k * 0.65f)), Sub(pin, Scale(sd, k * 0.65f)), wc);
        }
    }
    // Player: a blue arrow pointing where they face (as in the reference), with a soft halo.
    if (inside(c, 0.0f)) {
        const Vector2 f = FromAngle(m.playerFacing);
        const Vector2 side{-f.y, f.x};
        const float a = ctx.S(10.0f);
        DrawCircleV(c, ctx.S(11.0f), Color{120, 200, 255, 50});
        const Vector2 tip = Add(c, Scale(f, a));
        const Vector2 l = Add(Sub(c, Scale(f, a * 0.6f)), Scale(side, a * 0.68f));
        const Vector2 rr = Sub(Sub(c, Scale(f, a * 0.6f)), Scale(side, a * 0.68f));
        const Vector2 notch = Sub(c, Scale(f, a * 0.25f));
        gfx::FillTriangle(Add(tip, Scale(f, ctx.S(2.4f))), Add(l, Scale(Sub(l, c), 0.3f)), Add(rr, Scale(Sub(rr, c), 0.3f)), ui::theme::kOutline);
        gfx::FillTriangle(tip, l, notch, Color{140, 210, 255, 255});
        gfx::FillTriangle(tip, notch, rr, Color{70, 140, 235, 255});
    }
    // North badge, zoom buttons, zoom level.
    const Vector2 nb{mc.x, mc.y - r - ctx.S(6.0f)};
    DrawCircleV(nb, ctx.S(10.0f), ui::theme::kOutline);
    DrawCircleV(nb, ctx.S(8.5f), Color{176, 60, 50, 255});
    ui::DrawTextCentered(*ctx.font, "N", nb, ctx.S(13.0f), WHITE, ui::theme::kOutline, ctx.S(1.2f));
    for (int i = 0; i < 2; ++i) {
        float br = 0.0f;
        const Vector2 bc = ZoomButton(area, i, &br);
        const bool hover = Length(Sub(ctx.mouse, bc)) <= br;
        DrawCircleV(bc, br + ctx.S(2.0f), ui::theme::kOutline);
        DrawCircleV(bc, br, hover ? Color{70, 62, 90, 255} : Color{44, 38, 58, 255});
        DrawRing(bc, br - ctx.S(1.5f), br, 0.0f, 360.0f, 24, Color{214, 170, 84, 255});
        const float h = br * 0.5f;
        DrawLineEx({bc.x - h, bc.y}, {bc.x + h, bc.y}, ctx.S(2.4f), WHITE);
        if (i == 0) DrawLineEx({bc.x, bc.y - h}, {bc.x, bc.y + h}, ctx.S(2.4f), WHITE);
    }
    if (std::fabs(zoom_ - 1.0f) > 0.01f || CheckCollisionPointRec(ctx.mouse, area)) {
        const std::string z = TextFormat("x%.1f", zoom_);
        ui::DrawTextOutlined(*ctx.font, z, {mc.x - r * 0.75f, mc.y + r * 0.62f}, ctx.S(14.0f), ui::theme::kText, ui::theme::kOutline, ctx.S(1.4f));
    }
}

void Minimap::UpdateFog(const std::vector<std::uint8_t>& explored, int columns, int revision) {
    if (revision == fogRevision_ || columns <= 0 || explored.empty()) return;
    const int rows = static_cast<int>(explored.size()) / columns;
    // One pixel per fog cell; bilinear filtering softens the edge of the explored area.
    std::vector<unsigned char> px(explored.size() * 4u);
    for (std::size_t i = 0; i < explored.size(); ++i) {
        px[i * 4 + 0] = 30;
        px[i * 4 + 1] = 34;
        px[i * 4 + 2] = 48;
        px[i * 4 + 3] = explored[i] ? 0 : 212;
    }
    if (fog_.id == 0 || fogColumns_ != columns) {
        if (fog_.id != 0) UnloadTexture(fog_);
        Image img{px.data(), columns, rows, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        fog_ = LoadTextureFromImage(img);
        SetTextureFilter(fog_, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(fog_, TEXTURE_WRAP_CLAMP);
        fogColumns_ = columns;
    } else {
        UpdateTexture(fog_, px.data());
    }
    fogRevision_ = revision;
}

Rectangle Minimap::WorldMapArea(const ui::Context& ctx) {
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    // Room on both sides for the legend panel beside the map (2026-12-22: it used to cover the map's corner).
    const float size = std::min(W - ctx.S(120.0f) - 2.0f * ctx.S(190.0f), H - ctx.S(182.0f));
    return {(W - size) * 0.5f, ctx.S(96.0f), size, size};
}

Rectangle Minimap::WorldMapView() const {
    const float s = 1.0f / mapZoom_;
    const float cx = Clamp(mapCentre_.x, s * 0.5f, 1.0f - s * 0.5f);
    const float cy = Clamp(mapCentre_.y, s * 0.5f, 1.0f - s * 0.5f);
    return {cx - s * 0.5f, cy - s * 0.5f, s, s};
}

void Minimap::ZoomWorldMap(const ui::Context& ctx, float wheel) {
    const Rectangle area = WorldMapArea(ctx);
    if (wheel == 0.0f || !CheckCollisionPointRec(ctx.mouse, area)) return;
    // The point under the cursor stays under the cursor.
    const Rectangle v = WorldMapView();
    const Vector2 f{(ctx.mouse.x - area.x) / area.width, (ctx.mouse.y - area.y) / area.height};
    const Vector2 under{v.x + f.x * v.width, v.y + f.y * v.height};
    mapZoom_ = Clamp(mapZoom_ * std::pow(1.25f, wheel), 1.0f, kMapMaxZoom);
    const float s = 1.0f / mapZoom_;
    mapCentre_ = {under.x - (f.x - 0.5f) * s, under.y - (f.y - 0.5f) * s};
    mapCentre_ = {WorldMapView().x + s * 0.5f, WorldMapView().y + s * 0.5f};  // clamped inside the world
}

Vector2 Minimap::WorldMapToWorld(const ui::Context& ctx, Rectangle bounds, Vector2 screen) const {
    const Rectangle area = WorldMapArea(ctx);
    const Rectangle v = WorldMapView();
    return {bounds.x + (v.x + (screen.x - area.x) / area.width * v.width) * bounds.width,
            bounds.y + (v.y + (screen.y - area.y) / area.height * v.height) * bounds.height};
}

bool Minimap::DrawWorldMap(ui::Context& ctx, const World& world, const GameSession& session, const Markers& m) const {
    if (!Ready()) return false;
    const float W = static_cast<float>(ctx.screenWidth);
    ui::DimScreen(ctx, 0.55f);
    const Rectangle area = WorldMapArea(ctx);
    ui::DrawPanel({area.x - ctx.S(14.0f), area.y - ctx.S(58.0f), area.width + ctx.S(28.0f), area.height + ctx.S(122.0f)},
                  ctx.S(22.0f), ctx.S(2.5f));
    ui::DrawTextCentered(*ctx.titleFont, "World Map", {W * 0.5f, area.y - ctx.S(30.0f)}, ctx.S(34.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(2.5f));
    const Rectangle bounds = world.Bounds();
    const Rectangle v = WorldMapView();
    auto part = [&](const Texture2D& tex) {  // the zoomed part of a whole-world texture
        const float tw = static_cast<float>(tex.width), th = static_cast<float>(tex.height);
        return Rectangle{v.x * tw, v.y * th, v.width * tw, v.height * th};
    };
    DrawTexturePro(texture_, part(texture_), area, {0.0f, 0.0f}, 0.0f, WHITE);
    if (fog_.id != 0) DrawTexturePro(fog_, part(fog_), area, {0.0f, 0.0f}, 0.0f, WHITE);
    auto toScreen = [&](Vector2 w) {
        return Vector2{area.x + ((w.x - bounds.x) / bounds.width - v.x) / v.width * area.width,
                       area.y + ((w.y - bounds.y) / bounds.height - v.y) / v.height * area.height};
    };
    // Markers outside the zoomed view are cut at the map's edge.
    rlDrawRenderBatchActive();
    BeginScissorMode(static_cast<int>(area.x), static_cast<int>(area.y), static_cast<int>(area.width), static_cast<int>(area.height));
    // Biome names at their landmarks (unknown ones stay a question).
    const Terrain& t = world.GetTerrain();
    for (int r = 0; r < kRegionCount; ++r) {
        const Biome biome = t.Assignment()[static_cast<std::size_t>(r)];
        const Vector2 at = toScreen(r == 0 ? Add(world.SpawnPoint(), {0.0f, 900.0f}) : t.RegionLandmark(r));
        const bool known = session.Discovered(biome);
        ui::DrawTextCentered(*ctx.font, known ? BiomeDisplayName(biome) : "???", at, ctx.S(known ? 20.0f : 24.0f),
                             known ? ui::theme::kText : ui::theme::kTextMuted, ui::theme::kOutline, ctx.S(2.0f));
    }
    // Bosses (2026-12-15, same icons as the minimap): Boss up = red horned skull with a pulse, its altar while it
    // sleeps = a small gold altar, Mini Boss roaming = a small red skull. Names under them.
    for (const auto& b : m.bosses) {
        const Vector2 p = toScreen(b.position);
        Color label = Color{255, 214, 150, 255};
        if (b.main && b.awake) {
            const float pulse = 0.5f + 0.5f * std::sin(ctx.time * 6.0f);
            DrawCircleV(p, ctx.S(18.0f + 6.0f * pulse), gfx::WithAlpha(Color{255, 70, 60, 255}, 0.35f * (1.0f - pulse * 0.6f)));
            DrawSkull(p, ctx.S(12.0f), Color{236, 64, 58, 255}, ui::theme::kOutline, true);
            label = Color{255, 120, 110, 255};
        } else if (b.main) {
            DrawAltar(p, ctx.S(8.5f), b.color);
            label = gfx::Mix(b.color, WHITE, 0.3f);
        } else {
            DrawSkull(p, ctx.S(8.5f), Color{226, 70, 64, 255}, ui::theme::kOutline, false);
            label = Color{255, 140, 120, 255};
        }
        // The name only under the cursor (near the camp the icons crowd the biome names).
        if (!b.name.empty() && Length(Sub(ctx.mouse, p)) <= ctx.S(16.0f)) {
            ui::DrawTextCentered(*ctx.font, b.name, {p.x, p.y + ctx.S(24.0f)}, ctx.S(17.0f), label, ui::theme::kOutline, ctx.S(1.8f));
        }
    }
    if (m.event.on) {
        const Vector2 p = toScreen(m.event.position);
        const float reach = m.event.radius / bounds.width / v.width * area.width;
        if (reach > ctx.S(10.0f)) DrawCircleV(p, reach, gfx::WithAlpha(m.event.color, 0.16f));
        DrawCircleV(p, ctx.S(15.0f + 4.0f * std::sin(ctx.time * 4.0f)), gfx::WithAlpha(m.event.color, 0.28f));
        DrawEventIcon(p, ctx.S(9.0f), m.event.color, ctx.time);
        ui::DrawTextCentered(*ctx.font, m.event.name, {p.x, p.y + ctx.S(24.0f)}, ctx.S(16.0f), gfx::Mix(m.event.color, WHITE, 0.35f), ui::theme::kOutline, ctx.S(1.8f));
    }
    // Camp, pet.
    const Vector2 camp = toScreen(m.camp);
    const float s = ctx.S(9.0f);
    gfx::FillTriangle({camp.x, camp.y - s * 1.1f}, {camp.x - s, camp.y + s * 0.7f}, {camp.x + s, camp.y + s * 0.7f}, ui::theme::kOutline);
    gfx::FillTriangle({camp.x, camp.y - s * 0.7f}, {camp.x - s * 0.62f, camp.y + s * 0.45f}, {camp.x + s * 0.62f, camp.y + s * 0.45f},
                      ui::theme::kGold);
    for (const auto& n : m.npcs) {  // NPCs: their quest mark, or a dot in the biome colour
        const Vector2 p = toScreen(n.position);
        const QuestState st = static_cast<QuestState>(n.state);
        if (st == QuestState::Available || st == QuestState::Active || st == QuestState::Ready) {
            DrawQuestMark(st, p, ctx.S(20.0f), ctx.time, ctx.font);
        } else {
            DrawCircleV(p, ctx.S(5.5f), ui::theme::kOutline);
            DrawCircleV(p, ctx.S(4.0f), n.color);
        }
        if (Length(Sub(ctx.mouse, p)) <= ctx.S(14.0f))
            ui::DrawTextCentered(*ctx.font, n.name, {p.x, p.y + ctx.S(22.0f)}, ctx.S(17.0f), gfx::Mix(n.color, WHITE, 0.35f), ui::theme::kOutline, ctx.S(1.8f));
    }
    for (const Vector2& chest : m.chests) {
        const Vector2 p = toScreen(chest);
        DrawChestIcon(p, ctx.S(7.0f));
        if (Length(Sub(ctx.mouse, p)) <= ctx.S(12.0f))
            ui::DrawTextCentered(*ctx.font, "Storage Chest", {p.x, p.y + ctx.S(22.0f)}, ctx.S(17.0f), Color{255, 214, 140, 255},
                                 ui::theme::kOutline, ctx.S(1.8f));
    }
    if (m.hasPet) {
        const Vector2 pet = toScreen(m.pet);
        DrawCircleV(pet, ctx.S(5.0f), ui::theme::kOutline);
        DrawCircleV(pet, ctx.S(3.5f), Color{120, 230, 120, 255});
    }
    // Waypoint: a dotted route from the player, a pin and the distance.
    const Vector2 c = toScreen(m.player);
    if (m.hasWaypoint) {
        const Vector2 w = toScreen(m.waypoint);
        const Vector2 dir = Normalize(Sub(w, c));
        const float len = Length(Sub(w, c));
        for (float d = ctx.S(14.0f); d < len - ctx.S(10.0f); d += ctx.S(10.0f)) DrawCircleV(Add(c, Scale(dir, d)), ctx.S(1.9f), Color{120, 240, 255, 220});
        DrawPin(w, ctx.S(1.3f), ctx.time);
        const int metres = static_cast<int>(std::lround(Length(Sub(m.waypoint, m.player)) / 50.0f));
        ui::DrawTextCentered(*ctx.font, TextFormat("Waypoint  %d m", metres), {w.x, w.y - ctx.S(36.0f)}, ctx.S(15.0f),
                             Color{170, 240, 255, 255}, ui::theme::kOutline, ctx.S(1.5f));
    }
    DrawPlayerArrow(c, m.playerFacing, ctx.S(12.0f) * (1.0f + 0.12f * std::sin(ctx.time * 4.0f)));
    // Hover: a ghost pin where a click would put the waypoint.
    if (CheckCollisionPointRec(ctx.mouse, area)) {
        ctx.wantsHandCursor = true;
        DrawCircleLinesV(ctx.mouse, ctx.S(9.0f), Color{170, 240, 255, 200});
        DrawLineEx({ctx.mouse.x - ctx.S(14.0f), ctx.mouse.y}, {ctx.mouse.x - ctx.S(5.0f), ctx.mouse.y}, ctx.S(1.5f), Color{170, 240, 255, 200});
        DrawLineEx({ctx.mouse.x + ctx.S(5.0f), ctx.mouse.y}, {ctx.mouse.x + ctx.S(14.0f), ctx.mouse.y}, ctx.S(1.5f), Color{170, 240, 255, 200});
    }
    if (mapZoom_ > 1.01f) {
        ui::DrawTextOutlined(*ctx.font, TextFormat("x%.1f", mapZoom_), {area.x + ctx.S(12.0f), area.y + ctx.S(10.0f)}, ctx.S(18.0f),
                             ui::theme::kText, ui::theme::kOutline, ctx.S(1.6f));
    }
    rlDrawRenderBatchActive();
    EndScissorMode();
    // Gold frame like the minimap's.
    DrawRectangleLinesEx({area.x - ctx.S(4.0f), area.y - ctx.S(4.0f), area.width + ctx.S(8.0f), area.height + ctx.S(8.0f)}, ctx.S(4.0f),
                         Color{214, 170, 84, 255});
    DrawRectangleLinesEx(area, ctx.S(2.0f), ui::theme::kOutline);
    // Legend: its own panel left of the map, level with the map's bottom (2026-12-22: it used to cover the map).
    {
        const float lx = area.x - ctx.S(14.0f) - ctx.S(18.0f) - ctx.S(150.0f), ly = area.y + area.height - ctx.S(204.0f);
        ui::DrawPanel({lx, ly, ctx.S(150.0f), ctx.S(204.0f)}, ctx.S(14.0f), ctx.S(2.0f));
        const float row = ctx.S(22.0f);
        auto text = [&](int i, const char* what) {
            ui::DrawTextOutlined(*ctx.font, what, {lx + ctx.S(38.0f), ly + ctx.S(8.0f) + row * static_cast<float>(i)}, ctx.S(15.0f),
                                 ui::theme::kText, ui::theme::kOutline, ctx.S(1.2f));
        };
        auto at = [&](int i) { return Vector2{lx + ctx.S(20.0f), ly + ctx.S(17.0f) + row * static_cast<float>(i)}; };
        DrawPlayerArrow(at(0), 0.0f, ctx.S(8.0f));
        text(0, "Player");
        DrawSkull(at(1), ctx.S(6.0f), Color{236, 64, 58, 255}, ui::theme::kOutline, true);
        text(1, "Boss");
        DrawSkull(at(2), ctx.S(6.0f), Color{226, 70, 64, 255}, ui::theme::kOutline, false);
        text(2, "Mini Boss");
        DrawAltar(at(3), ctx.S(6.0f), Color{255, 200, 90, 255});
        text(3, "Boss Altar");
        DrawPin({at(4).x, at(4).y + ctx.S(5.0f)}, ctx.S(0.85f), 0.0f);
        text(4, "Waypoint");
        const Vector2 tc = at(5);
        gfx::FillTriangle({tc.x, tc.y - s * 0.9f}, {tc.x - s * 0.8f, tc.y + s * 0.6f}, {tc.x + s * 0.8f, tc.y + s * 0.6f}, ui::theme::kGold);
        text(5, "Camp");
        DrawQuestMark(QuestState::Available, at(6), ctx.S(15.0f), 0.0f, ctx.font);
        text(6, "Quest NPC");
        DrawChestIcon(at(7), ctx.S(6.0f));
        text(7, "Chest");
        DrawEventIcon(at(8), ctx.S(5.5f), Color{255, 158, 74, 255}, 0.0f);
        text(8, "World Event");
    }
    // Footer.
    const std::string here = std::string("You are in: ") + BiomeDisplayName(world.BiomeAt(m.player));
    ui::DrawTextCentered(*ctx.font, here, {W * 0.5f, area.y + area.height + ctx.S(22.0f)}, ctx.S(20.0f), ui::theme::kText,
                         ui::theme::kOutline, ctx.S(1.8f));
    ui::DrawTextCentered(*ctx.font, "Left click: set a waypoint    Right click: clear it    Wheel: zoom    Hover an icon: its name    M / Esc: close",
                         {W * 0.5f, area.y + area.height + ctx.S(46.0f)}, ctx.S(16.0f), ui::theme::kTextMuted, ui::theme::kOutline,
                         ctx.S(1.5f));
    return false;
}

}  // namespace elymon
