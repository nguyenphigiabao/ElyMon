// Dynamic World Events (2026-12-27): what lies, falls or hangs in the world while one is on. Member functions of
// WorldRenderer; reads state only. The bursts and dust are particles (systems/EventVfx.cpp).
#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "systems/CelestialVfx.h"
#include "systems/EventVfx.h"

namespace elymon {

using namespace elymon::math;

// Under the bodies: where the next stone will land, and the cores lying in their holes.
void WorldRenderer::DrawEventGround(const GameSession& session, float time) {
    const WorldEvent& e = session.Events().Now();
    if (e.kind != WorldEventKind::MeteorShower || !e.On()) return;
    for (std::size_t i = 0; i < e.pieces.size(); ++i) {
        const EventPiece& p = e.pieces[i];
        if (!CheckCollisionCircleRec(p.at, 220.0f, view_)) continue;
        const bool star = i + 1 == e.pieces.size();
        if (p.state == EventPiece::State::Coming) {
            // The ground warms up, then the shadow of the stone gathers on it.
            const float warm = Clamp(p.timer / eventvfx::kGlowSeconds, 0.0f, 1.0f);
            const float fall = Clamp((p.timer - eventvfx::kGlowSeconds) / eventvfx::kFallSeconds, 0.0f, 1.0f);
            const float beat = 1.0f + 0.06f * std::sin(time * 13.0f);
            DrawVfxSprite(VfxSprite::SoftGlow, p.at, (120.0f + 130.0f * warm) * beat, 0.0f, gfx::WithAlpha(Color{255, 122, 48, 255}, 0.42f * warm + 0.2f * fall));
            DrawShadow(p.at, 18.0f + 34.0f * fall, 0.42f * fall);
        } else if (p.state == EventPiece::State::Here) {
            const float in = Clamp(p.timer / 0.4f, 0.0f, 1.0f);
            const float fade = e.phase == EventPhase::Ending ? Clamp(e.left / 2.0f, 0.0f, 1.0f) : 1.0f;  // it grows cold
            const float beat = 0.5f + 0.5f * std::sin(time * 3.4f + p.seed);
            const Color warm = star ? Color{255, 220, 120, 255} : Color{255, 124, 52, 255};
            DrawShadow({p.at.x + 3.0f, p.at.y + 7.0f}, 20.0f, 0.34f * in * fade);
            DrawVfxSprite(VfxSprite::SoftGlow, p.at, (star ? 128.0f : 96.0f) + 14.0f * beat, 0.0f, gfx::WithAlpha(warm, (0.42f + 0.16f * beat) * in * fade));
            const float tall = (star ? 40.0f : 34.0f) * (0.8f + 0.2f * in);
            DrawVfxSprite(VfxSprite::VolcanicRock, {p.at.x, p.at.y - 4.0f}, tall, 23.0f * p.seed, gfx::WithAlpha(star ? Color{255, 236, 190, 255} : WHITE, in * fade));
            if (star) DrawVfxSprite(VfxSprite::Star4, {p.at.x, p.at.y - 8.0f}, 34.0f + 8.0f * beat, time * 24.0f, gfx::WithAlpha(Color{255, 244, 190, 255}, 0.95f * in * fade));
        }
    }
}

// Over the bodies: the falling stone, the light over a Surge, the motes of a storm.
void WorldRenderer::DrawEventAir(const GameSession& session, float time) {
    const WorldEvent& e = session.Events().Now();
    if (!e.On()) return;
    const float ending = e.phase == EventPhase::Ending ? Clamp(e.left / 1.5f, 0.0f, 1.0f) : 1.0f;
    if (e.kind == WorldEventKind::MeteorShower) {
        for (std::size_t i = 0; i < e.pieces.size(); ++i) {
            const EventPiece& p = e.pieces[i];
            if (p.state != EventPiece::State::Coming || p.timer < eventvfx::kGlowSeconds) continue;
            const Vector2 at = eventvfx::MeteorAt(p);
            if (!CheckCollisionCircleRec(at, 420.0f, view_)) continue;
            const bool star = i + 1 == e.pieces.size();
            const float r = star ? 34.0f : 27.0f, way = std::atan2(1150.0f, 640.0f);
            DrawVfxSprite(VfxSprite::SoftGlow, at, r * 7.0f, 0.0f, gfx::WithAlpha(Color{255, 132, 52, 255}, 0.4f));
            DrawComet(at, way, r * 1.25f, star ? VfxRamp::LionSun : VfxRamp::FoxFire, time, 2.7f, 0.45f, p.seed);
            DrawVfxSprite(VfxSprite::VolcanicRock, at, r * 1.7f, time * 300.0f + p.seed * 40.0f, WHITE);
        }
    } else if (e.kind == WorldEventKind::CrystalSurge && e.phase != EventPhase::Warning && CheckCollisionCircleRec({e.at.x, e.at.y - 300.0f}, 900.0f, view_)) {
        // One tall soft light: broad and faint outside, narrow and bright inside, never quite still.
        const celestialvfx::Tint tint = celestialvfx::Of(e.biome);
        const float up = (e.phase == EventPhase::Active ? Clamp(e.time / 1.2f, 0.0f, 1.0f) : 1.0f) * ending;
        const Rectangle glow = vfxAtlas_.Source(VfxSprite::SoftGlow);
        const float sway = std::sin(time * 1.7f);
        auto beam = [&](float width, float height, Color c, float a) {
            DrawTexturePro(vfxAtlas_.Texture(), glow, {e.at.x, e.at.y + height * 0.1f, width, height}, {width * 0.5f, height * 0.72f}, 0.0f, gfx::WithAlpha(c, a * up));
        };
        BeginBlendMode(BLEND_ADDITIVE);
        beam(430.0f + 24.0f * sway, 1500.0f, tint.mid, 0.30f);
        beam(170.0f - 14.0f * sway, 1360.0f, tint.mid, 0.34f);
        beam(62.0f + 8.0f * sway, 1200.0f, tint.light, 0.42f);
        EndBlendMode();
    } else if (e.kind == WorldEventKind::ElementalStorm) {
        const celestialvfx::Tint tint = celestialvfx::Of(e.biome);
        for (const EventPiece& p : e.pieces) {
            if (p.state != EventPiece::State::Here) continue;
            const Vector2 at = p.Drift();
            if (!CheckCollisionCircleRec(at, 90.0f, view_)) continue;
            const float in = Clamp(p.timer / 0.6f, 0.0f, 1.0f) * ending, beat = 0.5f + 0.5f * std::sin(time * 4.6f + p.seed);
            const Vector2 body{at.x, at.y - 14.0f - 4.0f * beat};
            DrawShadow({at.x + 2.0f, at.y + 10.0f}, 13.0f, 0.26f * in);
            DrawVfxSprite(VfxSprite::SoftGlow, body, 96.0f, 0.0f, gfx::WithAlpha(tint.dark, 0.85f * in));  // reads on snow and sand too
            DrawVfxSprite(VfxSprite::SoftGlow, body, 104.0f + 18.0f * beat, 0.0f, gfx::WithAlpha(tint.mid, 0.55f * in));
            DrawVfxSprite(VfxSprite::SoftGlow, body, 40.0f, 0.0f, gfx::WithAlpha(tint.light, 0.95f * in));
            DrawVfxSprite(VfxSprite::Star4, body, 34.0f + 9.0f * beat, time * 40.0f + p.seed * 50.0f, gfx::WithAlpha(WHITE, 0.95f * in));
        }
    }
}

}  // namespace elymon
