#pragma once

#include <initializer_list>
#include <string>

#include "systems/BossSystem.h"

namespace elymon {

// The minds of the bosses (one set per biome: src/systems/VerdantBosses.cpp, TundraBosses.cpp, ShadowBosses.cpp,
// DunesBosses.cpp, CoastBosses.cpp, InfernoBosses.cpp).
struct BossBrain {
    using Ctx = BossSystem::Context;
    using Rep = BossSystem::Report;
    static void Think(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void Pose(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static void Dying(BossSystem& s, Boss& b, float dt, const Ctx& ctx);

private:
    static void Brambleback(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void BeginBoarMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx);
    static void BoarCharge(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void Treant(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void BeginTreantMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx);
    static void TreantRelease(BossSystem& s, Boss& b, int slot, const Ctx& ctx);
    static void Rimefang(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void BeginWolfMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx);
    static void WolfRun(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void Frostwing(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void BeginDragonMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx);
    static void DragonRelease(BossSystem& s, Boss& b, int slot, const Ctx& ctx);
    static void DragonFlight(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void TundraPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static void Duskweaver(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void BeginShadeMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx);
    static void ShadeAct(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void MyceliumKing(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void BeginKingMove(BossSystem& s, Boss& b, int slot, const std::string& move, const Ctx& ctx);
    static void KingRelease(BossSystem& s, Boss& b, int slot, const Ctx& ctx);
    static void KingAct(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void UpdateSporelings(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx);
    static void ShadowPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static void Dunes(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static float DunesAttack(BossSystem& s, Boss& b, int slot, const BossMove& move, const Ctx& ctx);
    static void DunesPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static void Coast(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static float CoastAttack(BossSystem& s, Boss& b, int slot, const BossMove& move, const Ctx& ctx);
    static void UpdateTentacles(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static void Pull(BossSystem& s, Vector2 center, float radius, float speed, float dt, const Ctx& ctx);
    static void CoastPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static void Inferno(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static float InfernoAttack(BossSystem& s, Boss& b, int slot, const BossMove& move, const Ctx& ctx);
    static void CinderCharge(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void DragonCataclysm(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx);
    static void InfernoPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static void InfernoDying(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    // Celestials (src/systems/CelestialBosses.cpp): one mind for all eighteen, moves picked by their "kind".
    static void Celestial(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void BeginCelestialMove(BossSystem& s, Boss& b, int slot, const BossMove& m, const Ctx& ctx);
    static void CelestialAct(BossSystem& s, Boss& b, int slot, float dt, const Ctx& ctx, Rep& report);
    static void CelestialRelease(BossSystem& s, Boss& b, int slot, const Ctx& ctx);
    static void CelestialPose(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static void CelestialDying(BossSystem& s, Boss& b, float dt, const Ctx& ctx);
    static Vector2 Target(const Unit& u, const Ctx& ctx);
    static std::string Pick(BossSystem& s, Boss& b, std::initializer_list<const char*> moves, float distance);
    static void Walk(Boss& b, Unit& u, Vector2 to, float speed, float turn, float dt, const Ctx& ctx);
    static void Turn(Unit& u, Vector2 to, float rate, float dt);
    static BossStrike& Strike(BossSystem& s, int slot, StrikeShape shape, StrikeLook look, Vector2 at, float delay, float damage);
    static void StartCooldown(Boss& b, const BossDef& d, const std::string& move, float scale);
};

}  // namespace elymon
