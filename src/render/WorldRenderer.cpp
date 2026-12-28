#include "render/WorldRenderer.h"

#include "core/Profiler.h"
#include "render/BuildingArt.h"

#include "gfx/ItemArt.h"
#include "gfx/ArmorArt.h"
#include "gfx/WeaponArt.h"

#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "core/Paths.h"
#include "entities/Player.h"
#include "gfx/Palette.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "systems/EffectsSystem.h"
#include "systems/ResourceSystem.h"
#include "ui/UI.h"
#include "world/CameraController.h"

namespace elymon {

using namespace elymon::math;

namespace {

const char* BaseSpriteId(PropKind kind) {
    switch (kind) {
        case PropKind::LeafDecal: return sprites::kLeaf;
        case PropKind::GrassTuft: return sprites::kGrass;
        case PropKind::Flower: return sprites::kFlower;
        case PropKind::Pebble: return sprites::kPebble;
        case PropKind::Log: return sprites::kLog;
        case PropKind::Bush: return sprites::kBush;
        case PropKind::Rock: return sprites::kRock;
        case PropKind::Tree:
        case PropKind::WallTree: return sprites::kTree;
        case PropKind::Reed: return sprites::kReed;
        case PropKind::LilyPad: return sprites::kLilyPad;
        case PropKind::BerryBush: return sprites::kBerryBush;
        default: return nullptr;
    }
}

constexpr Color kDebugCollider{255, 64, 64, 255};

// Small deterministic RNG for the ambient life (visual only).
float AmbientRand(std::uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return static_cast<float>((state >> 8) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
}

// A prop is drawn while it stands, or while a biome shift grows / withers it.
bool Standing(const WorldProp& p) { return p.active || p.shift != PropShift::None; }

// Biome shift: a growing prop rises from small, a withering one shrinks away.
WorldProp Faded(const WorldProp& p, float fade) {
    if (fade >= 0.999f) return p;
    WorldProp q = p;
    const float t = Clamp(fade, 0.0f, 1.0f);
    const float k = 0.3f + 0.7f * (1.0f - (1.0f - t) * (1.0f - t));
    q.radius *= k;
    q.colliderRadius *= k;
    return q;
}

float Segment(float p, float a, float b) { return Clamp((p - a) / (b - a), 0.0f, 1.0f); }
float EaseOut(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
float EaseIn(float t) { return t * t; }
float EaseInOut(float t) { return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) * 0.5f; }
float EaseOutBack(float t) {
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
}

// Rotation of the held tool relative to the resting pose (radians, + = outward/clockwise).
// Each tool has its own rhythm: sword = wide horizontal slash, axe = heavy chop,
// pickaxe = big overhead strike with a hold.
float SwingOffset(ToolKind tool, float p) {
    switch (tool) {
        case ToolKind::Sword:
            if (p < 0.3f) return Lerp(0.0f, 1.2f, EaseOut(Segment(p, 0.0f, 0.3f)));
            if (p < 0.55f) return Lerp(1.2f, -1.45f, EaseInOut(Segment(p, 0.3f, 0.55f)));
            return Lerp(-1.45f, 0.0f, EaseInOut(Segment(p, 0.55f, 1.0f)));
        case ToolKind::Axe:
            if (p < 0.35f) return Lerp(0.0f, 1.5f, EaseOut(Segment(p, 0.0f, 0.35f)));
            if (p < 0.55f) return Lerp(1.5f, -0.45f, EaseIn(Segment(p, 0.35f, 0.55f)));
            if (p < 0.72f) return -0.45f;
            return Lerp(-0.45f, 0.0f, EaseInOut(Segment(p, 0.72f, 1.0f)));
        case ToolKind::Pickaxe:
            if (p < 0.4f) return Lerp(0.0f, 1.95f, EaseOut(Segment(p, 0.0f, 0.4f)));
            if (p < 0.6f) return Lerp(1.95f, -0.25f, EaseIn(Segment(p, 0.4f, 0.6f)));
            if (p < 0.75f) return -0.25f;
            return Lerp(-0.25f, 0.0f, EaseInOut(Segment(p, 0.75f, 1.0f)));
        default: return 0.0f;
    }
}

constexpr float kToolRestAngle = 0.12f;
constexpr float kHandAngle = 0.94f;  // where the right hand sits around the body (radians)

}  // namespace

void WorldRenderer::Init(const AssetManager& assets, const GreenForestConfig& forest) {
    assets_ = &assets;
    forest_ = forest;
    vfxAtlas_.Build(Paths::Assets());
    fields_.Init();
    shadow_ = assets.Find(sprites::kShadow);
    softGlow_ = assets.Find(sprites::kSoftGlow);
    trunk_ = assets.Find(sprites::kTreeTrunk);
    birchTrunk_ = assets.Find(sprites::kTreeTrunkBirch);
    for (int v = 0; v < 2; ++v) bareBerryBush_[static_cast<std::size_t>(v)] = assets.Find(sprites::Variant(sprites::kBareBerryBush, v));
    for (int v = 0; v < 2; ++v) fallingLeaf_[static_cast<std::size_t>(v)] = assets.Find(sprites::Variant(sprites::kFallingLeaf, v));
    for (int v = 0; v < 3; ++v) butterflyWing_[static_cast<std::size_t>(v)] = assets.Find(sprites::Variant(sprites::kButterflyWing, v));
    scenery_.clear();
    for (const SceneryDef& def : SceneryTable()) {
        ScenerySprites s;
        s.variants.fill(kInvalidSprite);
        for (int v = 0; v < def.variants && v < 4; ++v) s.variants[static_cast<std::size_t>(v)] = assets.Find(sprites::Variant(def.sprite, v));
        if (def.trunk != nullptr) s.trunk = assets.Find(def.trunk);
        scenery_.push_back(s);
    }
    snowflake_ = assets.Find("effects/snowflake_0");
    seagull_ = assets.Find("effects/seagull_0");
    playerBody_ = assets.Find(sprites::kPlayerBody);
    playerHandLeft_ = assets.Find(sprites::kPlayerHandLeft);
    playerHandRight_ = assets.Find(sprites::kPlayerHandRight);
    playerHead_ = assets.Find(sprites::kPlayerHead);
    for (int i = 1; i <= kArmorSetCount; ++i) {
        const ArmorSet set = static_cast<ArmorSet>(i);
        auto find = [&](const char* part) {
            const std::string id = sprites::ArmorLayer(set, part);
            return assets.Has(id) ? assets.Find(id) : kInvalidSprite;
        };
        armor_[static_cast<std::size_t>(i)] = {find("helmet"), find("torso"), find("tassets"), find("cape"), find("boot"), find("hand")};
    }

    for (int k = 0; k < static_cast<int>(PropKind::Count); ++k) {
        const PropKind kind = static_cast<PropKind>(k);
        auto& slots = propSprites_[static_cast<std::size_t>(k)];
        slots.fill(kInvalidSprite);
        if (kind == PropKind::GroundPatch) {
            slots.fill(softGlow_);
            continue;
        }
        const char* base = BaseSpriteId(kind);
        if (base == nullptr) continue;
        for (int v = 0; v < VariantCount(kind) && v < 4; ++v) {
            slots[static_cast<std::size_t>(v)] = assets.Find(sprites::Variant(base, v));
        }
    }
    for (int t = 0; t < 3; ++t) {
        for (int tier = 0; tier < kTierCount; ++tier) {
            toolSprites_[static_cast<std::size_t>(t)][static_cast<std::size_t>(tier)] =
                assets.Find(sprites::ToolSpriteId(static_cast<ToolKind>(t), tier));
        }
    }
    fangHeld_ = assets.Find("serpent_fang_held");
    cleaverHeld_ = assets.Has("execution_cleaver_held") ? assets.Find("execution_cleaver_held") : kInvalidSprite;
    petFloat_ = assets.Find(ItemSpriteId(ItemId::PetFloat));
    saddle_ = assets.Find(ItemSpriteId(ItemId::Saddle));
    for (int w = 1; w <= kWeaponCount; ++w) {
        const std::string id = sprites::WeaponHeld(static_cast<WeaponKind>(w));
        weaponHeld_[static_cast<std::size_t>(w)] = assets.Has(id) ? assets.Find(id) : kInvalidSprite;
    }
    for (int e = 0; e < kStaffElements; ++e) {
        const std::string id = sprites::ElemenHeld(e);
        elemenHeld_[static_cast<std::size_t>(e)] = assets.Has(id) ? assets.Find(id) : kInvalidSprite;
    }
    weaponBolt_ = assets.Has(sprites::kWeaponBolt) ? assets.Find(sprites::kWeaponBolt) : kInvalidSprite;
    crystalShell_ = assets.Has(sprites::kCrystalShell) ? assets.Find(sprites::kCrystalShell) : kInvalidSprite;
    weaponShard_ = assets.Has(sprites::kCrystalShard) ? assets.Find(sprites::kCrystalShard) : kInvalidSprite;
    InitCombatArt(assets);
}

SpriteHandle WorldRenderer::PropSprite(const WorldProp& prop) const {
    if (prop.kind == PropKind::Scenery) {
        if (prop.style >= scenery_.size()) return kInvalidSprite;
        return scenery_[prop.style].variants[std::min<std::size_t>(prop.variant, 3)];
    }
    const auto& slots = propSprites_[static_cast<std::size_t>(prop.kind)];
    return slots[std::min<std::size_t>(prop.variant, slots.size() - 1)];
}

void WorldRenderer::DrawShadow(Vector2 position, float radius, float alpha) {
    if (!gfx_.shadows) return;
    const Color tint = gfx::WithAlpha(palette::kShadowTint, std::min(1.0f, alpha * 1.15f * env_.shadow));
    // Low sun: the soft shadow slides away from the light and stretches along it (High and Ultra).
    const Vector2 lean = gfx_.quality >= VfxQuality::High ? Vector2{env_.sun.x - 0.12f, env_.sun.y - 0.16f} : Vector2{0.0f, 0.0f};
    const float reach = Length(lean);
    if (reach < 0.02f) {
        DrawSprite(assets_->Get(shadow_), position, radius, 0.0f, tint);
        return;
    }
    DrawSpriteEx(assets_->Get(shadow_), Add(position, Scale(lean, radius)), radius, std::atan2(lean.y, lean.x) * kRadToDeg, tint, 1.0f + reach * 0.55f, 1.0f);
}

void WorldRenderer::DrawGroundProp(const WorldProp& prop, float time) {
    const Sprite& sprite = assets_->Get(PropSprite(prop));
    switch (prop.kind) {
        case PropKind::GroundPatch: {
            const Color base = prop.variant == 0 ? forest_.lightPatchColor : forest_.darkPatchColor;
            DrawSprite(sprite, prop.position, prop.radius, 0.0f, gfx::WithAlpha(base, forest_.patchAlpha));
            break;
        }
        case PropKind::LeafDecal:
            DrawSprite(sprite, prop.position, prop.radius, prop.rotation, gfx::WithAlpha(WHITE, forest_.leafDecalAlpha * drawAlpha_));
            break;
        case PropKind::GrassTuft: {
            const float sway = std::sin(time * 1.6f + prop.phase) * 4.0f * wind_;
            DrawSprite(sprite, prop.position, prop.radius, prop.rotation + sway, gfx::WithAlpha(WHITE, drawAlpha_));
            break;
        }
        case PropKind::LilyPad: {
            // Pads drift and turn a little on the water.
            const float turn = std::sin(time * 0.45f + prop.phase) * 6.0f;
            const Vector2 bob{std::sin(time * 0.6f + prop.phase) * 1.5f, std::cos(time * 0.5f + prop.phase) * 1.2f};
            DrawSprite(sprite, Add(prop.position, bob), prop.radius, prop.rotation + turn, gfx::WithAlpha(WHITE, drawAlpha_));
            break;
        }
        default:
            DrawSprite(sprite, prop.position, prop.radius, prop.rotation, gfx::WithAlpha(WHITE, drawAlpha_));
            break;
    }
}

void WorldRenderer::Render(const World& world, const CameraController& camera, const RenderScene& scene, float time,
                           float dt) {
    stats_ = WorldRenderStats{};
    if (assets_ == nullptr) return;
    const Player* player = scene.player;

    const auto& props = world.Props();
    if (canopyAlpha_.size() != props.size()) canopyAlpha_.assign(props.size(), 1.0f);

    const Rectangle view = camera.VisibleWorldRect(48.0f);
    world.QueryVisible(view, visible_);
    stats_.candidates = static_cast<int>(visible_.size());

    // Only keep props whose visual bounds really touch the screen.
    std::size_t kept = 0;
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        const float r = p.radius * 1.2f;
        // Shattered by a shot (a used-up resource node still shows its stump).
        if (!Standing(p) && scene.resources != nullptr && scene.resources->NodeForProp(id) == nullptr) continue;
        if (RectsOverlap(view, {p.position.x - r, p.position.y - r, r * 2.0f, r * 2.0f})) visible_[kept++] = id;
    }
    visible_.resize(kept);
    stats_.drawn = static_cast<int>(kept);

    // Per-node visual state: hit shake and the pop-in after respawning.
    auto nodeOf = [&](int id) -> const ResourceNode* {
        return scene.resources != nullptr ? scene.resources->NodeForProp(id) : nullptr;
    };
    auto shakeOffset = [&](const ResourceNode* node) -> Vector2 {
        if (node == nullptr || node->shake <= 0.0f) return {0.0f, 0.0f};
        const float amount = node->shake * 5.0f * std::sin(time * 60.0f);
        return Scale(FromAngle(node->shakeAngle), amount);
    };
    auto growScale = [](const ResourceNode* node) {
        return node == nullptr ? 1.0f : std::max(0.05f, EaseOutBack(Clamp(node->regrow, 0.0f, 1.0f)));
    };

    view_ = view;
    vfxTime_ = time;
    UpdateWeather(dt);
    renderCamera_ = camera.RenderCamera();
    haveCamera_ = true;
    BeginMode2D(renderCamera_);  // shaken view for drawing only

    ELYMON_PROF_DRAW(Ground);
    // 1. Ground: terrain shader (Phase 4A) or the old flat colour if shaders are unavailable.
    const Rectangle bounds = world.Bounds();
    GroundWeather gw;
    if (ground_.Ready()) {
        gw.amounts = {env_.wet, env_.snowCover, env_.weather.rain, gfx_.fog ? env_.fog.w * 1.6f : 0.0f};
        const float haze = lit_ ? 1.0f : 0.85f;
        gw.fogColor = {env_.fog.x * haze, env_.fog.y * haze, env_.fog.z * haze};
        gw.drift = fogDrift_;
        // Sun by day, gold when it is low, the moon at night.
        const float low = env_.golden;
        gw.glint = {Lerp(Lerp(1.0f, 1.0f, low), 0.72f, env_.night), Lerp(Lerp(1.0f, 0.78f, low), 0.84f, env_.night),
                    Lerp(Lerp(0.94f, 0.48f, low), 1.0f, env_.night), (0.10f + 0.22f * low + 0.42f * env_.night) * (1.0f - 0.7f * env_.weather.gloom)};
        if (gfx_.quality == VfxQuality::Low) gw.glint.w = 0.0f;
        ground_.Draw(Expand(view, 64.0f), time, gw);
    } else {
        DrawRectangleRec(bounds, forest_.groundColor);
    }
    DrawScars(world, scene, time, gw);  // under the grass and flowers
    ELYMON_PROF_DRAW(Props);
    for (const PropKind pass : {PropKind::GroundPatch, PropKind::LilyPad, PropKind::LeafDecal, PropKind::Pebble,
                                PropKind::GrassTuft, PropKind::Flower}) {
        for (int id : visible_) {
            const WorldProp& p = props[static_cast<std::size_t>(id)];
            if (p.kind != pass) continue;
            const float fade = world.FadeOf(p);
            if (fade <= 0.01f) continue;
            drawAlpha_ = fade * GroundKeeps(p.position);
            if (drawAlpha_ > 0.01f) DrawGroundProp(Faded(p, fade), time);
        }
    }
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        if (p.kind != PropKind::Scenery || Scenery(p.style).layer != SceneryLayer::Ground) continue;
        const float fade = world.FadeOf(p);
        if (fade <= 0.01f || GroundKeeps(p.position) <= 0.5f) continue;
        drawAlpha_ = fade;
        DrawScenery(Faded(p, fade), time, SceneryLayer::Ground);
    }
    drawAlpha_ = 1.0f;
    if (!ground_.Ready()) DrawRectangleLinesEx(Expand(bounds, 9.0f), 18.0f, forest_.borderColor);
    if (world.HasTrainingGround()) DrawTrainingGround(world, scene.font);
    ELYMON_PROF_DRAW(Vfx);
    if (scene.effects != nullptr) DrawVfx(*scene.effects, VfxLayer::Ground);  // scorch marks, frost, puddles
    if (scene.session != nullptr) {
        DrawZones(*scene.session, time);
        DrawMarkers(*scene.session, time);
        DrawIndicators(*scene.session, time);
    }

    ELYMON_PROF_DRAW(Props);
    // 2. Soft shadows (light comes from the top-left)
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        const float fade = world.FadeOf(p);
        if (fade <= 0.01f) continue;
        drawAlpha_ = fade;
        const ResourceNode* node = nodeOf(id);
        if (p.kind == PropKind::Scenery && node != nullptr && node->depleted) continue;
        DrawPropShadow(Faded(p, fade), growScale(node));
    }
    drawAlpha_ = 1.0f;
    if (player != nullptr) {
        DrawShadow({player->Position().x + 5.0f, player->Position().y + 8.0f}, player->Radius() * 1.3f, 0.30f);
    }
    if (scene.session != nullptr && scene.session->HasPet() && !scene.session->ActivePet().IsKnockedOut()) {
        const Pet& pet = scene.session->ActivePet();
        DrawShadow({pet.position.x + 4.0f, pet.position.y + 7.0f}, pet.Radius() * palette::kPetVisualScale * 1.25f, 0.30f);
    }

    // 3. Objects at ground level: bushes, logs, rocks, tree trunks / stumps
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        const ResourceNode* node = nodeOf(id);
        const float fade = world.FadeOf(p);
        if (fade <= 0.01f) continue;
        drawAlpha_ = fade;
        WorldProp q = Faded(p, fade);
        if (p.kind == PropKind::Scenery) {
            // Biome trees and rocks are resource nodes too (R3): shake when hit, grow back after respawn.
            q.position = Add(q.position, shakeOffset(node));
            q.radius *= growScale(node);
            DrawScenery(q, time, SceneryLayer::Object, 1.0f, node != nullptr && node->depleted);
            continue;
        }
        DrawObjectProp(q, Add(q.position, shakeOffset(node)), growScale(node), time);
    }
    BeginBlendMode(BLEND_ADDITIVE);
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        if (p.kind != PropKind::Scenery || Scenery(p.style).glow.a == 0) continue;
        const float fade = world.FadeOf(p);
        if (fade <= 0.01f) continue;
        const ResourceNode* node = nodeOf(id);
        if (node != nullptr && node->depleted) continue;
        drawAlpha_ = fade;
        DrawSceneryGlow(Faded(p, fade), time);
    }
    EndBlendMode();
    drawAlpha_ = 1.0f;

    ELYMON_PROF_DRAW(Weather);
    if (gfx_.particles) UpdateAmbient(world, view, dt);
    if (gfx_.particles) DrawButterflies(time);
    DrawWeatherGround(world, time);

    // 4. Training targets, pet, player, projectiles, particles and pulses
    ELYMON_PROF_DRAW(Vfx);
    if (scene.session != nullptr) DrawWaterPlatforms(*scene.session, time);
    if (scene.session != nullptr) DrawIceSheets(*scene.session, time);  // before Under: its crystals and the altar stand on it
    if (scene.effects != nullptr) DrawVfx(*scene.effects, VfxLayer::Under);
    ELYMON_PROF_DRAW(Bodies);
    if (scene.session != nullptr) {
        for (const auto& b : world.Buildings()) {
            const float maxHp = static_cast<float>(std::max(1, world.BuildingSpecOf(b.kind).hp));
            if (CheckCollisionCircleRec(b.position, 95, view)) DrawBuildingArt(b.kind, b.position, 1, b.millSeconds, b.hp / maxHp);
        }
        DrawNovaCircle(*scene.session);
        DrawNovaBlast(*scene.session, true);
        DrawBossGround(*scene.session, world, time);  // Phase 4G: shrine, arena, telegraphs under every body
        DrawEventGround(*scene.session, time);
        DrawUnits(*scene.session, world, time);
        DrawNpcs(*scene.session, time, false);
        DrawWaterGear(world, *scene.session, time);
        if (scene.session->HasPet() && scene.session->ActivePet().IsKnockedOut()) DrawActivePet(*scene.session, time);  // faint
        if (scene.session->HasPet() && !scene.session->ActivePet().IsKnockedOut()) {
            DrawActivePet(*scene.session, time);
            const Pet& pet = scene.session->ActivePet();
            if (pet.swimming) DrawImmersion(world, pet.position, pet.Radius() * palette::kPetVisualScale, time, 0.37f);
            DrawPetBreath(*scene.session, time);
            DrawSaddle(*scene.session, time);
        }
    }
    if (player != nullptr) {
        DrawPlayer(*player, scene.item, scene.toolTier, scene.session);
        if (player->Swimming()) DrawImmersion(world, player->Position(), player->Radius(), time, 0.0f);
        DrawStatusVisuals(player->Status(), player->Position(), player->Radius(), time,
                          scene.session != nullptr && scene.session->Bosses().FrostStacks(true) > 0,
                          scene.session != nullptr ? PlayerBuffElement(*scene.session) : Element::Neutral);
    }
    if (scene.session != nullptr) DrawNpcs(*scene.session, time, true);
    ELYMON_PROF_DRAW(Vfx);
    if (scene.session != nullptr) DrawNovaBlast(*scene.session, false);
    if (scene.session != nullptr) DrawCyclones(*scene.session, time);
    if (scene.session != nullptr) DrawProjectiles(*scene.session, time);
    if (scene.session != nullptr) DrawBossShots(*scene.session, time);
    if (scene.session != nullptr) DrawEventAir(*scene.session, time);
    if (scene.effects != nullptr) {
        DrawEffectsBelowCanopy(*scene.effects);
        DrawCombatEffects(*scene.effects);
        DrawVfx(*scene.effects, VfxLayer::Over);
    }

    ELYMON_PROF_DRAW(Props);
    // 5. Tree canopies above everything; they fade when the player walks underneath.
    const float fadeStep = dt * 4.0f;
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        const bool sceneryCanopy = p.kind == PropKind::Scenery && Scenery(p.style).layer == SceneryLayer::Canopy;
        if ((p.kind != PropKind::Tree && p.kind != PropKind::WallTree && !sceneryCanopy) || !Standing(p)) continue;
        const float fade = world.FadeOf(p);
        if (fade <= 0.01f) continue;
        const ResourceNode* node = nodeOf(id);
        if (node != nullptr && node->depleted) continue;
        float target = 1.0f;
        if (player != nullptr) {
            const float reach = p.radius * 0.9f + player->Radius() * 0.5f;
            if (DistanceSq(player->Position(), p.position) < reach * reach) target = forest_.canopyFadeAlpha;
        }
        if (scene.session != nullptr) {  // Phase 4G: a giant never hides under a canopy
            for (const Boss& b : scene.session->Bosses().Bosses()) {
                const Unit* u = scene.session->Units().Get(b.unit);
                if (b.def < 0 || u == nullptr) continue;
                const float reach = p.radius * 0.9f + u->radius * 1.2f;
                if (DistanceSq(u->position, p.position) < reach * reach) target = forest_.canopyFadeAlpha;
            }
        }
        float& alpha = canopyAlpha_[static_cast<std::size_t>(id)];
        alpha = Approach(alpha, target, fadeStep);
        const WorldProp q = Faded(p, fade);
        if (sceneryCanopy) {
            WorldProp s = q;
            s.position = Add(s.position, Scale(shakeOffset(node), 0.6f));
            s.radius *= growScale(node);
            DrawScenery(s, time, SceneryLayer::Canopy, alpha * fade);
            continue;
        }
        const float shake = node != nullptr ? node->shake : 0.0f;
        DrawCanopy(q, Add(q.position, Scale(shakeOffset(node), 0.6f)), growScale(node), alpha * fade, time, shake);
    }
    ELYMON_PROF_DRAW(Weather);
    if (gfx_.particles) {
        DrawLeaves();
        UpdateMotes(world, view, dt);
        DrawMotes(time);
    }
    DrawWeatherAir(time);

    ELYMON_PROF_DRAW(Vfx);
    // 6. Big flashes above the canopy, then health bars and floating "+3 Wood" texts.
    if (scene.session != nullptr) DrawIgnitedProps(*scene.session, world);
    if (scene.effects != nullptr) DrawVfx(*scene.effects, VfxLayer::Top);
    EndMode2D();
}

void WorldRenderer::RenderOverlays(const World& world, const CameraController& camera, const RenderScene& scene,
                                   float time, bool debug) {
    if (assets_ == nullptr || !haveCamera_) return;
    const Player* player = scene.player;
    const auto& props = world.Props();
    if (!lit_ && env_.ambient.x + env_.ambient.y + env_.ambient.z < 2.98f) {  // no lighting pass: the time of day still tints the world
        auto byte = [](float v) { return static_cast<unsigned char>(Clamp(v, 0.0f, 1.0f) * 255.0f); };
        BeginBlendMode(BLEND_MULTIPLIED);
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{byte(env_.ambient.x), byte(env_.ambient.y), byte(env_.ambient.z), 255});
        EndBlendMode();
    }
    BeginMode2D(renderCamera_);
    if (scene.session != nullptr) DrawOverheadBars(*scene.session, scene.font, time);
    if (scene.session != nullptr) DrawNpcOverheads(*scene.session, scene.font, time);
    if (scene.effects != nullptr && scene.font != nullptr) DrawFloatingTexts(*scene.effects, *scene.font);

    // 7. Debug: collision circles (F3)
    if (debug) {
        for (int id : visible_) {
            const WorldProp& p = props[static_cast<std::size_t>(id)];
            if (p.colliderRadius > 0.0f && p.active) {
                DrawCircleLines(static_cast<int>(p.position.x), static_cast<int>(p.position.y), p.colliderRadius,
                                kDebugCollider);
            }
        }
        if (player != nullptr) {
            DrawCircleLines(static_cast<int>(player->Position().x), static_cast<int>(player->Position().y),
                            player->Radius(), YELLOW);
        }
        // Phase 4A: areas a biome shift keeps free of new obstacles (camp, Training Ground, landmarks).
        for (const ClearCircle& c : world.ProtectedAreas()) {
            DrawRing(c.center, c.radius - 4.0f, c.radius, 0.0f, 360.0f, 64, Color{255, 210, 90, 160});
        }
    }

    EndMode2D();
    if (!lit_) DrawAtmosphere(world, camera);
}

void WorldRenderer::DrawPropShadow(const WorldProp& p, float g) {
    if (!Standing(p) && p.kind != PropKind::Tree) return;
    const float a = drawAlpha_;
    switch (p.kind) {
        case PropKind::Tree:
            if (Standing(p)) {
                DrawShadow({p.position.x + p.radius * 0.10f, p.position.y + p.radius * 0.14f}, p.radius * 1.05f * g, 0.26f * a);
            }
            break;
        case PropKind::Rock:
            DrawShadow({p.position.x + p.radius * 0.14f, p.position.y + p.radius * 0.18f}, p.radius * 1.15f * g, 0.32f * a);
            break;
        case PropKind::Bush:
        case PropKind::BerryBush:
        case PropKind::Log:
            DrawShadow({p.position.x + p.radius * 0.10f, p.position.y + p.radius * 0.14f}, p.radius * 1.1f * g, 0.22f * a);
            break;
        case PropKind::WallTree:
            DrawShadow({p.position.x + p.radius * 0.10f, p.position.y + p.radius * 0.14f}, p.radius * 1.05f, 0.30f * a);
            break;
        case PropKind::Reed:
            DrawShadow({p.position.x + p.radius * 0.12f, p.position.y + p.radius * 0.16f}, p.radius * 0.8f, 0.16f * a);
            break;
        case PropKind::Scenery: {
            const SceneryDef& def = Scenery(p.style);
            if (def.layer == SceneryLayer::Ground) break;
            const float k = def.layer == SceneryLayer::Canopy ? 1.05f : 1.12f;
            DrawShadow({p.position.x + p.radius * 0.12f, p.position.y + p.radius * 0.16f}, p.radius * k * g,
                       (def.layer == SceneryLayer::Canopy ? 0.26f : 0.28f) * a);
            break;
        }
        default: break;
    }
}

void WorldRenderer::DrawObjectProp(const WorldProp& p, Vector2 pos, float g, float time) {
    if (p.kind == PropKind::Bush || p.kind == PropKind::BerryBush) {
        const float breathe = 1.0f + 0.02f * wind_ * std::sin(time * 1.3f + p.phase);
        const bool picked = p.kind == PropKind::BerryBush && !Standing(p);  // no berries until it grows back
        DrawSprite(assets_->Get(picked ? bareBerryBush_[std::min<std::size_t>(p.variant, 1)] : PropSprite(p)), pos, p.radius * breathe, 0.0f,
                   gfx::WithAlpha(WHITE, drawAlpha_));
    } else if (p.kind == PropKind::Reed) {
        // Reeds bend in the breeze; a second, faster ripple keeps them alive.
        const float sway = (std::sin(time * 1.1f + p.phase) * 5.0f + std::sin(time * 2.7f + p.phase * 2.0f) * 1.5f) * wind_;
        DrawSprite(assets_->Get(PropSprite(p)), pos, p.radius, p.rotation + sway, gfx::WithAlpha(WHITE, drawAlpha_));
    } else if (p.kind == PropKind::Rock && Standing(p)) {
        DrawSprite(assets_->Get(PropSprite(p)), pos, p.radius * g, 0.0f, gfx::WithAlpha(WHITE, drawAlpha_));
    } else if (p.kind == PropKind::Log && Standing(p)) {
        DrawSprite(assets_->Get(PropSprite(p)), pos, p.radius * g, p.rotation, gfx::WithAlpha(WHITE, drawAlpha_));
    } else if (p.kind == PropKind::Tree) {
        // A chopped tree leaves its stump until it grows back.
        const bool standing = Standing(p);
        const Color tint = standing ? WHITE : Color{190, 175, 160, 255};
        const SpriteHandle trunk = p.variant == 3 && birchTrunk_ != kInvalidSprite ? birchTrunk_ : trunk_;
        DrawSprite(assets_->Get(trunk), pos, p.colliderRadius * (standing ? 1.1f : 0.9f), p.rotation, gfx::WithAlpha(tint, drawAlpha_));
    }
}

void WorldRenderer::DrawCanopy(const WorldProp& p, Vector2 pos, float g, float alpha, float time, float shake) {
    // Wind: a slow drift plus a tiny rotation; the canopy is never rotated far, so its
    // baked top-left lighting stays consistent with the rest of the world.
    const float wind = std::sin(time * 0.7f + p.phase) * wind_;
    float sway = wind * 1.0f + shake * 6.0f * std::sin(time * 45.0f);
    const Vector2 drift{wind * p.radius * 0.012f, std::sin(time * 0.9f + p.phase * 1.3f) * p.radius * 0.006f};
    const float breathe = 1.0f + 0.008f * std::sin(time * 1.1f + p.phase);
    // The deep forest past the edge is a little darker, so the playable forest reads as lit.
    const Color tint = p.kind == PropKind::WallTree ? Color{118, 108, 150, 255} : WHITE;  // Shadow Woods border
    DrawSprite(assets_->Get(PropSprite(p)), Add(pos, drift), p.radius * g * breathe, sway, gfx::WithAlpha(tint, alpha));
}

void WorldRenderer::DrawScenery(const WorldProp& p, float time, SceneryLayer layer, float alpha, bool depleted) {
    const SceneryDef& def = Scenery(p.style);
    if (p.style >= scenery_.size()) return;
    const Sprite& sprite = assets_->Get(PropSprite(p));
    float rotation = p.rotation;
    float radius = p.radius;
    Vector2 pos = p.position;
    switch (def.anim) {
        case SceneryAnim::Sway:
            rotation += std::sin(time * (def.layer == SceneryLayer::Canopy ? 0.7f : 1.4f) + p.phase) *
                        (def.layer == SceneryLayer::Canopy ? 1.0f : 4.0f) * wind_;
            if (def.layer == SceneryLayer::Canopy) pos.x += std::sin(time * 0.7f + p.phase) * p.radius * 0.012f * wind_;
            break;
        case SceneryAnim::Breathe: radius *= 1.0f + 0.02f * std::sin(time * 1.3f + p.phase); break;
        case SceneryAnim::Bob: pos.y += std::sin(time * 1.2f + p.phase) * 1.5f; break;
        default: break;
    }
    Color tint = WHITE;
    if (def.water == SceneryWater::Shallow) tint = Color{196, 228, 236, 225};  // seen through shallow water
    if (layer == SceneryLayer::Object && def.layer == SceneryLayer::Canopy) {
        // Ground level of a canopy prop: its trunk / stem (a cut stump while the node regrows).
        const ScenerySprites& s = scenery_[p.style];
        const Color trunkTint = depleted ? Color{190, 175, 160, 255} : WHITE;
        if (s.trunk != kInvalidSprite) {
            DrawSprite(assets_->Get(s.trunk), p.position, (p.colliderRadius * 1.15f + 6.0f) * (depleted ? 0.85f : 1.0f), p.rotation,
                       gfx::WithAlpha(trunkTint, drawAlpha_));
        }
        return;
    }
    if (layer != def.layer || depleted) return;  // a used-up biome rock is gone until it respawns
    DrawSprite(sprite, pos, radius, rotation, gfx::WithAlpha(tint, (tint.a / 255.0f) * alpha * drawAlpha_));
}

void WorldRenderer::DrawSceneryGlow(const WorldProp& p, float time) {
    const SceneryDef& def = Scenery(p.style);
    const float pulse = def.anim == SceneryAnim::Pulse ? 0.75f + 0.25f * std::sin(time * 2.1f + p.phase) : 1.0f;
    const float a = (def.glow.a / 255.0f) * pulse * drawAlpha_;
    DrawSprite(assets_->Get(softGlow_), p.position, p.radius * 1.7f, 0.0f, gfx::WithAlpha(def.glow, a));
}

void WorldRenderer::UpdateMotes(const World& world, Rectangle view, float dt) {
    dt = std::min(dt, 0.1f);
    const Terrain& t = world.GetTerrain();
    for (Mote& m : motes_) {
        m.life -= dt;
        m.phase += dt;
        switch (m.kind) {
            case MoteKind::Snow: m.velocity.x = 26.0f + 18.0f * std::sin(m.phase * 0.9f + m.size); break;
            case MoteKind::Firefly:
            case MoteKind::Spore: m.velocity = Rotate(m.velocity, (AmbientRand(ambientRng_) - 0.5f) * 3.0f * dt); break;
            case MoteKind::Ember: m.velocity.x += std::sin(m.phase * 2.0f + m.size) * 20.0f * dt; break;
            default: break;
        }
        m.position = Add(m.position, Scale(m.velocity, dt));
    }
    motes_.erase(std::remove_if(motes_.begin(), motes_.end(), [](const Mote& m) { return m.life <= 0.0f; }), motes_.end());
    if (!t.Valid()) return;
    // Spawn at random points of the view; the biome there decides what drifts through the air.
    // Fireflies come out over the forest and the coast at night; rain keeps them away.
    const float fireflies = env_.night * (1.0f - Clamp(env_.weather.rain * 2.0f, 0.0f, 1.0f));
    moteSpawn_ += dt * 70.0f * Amount();
    while (moteSpawn_ >= 1.0f && motes_.size() < static_cast<std::size_t>(170.0f * Amount())) {
        moteSpawn_ -= 1.0f;
        const Vector2 p{view.x - 100.0f + (view.width + 200.0f) * AmbientRand(ambientRng_),
                        view.y - 100.0f + (view.height + 200.0f) * AmbientRand(ambientRng_)};
        const float r = AmbientRand(ambientRng_);
        Mote m;
        m.position = p;
        m.phase = AmbientRand(ambientRng_) * 10.0f;
        if (r < t.BiomeWeight(p, Biome::FrozenTundra) * 0.9f) {
            m.kind = MoteKind::Snow;
            m.velocity = {30.0f, 60.0f + 40.0f * AmbientRand(ambientRng_)};
            m.size = 3.5f + 3.0f * AmbientRand(ambientRng_);
            m.maxLife = m.life = 5.0f + 3.0f * AmbientRand(ambientRng_);
        } else if (r < t.BiomeWeight(p, Biome::ShadowWoods) * 0.45f) {
            m.kind = AmbientRand(ambientRng_) < 0.6f ? MoteKind::Firefly : MoteKind::Spore;
            m.velocity = Scale(FromAngle(AmbientRand(ambientRng_) * kTau), 14.0f + 12.0f * AmbientRand(ambientRng_));
            m.size = m.kind == MoteKind::Firefly ? 3.0f : 2.4f;
            m.maxLife = m.life = 4.0f + 4.0f * AmbientRand(ambientRng_);
        } else if (r < t.BiomeWeight(p, Biome::GoldenDunes) * 0.35f && t.Water(p) < -40.0f) {
            m.kind = MoteKind::Sand;
            m.velocity = {220.0f + 120.0f * AmbientRand(ambientRng_), 18.0f * (AmbientRand(ambientRng_) - 0.5f)};
            m.size = 10.0f + 16.0f * AmbientRand(ambientRng_);
            m.maxLife = m.life = 0.8f + 0.8f * AmbientRand(ambientRng_);
        } else if (r < t.BiomeWeight(p, Biome::InfernoHighlands) * 0.55f) {
            m.kind = AmbientRand(ambientRng_) < 0.55f ? MoteKind::Ember : MoteKind::Ash;
            m.velocity = m.kind == MoteKind::Ember ? Vector2{8.0f, -50.0f - 40.0f * AmbientRand(ambientRng_)}
                                                   : Vector2{18.0f, 24.0f + 14.0f * AmbientRand(ambientRng_)};
            m.size = m.kind == MoteKind::Ember ? 2.6f + 2.0f * AmbientRand(ambientRng_) : 2.4f + 1.6f * AmbientRand(ambientRng_);
            m.maxLife = m.life = 3.0f + 3.0f * AmbientRand(ambientRng_);
        } else if (r < (t.BiomeWeight(p, Biome::VerdantForest) * 0.22f + t.BiomeWeight(p, Biome::AzureCoast) * 0.08f) * fireflies) {
            m.kind = MoteKind::Firefly;
            m.velocity = Scale(FromAngle(AmbientRand(ambientRng_) * kTau), 14.0f + 14.0f * AmbientRand(ambientRng_));
            m.size = 2.6f + 0.8f * AmbientRand(ambientRng_);
            m.maxLife = m.life = 4.0f + 5.0f * AmbientRand(ambientRng_);
        } else if (r < t.BiomeWeight(p, Biome::AzureCoast) * 0.012f * (1.0f - env_.night)) {
            m.kind = MoteKind::Gull;
            m.position = {view.x - 60.0f, view.y + view.height * AmbientRand(ambientRng_)};
            m.velocity = {150.0f + 50.0f * AmbientRand(ambientRng_), -20.0f + 40.0f * AmbientRand(ambientRng_)};
            m.size = 16.0f;
            m.maxLife = m.life = (view.width + 120.0f) / m.velocity.x;
        } else {
            continue;
        }
        motes_.push_back(m);
    }
    moteSpawn_ = std::min(moteSpawn_, 3.0f);
}

void WorldRenderer::DrawMotes(float time) {
    (void)time;
    // Shadows of the gulls on the ground first.
    for (const Mote& m : motes_) {
        if (m.kind == MoteKind::Gull) DrawShadow({m.position.x + 40.0f, m.position.y + 70.0f}, 14.0f, 0.14f);
    }
    for (const Mote& m : motes_) {
        const float age = m.maxLife - m.life;
        const float alpha = std::min(1.0f, std::min(age * 2.0f, m.life * 1.5f));
        switch (m.kind) {
            case MoteKind::Snow:
                DrawSprite(assets_->Get(snowflake_), m.position, m.size, m.phase * 40.0f, gfx::WithAlpha(WHITE, 0.9f * alpha));
                break;
            case MoteKind::Sand:
                DrawLineEx(m.position, Add(m.position, {-m.size, 0.0f}), 2.0f, Color{246, 220, 160, static_cast<unsigned char>(110 * alpha)});
                break;
            case MoteKind::Ash:
                DrawCircleV(m.position, m.size, Color{96, 90, 92, static_cast<unsigned char>(170 * alpha)});
                break;
            case MoteKind::Gull: {
                const float flap = 0.75f + 0.25f * std::sin(m.phase * 4.0f);
                DrawSpriteEx(assets_->Get(seagull_), m.position, m.size, std::atan2(m.velocity.y, m.velocity.x) * kRadToDeg,
                             gfx::WithAlpha(WHITE, alpha), 1.0f, flap);
                break;
            }
            default: break;
        }
    }
    BeginBlendMode(BLEND_ADDITIVE);
    for (const Mote& m : motes_) {
        const float age = m.maxLife - m.life;
        const float alpha = std::min(1.0f, std::min(age * 2.0f, m.life * 1.5f));
        Color glow{0, 0, 0, 0};
        float pulse = 1.0f;
        switch (m.kind) {
            case MoteKind::Firefly:
                glow = Color{210, 255, 140, 255};
                pulse = 0.45f + 0.55f * std::fabs(std::sin(m.phase * 2.2f));
                break;
            case MoteKind::Spore: glow = Color{190, 130, 255, 255}; break;
            case MoteKind::Ember: glow = Color{255, 150, 60, 255}; break;
            default: continue;
        }
        DrawSprite(assets_->Get(softGlow_), m.position, m.size * 4.0f, 0.0f, gfx::WithAlpha(glow, 0.45f * alpha * pulse));
        DrawCircleV(m.position, m.size * 0.6f, gfx::WithAlpha(glow, alpha * pulse));
    }
    EndBlendMode();
}

void WorldRenderer::DrawAtmosphere(const World& world, const CameraController& camera) {
    // Each biome has its own light: a soft colour wash over the whole view (presentation only).
    const Terrain& t = world.GetTerrain();
    if (!t.Valid()) return;
    const Vector2 c = camera.Camera().target;
    struct Wash {
        Biome biome;
        Color color;
        float alpha;
    };
    const Wash washes[] = {{Biome::ShadowWoods, {46, 22, 92, 255}, 0.20f},
                           {Biome::InfernoHighlands, {150, 46, 12, 255}, 0.11f},
                           {Biome::FrozenTundra, {190, 222, 255, 255}, 0.07f},
                           {Biome::GoldenDunes, {255, 214, 140, 255}, 0.06f}};
    for (const Wash& w : washes) {
        const float weight = t.BiomeWeight(c, w.biome);
        if (weight > 0.01f) {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), gfx::WithAlpha(w.color, w.alpha * weight));
        }
    }
}

void WorldRenderer::UpdateAmbient(const World& world, Rectangle view, float dt) {
    dt = std::min(dt, 0.1f);
    const Terrain& terrain = world.GetTerrain();
    // Leaves: a few at a time, from canopies on screen.
    for (FallingLeaf& l : leaves_) {
        l.life -= dt;
        l.position = Add(l.position, Scale(l.drift, dt));
        l.drift.x += std::sin(l.life * 2.3f + l.spin) * 18.0f * dt;
        l.angle += l.spin * dt;
    }
    leaves_.erase(std::remove_if(leaves_.begin(), leaves_.end(), [](const FallingLeaf& l) { return l.life <= 0.0f; }),
                  leaves_.end());
    int canopies = 0;
    for (int id : visible_) {
        const WorldProp& p = world.Props()[static_cast<std::size_t>(id)];
        if ((p.kind == PropKind::Tree || p.kind == PropKind::WallTree) && p.active) ++canopies;
    }
    leafSpawn_ += dt * std::min(6.0f, 0.12f * static_cast<float>(canopies)) * Amount() * (0.4f + 0.6f * wind_);
    while (leafSpawn_ >= 1.0f && leaves_.size() < static_cast<std::size_t>(36.0f * Amount()) && canopies > 0) {
        leafSpawn_ -= 1.0f;
        int pick = static_cast<int>(AmbientRand(ambientRng_) * static_cast<float>(canopies));
        for (int id : visible_) {
            const WorldProp& p = world.Props()[static_cast<std::size_t>(id)];
            if ((p.kind != PropKind::Tree && p.kind != PropKind::WallTree) || !p.active || pick-- > 0) continue;
            FallingLeaf l;
            const float a = AmbientRand(ambientRng_) * kTau;
            l.position = Add(p.position, Scale(FromAngle(a), p.radius * (0.3f + 0.6f * AmbientRand(ambientRng_))));
            l.drift = {(14.0f + 22.0f * AmbientRand(ambientRng_)) * (wind_ * 2.0f - 1.0f), 26.0f + 20.0f * AmbientRand(ambientRng_)};
            l.maxLife = l.life = 3.2f + 2.0f * AmbientRand(ambientRng_);
            l.spin = (AmbientRand(ambientRng_) - 0.5f) * 3.0f;
            l.angle = AmbientRand(ambientRng_) * 360.0f;
            l.size = 7.0f + 3.0f * AmbientRand(ambientRng_);
            l.variant = AmbientRand(ambientRng_) < 0.75f ? 0 : 1;
            leaves_.push_back(l);
            break;
        }
    }
    leafSpawn_ = std::min(leafSpawn_, 2.0f);

    // Butterflies: wander over open meadows on screen, never over water.
    for (Butterfly& b : butterflies_) {
        b.life -= dt;
        b.turn += (AmbientRand(ambientRng_) - 0.5f) * 6.0f * dt;
        b.turn = Clamp(b.turn, -1.6f, 1.6f);
        b.velocity = Rotate(b.velocity, b.turn * dt);
        Vector2 next = Add(b.position, Scale(b.velocity, dt));
        if (terrain.Valid() && (terrain.Water(next) > -20.0f || terrain.Edge(next) < 80.0f ||
                                terrain.BiomeWeight(next, Biome::VerdantForest) < 0.5f)) {
            b.velocity = Scale(b.velocity, -1.0f);
            next = b.position;
        }
        b.position = next;
        b.phase += dt;
    }
    butterflies_.erase(std::remove_if(butterflies_.begin(), butterflies_.end(),
                                      [&](const Butterfly& b) {
                                          return b.life <= 0.0f || !RectsOverlap(Expand(view, 300.0f), {b.position.x, b.position.y, 1.0f, 1.0f});
                                      }),
                       butterflies_.end());
    butterflySpawn_ += dt * 0.35f * (1.0f - env_.night) * (1.0f - Clamp(env_.weather.rain * 2.0f, 0.0f, 1.0f));  // asleep at night and in the rain
    if (butterflySpawn_ >= 1.0f && butterflies_.size() < 5) {
        butterflySpawn_ = 0.0f;
        const Vector2 p{view.x + view.width * AmbientRand(ambientRng_), view.y + view.height * AmbientRand(ambientRng_)};
        if (!terrain.Valid() || (terrain.Forest(p) < 0.35f && terrain.Water(p) < -60.0f && terrain.Edge(p) > 150.0f &&
                                 terrain.BiomeWeight(p, Biome::VerdantForest) > 0.7f)) {
            Butterfly b;
            b.position = p;
            b.velocity = Scale(FromAngle(AmbientRand(ambientRng_) * kTau), 38.0f + 20.0f * AmbientRand(ambientRng_));
            b.maxLife = b.life = 10.0f + 8.0f * AmbientRand(ambientRng_);
            b.phase = AmbientRand(ambientRng_) * 10.0f;
            b.variant = static_cast<int>(AmbientRand(ambientRng_) * 2.99f);
            butterflies_.push_back(b);
        }
    }
}

void WorldRenderer::DrawLeaves() {
    for (const FallingLeaf& l : leaves_) {
        const float age = 1.0f - l.life / l.maxLife;
        const float alpha = std::min(1.0f, std::min(age * 6.0f, l.life * 1.6f));
        const Sprite& sprite = assets_->Get(fallingLeaf_[static_cast<std::size_t>(l.variant)]);
        // The leaf tumbles: its width breathes as it flips over.
        const float flip = 0.35f + 0.65f * std::fabs(std::cos(l.angle * 0.035f));
        DrawShadow({l.position.x + 10.0f * (1.0f - age), l.position.y + 18.0f * (1.0f - age)}, l.size * 0.9f, 0.10f * alpha);
        DrawSpriteEx(sprite, l.position, l.size, l.angle, gfx::WithAlpha(WHITE, alpha), 1.0f, flip);
    }
}

void WorldRenderer::DrawButterflies(float time) {
    (void)time;
    for (const Butterfly& b : butterflies_) {
        const float alpha = std::min(1.0f, std::min((b.maxLife - b.life) * 1.5f, b.life * 1.5f));
        const float heading = std::atan2(b.velocity.y, b.velocity.x) * kRadToDeg;
        const float flap = 0.25f + 0.75f * std::fabs(std::sin(b.phase * 11.0f));
        const Vector2 hover{0.0f, -6.0f - 3.0f * std::sin(b.phase * 3.0f)};
        DrawShadow({b.position.x + 6.0f, b.position.y + 10.0f}, 6.0f, 0.12f * alpha);
        const Sprite& sprite = assets_->Get(butterflyWing_[static_cast<std::size_t>(b.variant)]);
        DrawSpriteEx(sprite, Add(b.position, hover), 9.0f, heading, gfx::WithAlpha(WHITE, alpha), 1.0f, flap);
    }
}

void WorldRenderer::PreviewProp(const WorldProp& p, float time, bool withShadow) {
    if (assets_ == nullptr) return;
    switch (p.kind) {
        case PropKind::GroundPatch:
        case PropKind::LeafDecal:
        case PropKind::GrassTuft:
        case PropKind::Flower:
        case PropKind::LilyPad:
        case PropKind::Pebble: DrawGroundProp(p, time); return;
        default: break;
    }
    if (withShadow) DrawPropShadow(p, 1.0f);
    if (p.kind == PropKind::Scenery) {
        DrawScenery(p, time, SceneryLayer::Ground);
        DrawScenery(p, time, SceneryLayer::Object);
        DrawScenery(p, time, SceneryLayer::Canopy);
        if (Scenery(p.style).glow.a > 0) {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawSceneryGlow(p, time);
            EndBlendMode();
        }
        return;
    }
    DrawObjectProp(p, p.position, 1.0f, time);
    if ((p.kind == PropKind::Tree || p.kind == PropKind::WallTree) && p.active) DrawCanopy(p, p.position, 1.0f, 1.0f, time, 0.0f);
}

void WorldRenderer::PreviewPlayer(const Player& player, HeldItem item, int tier, float time) {
    if (assets_ == nullptr) return;
    DrawShadow({player.Position().x + 5.0f, player.Position().y + 8.0f}, player.Radius() * 1.3f, 0.30f);
    DrawPlayer(player, item, tier, nullptr);
    DrawStatusVisuals(player.Status(), player.Position(), player.Radius(), time);
}

void WorldRenderer::PreviewPet(const Pet& pet, float time, PetAnimState* anim, float scaleMul) {
    if (assets_ == nullptr || !pet.Valid()) return;
    DrawShadow({pet.position.x + 4.0f * scaleMul, pet.position.y + 7.0f * scaleMul},
               pet.Radius() * palette::kPetVisualScale * 1.25f * scaleMul, 0.30f);
    DrawPet(pet, time, anim, scaleMul);
}

void WorldRenderer::PreviewUnit(const Unit& unit, float time) {
    if (assets_ == nullptr) return;
    DrawUnit(unit, time);
}

void WorldRenderer::DrawEffectsBelowCanopy(const EffectsSystem& effects) {
    for (const Particle& p : effects.Particles()) {
        if (!p.alive || p.sprite != VfxSprite::None || p.delay > 0.0f) continue;  // v2 particles: DrawVfx
        const float t = p.life / p.maxLife;
        const Color c = gfx::WithAlpha(p.color, std::min(1.0f, t * 1.6f));
        const float size = p.size * (0.6f + 0.4f * t);
        if (p.square) {
            DrawRectanglePro({p.position.x, p.position.y, size * 1.6f, size * 1.6f}, {size * 0.8f, size * 0.8f},
                             p.angle * kRadToDeg, c);
        } else {
            DrawCircleV(p.position, size, c);
        }
    }
    for (const RingPulse& r : effects.Rings()) {
        const float t = 1.0f - r.life / r.maxLife;  // 0 -> 1
        const float radius = r.maxRadius * EaseOut(t);
        const float width = 7.0f * (1.0f - t) + 1.5f;
        DrawRing(r.position, std::max(0.0f, radius - width), radius, 0.0f, 360.0f, 64,
                 gfx::WithAlpha(r.color, 0.85f * (1.0f - t)));
    }
}

void WorldRenderer::DrawFloatingTexts(const EffectsSystem& effects, const Font& font) {
    for (const FloatingText& t : effects.Texts()) {
        const float age = 1.0f - t.life / t.maxLife;  // 0 -> 1
        const float alpha = age < 0.6f ? 1.0f : 1.0f - (age - 0.6f) / 0.4f;
        const float pop = age < 0.15f ? 0.7f + 0.3f * EaseOutBack(age / 0.15f) : 1.0f;
        ui::DrawTextCentered(font, t.text, t.position, t.size * pop, gfx::WithAlpha(t.color, alpha),
                             gfx::WithAlpha(ui::theme::kOutline, alpha), 2.5f);
    }
}

void WorldRenderer::DrawWaterGear(const World& world, const GameSession& session, float time) {
    auto ripples = [&](Vector2 at, float r, float seed) {
        // Two rings spreading out from under the walker, a pale foam disc where it treads.
        DrawCircleV(at, r * 1.05f, Color{235, 250, 255, 46});
        for (int i = 0; i < 2; ++i) {
            const float t = std::fmod(time * 0.9f + seed + 0.5f * static_cast<float>(i), 1.0f);
            const float rr = r * (0.9f + 0.9f * t);
            DrawRing(at, rr - 2.5f, rr, 0.0f, 360.0f, 48, gfx::WithAlpha(Color{240, 252, 255, 255}, 0.45f * (1.0f - t)));
        }
    };
    const Player& player = session.GetPlayer();
    if ((player.WaterWalker() || player.Swimming()) && session.OnWater(world, player.Position())) {
        ripples(player.Position(), player.Radius() * (player.Swimming() ? 1.2f : 1.0f), 0.0f);
    }
    if (!session.HasPet()) return;
    const Pet& pet = session.ActivePet();
    if (!(pet.waterWalk || pet.swimming) || pet.IsKnockedOut() || !session.OnWater(world, pet.position)) return;
    const float R = pet.Radius() * palette::kPetVisualScale;
    ripples(pet.position, R * (pet.swimming ? 1.15f : 1.0f), 0.37f);
    if (!pet.waterWalk) return;
    if (petFloat_ != kInvalidSprite) {
        // The ring icon's outer edge is 39 of its 50 half-units (baseRadius 16 world): fit it just outside the body.
        const float bob = 1.0f + 0.03f * std::sin(time * 3.1f);
        DrawSpriteCentered(assets_->Get(petFloat_), pet.position, 16.0f * R * 1.12f / 9.75f * bob, pet.facing * kRadToDeg * 0.3f, WHITE);
    }
}

void WorldRenderer::DrawSaddle(const GameSession& session, float time) {
    const Pet& pet = session.ActivePet();
    if (saddle_ == kInvalidSprite || session.PetWorn(PetGearSlot::Saddle) != ItemId::Saddle || !pet.Data()->IsMythicalForm()) return;
    const float R = pet.Radius() * palette::kPetVisualScale * std::max(1.0f, pet.Data()->artScale);
    const float bob = session.Mounted() ? 1.0f + 0.025f * std::sin(time * 9.0f) : 1.0f;
    Vector2 at = Add(pet.position, Scale(FromAngle(pet.facing), -R * 0.08f));  // a little behind the shoulders
    at.y -= sessionPetLift_;  // on the back of a flier in the air
    DrawSpriteCentered(assets_->Get(saddle_), at, R * 0.72f * bob, pet.facing * kRadToDeg, WHITE);
}

void WorldRenderer::DrawImmersion(const World& world, Vector2 at, float radius, float time, float seed) {
    // Drawn over the swimmer: the water's own colour veils the lower body, a wobbling foam line marks the
    // waterline, two glints drift across it.
    const Terrain& t = world.GetTerrain();
    const Terrain::Liquid liquid = t.LiquidAt(at);
    const bool lava = liquid == Terrain::Liquid::Lava;  // a Magma Mythical swimming in lava (2026-12-20)
    const Color water = liquid == Terrain::Liquid::Sea     ? Color{38, 150, 196, 255}
                        : liquid == Terrain::Liquid::Swamp ? Color{74, 98, 70, 255}
                        : lava                             ? Color{236, 92, 26, 255}
                                                           : Color{58, 136, 190, 255};
    const Color foam = lava ? Color{255, 214, 90, 220} : Color{240, 252, 255, 200};
    // A soft veil (no hard band: that read as a glass ball), a broken foam line hugging the outline, small
    // lapping wavelets just outside it.
    DrawCircleV(at, radius * 0.97f, gfx::WithAlpha(water, 0.38f));
    DrawCircleV(at, radius * 0.7f, gfx::WithAlpha(water, 0.12f));
    for (int i = 0; i < 5; ++i) {
        const float a0 = time * 25.0f + seed * 200.0f + static_cast<float>(i) * 72.0f + 8.0f * std::sin(time * 2.0f + static_cast<float>(i));
        const float rr = radius * (1.0f + 0.03f * std::sin(time * 3.4f + static_cast<float>(i) * 1.7f));
        DrawRing(at, rr - 1.6f, rr + 1.4f, a0, a0 + 38.0f, 10, foam);
        DrawRing(at, rr + 4.0f, rr + 5.6f, a0 + 30.0f, a0 + 52.0f, 6, gfx::WithAlpha(foam, 0.43f));
    }
}

void WorldRenderer::DrawPetBreath(const GameSession& session, float time) {
    if (!session.HasPet()) return;
    const Pet& pet = session.ActivePet();
    const float breath = session.PetBreath();
    if (pet.IsKnockedOut() || (!session.PetInDeepWater() && breath >= GameSession::kBreathMax - 0.01f)) return;
    const float R = pet.Radius() * palette::kPetVisualScale;
    const int count = static_cast<int>(GameSession::kBreathMax);
    const float r = 4.2f, gap = 10.5f;
    const float y = pet.position.y - R - 34.0f;
    const float x0 = pet.position.x - gap * static_cast<float>(count - 1) * 0.5f;
    for (int i = 0; i < count; ++i) {
        const float fill = Clamp(breath - static_cast<float>(i), 0.0f, 1.0f);
        const Vector2 c{x0 + gap * static_cast<float>(i), y + std::sin(time * 3.0f + static_cast<float>(i)) * 1.0f};
        if (fill <= 0.0f) {
            DrawRing(c, r * 0.6f, r * 0.8f, 0.0f, 360.0f, 16, Color{255, 140, 130, 110});
            continue;
        }
        const float rr = r * (0.55f + 0.45f * fill);
        DrawCircleV(c, rr + 1.4f, Color{43, 29, 26, 220});
        DrawCircleV(c, rr, Color{120, 200, 250, 255});
        DrawCircleV({c.x - rr * 0.3f, c.y - rr * 0.32f}, rr * 0.3f, WHITE);
    }
}

// Living light of the crystal sets: Elemental's core pulses on the back plate; Celestial glows beneath the
// explorer, its star core shines and crystal shards circle it (more of them with the full set).
void WorldRenderer::DrawArmorGlow(const Player& player, float facing, float R, bool under) const {
    const GearStats gear = GearStatsOf(player.Items().gear);
    const ArmorSet chest = gear.look[static_cast<std::size_t>(GearSlot::Chestplate)];
    const ArmorSet helm = gear.look[static_cast<std::size_t>(GearSlot::Helmet)];
    const Vector2 pos = player.Position();
    const float t = player.AnimTime();
    auto at = [&](float x, float y) { return Add(pos, Rotate({x * R, y * R}, facing)); };
    int celestialPieces = 0;
    for (GearSlot s : kArmorSlots) celestialPieces += gear.look[static_cast<std::size_t>(s)] == ArmorSet::Celestial ? 1 : 0;
    BeginBlendMode(BLEND_ADDITIVE);
    if (under) {
        if (celestialPieces > 0) {
            const float pulse = 0.75f + 0.25f * std::sin(t * 2.2f);
            const float rad = R * (1.5f + 0.25f * static_cast<float>(celestialPieces));
            DrawCircleGradient(pos, rad,
                               Color{120, 190, 255, static_cast<unsigned char>((30 + 14 * celestialPieces) * pulse)}, Color{120, 190, 255, 0});
        }
        EndBlendMode();
        return;
    }
    if (chest == ArmorSet::Elemental) {
        const float pulse = 0.6f + 0.4f * std::sin(t * 3.4f);
        const Vector2 c = at(-0.78f, 0.0f);
        DrawCircleGradient(c, R * (0.42f + 0.1f * pulse), Color{90, 220, 255, static_cast<unsigned char>(150 * pulse)},
                           Color{90, 220, 255, 0});
    }
    if (helm == ArmorSet::Elemental) {
        const Vector2 c = at(0.78f, 0.0f);
        DrawCircleGradient(c, R * 0.34f, Color{90, 220, 255, 70}, Color{90, 220, 255, 0});
    }
    if (helm == ArmorSet::Celestial) {
        for (float y : {-0.28f, 0.28f}) {
            const Vector2 c = at(0.7f, y);
            DrawCircleGradient(c, R * 0.22f, Color{150, 230, 255, 150}, Color{150, 230, 255, 0});
        }
    }
    if (chest == ArmorSet::Celestial) {
        const float pulse = 0.65f + 0.35f * std::sin(t * 2.6f);
        const Vector2 c = at(-0.74f, 0.0f);
        DrawCircleGradient(c, R * (0.55f + 0.15f * pulse), Color{255, 236, 170, static_cast<unsigned char>(170 * pulse)},
                           Color{255, 236, 170, 0});
    }
    EndBlendMode();
    if (celestialPieces > 0) {
        // Crystal shards orbiting the champion (2 per Celestial piece, up to 8 with the full set).
        const int shards = 2 * celestialPieces;
        for (int i = 0; i < shards; ++i) {
            const float a = t * 0.7f + kTau * static_cast<float>(i) / static_cast<float>(shards);
            const float r = R * (1.75f + 0.12f * std::sin(t * 1.7f + static_cast<float>(i)));
            const Vector2 c = Add(pos, {std::cos(a) * r, std::sin(a) * r * 0.92f - R * 0.1f * std::sin(t * 2.0f + static_cast<float>(i) * 1.3f)});
            const float spin = t * 1.6f + static_cast<float>(i);
            const Vector2 d = FromAngle(spin), n{-d.y, d.x};
            const float L = R * (0.2f + 0.05f * static_cast<float>(i % 3)), W = L * 0.42f;
            const Vector2 tip = Add(c, Scale(d, L)), tail = Sub(c, Scale(d, L * 0.7f)), s1 = Add(c, Scale(n, W)), s2 = Sub(c, Scale(n, W));
            const Color lit = i % 2 ? Color{222, 196, 255, 235} : Color{206, 244, 255, 235};
            const Color shade = i % 2 ? Color{124, 82, 214, 235} : Color{96, 160, 232, 235};
            gfx::FillTriangle(Add(tip, Scale(d, 1.5f)), Add(s1, Scale(n, 1.5f)), Sub(tail, Scale(d, 1.5f)), Color{43, 29, 26, 200});
            gfx::FillTriangle(Add(tip, Scale(d, 1.5f)), Sub(s2, Scale(n, 1.5f)), Sub(tail, Scale(d, 1.5f)), Color{43, 29, 26, 200});
            gfx::FillTriangle(tip, s1, tail, lit);
            gfx::FillTriangle(tip, tail, s2, shade);
        }
    }
}

void WorldRenderer::DrawPlayer(const Player& player, HeldItem item, int tier, const GameSession* session) {
    const ToolKind tool = ToolOf(item);
    Vector2 pos = player.Position();
    if (session != nullptr && session->Mounted()) pos.y -= sessionPetLift_;  // up in the saddle of a flier
    const float R = player.Radius();
    const float facing = player.Facing();
    const float facingDeg = facing * kRadToDeg;
    const float t = player.AnimTime();
    const float p = player.IsSwinging() ? player.SwingProgress() : 0.0f;
    const float k = R / sprites::kPlayerBodyRadius;

    // Idle breathing and walking sway shared by both hands.
    const float walk = std::sin(player.WalkPhase()) * R * 0.18f * player.MoveBlend();
    const float idle = std::sin(t * 2.2f) * R * 0.03f * (1.0f - player.MoveBlend());
    Vector2 leftLocal{R * 0.62f + walk + idle, -R * 0.84f};
    Vector2 rightLocal{R * 0.62f - walk + idle, R * 0.84f};

    const bool holdingTool = IsTool(item) && tool != ToolKind::Hands;
    float toolAngle = kToolRestAngle;
    WeaponPose weaponPose;
    if (item == HeldItem::Weapon && session != nullptr) DrawWeaponCharge(*session);
    const float eat = session != nullptr ? session->EatAnim() : 0.0f;
    const float shoot = session != nullptr ? session->FeederAnim() : 0.0f;
    if (item == HeldItem::Apple) {
        // Apple in the right hand; eating brings it to the mouth.
        const float bite = std::sin(kPi * Clamp(eat, 0.0f, 1.0f));
        rightLocal = Lerp(rightLocal, Vector2{R * 0.95f, R * 0.12f}, bite);
    } else if (item == HeldItem::Bow) {
        // Bow: front hand holds the grip, the back hand pulls the string with the draw.
        const float draw = session != nullptr ? session->BowDraw() : 0.0f;
        const float kick = std::sin(kPi * Clamp(shoot, 0.0f, 1.0f)) * R * 0.12f;
        leftLocal = {R * 1.2f - kick + idle, -R * 0.04f};
        rightLocal = {R * 0.98f - draw * R * 0.6f + idle, R * 0.06f};
    } else if (item == HeldItem::Food) {
        const float bite = std::sin(kPi * Clamp(eat, 0.0f, 1.0f));
        rightLocal = Lerp(rightLocal, Vector2{R * 0.95f, R * 0.12f}, bite);
    } else if (item == HeldItem::Weapon && session != nullptr) {
        weaponPose = PoseWeapon(*session, R, idle, walk);
        leftLocal = weaponPose.left;
        rightLocal = weaponPose.right;
    } else if (item == HeldItem::Feeder) {
        // Crossbow held forward with both hands; it kicks back when fired.
        const float kick = std::sin(kPi * Clamp(shoot, 0.0f, 1.0f)) * R * 0.18f;
        rightLocal = {R * 0.7f - kick + idle, R * 0.42f};
        leftLocal = {R * 1.15f - kick + idle, R * 0.05f};
    } else if (holdingTool) {
        const float offset = player.IsSwinging() ? SwingOffset(tool, p) : 0.0f;
        toolAngle = kToolRestAngle + offset;
        float handDist = R * 1.04f;
        if (tool == ToolKind::Pickaxe && player.IsSwinging()) handDist += R * 0.22f * std::sin(kPi * Segment(p, 0.4f, 0.8f));
        if (tool == ToolKind::Axe && player.IsSwinging()) handDist += R * 0.14f * std::sin(kPi * Segment(p, 0.35f, 0.75f));
        rightLocal = Scale(FromAngle(kHandAngle + offset * 0.55f), handDist);
        rightLocal.x += idle;
    } else if (player.IsSwinging()) {
        // Punch: hands alternate, the punching hand shoots forward.
        const float ext = std::sin(kPi * Clamp(p / 0.85f, 0.0f, 1.0f));
        Vector2& hand = (player.SwingCount() % 2 == 0) ? leftLocal : rightLocal;
        hand.x += R * 0.62f * ext;
        hand.y *= 1.0f - 0.45f * ext;
    }

    const Vector2 leftHand = Add(pos, Rotate(leftLocal, facing));
    const Vector2 rightHand = Add(pos, Rotate(rightLocal, facing));

    // Body first; tools and hands overlap its edge (they are in front of the explorer).
    const float breathe = 1.0f + 0.015f * std::sin(t * 2.4f);
    const float bodyBob = std::fabs(std::sin(player.WalkPhase())) * R * 0.04f * player.MoveBlend();
    if (player.WaterWalker()) {
        // DuckFeed Boots: two orange webbed feet peeking out under the explorer, stepping with the walk.
        for (float side : {-1.0f, 1.0f}) {
            const float step = std::sin(player.WalkPhase() + (side > 0.0f ? kPi : 0.0f)) * R * 0.22f * player.MoveBlend();
            const Vector2 heel = Add(pos, Rotate({R * 0.38f + step, side * R * 0.46f}, facing));
            const Vector2 fwd = FromAngle(facing), sideV = FromAngle(facing + kPi * 0.5f);
            const Vector2 a = Add(heel, Scale(fwd, R * 0.52f)), b = Add(heel, Add(Scale(fwd, R * 0.36f), Scale(sideV, R * 0.24f))),
                          c = Add(heel, Sub(Scale(fwd, R * 0.36f), Scale(sideV, R * 0.24f)));
            const Color ink{43, 29, 26, 255}, orange{245, 154, 46, 255};
            DrawTriangle(heel, Add(heel, Scale(Sub(b, heel), 1.12f)), Add(heel, Scale(Sub(a, heel), 1.12f)), ink);
            DrawTriangle(heel, Add(heel, Scale(Sub(a, heel), 1.12f)), Add(heel, Scale(Sub(c, heel), 1.12f)), ink);
            DrawTriangle(heel, Add(heel, Scale(Sub(a, heel), 1.12f)), Add(heel, Scale(Sub(b, heel), 1.12f)), ink);
            DrawTriangle(heel, Add(heel, Scale(Sub(c, heel), 1.12f)), Add(heel, Scale(Sub(a, heel), 1.12f)), ink);
            DrawTriangle(heel, b, a, orange);
            DrawTriangle(heel, a, c, orange);
            DrawTriangle(heel, a, b, orange);
            DrawTriangle(heel, c, a, orange);
            DrawCircleV(heel, R * 0.13f, Color{246, 196, 69, 255});
        }
    }
    // Player Equipment (2026-12-14): each worn piece is its own layer turning with the explorer. Pants (hip
    // plates) and boots go under the body, the cape behind the torso; a chestplate replaces the backpack (head
    // drawn alone over its torso); the helmet sits on the head; the chestplate's gauntlets replace the hands.
    const GearStats gear = GearStatsOf(player.Items().gear);
    auto look = [&](GearSlot slot) { return &armor_[static_cast<std::size_t>(gear.look[static_cast<std::size_t>(slot)])]; };
    const ArmorSprites* helmet = look(GearSlot::Helmet);
    const ArmorSprites* chest = look(GearSlot::Chestplate);
    const ArmorSprites* pants = look(GearSlot::Pants);
    const ArmorSprites* boots = look(GearSlot::Boots);
    const Vector2 bodyAt{pos.x, pos.y - bodyBob};
    const float sway = std::sin(player.WalkPhase()) * 3.0f * player.MoveBlend();
    DrawArmorGlow(player, facing, R, true);
    if (pants->tassets != kInvalidSprite) DrawSprite(assets_->Get(pants->tassets), bodyAt, R * breathe, facingDeg + sway, WHITE);
    if (boots->boot != kInvalidSprite) {
        const Sprite& boot = assets_->Get(boots->boot);
        for (float side : {-1.0f, 1.0f}) {
            const float step = std::sin(player.WalkPhase() + (side > 0.0f ? kPi : 0.0f)) * R * 0.22f * player.MoveBlend();
            const Vector2 at = Add(pos, Rotate({R * 0.66f + step, side * R * 0.46f}, facing));
            DrawSpriteEx(boot, at, sprites::kBootRadius * k, facingDeg, WHITE, 1.0f, 1.0f, side > 0.0f);
        }
    }
    if (chest->cape != kInvalidSprite) {
        const float capeSway = std::sin(player.WalkPhase() * 0.5f) * 5.0f * player.MoveBlend() + std::sin(t * 1.3f) * 1.2f;
        DrawSprite(assets_->Get(chest->cape), bodyAt, R * breathe, facingDeg + capeSway, WHITE);
    }
    if (chest->torso != kInvalidSprite) {
        DrawSprite(assets_->Get(chest->torso), bodyAt, R * breathe, facingDeg, WHITE);
        DrawSprite(assets_->Get(playerHead_), bodyAt, R * breathe, facingDeg, WHITE);
    } else {
        DrawSprite(assets_->Get(playerBody_), bodyAt, R * breathe, facingDeg, WHITE);
    }
    if (helmet->helmet != kInvalidSprite) DrawSprite(assets_->Get(helmet->helmet), bodyAt, R * breathe, facingDeg, WHITE);

    if (holdingTool) {
        const std::size_t ti = static_cast<std::size_t>(ToolIndex(tool));
        const bool fang = tool == ToolKind::Sword && session != nullptr && session->HoldingSerpentFang() && fangHeld_ != kInvalidSprite;
        const bool cleaver = tool == ToolKind::Sword && session != nullptr && session->HoldingCleaver() && cleaverHeld_ != kInvalidSprite;
        const Sprite& sprite = assets_->Get(cleaver ? cleaverHeld_
                                            : fang  ? fangHeld_
                                                    : toolSprites_[ti][static_cast<std::size_t>(std::clamp(tier, 0, kTierCount - 1))]);
        const float length = sprite.baseRadius * 2.0f * k;

        // Sword slash trail during the strike.
        if (tool == ToolKind::Sword && player.IsSwinging() && p > 0.3f && p < 0.7f) {
            const float a1 = facing + toolAngle;
            const float a0 = facing + kToolRestAngle + SwingOffset(tool, std::max(0.3f, p - 0.14f));
            const int steps = 10;
            for (int i = 0; i < steps; ++i) {
                const float u0 = static_cast<float>(i) / steps;
                const float u1 = static_cast<float>(i + 1) / steps;
                const float b0 = Lerp(a0, a1, u0);
                const float b1 = Lerp(a0, a1, u1);
                const Color c = gfx::WithAlpha(cleaver ? Color{255, 120, 100, 255} : fang ? Color{150, 255, 220, 255} : WHITE, 0.55f * u1 * (1.0f - Segment(p, 0.55f, 0.7f)));
                const Vector2 i0 = Add(rightHand, Scale(FromAngle(b0), length * 0.45f));
                const Vector2 o0 = Add(rightHand, Scale(FromAngle(b0), length * 0.98f));
                const Vector2 i1 = Add(rightHand, Scale(FromAngle(b1), length * 0.45f));
                const Vector2 o1 = Add(rightHand, Scale(FromAngle(b1), length * 0.98f));
                gfx::FillTriangle(i0, o0, o1, c);
                gfx::FillTriangle(i0, o1, i1, c);
            }
        }
        DrawSprite(sprite, rightHand, sprite.baseRadius * k, (facing + toolAngle) * kRadToDeg, WHITE);
    }

    if (item == HeldItem::Weapon && session != nullptr) DrawHeldWeapon(weaponPose, *session, pos, R, facing, k);
    if (item == HeldItem::Bow) {
        // Vector bow (wood limb, light string) in front of the explorer; an arrow is nocked while drawing.
        const float draw = session != nullptr ? session->BowDraw() : 0.0f;
        const bool hasArrow = session == nullptr || session->GetPlayer().Items().Has(ItemId::Arrow);
        auto W = [&](float x, float y) { return Add(pos, Rotate(Vector2{x, y}, facing)); };
        const Vector2 grip = Add(leftLocal, Vector2{R * 0.04f, 0.0f});
        const Vector2 top{grip.x - R * 0.34f, grip.y - R * 1.25f};
        const Vector2 bottom{grip.x - R * 0.34f, grip.y + R * 1.25f};
        const Vector2 pull{rightLocal.x, rightLocal.y};
        DrawLineEx(W(top.x, top.y), W(pull.x, pull.y), 2.0f, Color{240, 234, 220, 255});
        DrawLineEx(W(bottom.x, bottom.y), W(pull.x, pull.y), 2.0f, Color{240, 234, 220, 255});
        if (hasArrow && draw > 0.02f) {
            const Vector2 a0 = W(pull.x, pull.y), a1 = W(grip.x + R * 0.45f, grip.y * 0.5f);
            DrawLineEx(a0, a1, 4.6f, palette::kInk);
            DrawLineEx(a0, a1, 2.6f, Color{196, 150, 98, 255});
            const Vector2 d = Normalize(Sub(a1, a0)), n{-d.y, d.x};
            gfx::FillTriangle(Add(a1, Scale(d, 9.0f)), Add(a1, Scale(n, 5.0f)), Sub(a1, Scale(n, 5.0f)), Color{176, 182, 192, 255});
            gfx::FillTriangle(Add(a0, Scale(n, 5.0f)), Add(a0, Scale(d, 10.0f)), a0, Color{214, 72, 64, 255});
            gfx::FillTriangle(Sub(a0, Scale(n, 5.0f)), a0, Add(a0, Scale(d, 10.0f)), Color{214, 72, 64, 255});
        }
        Vector2 prev = W(top.x, top.y);
        for (int i = 1; i <= 12; ++i) {
            const float t2 = static_cast<float>(i) / 12.0f;
            const float y = Lerp(top.y, bottom.y, t2);
            const float x = top.x + std::sin(kPi * t2) * R * 0.5f;
            const Vector2 q = W(x, y);
            DrawLineEx(prev, q, 10.0f, palette::kInk);
            DrawCircleV(q, 5.0f, palette::kInk);
            prev = q;
        }
        prev = W(top.x, top.y);
        for (int i = 1; i <= 12; ++i) {
            const float t2 = static_cast<float>(i) / 12.0f;
            const Vector2 q = W(top.x + std::sin(kPi * t2) * R * 0.5f, Lerp(top.y, bottom.y, t2));
            DrawLineEx(prev, q, 5.6f, Color{156, 102, 56, 255});
            DrawCircleV(q, 2.8f, Color{156, 102, 56, 255});
            prev = q;
        }
    }
    if (item == HeldItem::Feeder) {
        const Sprite& bow = assets_->Get(feeder_);
        DrawSprite(bow, rightHand, bow.baseRadius * k * 1.15f, facingDeg, WHITE);
    }
    const float handRadius = R * (sprites::kHandRadius / sprites::kPlayerBodyRadius);
    const SpriteHandle gauntlet = chest->hand;
    DrawSprite(assets_->Get(gauntlet != kInvalidSprite ? gauntlet : playerHandLeft_), leftHand, handRadius, facingDeg, WHITE);
    DrawSprite(assets_->Get(gauntlet != kInvalidSprite ? gauntlet : playerHandRight_), rightHand, handRadius, facingDeg, WHITE);
    DrawArmorGlow(player, facing, R, false);
    if (item == HeldItem::Food && session != nullptr) {
        const auto sprite = ItemSpriteId(session->GetPlayer().Items().Slot(session->SelectedSlot()).id);
        const float shrink = 1.0f - 0.5f * Clamp(eat, 0.0f, 1.0f);
        if (assets_->Has(sprite)) DrawSprite(assets_->Get(assets_->Find(sprite)), Add(rightHand, Rotate({R * 0.2f, 0.0f}, facing)),
                   R * 0.42f * shrink, facingDeg + 45.0f, WHITE);
    }
    if (item == HeldItem::Apple && session != nullptr && session->GetPlayer().Items().Count(ItemId::Apple) > 0) {
        const float shrink = 1.0f - 0.5f * Clamp(eat, 0.0f, 1.0f);
        const Vector2 applePos = Add(rightHand, Rotate({R * 0.18f, 0.0f}, facing));
        DrawSprite(assets_->Get(apple_), applePos, R * 0.36f * shrink, 0.0f, WHITE);
    }

}

}  // namespace elymon
