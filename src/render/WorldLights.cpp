// Which things on screen give light, and the inputs of the lighting pass (2026-12-22, docs/ENVIRONMENT_DESIGN.md).
// Reads the state the renderer already draws; nothing in the game knows about lights.
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "entities/Player.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "systems/EventVfx.h"
#include "systems/WeaponVfx.h"
#include "world/CameraController.h"

namespace elymon {

using namespace elymon::math;

namespace {

// Colour of a biome's own magic: its crystals, Celestials and bosses.
Color MagicOf(Biome b) {
    switch (b) {
        case Biome::VerdantForest: return Color{120, 255, 130, 255};
        case Biome::FrozenTundra: return Color{130, 214, 255, 255};
        case Biome::ShadowWoods: return Color{170, 92, 255, 255};
        case Biome::GoldenDunes: return Color{255, 200, 88, 255};
        case Biome::AzureCoast: return Color{64, 176, 255, 255};
        default: return Color{255, 104, 38, 255};
    }
}

Color Blend3(Color a, Color b, Color c, float t) { return t < 0.5f ? gfx::Mix(a, b, t * 2.0f) : gfx::Mix(b, c, t * 2.0f - 1.0f); }

}  // namespace

void WorldRenderer::AddLight(Vector2 at, float radius, Color color, float strength, float flicker, float time, float seed) {
    if (strength <= 0.01f || !RectsOverlap(view_, {at.x - radius, at.y - radius, radius * 2.0f, radius * 2.0f})) return;
    const float wave = 0.5f * std::sin(time * 5.3f + seed) + 0.3f * std::sin(time * 9.1f + seed * 2.7f) + 0.2f * std::sin(time * 2.1f + seed * 1.3f);
    strength *= 1.0f + flicker * wave;
    color.a = static_cast<unsigned char>(Clamp(strength, 0.0f, 1.0f) * 255.0f);
    lights_.push_back({at, radius * (1.0f + flicker * 0.18f * wave), color});
}

PostFrame WorldRenderer::MakePostFrame(const World& world, const CameraController& camera, const RenderScene& scene, float time) {
    PostFrame f;
    f.camera = renderCamera_;
    f.time = time;
    f.env = &env_;
    f.options = gfx_;
    f.drift = fogDrift_;
    lights_.clear();
    f.lights = &lights_;
    const Terrain& t = world.GetTerrain();
    const Vector2 centre = camera.Camera().target;
    const Vector2 focus = GetWorldToScreen2D(scene.player != nullptr ? scene.player->Position() : centre, renderCamera_);
    f.focus = {focus.x / static_cast<float>(GetScreenWidth()), focus.y / static_cast<float>(GetScreenHeight())};

    // The biome's own light (was DrawAtmosphere), softer at night where it would only darken.
    if (t.Valid()) {
        struct Wash { Biome biome; Vector3 color; float amount; };
        static constexpr Wash kWashes[] = {{Biome::ShadowWoods, {0.18f, 0.09f, 0.36f}, 0.18f},
                                           {Biome::InfernoHighlands, {0.59f, 0.18f, 0.05f}, 0.11f},
                                           {Biome::FrozenTundra, {0.75f, 0.87f, 1.0f}, 0.07f},
                                           {Biome::GoldenDunes, {1.0f, 0.84f, 0.55f}, 0.06f}};
        Vector4 sum{0.0f, 0.0f, 0.0f, 0.0f};
        for (const Wash& w : kWashes) {
            const float a = t.BiomeWeight(centre, w.biome) * w.amount;
            sum = {sum.x + w.color.x * a, sum.y + w.color.y * a, sum.z + w.color.z * a, sum.w + a};
        }
        if (sum.w > 0.001f) f.wash = {sum.x / sum.w, sum.y / sum.w, sum.z / sum.w, sum.w * (1.0f - 0.55f * env_.night)};
        const float inferno = t.BiomeWeight(centre, Biome::InfernoHighlands);
        f.heat = env_.weather.heat * (1.0f - 0.5f * env_.night);
        f.hotLights = Clamp(0.45f * inferno + 0.4f * env_.weather.heat + 0.30f, 0.0f, 1.0f);
    }
    if (scene.effects != nullptr) {
        std::size_t n = 0;
        for (const VfxShockwave& w : scene.effects->Shockwaves()) {
            if (n >= f.rings.size()) break;
            if (w.arcSpread > 0.0f && w.arcSpread < kTau - 0.01f) continue;
            const float k = 1.0f - w.life / std::max(0.001f, w.maxLife);
            const float r = w.radiusStart + (w.radiusEnd - w.radiusStart) * (1.0f - (1.0f - k) * (1.0f - k) * (1.0f - k));
            if (w.radiusEnd < 90.0f) continue;  // small puffs do not bend the air
            f.rings[n++] = {w.position.x, w.position.y, r, 7.0f * (1.0f - k) * std::min(1.0f, w.radiusEnd / 260.0f)};
        }
        for (const VfxField& w : scene.effects->Fields()) {  // big pressure fronts bend it too
            if (n >= f.rings.size()) break;
            if (w.shape != FieldShape::Front || w.c > 0.0f || w.delay > 0.0f || w.size < 110.0f) continue;
            const float k = 1.0f - w.age / std::max(0.001f, w.life);
            f.rings[n++] = {w.position.x, w.position.y, w.size * (1.0f - k * k * k), 8.0f * k * std::min(1.0f, w.size / 260.0f)};
        }
    }
    if (!gfx_.lighting) return f;

    static constexpr std::array<int, 4> kMaxLamps{24, 48, 96, 160};
    static constexpr std::array<int, 4> kMaxSparks{120, 350, 800, 1400};
    const std::size_t q = static_cast<std::size_t>(gfx_.quality);

    // --- People, pets, fights: always kept ---
    if (scene.session != nullptr) {
        const GameSession& s = *scene.session;
        const Vector2 me = s.GetPlayer().Position();
        // Lamps people carry only show once the light goes: by day they would just bleach snow and sand.
        const float dusk = Clamp((1.0f - (env_.ambient.x + env_.ambient.y + env_.ambient.z) / 3.0f) / 0.30f, 0.0f, 1.0f);
        AddLight(me, 250.0f, Color{222, 226, 255, 255}, 0.30f * dusk, 0.0f, time);  // moonlight round the player: never lost in the dark
        const WeaponKind held = s.HeldWeapon();
        if (held == WeaponKind::ArcaneStaff || held == WeaponKind::ElemenStaff || held == WeaponKind::CrystalLauncher) {
            AddLight(me, 230.0f, weaponvfx::Of(held, s.StaffElement()).light, 0.42f, 0.10f, time, 1.0f);
        }
        if (held == WeaponKind::StarfallGlaive) {
            // The core brightens with the energy stored; Starfall Nova lights the ground, then softly lets go.
            const float energy = static_cast<float>(s.GlaiveEnergy()) / static_cast<float>(kGlaiveEnergyMax);
            const Color c = weaponvfx::Of(held).glow;
            AddLight(me, 220.0f + 60.0f * energy, c, 0.34f + 0.22f * energy, 0.08f, time, 1.0f);
            const GameSession::WeaponAnim& a = s.Weapon();
            if (a.charged && a.time < 0.74f) AddLight(me, 480.0f, c, a.time / 0.74f * 0.4f, 0.0f, time);
        }
        if (const GameSession::NovaBlast& nova = s.LastNova(); nova.age < kNovaScarLife) {
            // A hard flash over everything near, then the light left in the broken ground.
            AddLight(nova.at, 760.0f, Color{150, 220, 255, 255}, 0.85f * std::exp(-nova.age / 0.22f), 0.0f, time);
            if (nova.ground) AddLight(nova.at, 330.0f, Color{90, 176, 255, 255}, 0.62f * std::exp(-nova.age / 2.6f) * NovaScarOpen(nova.age), 0.06f, time);
        }
        if (s.HasPet() && !s.ActivePet().IsKnockedOut()) {
            const Pet& pet = s.ActivePet();
            const bool mythic = pet.Data() != nullptr && pet.Data()->IsMythicalForm();
            const Color c = pet.Data() != nullptr ? CombatSystem::ElementColor(pet.Data()->element) : WHITE;
            AddLight(pet.position, mythic ? 330.0f : 190.0f, mythic ? c : gfx::Mix(c, WHITE, 0.55f), mythic ? Lerp(0.36f, 0.58f, dusk) : 0.26f * dusk, mythic ? 0.12f : 0.0f, time, 2.0f);
        }
        for (const Projectile& p : s.Combat().Projectiles()) {
            AddLight(p.position, 90.0f + p.radius * 6.0f, CombatSystem::ElementColor(p.element), 0.60f, 0.10f, time, p.position.x * 0.01f);
        }
        for (const GroundZone& z : s.Combat().Zones()) {
            if (z.inert) continue;
            const float fade = std::min({1.0f, z.age * 3.0f, z.remaining * 2.0f});
            AddLight(z.position, z.radius * 1.55f, CombatSystem::ElementColor(z.element), (z.small ? 0.30f : 0.50f) * fade, 0.16f, time, z.position.y * 0.01f);
        }
        for (const GameSession::WeaponShot& w : s.WeaponShots()) {
            const weaponvfx::Palette pal = weaponvfx::Of(w.weapon, w.weapon == WeaponKind::CrystalLauncher ? w.color : w.element);
            const bool field = w.kind == GameSession::ShotKind::Field;
            AddLight(w.position, field ? w.radius * 1.5f : 120.0f + w.radius * 2.0f, pal.light, field ? 0.42f : 0.55f, 0.10f, time, w.position.x * 0.01f);
        }
        const BossSystem& bosses = s.Bosses();
        for (const Boss& b : bosses.Bosses()) {
            const BossDef* def = bosses.DefOf(b);
            const Unit* u = b.def >= 0 ? s.Units().Get(b.unit) : nullptr;
            if (def == nullptr || u == nullptr || !u->alive || b.burrowed || u->hiddenSince >= 0.0f) continue;  // its glow would give it away among its shades
            AddLight(u->position, def->artRadius * 2.7f + 110.0f, MagicOf(def->biome), (def->tier == BossTier::Celestial ? 0.62f : 0.42f) * (1.0f - b.pose.sink), 0.10f, time, static_cast<float>(b.unit));
        }
        for (const BossShot& shot : bosses.Shots()) {
            using L = BossShot::Look;
            if (shot.look == L::Log || shot.look == L::Quill || shot.look == L::Leaf || shot.look == L::Web || shot.look == L::Ink) continue;
            const Boss* owner = shot.boss >= 0 && shot.boss < static_cast<int>(bosses.Bosses().size()) ? &bosses.Bosses()[static_cast<std::size_t>(shot.boss)] : nullptr;
            const BossDef* def = owner != nullptr ? bosses.DefOf(*owner) : nullptr;
            AddLight(shot.position, 110.0f + shot.radius * 3.0f, def != nullptr ? MagicOf(def->biome) : WHITE, 0.50f, 0.10f, time, shot.spin);
        }
        for (const BossPatch& p : bosses.Patches()) {
            const float fade = std::min({1.0f, p.age * 3.0f, (p.life - p.age) * 1.5f});
            if (p.look == BossPatch::Look::Lava) AddLight(p.position, p.radius * 2.0f, Color{255, 108, 36, 255}, 0.55f * fade, 0.14f, time, p.rotation);
            if (p.look == BossPatch::Look::Ice) AddLight(p.position, p.Reach() * 1.25f, Color{120, 200, 255, 255}, 0.34f * fade, 0.03f, time, p.rotation);
            if (p.look == BossPatch::Look::Spores || p.look == BossPatch::Look::Gloom) AddLight(p.position, p.radius * 1.6f, Color{160, 96, 240, 255}, 0.30f * fade, 0.08f, time, p.rotation);
        }
        if (const WorldEvent& e = s.Events().Now(); e.On()) {  // World Events
            const float fade = e.phase == EventPhase::Ending ? Clamp(e.left / 2.0f, 0.0f, 1.0f) : 1.0f;
            if (e.kind == WorldEventKind::CrystalSurge && e.phase != EventPhase::Warning) AddLight(e.at, 620.0f, MagicOf(e.biome), 0.72f * fade, 0.05f, time, 0.0f);
            for (const EventPiece& p : e.pieces) {
                if (e.kind == WorldEventKind::MeteorShower && p.state == EventPiece::State::Coming) {
                    AddLight(p.at, 260.0f, Color{255, 132, 56, 255}, 0.5f * Clamp(p.timer, 0.0f, 1.0f), 0.1f, time, p.seed);
                    if (p.timer > eventvfx::kGlowSeconds) AddLight(eventvfx::MeteorAt(p), 420.0f, Color{255, 146, 64, 255}, 0.9f, 0.1f, time, p.seed);
                }
                if (p.state != EventPiece::State::Here) continue;
                if (e.kind == WorldEventKind::MeteorShower) AddLight(p.at, 190.0f, Color{255, 146, 64, 255}, 0.6f * fade, 0.12f, time, p.seed);
                if (e.kind == WorldEventKind::ElementalStorm) AddLight(p.Drift(), 210.0f, MagicOf(e.biome), 0.7f * fade, 0.12f, time, p.seed);
            }
        }
        for (int i = 0; i < kNpcCount; ++i) {
            const NpcRecord& n = s.Quests().Npc(i);
            if (n.placed) AddLight(n.position, 210.0f, Color{255, 206, 138, 255}, 0.46f * dusk, 0.08f, time, static_cast<float>(i));  // their lantern
        }
    }
    const std::size_t keep = lights_.size();

    // --- The land: crystals, glowing plants, lava ---
    if (scene.session != nullptr) {
        for (const Crystal& c : scene.session->Celestials().Crystals()) {
            const bool charging = c.state == Crystal::State::Charging;
            if (c.state != Crystal::State::Dormant && !charging) continue;
            static constexpr float kReach[3] = {210.0f, 320.0f, 520.0f};
            AddLight(c.position, kReach[std::clamp(c.tier, 0, 2)] * (charging ? 1.35f : 1.0f), MagicOf(c.biome), (charging ? 0.85f : 0.46f) + 0.06f * static_cast<float>(c.tier), charging ? 0.30f : 0.12f, time, c.seed * 6.0f);
        }
    }
    const auto& props = world.Props();
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        if (p.kind != PropKind::Scenery) continue;
        const SceneryDef& def = Scenery(p.style);
        if (def.glow.a == 0 || (!p.active && p.shift == PropShift::None)) continue;
        const float fade = world.FadeOf(p);
        if (fade <= 0.01f) continue;
        AddLight(p.position, p.radius * 2.6f + 60.0f, def.glow, (0.24f + 0.40f * def.glow.a / 255.0f) * fade, def.anim == SceneryAnim::Pulse ? 0.16f : 0.08f, time, p.phase);
    }
    if (t.Valid()) {
        // Lava glows from a grid of spots fixed to the world.
        constexpr float kStep = 230.0f;
        const Rectangle r = Expand(view_, 260.0f);
        const bool near = t.BiomeWeight(centre, Biome::InfernoHighlands) > 0.0f || t.BiomeWeight({r.x, r.y}, Biome::InfernoHighlands) > 0.0f ||
                          t.BiomeWeight({r.x + r.width, r.y}, Biome::InfernoHighlands) > 0.0f || t.BiomeWeight({r.x, r.y + r.height}, Biome::InfernoHighlands) > 0.0f ||
                          t.BiomeWeight({r.x + r.width, r.y + r.height}, Biome::InfernoHighlands) > 0.0f;
        for (float y = std::floor(r.y / kStep) * kStep; near && y < r.y + r.height; y += kStep) {
            for (float x = std::floor(r.x / kStep) * kStep; x < r.x + r.width; x += kStep) {
                const Vector2 p{x, y};
                const float depth = t.Water(p);
                if (depth <= 4.0f || t.LiquidAt(p) != Terrain::Liquid::Lava) continue;
                AddLight(p, 330.0f, Color{255, 104, 34, 255}, 0.46f * Clamp(depth / 40.0f, 0.3f, 1.0f), 0.10f, time, x * 0.013f + y * 0.021f);
            }
        }
    }
    // Too many lamps: the ones furthest from the middle of the screen go first.
    const std::size_t cap = std::max(keep, static_cast<std::size_t>(kMaxLamps[q]));
    if (lights_.size() > cap) {
        const auto first = lights_.begin() + static_cast<std::ptrdiff_t>(keep);
        std::nth_element(first, lights_.begin() + static_cast<std::ptrdiff_t>(cap), lights_.end(), [&](const WorldLight& a, const WorldLight& b) {
            return DistanceSq(a.position, centre) - a.radius * a.radius < DistanceSq(b.position, centre) - b.radius * b.radius;
        });
        lights_.resize(cap);
    }

    // --- Sparks: glowing particles light what is next to them, so skills never sink into the night ---
    int sparks = kMaxSparks[q];
    for (const Mote& m : motes_) {
        if (m.kind != MoteKind::Firefly && m.kind != MoteKind::Ember) continue;
        const float a = std::min({1.0f, (m.maxLife - m.life) * 2.0f, m.life * 1.5f});
        const bool fly = m.kind == MoteKind::Firefly;
        AddLight(m.position, fly ? 58.0f : 46.0f, fly ? Color{206, 255, 128, 255} : Color{255, 140, 52, 255}, 0.36f * a * (fly ? 0.3f + 0.7f * std::fabs(std::sin(m.phase * 2.2f)) : 1.0f), 0.0f, time);
        if (--sparks <= 0) return f;
    }
    if (scene.effects == nullptr) return f;
    for (const VfxField& w : scene.effects->Fields()) {
        if (w.light <= 0.0f || w.delay > 0.0f) continue;
        const float k = w.age / std::max(0.001f, w.life);
        const Color c = RampTone(w.ramp, 1);
        // Directed shapes light the middle of their reach, not the mouth they come from.
        const bool fan = w.shape == FieldShape::Breath || w.shape == FieldShape::Claw || (w.shape == FieldShape::Front && w.c > 0.0f);
        const Vector2 at = fan ? Add(w.position, Scale(FromAngle(w.rotation), w.size * 0.55f)) : w.position;
        AddLight(at, std::min(620.0f, w.size * std::max(1.0f, w.aspect * 0.7f) * 1.7f + 40.0f), c, w.light * w.alpha * (1.0f - k) * (1.0f - k), 0.0f, time);
    }
    for (const Particle& p : scene.effects->Particles()) {
        if (!p.alive || p.blend != VfxBlend::Additive || p.sprite == VfxSprite::None || p.delay > 0.0f) continue;
        const float k = 1.0f - p.life / std::max(0.001f, p.maxLife);
        const float alpha = k < 0.5f ? Lerp(p.alpha0, p.alpha1, k * 2.0f) : Lerp(p.alpha1, p.alpha2, k * 2.0f - 1.0f);
        const float size = p.size * (1.0f + (p.sizeEnd - 1.0f) * k);
        if (size < 2.0f) continue;
        AddLight(p.position, std::min(360.0f, size * 2.4f + 24.0f), Blend3(p.color, p.color1, p.color2, k), std::min(0.55f, alpha * 0.34f), 0.0f, time);
        if (--sparks <= 0) break;
    }
    return f;
}

}  // namespace elymon
