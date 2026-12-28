// Unit tests for the window-independent parts of the engine.
// Run with: ctest --preset debug   (or execute elymon_tests directly)

#include <algorithm>
#include <map>
#include <cmath>
#include <complex>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/Config.h"
#include "core/Armor.h"
#include "render/NovaScar.h"
#include "render/Minimap.h"
#include "core/Economy.h"
#include "core/GameFiles.h"
#include <limits>
#include "core/GameSession.h"
#include "core/GameSettings.h"
#include "core/GameStateManager.h"
#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "core/Paths.h"
#include "core/SaveManager.h"
#include "systems/AudioSystem.h"
#include "core/AssetManager.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/BeastVfx.h"
#include "systems/ElementVfx.h"
#include "systems/VfxKit.h"
#include "systems/WeaponVfx.h"
#include "systems/VfxLibrary.h"
#include "systems/UnitSystem.h"
#include "combat/StatusEffects.h"
#include "gfx/SvgLite.h"
#include "data/PetDatabase.h"
#include "data/WildlifeDatabase.h"
#include "entities/Pet.h"
#include "world/CollisionSystem.h"
#include "world/SpatialGrid.h"
#include "entities/Player.h"
#include "systems/EquipmentSystem.h"
#include "systems/ResourceSystem.h"
#include "systems/AmbientAudio.h"
#include "systems/EnvironmentSystem.h"
#include "systems/SkillAudio.h"
#include "systems/BeastAudio.h"
#include "systems/MythicAudio.h"
#include "systems/MythicVfx.h"
#include "systems/CelestialVfx.h"
#include "systems/BossArt.h"
#include "systems/BossAudio.h"
#include "systems/WildlifeAudio.h"
#include "ui/BestiaryScreen.h"
#include "ui/HUD.h"
#include "ui/InventoryScreen.h"
#include "ui/ShopMenu.h"
#include "world/World.h"
#include "core/Quests.h"
#include "core/DiscordPresence.h"
#include "FakeDiscord.h"
#include <chrono>
#include <thread>
#include <nlohmann/json.hpp>

namespace {

int g_failures = 0;
int g_checks = 0;

void Check(bool condition, const std::string& what) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::printf("  FAIL: %s\n", what.c_str());
    }
}

using namespace elymon;
using namespace elymon::math;

void TestHexColor() {
    std::printf("[HexColor]\n");
    Color c{};
    Check(ParseHexColor("#4B7C35", c) && c.r == 0x4B && c.g == 0x7C && c.b == 0x35 && c.a == 255, "parse #RRGGBB");
    Check(ParseHexColor("#10203040", c) && c.a == 0x40, "parse #RRGGBBAA");
    Check(!ParseHexColor("4B7C35", c), "reject missing #");
    Check(!ParseHexColor("#12345", c), "reject wrong length");
    Check(!ParseHexColor("#GG0000", c), "reject non-hex digits");
}

void TestTextureBleed() {
    std::printf("[TextureBleed]\n");
    // 5x1: one opaque red texel, one half-transparent blue texel, three fully transparent ones.
    Image img = GenImageColor(5, 1, BLANK);
    ImageDrawPixel(&img, 1, 0, Color{200, 10, 10, 255});
    ImageDrawPixel(&img, 3, 0, Color{10, 10, 200, 128});
    const Color* before = static_cast<const Color*>(img.data);
    const Color keepRed = before[1];
    const Color keepBlue = before[3];
    BleedTransparentTexels(img);
    const Color* px = static_cast<const Color*>(img.data);
    bool alphaKept = true;
    for (int i : {0, 2, 4}) alphaKept = alphaKept && px[i].a == 0;
    Check(alphaKept, "bleeding never changes alpha");
    Check(px[1].r == keepRed.r && px[1].g == keepRed.g && px[1].a == 255 && px[3].b == keepBlue.b && px[3].a == keepBlue.a,
          "visible texels keep their exact colour");
    Check(px[0].r == 200 && px[0].b == 10, "a transparent texel takes its visible neighbour's colour (no black fringe)");
    Check(px[2].r > 90 && px[2].b > 90, "a texel between two colours takes their mix");
    Check(px[4].b == 200, "the edge texel takes the colour next to it");
    UnloadImage(img);
}

void TestMoveInput() {
    std::printf("[MoveInput]\n");
    const Vector2 diag = InputManager::NormalizeMoveInput(true, false, false, true);
    Check(std::fabs(Length(diag) - 1.0f) < 1e-5f, "diagonal movement is normalized to length 1");
    const Vector2 up = InputManager::NormalizeMoveInput(true, false, false, false);
    Check(up.x == 0.0f && up.y == -1.0f, "W moves up (-Y)");
    const Vector2 none = InputManager::NormalizeMoveInput(true, true, true, true);
    Check(none.x == 0.0f && none.y == 0.0f, "opposite keys cancel out");
}

void TestStateStack() {
    std::printf("[GameStateManager]\n");
    GameStateManager s;
    Check(s.Current() == GameState::MainMenu, "starts at the main menu");
    s.Reset(GameState::Playing);
    s.Push(GameState::Paused);
    s.Push(GameState::Settings);
    Check(s.Current() == GameState::Settings && s.Contains(GameState::Playing), "overlays stack on gameplay");
    s.Pop();
    s.Pop();
    s.Pop();
    Check(s.Current() == GameState::Playing && s.Depth() == 1, "never pops the last state");
}

void TestDiscordPresence() {
    std::printf("[DiscordPresence]\n");
    using json = nlohmann::json;
    using Scene = PresenceFacts::Scene;
    // The words.
    const auto says = [](const PresenceFacts& f, const char* details, const char* state) {
        const PresenceActivity a = DescribePresence(f);
        Check(a.details == details && a.state == state, std::string("Discord text: ") + a.details + " / " + a.state);
    };
    PresenceFacts f;
    says(f, "In the Main Menu", "Preparing for an adventure");
    f.scene = Scene::StarterSelect;
    says(f, "Choosing a starter pet", "Preparing for an adventure");
    f = {Scene::Exploring, Biome::FrozenTundra, 12, "Red Fox", "", 7};
    says(f, "Exploring Frozen Tundra", "Level 12 | Pet: Red Fox");
    Check(DescribePresence(f).smallImage == "biome_frozen_tundra" && DescribePresence(f).start == 7, "Discord: biome icon and start time");
    f.pet.clear();
    says(f, "Exploring Frozen Tundra", "Level 12");
    f.scene = Scene::BossFight;
    says(f, "Exploring Frozen Tundra", "Level 12");  // no boss name: never an empty "Fighting"
    f.boss = "Rimefang";
    says(f, "Fighting Rimefang", "Level 12 | Frozen Tundra");
    f.scene = Scene::AncientCelestial;
    says(f, "Encountering an Ancient Celestial", "Level 12 | Frozen Tundra");
    f.scene = Scene::Break;
    says(f, "Taking a break", "Exploring Frozen Tundra");
    f.scene = Scene::Defeated;
    says(f, "Defeated", "In Frozen Tundra");
    f = {Scene::Exploring, Biome::Count, 0, "", "", 0};
    says(f, "Exploring", "");
    Check(DescribePresence(f).smallImage.empty(), "Discord: an unknown biome has no icon");

    // The setting: on by default, kept, and a file from before it still loads.
    const std::string path = (std::filesystem::temp_directory_path() / "elymon_discord_settings.json").string();
    GameSettings off, back;
    off.discordPresence = false;
    Check(back.discordPresence && SaveSettings(path, off) && LoadSettings(path, back) && !back.discordPresence, "the Discord setting is saved");
    std::ofstream(path) << "{\"showFps\": false}";
    GameSettings old;
    Check(LoadSettings(path, old) && old.discordPresence, "an old settings file leaves Discord on");
    std::filesystem::remove(path);

    // The connection, against a stand-in for Discord.
    using Clock = std::chrono::steady_clock;
    const auto msSince = [](Clock::time_point t) { return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t).count(); };
    const auto waitFor = [&](const DiscordPresence& p, bool connected) {
        const auto t = Clock::now();
        while (p.Connected() != connected && msSince(t) < 2000) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        return p.Connected() == connected;
    };
    DiscordPresence::Options o;
    o.pipe = FakeDiscordPipePrefix();
    o.retryMs = 50;
    o.gapMs = 400;
    const std::string ready = "{\"cmd\":\"DISPATCH\",\"evt\":\"READY\",\"data\":{}}";
    std::uint32_t op = 99;
    std::string body;
    PresenceActivity a{"Exploring Azure Coast", "Level 3", "biome_azure_coast", "Azure Coast", 1000};
    DiscordPresence p(o);
    p.Set(a);
    p.SetEnabled(true);
    std::this_thread::sleep_for(std::chrono::milliseconds(150));
    Check(!p.Connected(), "no Discord: the game just waits");
    {
        FakeDiscord discord(o.pipe + "3");  // not the first pipe number
        Check(discord.Accept(2000) && discord.Read(op, body, 1000) && op == 0 && json::parse(body)["client_id"] == "1585825260585091137" &&
                  json::parse(body)["v"] == 1, "Discord opened later: found, handshake sent");
        Check(!discord.Read(op, body, 150), "nothing is sent before READY");
        const auto sentAt = Clock::now();  // before the send, so a busy computer cannot fail the gap check
        discord.Write(1, ready);
        Check(discord.Read(op, body, 1000) && op == 1, "the activity follows READY");
        json j = json::parse(body);
        const json act = j["args"]["activity"];
        Check(j["cmd"] == "SET_ACTIVITY" && j["args"]["pid"].get<int>() > 0 && act["details"] == a.details && act["state"] == a.state &&
                  act["timestamps"]["start"] == 1000 && act["assets"]["small_image"] == "biome_azure_coast" && act["assets"]["large_image"] == "elymon_logo",
              "the activity has its text, time and pictures");
        for (int i = 0; i < 20; ++i) {
            a.state = "Level " + std::to_string(4 + i);
            p.Set(a);
        }
        Check(discord.Read(op, body, 1500) && json::parse(body)["args"]["activity"]["state"] == "Level 23" && msSince(sentAt) >= 300,
              "quick changes: one update after the gap, with the newest text");
        Check(!discord.Read(op, body, 600), "the same activity is never sent twice");
        discord.Write(3, "{\"x\":1}");
        Check(discord.Read(op, body, 1000) && op == 4 && body == "{\"x\":1}", "PING is answered with PONG");
        a.details = std::string(127, 'a') + "\xC3\xA9";  // the last character crosses byte 128
        a.state = "x";
        p.Set(a);
        Check(discord.Read(op, body, 1500) && json::parse(body)["args"]["activity"]["details"] == std::string(127, 'a') &&
                  !json::parse(body)["args"]["activity"].contains("state"), "texts stay within Discord's 2 to 128 characters");
        discord.Drop();
        Check(waitFor(p, false), "Discord closed: noticed");
        a.details = "Defeated";
        p.Set(a);
        Check(discord.Accept(2000) && discord.Read(op, body, 1000) && op == 0, "Discord back: a new handshake");
        discord.Write(1, ready);
        Check(discord.Read(op, body, 1500) && json::parse(body)["args"]["activity"]["details"] == "Defeated", "and the current activity again");
        const auto t = Clock::now();
        p.SetEnabled(false);
        Check(msSince(t) < 500 && !p.Connected() && discord.Read(op, body, 500) && json::parse(body)["args"]["activity"].is_null(),
              "switched off: the activity is cleared at once");
        discord.Drop();
        p.SetEnabled(true);
        Check(discord.Accept(2000) && discord.Read(op, body, 1000) && op == 0, "switched on again: connects again");
        // This Discord hangs: it never answers. Leaving the game must not wait for it.
        const auto hang = Clock::now();
        p.SetEnabled(false);
        Check(msSince(hang) < 500, "a hung Discord does not hold up the exit");
    }
    {
        FakeDiscord refuses(o.pipe + "0"), works(o.pipe + "1");
        p.SetEnabled(true);
        Check(refuses.Accept(2000) && refuses.Read(op, body, 1000), "two Discords: the first pipe is tried");
        refuses.Write(2, "{}");
        Check(works.Accept(2000) && works.Read(op, body, 1000) && op == 0, "it refuses: the next one is tried");
        p.SetEnabled(false);
    }
}

void TestSpatialGrid() {
    std::printf("[SpatialGrid]\n");
    SpatialGrid grid;
    grid.Init(1000.0f, 1000.0f, 100.0f);
    grid.Insert(1, {50.0f, 50.0f});
    grid.Insert(2, {950.0f, 950.0f});
    grid.Insert(3, {-20.0f, 2000.0f});  // outside: clamped into an edge cell
    std::vector<int> out;
    grid.Query({0.0f, 0.0f, 120.0f, 120.0f}, out);
    Check(out.size() == 1 && out[0] == 1, "query returns only the nearby id");
    out.clear();
    grid.Query({5000.0f, 5000.0f, 10.0f, 10.0f}, out);
    Check(out.empty(), "query outside the world returns nothing");
}

WorldConfig SmallTestWorld() {
    WorldConfig cfg;  // defaults mirror data/balance.json
    return cfg;
}

void TestWorldGeneration() {
    std::printf("[World]\n");
    const WorldConfig cfg = SmallTestWorld();
    World a;
    World b;
    a.Generate(cfg);
    b.Generate(cfg);

    Check(a.Props().size() == b.Props().size(), "same seed gives the same number of props");
    bool identical = a.Props().size() == b.Props().size();
    for (std::size_t i = 0; identical && i < a.Props().size(); ++i) {
        identical = a.Props()[i].position.x == b.Props()[i].position.x &&
                    a.Props()[i].position.y == b.Props()[i].position.y;
    }
    Check(identical, "same seed gives identical positions");

    const GreenForestConfig& f = cfg.greenForest;
    Check(a.CountOf(PropKind::Tree) >= f.trees.count * 9 / 10, "at least 90% of trees placed");
    Check(a.CountOf(PropKind::Rock) >= f.rocks.count * 9 / 10, "at least 90% of rocks placed");
    Check(a.CountOf(PropKind::Bush) >= f.bushes.count * 9 / 10, "at least 90% of bushes placed");
    std::printf("  trees=%d rocks=%d bushes=%d total=%zu\n", a.CountOf(PropKind::Tree), a.CountOf(PropKind::Rock),
                a.CountOf(PropKind::Bush), a.Props().size());

    // No solid prop overlaps another, every prop is inside the world, spawn is clear.
    std::vector<const WorldProp*> solids;
    bool inside = true;
    bool spawnClear = true;
    for (const WorldProp& p : a.Props()) {
        if (p.position.x < 0.0f || p.position.y < 0.0f || p.position.x > cfg.width || p.position.y > cfg.height) {
            inside = false;
        }
        if (IsSolidPlacement(p.kind)) {
            solids.push_back(&p);
            // Spawn logs are placed inside the clearing on purpose; everything else stays out.
            if (p.kind != PropKind::Log && Distance(p.position, a.SpawnPoint()) < cfg.spawnClearRadius + p.radius - 0.01f) {
                spawnClear = false;
            }
        }
    }
    int overlaps = 0;
    for (std::size_t i = 0; i < solids.size(); ++i) {
        for (std::size_t j = i + 1; j < solids.size(); ++j) {
            const float minDist = solids[i]->radius + solids[j]->radius + cfg.propPadding;
            if (DistanceSq(solids[i]->position, solids[j]->position) < minDist * minDist - 0.01f) ++overlaps;
        }
    }
    Check(inside, "all props are inside the world bounds");
    Check(spawnClear, "the spawn area is free of trees, rocks and bushes");
    int spawnLogs = 0;
    for (const WorldProp& p : a.Props()) {
        if (p.kind == PropKind::Log && Distance(p.position, a.SpawnPoint()) < cfg.spawnClearRadius) ++spawnLogs;
    }
    Check(spawnLogs >= cfg.greenForest.spawnLogs - 1, "logs are waiting near the spawn for bare-hand gathering");
    Check(a.CountOf(PropKind::Log) >= f.logs.count * 9 / 10, "at least 90% of logs placed");
    Check(overlaps == 0, "no tree / rock / bush overlaps another (" + std::to_string(overlaps) + " found)");
}

void TestCollision() {
    std::printf("[Collision]\n");
    const WorldConfig cfg = SmallTestWorld();
    World world;
    world.Generate(cfg);
    CollisionSystem collision;
    const float radius = 34.0f;

    // Push out of a specific tree trunk.
    const WorldProp* tree = nullptr;
    for (const WorldProp& p : world.Props()) {
        if (p.kind == PropKind::Tree) {
            tree = &p;
            break;
        }
    }
    Check(tree != nullptr, "world contains a tree");
    if (tree != nullptr) {
        Vector2 pos{tree->position.x + 3.0f, tree->position.y};
        collision.ResolveCircle(world, pos, radius);
        Check(Distance(pos, tree->position) >= radius + tree->colliderRadius - 0.01f, "player is pushed out of a trunk");
    }

    // Boundary clamp.
    Vector2 edge{-500.0f, cfg.height + 500.0f};
    collision.ResolveCircle(world, edge, radius);
    Check(edge.x >= radius && edge.y <= cfg.height - radius, "player is kept inside the world boundary");

    // Simulated walking: random directions for many frames, never inside a collider.
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> angle(0.0f, kTau);
    Vector2 pos = world.SpawnPoint();
    Vector2 dir = FromAngle(angle(rng));
    float worstPenetration = 0.0f;
    for (int frame = 0; frame < 60 * 120; ++frame) {
        if (frame % 45 == 0) dir = FromAngle(angle(rng));
        pos = Add(pos, Scale(dir, 280.0f / 60.0f));
        collision.ResolveCircle(world, pos, radius);
        std::vector<int> near;
        world.QueryColliders(pos, radius, near);
        for (int id : near) {
            const WorldProp& p = world.Props()[static_cast<std::size_t>(id)];
            const float pen = radius + p.colliderRadius - Distance(pos, p.position);
            worstPenetration = std::max(worstPenetration, pen);
        }
    }
    std::printf("  worst penetration over 2 simulated minutes: %.3f units\n", worstPenetration);
    Check(worstPenetration < 1.0f, "walking never sinks into trees or rocks");
}

void TestConfigValidation() {
    std::printf("[Config]\n");
    GameConfig cfg;
    cfg.player.moveSpeed = -50.0f;
    cfg.world.greenForest.trees.count = -3;
    cfg.world.greenForest.rocks.maxRadius = 1.0f;
    ValidateGameConfig(cfg);
    Check(cfg.player.moveSpeed >= 0.0f, "negative speed is clamped");
    Check(cfg.world.greenForest.trees.count == 0, "negative count is clamped");
    Check(cfg.world.greenForest.rocks.maxRadius >= cfg.world.greenForest.rocks.minRadius, "radius range is ordered");
}


// ---------------------------------------------------------------------------
// Phase 2
// ---------------------------------------------------------------------------
void TestExperience() {
    std::printf("[Experience]\n");
    const ProgressionConfig prog;
    Check(ExpRequiredForLevel(prog, 1) == 100, "Level 1 needs 100 EXP");
    Check(ExpRequiredForLevel(prog, 2) == 283, "Level 2 needs round(100*2^1.5) = 283 EXP");
    Check(ExpRequiredForLevel(prog, 10) == 3162, "Level 10 needs 3162 EXP");

    Player p;
    p.Reset(PlayerConfig{}, prog, {0.0f, 0.0f});
    Check(p.Level() == 1 && p.Experience() == 0 && p.Items().Count(ItemId::Wood) == 0, "starts at Level 1 with empty hands");
    const float hp1 = p.MaxHp();
    Check(p.AddExperience(99) == 0 && p.Level() == 1, "99 EXP is not enough");
    Check(p.AddExperience(1) == 1 && p.Level() == 2 && p.Experience() == 0, "100 EXP reaches Level 2");
    Check(p.MaxHp() > hp1 && p.Defense() > prog.baseDefense && p.AttackBonus() > prog.baseAttack,
          "levelling raises HP, Defense and Attack");
    Check(p.Hp() == p.MaxHp(), "a full-health player stays at full health after levelling");
    const int gained = p.AddExperience(50000000);
    Check(p.Level() == 50 && gained == 48 && p.Experience() == 0 && p.IsMaxLevel(), "levels stop at the cap of 50");
    Check(p.AddExperience(1000) == 0 && p.Level() == 50, "no EXP gain past the cap");
}

void TestEquipment() {
    std::printf("[Equipment]\n");
    EquipmentSystem eq;
    eq.Init(EquipmentConfig::Defaults());
    Check(eq.TierIndexForLevel(1) == 0 && eq.TierIndexForLevel(9) == 0, "Levels 1-9: Wooden");
    Check(eq.TierIndexForLevel(10) == 1 && eq.TierIndexForLevel(19) == 1, "Levels 10-19: Stone");
    Check(eq.TierIndexForLevel(20) == 2 && eq.TierIndexForLevel(29) == 2, "Levels 20-29: Iron");
    Check(eq.TierIndexForLevel(30) == 3 && eq.TierIndexForLevel(49) == 3, "Levels 30-49: Golden");
    Check(eq.TierIndexForLevel(50) == 4, "Level 50: Diamond");

    Check(eq.Owns(ToolKind::Hands) && !eq.HasAnyCraftedTool(), "only bare hands at the start");
    Check(!eq.Select(ToolKind::Axe) && eq.Selected() == ToolKind::Hands, "cannot equip a tool that was not crafted");
    Check(!eq.Owns(ToolKind::Sword), "reaching a level never grants a free tool");

    Inventory inv;
    inv.Set(ItemId::Wood, 29);
    Check(eq.Craft(ToolKind::Axe, inv) == CraftResult::NotEnoughWood && inv.Count(ItemId::Wood) == 29, "29 Wood cannot craft an Axe");
    inv.Set(ItemId::Wood, 30);
    Check(eq.Craft(ToolKind::Axe, inv) == CraftResult::Crafted && inv.Count(ItemId::Wood) == 0, "30 Wood crafts a Wooden Axe");
    Check(eq.Owns(ToolKind::Axe) && eq.Selected() == ToolKind::Axe, "the crafted Axe is equipped");
    inv.Set(ItemId::Wood, 100);
    Check(eq.Craft(ToolKind::Axe, inv) == CraftResult::AlreadyOwned && inv.Count(ItemId::Wood) == 100, "no duplicate crafting");
    Check(eq.Craft(ToolKind::Hands, inv) == CraftResult::NotCraftable, "bare hands are not craftable");
    Check(eq.Craft(ToolKind::Sword, inv) == CraftResult::Crafted && inv.Count(ItemId::Wood) == 80, "Sword costs 20 Wood");
    Check(eq.Craft(ToolKind::Pickaxe, inv) == CraftResult::Crafted && inv.Count(ItemId::Wood) == 55, "Pickaxe costs 25 Wood");

    Check(eq.ToolName(ToolKind::Axe, 25) == "Iron Axe", "Axe becomes an Iron Axe at Level 25");
    Check(static_cast<int>(eq.Stats(ToolKind::Axe, 25).woodGathering) == 8, "Iron Axe gathers 8 Wood");
    Check(static_cast<int>(eq.Stats(ToolKind::Sword, 50).damage) == 100, "Diamond Sword deals 100");
    Check(static_cast<int>(eq.Stats(ToolKind::Pickaxe, 1).stoneGathering) == 2, "Wooden Pickaxe gathers 2 Stone");
    const ToolStats hands = eq.Stats(ToolKind::Hands, 50);
    Check(static_cast<int>(hands.damage) == 5 && static_cast<int>(hands.woodGathering) == 1 &&
              static_cast<int>(hands.stoneGathering) == 0,
          "bare hands: 5 damage, 1 Wood, no Stone");
}

const WorldProp* FindProp(const World& w, PropKind kind) {
    for (const WorldProp& p : w.Props()) {
        if (p.kind == kind) return &p;
    }
    return nullptr;
}

void TestGathering() {
    std::printf("[Gathering]\n");
    World world;
    world.Generate(WorldConfig{});
    ResourcesConfig rc;
    ResourceSystem res;
    res.Init(world, rc);
    const int resourceProps = static_cast<int>(std::count_if(world.Props().begin(), world.Props().end(), IsResourceProp));
    Check(static_cast<int>(res.Nodes().size()) == resourceProps &&
              resourceProps > world.CountOf(PropKind::Tree) + world.CountOf(PropKind::Log) + world.CountOf(PropKind::Rock),
          "every tree, log and rock is a resource node (biome trees / rocks too, R3)");

    EquipmentSystem eq;
    eq.Init(EquipmentConfig::Defaults());
    const ToolStats hands = eq.Stats(ToolKind::Hands, 1);
    const ToolStats pick = eq.Stats(ToolKind::Pickaxe, 1);

    // Rock + bare hands: no stone, durability untouched.
    const WorldProp* bush = FindProp(world, PropKind::BerryBush);
    const int bushNode = bush ? res.FindTarget(world, bush->position, 10.f) : -1;
    Check(bushNode >= 0 && res.Gather(world, bushNode, hands, bush->position).kind == PropKind::BerryBush,
          "a Verdant berry bush can be harvested with bare hands");
    const WorldProp* rock = FindProp(world, PropKind::Rock);
    const int rockId = static_cast<int>(rock - world.Props().data());
    const int rockNode = res.FindTarget(world, rock->position, 10.0f);
    Check(rockNode >= 0, "a rock can be targeted");
    GatherResult r = res.Gather(world, rockNode, hands, rock->position);
    Check(r.needsBetterTool && r.amount == 0 && res.NodeForProp(rockId)->durability == rc.rock.maxDurability,
          "bare hands cannot mine stone");
    r = res.Gather(world, rockNode, pick, rock->position);
    Check(r.amount == 2 && r.type == ResourceType::Stone && r.experience == 10, "Wooden Pickaxe: +2 Stone, +10 EXP");

    // Log: hit until used up, then it disappears and comes back later.
    const WorldProp* log = FindProp(world, PropKind::Log);
    const int logId = static_cast<int>(log - world.Props().data());
    const int logNode = res.FindTarget(world, log->position, 10.0f);
    int wood = 0;
    int gold = 0;
    for (int i = 0; i < rc.log.maxDurability; ++i) {
        const GatherResult g = res.Gather(world, logNode, hands, log->position);
        wood += g.amount;
        gold += g.gold;
    }
    Check(wood == rc.log.maxDurability && gold == rc.log.goldOnDeplete, "a log gives Wood each hit and Gold when used up");
    Check(!world.Props()[static_cast<std::size_t>(logId)].active && res.NodeForProp(logId)->depleted,
          "a used-up log disappears");
    CollisionSystem col;
    Check(!col.Overlaps(world, log->position, 10.0f), "a used-up log no longer blocks movement");
    Check(res.FindTarget(world, log->position, 10.0f) != logNode, "a used-up log cannot be hit");

    // Standing on the spot delays the respawn.
    res.Update(rc.log.respawnSeconds + 1.0f, world, log->position, 34.0f);
    Check(!world.Props()[static_cast<std::size_t>(logId)].active, "no respawn on top of the player");
    res.Update(1.0f, world, {log->position.x + 2000.0f, log->position.y}, 34.0f);
    Check(world.Props()[static_cast<std::size_t>(logId)].active &&
              res.NodeForProp(logId)->durability == rc.log.maxDurability,
          "the log respawns at full durability once the spot is clear");
}

void TestSessionLoop() {
    std::printf("[Session]\n");
    GameConfig cfg;
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), nullptr, world, nullptr);

    // Stand next to a spawn log, face it and hold the mouse button.
    const WorldProp* log = nullptr;
    for (const WorldProp& p : world.Props()) {
        if (p.kind == PropKind::Log && Distance(p.position, world.SpawnPoint()) < cfg.world.spawnClearRadius) {
            log = &p;
            break;
        }
    }
    Check(log != nullptr, "a spawn log exists");
    if (log == nullptr) return;
    const Vector2 dir = Normalize(Sub(world.SpawnPoint(), log->position));
    session.GetPlayer().SetPosition(Add(log->position, Scale(dir, log->colliderRadius + session.GetPlayer().Radius() + 4.0f)));

    GameSession::FrameInput in;
    in.aimWorld = log->position;
    in.useHeld = true;
    for (int frame = 0; frame < 60 * 4; ++frame) session.Update(1.0f / 60.0f, in, world);

    const Inventory& items = session.GetPlayer().Items();
    Check(items.Count(ItemId::Wood) == cfg.resources.log.maxDurability, "punching a log for 4 s collects all of its Wood (" +
                                                             std::to_string(items.Count(ItemId::Wood)) + ")");
    Check(items.gold == cfg.resources.log.goldOnDeplete, "using up the log pays Gold");
    Check(session.GetPlayer().Experience() == items.Count(ItemId::Wood) * 3, "Wood gives 3 EXP each");
    Check(!log->active, "the log is gone after it was used up");

    // Crafting through the session.
    session.GetPlayer().Items().Set(ItemId::Wood, 30);
    Check(session.Craft(ToolKind::Axe) == CraftResult::Crafted && session.Equipment().Selected() == ToolKind::Axe,
          "crafting from the session equips the new Axe");
    in.useHeld = false;
    in.selectItem = static_cast<int>(HeldItem::Pickaxe);
    session.Update(1.0f / 60.0f, in, world);
    Check(session.Equipment().Selected() == ToolKind::Axe && !session.Notifications().Items().empty(),
          "selecting an uncrafted Pickaxe keeps the Axe and shows a hint");

    session.StartNewRun(world);
    Check(log->active && session.GetPlayer().Items().Count(ItemId::Wood) == 0 && !session.Equipment().HasAnyCraftedTool(),
          "a new run restores the forest and starts with bare hands");
}

void TestEquipmentConfigValidation() {
    std::printf("[EquipmentConfig]\n");
    EquipmentConfig cfg = EquipmentConfig::Defaults();
    cfg.tiers[2].minLevel = 5;  // lower than the previous tier
    cfg.tools[0].swingsPerSecond = -3.0f;
    cfg.tools[1].woodGathering[0] = -4.0f;
    ValidateEquipmentConfig(cfg);
    Check(cfg.tiers[2].minLevel >= cfg.tiers[1].minLevel, "tier thresholds never go down");
    Check(cfg.tools[0].swingsPerSecond > 0.0f, "swing rate stays positive");
    Check(cfg.tools[1].woodGathering[0] >= 0.0f, "gathering is never negative");
}

// ---------------------------------------------------------------------------
// Phase 2.1 / Phase 3
// ---------------------------------------------------------------------------

constexpr float kStep = 1.0f / 60.0f;

void Run(GameSession& session, World& world, GameSession::FrameInput in, float seconds) {
    in.usePressed = false;
    in.commandPressed = false;
    in.recallPressed = false;
    in.selectItem = -1;
    in.skillPressed = {};
    in.skillReleased = {};
    for (float t = 0.0f; t < seconds; t += kStep) session.Update(kStep, in, world);
}

void Tap(GameSession& session, World& world, GameSession::FrameInput in) { session.Update(kStep, in, world); }

const Unit* FindUnit(const GameSession& session, UnitKind kind) {
    for (const Unit& u : session.Units().Units()) {
        if (u.kind == kind && u.alive) return &u;
    }
    return nullptr;
}

void TestDataFiles(PetDatabase& db) {
    std::printf("[Data files]\n");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg), "balance.json loads");
    std::string itemError;
    Check(LoadItemTable(Paths::Data("items.json"), &itemError), "items.json loads " + itemError);
    Check(std::fabs(cfg.items.appleDropChance - 0.2f) < 1e-4f && cfg.items.appleHeal == 15 && cfg.items.appleMaxStack == 999,
          "Apple: 20% drop, heals 15, stacks to 999");
    Check(std::fabs(cfg.items.appleCooldown - 1.0f) < 1e-4f && std::fabs(cfg.items.feederCooldown - 1.5f) < 1e-4f,
          "Apple 1 s / Feeder 1.5 s cooldowns");
    Check(cfg.items.feedHeal == 15 && cfg.items.feedExp == 40, "feeding gives +15 HP and +40 EXP (owner: faster pacing)");
    const std::vector<int> expected{1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 30, 33, 36, 40, 45, 50};
    Check(cfg.pets.skillPointLevels == expected, "18 Skill Point levels from Design Update 1");
    Check(cfg.pets.MaxRank(static_cast<int>(SkillSlot::Q)) == 5 && cfg.pets.MaxRank(static_cast<int>(SkillSlot::R)) == 3, "max ranks Q 5 / R 3");
    Check(cfg.pets.maxLevel == 50 && cfg.pets.mythicalLevel == 40 && std::fabs(cfg.pets.respawnSeconds - 75.0f) < 1e-4f,
          "pet level cap 50, Mythical at 40, 75 s knock-out");
    EquipmentConfig eq = EquipmentConfig::Defaults();
    Check(LoadEquipmentConfig(Paths::Data("equipment.json"), eq), "equipment.json loads");

    Check(db.Load(Paths::Data("pets.json"), Paths::Data("skills.json")), "pets.json + skills.json load");
    Check(db.Errors().empty(), "pet data has no errors" + (db.Errors().empty() ? std::string() : ": " + db.Errors()[0]));
    Check(db.Starters().size() == 6, "six starter pets");
    const char* ids[6] = {"red_fox", "snowy_owl", "otter", "pangolin", "cheetah", "cobra"};
    const Element elements[6] = {Element::Fire, Element::Ice, Element::Water, Element::Earth, Element::Lightning, Element::Poison};
    for (int i = 0; i < 6; ++i) {
        const PetData* p = db.Pet(ids[i]);
        Check(p != nullptr && p->element == elements[i], std::string(ids[i]) + " exists with the right element");
        if (p == nullptr) continue;
        const bool hasUltimate = true; // All six starters now have approved Base ultimates.
        Check(db.Skill(p->basicAttack) && db.Skill(p->passive) && db.Skill(p->skills[0]) && db.Skill(p->skills[1]) &&
                  db.Skill(p->skills[2]) && (hasUltimate ? db.Skill(p->skills[3]) != nullptr : p->skills[3].empty()),
              std::string(ids[i]) + ": basic, passive, Q, E, F exist" + (hasUltimate ? " and R" : ", R not yet"));
    }
    if (const SkillData* fireball = db.Skill("fireball")) {
        Check(fireball->RankCount() == 5 && fireball->Get("damage", 0) == 30.0f && fireball->Get("damage", 4) == 70.0f,
              "Fireball damage 30 -> 70 over five ranks");
        Check(fireball->Get("cooldown", 0) == 6.0f && fireball->Get("cooldown", 4) == 4.0f, "Fireball cooldown 6 s -> 4 s");
    } else {
        Check(false, "fireball exists");
    }
}

void TestPetProgression(const PetDatabase& db) {
    std::printf("[Pet stats and Skill Points]\n");
    const PetData* fox = db.Pet("red_fox");
    if (fox == nullptr) return Check(false, "red fox data");
    PetRulesConfig rules;
    Pet pet;
    pet.Init(fox, rules, 1);
    Check(std::fabs(pet.MaxHp() - fox->base.hp) < 0.01f && pet.Hp() == pet.MaxHp(), "Level 1 uses the base stats");
    Check(pet.ExperienceToNextLevel() == 100, "Level 1 -> 2 needs 100 EXP");
    pet.SetLevel(40);
    Check(std::fabs(pet.MaxHp() - fox->mythical.hp) < 0.01f && std::fabs(pet.Attack() - fox->mythical.atk) < 0.01f,
          "Level 40 reaches the Mythical stats");
    pet.SetLevel(50);
    Check(std::fabs(pet.MaxHp() - fox->mythical.hp * 1.25f) < 0.05f, "Level 50 adds +25% HP");
    Check(std::fabs(pet.MoveSpeed() - fox->mythical.moveSpeed) < 0.01f, "move speed stops growing after 40");

    pet.Init(fox, rules, 1);
    Check(pet.SkillPointsEarned() == 1 && pet.AvailableSkillPoints() == 1, "1 Skill Point at Level 1");
    Check(pet.SkillRank(SkillSlot::Q) == 0, "no automatic allocation");
    Check(pet.CanUpgrade(SkillSlot::E) == UpgradeBlock::LevelTooLow, "E needs Level 5");
    Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "Inferno (R) needs Level 10");
    Check(pet.Upgrade(SkillSlot::Q) && pet.SkillRank(SkillSlot::Q) == 1 && pet.AvailableSkillPoints() == 0, "Q learned");
    Check(pet.CanUpgrade(SkillSlot::Q) != UpgradeBlock::None && pet.CanUpgrade(SkillSlot::E) != UpgradeBlock::None,
          "nothing else can be ranked at Level 1");
    pet.SetLevel(5);
    Check(pet.SkillPointsEarned() == 3 && pet.AvailableSkillPoints() == 2, "Levels 1, 3, 5 give 3 points");
    Check(pet.CanUpgrade(SkillSlot::Q) == UpgradeBlock::LevelTooLow && pet.NextRankLevel(SkillSlot::Q) == 10,
          "Q rank 2 needs Level 10");
    Check(pet.CanUpgrade(SkillSlot::F) == UpgradeBlock::LevelTooLow, "F needs Level 10");
    Check(pet.Upgrade(SkillSlot::E), "E learned at Level 5");
    pet.StartCooldown(SkillSlot::Q, 5.0f);
    pet.SetLevel(10);
    Check(pet.Upgrade(SkillSlot::Q) && pet.SkillRank(SkillSlot::Q) == 2, "Q rank 2 at Level 10");
    Check(std::fabs(pet.CooldownRemaining(SkillSlot::Q) - 5.0f) < 1e-4f, "ranking up never resets a cooldown");
    pet.SetLevel(50);
    while (pet.Upgrade(SkillSlot::Q) || pet.Upgrade(SkillSlot::E) || pet.Upgrade(SkillSlot::F)) {
    }
    Check(pet.SkillRank(SkillSlot::Q) == 5 && pet.SkillRank(SkillSlot::E) == 5 && pet.SkillRank(SkillSlot::F) == 5,
          "Level 50 can max Q, E and F");
    Check(pet.SkillPointsEarned() == 18 && pet.AvailableSkillPoints() == 3, "18 points total, 3 kept for R");
    Check(pet.CanUpgrade(SkillSlot::Q) == UpgradeBlock::MaxRank, "rank 5 is the cap");

    // Ultimate (owner decision, Phase 3.5H-D): ranks at Lv 10 / 25 / 40, no Mythical evolution needed.
    PetData withUlt = *fox;
    withUlt.skills[3] = "fireball";  // any real skill id stands in for an Ultimate here
    Check(rules.rankLevels[3] == std::vector<int>({10, 25, 40}), "R ranks unlock at Levels 10, 25 and 40");
    Pet ult;
    ult.Init(&withUlt, rules, 9);
    Check(ult.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "R needs Level 10");
    ult.SetLevel(10);
    Check(ult.Stage() != EvolutionStage::Mythical && ult.CanUpgrade(SkillSlot::R) == UpgradeBlock::None,
          "Base form learns R at Level 10 (no Mythical needed)");
    Check(ult.Upgrade(SkillSlot::R) && ult.SkillRank(SkillSlot::R) == 1, "R rank 1 learned");
    ult.SetLevel(24);
    Check(ult.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow && ult.NextRankLevel(SkillSlot::R) == 25,
          "R rank 2 needs Level 25");
    ult.SetLevel(40);
    Check(ult.Upgrade(SkillSlot::R) && ult.Upgrade(SkillSlot::R) && ult.SkillRank(SkillSlot::R) == 3,
          "R rank 3 at Level 40 without evolving");
    Check(ult.CanUpgrade(SkillSlot::R) == UpgradeBlock::MaxRank, "R caps at rank 3");
}

void TestStatusEffects() {
    std::printf("[Status effects]\n");
    StatusEffects s;
    s.Apply(StatusType::Freeze, 5.0f, 1.0f);
    Check(s.Find(StatusType::Freeze) && s.Find(StatusType::Freeze)->remaining <= 3.0f + 1e-4f, "Freeze lasts at most 3 s");
    Check(!s.CanMove() && !s.CanAct(), "frozen units cannot move or act");
    StatusEffects boss;
    boss.Apply(StatusType::Shock, 2.0f, 1.0f, 0.0f, 1, true);
    Check(boss.Find(StatusType::Shock) && std::fabs(boss.Find(StatusType::Shock)->remaining - 0.6f) < 1e-3f,
          "bosses take 70% shorter hard CC");
    StatusEffects slow;
    slow.Apply(StatusType::Chill, 30.0f, 0.95f);
    Check(std::fabs(slow.MoveMultiplier() - 0.2f) < 1e-3f, "slows are capped at 80%");
    Check(slow.Find(StatusType::Chill)->remaining <= 10.0f + 1e-4f, "no status lasts more than 10 s");
    StatusEffects poison;
    for (int i = 0; i < 5; ++i) poison.Apply(StatusType::Poison, 4.0f, 2.0f, 0.0f, 3);
    Check(poison.Find(StatusType::Poison)->stacks == 3, "Poison stacks up to its limit");
    const StatusTick a = poison.Update(0.25f);
    const StatusTick b = poison.Update(0.25f);
    Check(!a.ready && b.ready && b.damage > 0.0f, "damage over time ticks every 0.5 s");
    StatusEffects shield;
    shield.Apply(StatusType::Shield, 4.0f, 30.0f);
    Check(std::fabs(shield.AbsorbDamage(50.0f) - 20.0f) < 1e-3f && !shield.Has(StatusType::Shield),
          "a shield absorbs damage and breaks");

    // Petrify (Phase 3.5H-D): its own hard CC, not a re-skinned Shock.
    StatusEffects stone;
    stone.Apply(StatusType::Petrify, 5.0f, 1.0f);
    Check(stone.Has(StatusType::Petrify) && !stone.Has(StatusType::Shock), "Petrify is its own status");
    Check(stone.Find(StatusType::Petrify)->remaining <= 3.0f + 1e-4f, "Petrify lasts at most 3 s on normal targets");
    Check(!stone.CanMove() && !stone.CanAct() && !stone.CanCast(), "petrified units cannot move, act or cast");
    Check(IsHardCrowdControl(StatusType::Petrify) && IsDebuff(StatusType::Petrify), "Petrify counts as hard CC");
    StatusEffects stoneBoss;
    stoneBoss.Apply(StatusType::Petrify, 2.0f, 1.0f, 0.0f, 1, true);
    Check(std::fabs(stoneBoss.Find(StatusType::Petrify)->remaining - 0.6f) < 1e-3f, "bosses are petrified 70% shorter");
    stone.Update(3.1f);
    Check(!stone.Has(StatusType::Petrify) && stone.CanMove(), "Petrify wears off");
}

void TestItemsAndPet(const PetDatabase& db) {
    std::printf("[Apple, Apple Crossbow and pet commands]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox", "Tester");
    Check(session.HasPet() && session.ActivePet().Level() == 1, "the chosen starter joins at Level 1");
    Check(session.GetPlayer().Name() == "Tester", "the typed name is used");
    Check(session.Equipment().OwnsItem(HeldItem::Feeder) && session.GetPlayer().Items().Count(ItemId::Apple) == 0,
          "free Apple Crossbow, no Apples at the start");
    Check(FindUnit(session, UnitKind::TrainingDummy) && FindUnit(session, UnitKind::MovingTarget) &&
              FindUnit(session, UnitKind::SparringDummy),
          "Pet Test has every kind of practice target");

    GameSession::FrameInput in;
    in.aimWorld = Add(session.GetPlayer().Position(), {100.0f, 0.0f});
    Run(session, world, in, 0.5f);

    // Apple
    Inventory& items = session.GetPlayer().Items();
    items.Set(ItemId::Apple, 3);
    in.selectItem = static_cast<int>(HeldItem::Apple);
    Tap(session, world, in);
    in.selectItem = -1;
    Check(session.Equipment().SelectedItem() == HeldItem::Apple, "key 5 selects the Apple");
    in.usePressed = true;
    Tap(session, world, in);
    Check(items.Count(ItemId::Apple) == 3, "no Apple is eaten at full health");
    session.GetPlayer().TakeDamage(40.0f);
    const float hpBefore = session.GetPlayer().Hp();
    Run(session, world, in, 1.1f);
    Tap(session, world, in);
    Check(items.Count(ItemId::Apple) == 2 && std::fabs(session.GetPlayer().Hp() - std::min(session.GetPlayer().MaxHp(), hpBefore + 15.0f)) < 1.0f,
          "eating an Apple heals 15 HP");
    Tap(session, world, in);
    Check(items.Count(ItemId::Apple) == 2, "the Apple has a 1 s cooldown");
    in.usePressed = false;

    // Feeder
    in.selectItem = static_cast<int>(HeldItem::Feeder);
    Tap(session, world, in);
    in.selectItem = -1;
    Pet& pet = session.ActivePet();
    Check(pet.Hp() == pet.MaxHp(), "the pet is at full health");
    in.usePressed = true;
    Tap(session, world, in);
    in.usePressed = false;
    Check(items.Count(ItemId::Apple) == 1 && !session.Combat().Projectiles().empty(), "the Feeder shoots an Apple");
    Run(session, world, in, 1.0f);
    Check(pet.Experience() == 40, "feeding gives 40 EXP even at full health");
    pet.KnockOut(75.0f);
    Run(session, world, in, 1.6f);
    in.usePressed = true;
    Tap(session, world, in);
    in.usePressed = false;
    Check(items.Count(ItemId::Apple) == 1, "no Apple is used without a pet to feed");
    pet.Revive();
    session.GetPlayer().Items().Set(ItemId::Apple, 0);

    // Commands: attack a dummy, recall, move.
    const Unit* dummy = FindUnit(session, UnitKind::TrainingDummy);
    session.GetPlayer().SetPosition(Add(dummy->position, {-260.0f, 0.0f}));
    pet.position = Add(dummy->position, {-200.0f, 40.0f});
    Run(session, world, in, 0.2f);
    in.aimWorld = dummy->position;
    in.commandPressed = true;
    Tap(session, world, in);
    in.commandPressed = false;
    Check(pet.state == PetState::AttackTarget && pet.targetUnit == dummy->id, "right-click on a target attacks it");
    const float dummyHp = dummy->hp;
    Run(session, world, in, 3.0f);
    Check(dummy->hp < dummyHp || dummy->lastDps > 0.0f, "basic attacks hurt the target");
    in.recallPressed = true;
    Tap(session, world, in);
    in.recallPressed = false;
    Check(pet.targetUnit < 0 && (pet.state == PetState::Return || pet.state == PetState::Follow), "Space recalls the pet");
    const Vector2 spot = Add(session.GetPlayer().Position(), {0.0f, 220.0f});
    in.aimWorld = spot;
    in.commandPressed = true;
    Tap(session, world, in);
    in.commandPressed = false;
    Check(pet.state == PetState::MoveToPosition, "right-click on the ground moves the pet");
    Run(session, world, in, 2.5f);
    Check(Distance(pet.position, spot) < 60.0f, "the pet reaches the spot and holds there");

    // Skills: E not learned, Ctrl+Q learns Q, indicator then release casts.
    in.aimWorld = dummy->position;
    in.skillPressed[1] = true;
    Tap(session, world, in);
    in.skillPressed[1] = false;
    Check(!session.IsAiming() && pet.CooldownRemaining(SkillSlot::E) == 0.0f, "an unlearned skill does not cast");
    in.ctrlDown = true;
    in.skillPressed[0] = true;
    Tap(session, world, in);
    in.ctrlDown = false;
    Check(pet.SkillRank(SkillSlot::Q) == 1 && !session.IsAiming(), "Ctrl+Q spends the Skill Point");
    Tap(session, world, in);  // Q is still held from the Ctrl press: no aiming starts
    in.skillPressed[0] = false;
    pet.position = Add(dummy->position, {-220.0f, 0.0f});
    in.castMode = CastMode::Indicator;
    in.skillPressed[0] = true;
    Tap(session, world, in);
    in.skillPressed[0] = false;
    Check(session.IsAiming() && session.AimingSlot() == 0, "Q shows the indicator while held");
    in.skillReleased[0] = true;
    Tap(session, world, in);
    in.skillReleased[0] = false;
    Check(!session.IsAiming(), "releasing Q ends the indicator");
    Run(session, world, in, 0.4f);
    Check(pet.CooldownRemaining(SkillSlot::Q) > 0.0f, "Fireball was cast and went on cooldown");

    // Apple drop: chop a standing tree with an Axe.
    session.GetPlayer().Items().Set(ItemId::Wood, 30);
    session.Craft(ToolKind::Axe);
    const WorldProp* tree = nullptr;
    for (const WorldProp& p : world.Props()) {
        if (p.kind == PropKind::Tree && Distance(p.position, world.SpawnPoint()) < 1500.0f) {
            tree = &p;
            break;
        }
    }
    if (tree != nullptr) {
        const Vector2 dir = Normalize(Sub(world.SpawnPoint(), tree->position));
        session.GetPlayer().SetPosition(
            Add(tree->position, Scale(dir, tree->colliderRadius + session.GetPlayer().Radius() + 4.0f)));
        GameSession::FrameInput chop;
        chop.aimWorld = tree->position;
        chop.useHeld = true;
        const int woodBefore = session.GetPlayer().Items().Count(ItemId::Wood);
        Run(session, world, chop, 25.0f);
        const int hits = (session.GetPlayer().Items().Count(ItemId::Wood) - woodBefore);
        Check(session.GetPlayer().Items().Count(ItemId::Apple) > 0 && session.GetPlayer().Items().Count(ItemId::Apple) < hits,
              "trees sometimes drop Apples (" + std::to_string(session.GetPlayer().Items().Count(ItemId::Apple)) + ")");
    } else {
        Check(false, "a tree near the spawn");
    }
}

void TestEverySkillCasts(const PetDatabase& db) {
    std::printf("[Every starter skill casts]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    for (const PetData* data : db.Starters()) {
        session.StartNewRun(world, data->id);
        session.DevAddPetLevels(9);
        Pet& pet = session.ActivePet();
        Check(pet.Level() == 10 && pet.AvailableSkillPoints() == 5, data->name + " Level 10 has 5 Skill Points");
        pet.Upgrade(SkillSlot::Q);
        pet.Upgrade(SkillSlot::E);
        pet.Upgrade(SkillSlot::F);
        const Unit* dummy = FindUnit(session, UnitKind::TrainingDummy);
        session.GetPlayer().SetPosition(Add(dummy->position, {-160.0f, 30.0f}));
        pet.position = Add(dummy->position, {-130.0f, 0.0f});
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        in.aimWorld = dummy->position;
        Run(session, world, in, 0.1f);
        for (int s = 0; s < 3; ++s) {
            in.skillPressed[static_cast<std::size_t>(s)] = true;
            Tap(session, world, in);
            in.skillPressed[static_cast<std::size_t>(s)] = false;
            Run(session, world, in, 0.6f);
            Check(pet.CooldownRemaining(static_cast<SkillSlot>(s)) > 0.0f,
                  data->name + " casts " + db.Skill(data->skills[static_cast<std::size_t>(s)])->name);
            pet.position = Add(dummy->position, {-130.0f, 0.0f});
        }
        Run(session, world, in, 2.0f);
        float damage = 0.0f;
        for (const Unit& u : session.Units().Units()) damage += u.maxHp - u.hp;
        bool anyDefeated = false;
        for (const Unit& u : session.Units().Units()) anyDefeated = anyDefeated || !u.alive;
        Check(damage > 0.0f || anyDefeated, data->name + "'s kit damages the training targets");
    }
}

void TestUltimateCharge(const PetDatabase& db) {
    std::printf("[Ultimate charge (Red Fox Inferno)]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    session.DevAddPetLevels(9);  // Level 10
    Pet& pet = session.ActivePet();
    Check(pet.Upgrade(SkillSlot::R) && pet.SkillRank(SkillSlot::R) == 1, "Base-form Red Fox learns Inferno at Level 10");
    pet.Upgrade(SkillSlot::Q);
    const Unit* dummy = FindUnit(session, UnitKind::TrainingDummy);
    const int dummyId = dummy->id;
    auto hpOf = [&]() {
        for (const Unit& u : session.Units().Units()) {
            if (u.id == dummyId) return u.hp;
        }
        return 0.0f;
    };
    auto place = [&]() {
        session.GetPlayer().SetPosition(Add(dummy->position, {-170.0f, 40.0f}));
        pet.position = Add(dummy->position, {-120.0f, 0.0f});
    };
    GameSession::FrameInput in;
    in.castMode = CastMode::Instant;
    in.aimWorld = dummy->position;
    place();
    Run(session, world, in, 0.05f);
    place();
    const float hp0 = hpOf();

    // Charge, then fire.
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    Check(pet.Charging() && pet.CooldownRemaining(SkillSlot::R) > 40.0f, "R starts a charge and its cooldown at once");
    in.skillPressed[0] = true;
    Tap(session, world, in);
    in.skillPressed[0] = false;
    Check(pet.CooldownRemaining(SkillSlot::Q) <= 0.0f, "other skills are refused while charging");
    Run(session, world, in, 0.2f);
    Check(pet.Charging() && std::fabs(hpOf() - hp0) < 0.01f, "no damage before the charge completes (0.35 s)");
    Run(session, world, in, 0.25f);
    Check(!pet.Charging(), "Inferno launches after the charge");
    Run(session, world, in, 0.3f);
    Check(hpOf() < hp0, "Inferno projectile impacts after flight and damages the target");
    bool burning = false;
    for (const Unit& u : session.Units().Units()) {
        if (u.id == dummyId) burning = u.status.Has(StatusType::Inferno);
    }
    bool ring = false;
    for (const GroundZone& z : session.Combat().Zones()) ring = ring || z.visual == 4;
    Check(burning && ring, "targets get Inferno and the ground keeps burning");

    // Hard CC cancels: no effect, 2 s cooldown.
    Run(session, world, in, 7.5f);
    pet.StartCooldown(SkillSlot::R, 0.0f);
    place();
    const float hp1 = hpOf();
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    pet.status.Apply(StatusType::Freeze, 1.0f, 1.0f);
    Run(session, world, in, 0.05f);
    Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R) <= kChargeCancelCooldown + 1e-3f &&
              pet.CooldownRemaining(SkillSlot::R) > 1.5f,
          "Freeze cancels the charge with a 2 s cooldown");
    Run(session, world, in, 0.5f);
    Check(hpOf() >= hp1 - 40.0f, "a cancelled Inferno does not erupt");  // only the old burning ground may tick

    // Knock-out cancels with no cooldown.
    pet.status.Clear();
    Run(session, world, in, 1.0f);
    pet.StartCooldown(SkillSlot::R, 0.0f);
    place();
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    pet.KnockOut(5.0f);
    Run(session, world, in, 0.05f);
    Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R) <= 0.0f, "a knock-out cancels the charge, cooldown reset");
}

void TestCobraUltimate(const PetDatabase& db) {
    std::printf("[Cobra Ultimate (Petrifying Venom) and Petrify]\n");
    const SkillData* ult = db.Skill("petrifying_venom");
    Check(ult != nullptr && ult->slot == "R" && ult->behavior == SkillBehavior::Cone && ult->RankCount() == 3,
          "Petrifying Venom is a 3-rank cone Ultimate");
    if (ult == nullptr) return;
    Check(std::fabs(ult->Get("chargeTime", 0) - 0.35f) < 1e-4f && std::fabs(ult->Get("petrifyDuration", 0) - 1.2f) < 1e-4f &&
              std::fabs(ult->Get("petrifyDuration", 2) - 1.6f) < 1e-4f,
          "0.35 s charge, Petrify 1.2 s -> 1.6 s");
    Check(SkillSystem::HasOwnEffects(*ult), "Cobra skills use their own VFX/SFX presets");
    // Base / Basic / Q / E / F data untouched by D4 (visual-only round for them).
    const SkillData* orb = db.Skill("poison_orb");
    Check(orb != nullptr && orb->Get("damage", 0) == 26.0f && orb->Get("explodeRadius", 4) == 90.0f && orb->Get("cooldown", 4) == 4.0f,
          "Poison Orb numbers unchanged");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "cobra");
    Pet& pet = session.ActivePet();
    Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "Cobra R is locked before Level 10");
    session.DevAddPetLevels(9);  // Level 10, Base form (no Mythical evolution)
    Check(pet.Stage() != EvolutionStage::Mythical && pet.Upgrade(SkillSlot::R) && pet.SkillRank(SkillSlot::R) == 1,
          "Base-form Cobra learns Petrifying Venom at Level 10");

    const Unit* dummy = FindUnit(session, UnitKind::TrainingDummy);
    const int dummyId = dummy->id;
    auto unit = [&]() -> const Unit& {
        for (const Unit& u : session.Units().Units()) {
            if (u.id == dummyId) return u;
        }
        return *dummy;
    };
    auto place = [&]() {
        session.GetPlayer().SetPosition(Add(unit().position, {-200.0f, 60.0f}));
        pet.position = Add(unit().position, {-160.0f, 0.0f});
    };
    GameSession::FrameInput in;
    in.castMode = CastMode::Instant;
    in.aimWorld = unit().position;
    place();
    Run(session, world, in, 0.05f);
    place();
    const float hp0 = unit().hp;

    in.aimWorld = unit().position;
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    Check(pet.Charging(), "R starts the 0.35 s charge");
    Run(session, world, in, 0.2f);
    Check(pet.Charging() && std::fabs(unit().hp - hp0) < 0.01f && !unit().status.Has(StatusType::Petrify),
          "no damage or Petrify before the charge completes");
    Run(session, world, in, 0.2f);
    Check(!pet.Charging() && unit().hp < hp0, "the venom fan hits the target in front");
    const StatusEffect* stone = unit().status.Find(StatusType::Petrify);
    Check(stone != nullptr && stone->duration <= 1.2f + 1e-3f && stone->duration > 1.1f, "the target is petrified for 1.2 s (rank 1)");
    Check(unit().status.Has(StatusType::Poison), "the target is poisoned");
    Check(!unit().status.CanMove() && !unit().status.CanAct(), "a petrified target cannot move or act");
    Run(session, world, in, 1.4f);
    Check(!unit().status.Has(StatusType::Petrify) && !unit().wasPetrified, "Petrify wears off (stone breaks)");

    // Aimed away from the target: the cone misses it.
    pet.StartCooldown(SkillSlot::R, 0.0f);
    place();
    Run(session, world, in, 4.5f);  // poison runs out
    place();
    const float hp1 = unit().hp;
    in.aimWorld = Sub(pet.position, Sub(unit().position, pet.position));
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    Run(session, world, in, 0.5f);
    Check(std::fabs(unit().hp - hp1) < 0.01f && !unit().status.Has(StatusType::Petrify), "targets behind the cobra are not hit");
}
void TestOwlKit(const PetDatabase& db) {
    std::printf("[Snowy Owl: Glacial Bloom, unchanged Q/E/F and passive]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    Player player;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    CombatSystem combat;
    EffectsSystem fx;
    Pet pet;
    pet.Init(db.Pet("snowy_owl"), cfg.pets);
    Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "Owl R locked below Lv10");
    for (int rank = 0; rank < 3; ++rank) {
        const int level = rank == 0 ? 10 : (rank == 1 ? 25 : 40);
        pet.SetLevel(level - 1);
        Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "next Owl R rank has level gate");
        pet.SetLevel(level);
        const int points = pet.AvailableSkillPoints();
        pet.StartCooldown(SkillSlot::R, 12.0f);
        Check(pet.Upgrade(SkillSlot::R) && pet.AvailableSkillPoints() == points - 1, "R rank consumes exactly one point");
        Check(pet.CooldownRemaining(SkillSlot::R) == 12.0f, "R upgrade preserves cooldown");
        pet.StartCooldown(SkillSlot::R, 0.0f);
        pet.position = world.TrainingCenter();
        const Vector2 origin = pet.position;
        const Vector2 center = Add(origin, {60.0f, 0.0f}); // pet displaced during charge
        const float radius = 180.0f + static_cast<float>(rank) * 20.0f;
        for (const Unit& view : units.Units()) {
            Unit* u = units.Get(view.id);
            u->position = Add(center, {1000.0f, 0.0f});
            u->hp = u->maxHp = 10000.0f;
            u->status.Clear();
        }
        Unit* target = units.Get(0);
        Unit* outside = units.Get(1);
        target->position = center;
        outside->position = Add(center, {radius + outside->radius + 1.0f, 0.0f});
        const float expectedDamage = (70.0f + 30.0f * rank + 0.6f * pet.Attack()) * 100.0f / (100.0f + target->defense);
        Check(skills.Cast(pet, SkillSlot::R, Add(origin, {1000.0f, 0.0f}), player, units, combat, fx) == CastResult::Cast,
              "Glacial Bloom starts charging");
        Check(db.Skill("glacial_bloom")->targeting == SkillTargeting::SelfArea, "Owl R targets itself, not the cursor");
        skills.UpdateCharge(pet, 0.34f, player, units, combat, fx);
        Check(pet.Charging() && target->hp == 10000.0f && !target->status.Has(StatusType::Freeze), "no early R hit or Freeze");
        pet.position = center; // self-area follows displacement during charge
        skills.UpdateCharge(pet, 0.02f, player, units, combat, fx);
        Check(!pet.Charging() && std::fabs(10000.0f - target->hp - expectedDamage) < 0.01f, "R damage uses approved rank and ATK, once");
        Check(outside->hp == 10000.0f && !outside->status.Has(StatusType::Freeze), "R respects radius plus target collision radius");
        const auto* frozen = target->status.Find(StatusType::Freeze);
        const float freezeTime = 1.0f + 0.2f * rank;
        Check(frozen && std::fabs(frozen->duration - freezeTime) < 0.001f, "R Freeze uses approved rank duration");
        Check(combat.Zones().size() == 1 && Distance(combat.Zones()[0].position, pet.position) < 0.01f, "Owl R erupts around its current position");
        combat.Update(freezeTime - 0.01f, world, units, &pet, fx);
        Check(!target->status.Has(StatusType::Chill), "mist slow waits until crystal phase ends");
        combat.Update(0.02f, world, units, &pet, fx);
        const auto* chill = target->status.Find(StatusType::Chill);
        Check(chill && std::fabs(chill->strength - 0.4f) < 0.001f, "mist slows 40 percent");
        for (int i = 0; i < 310; ++i) combat.Update(0.01f, world, units, &pet, fx);
        Check(combat.Zones().empty() && std::fabs(10000.0f - target->hp - expectedDamage) < 0.01f,
              "mist expires after three seconds and never deals extra damage");
        for (int i = 0; i < 480; ++i) fx.Update(1.0f / 60.0f);  // 8 s in frames: later beats wait for their turn
        Check(fx.AliveParticles() == 0 && fx.Decals().empty(), "R presentation leaves no permanent particles or decals");
        fx.Clear();
    }
    // The shared cancellation contract applies to Owl too, with no zone or damage.
    for (StatusType cc : {StatusType::Freeze, StatusType::Shock, StatusType::Petrify, StatusType::Silence}) {
        pet.status.Clear(); pet.StartCooldown(SkillSlot::R, 0.0f);
        skills.Cast(pet, SkillSlot::R, pet.position, player, units, combat, fx);
        pet.status.Apply(cc, 1.0f, 1.0f);
        Check(skills.UpdateCharge(pet, 0.1f, player, units, combat, fx) == ChargeEvent::Cancelled &&
              pet.CooldownRemaining(SkillSlot::R) == kChargeCancelCooldown && combat.Zones().empty(),
              "Owl charge cancelled by CC without spawning gameplay effects");
    }
    pet.status.Clear(); pet.StartCooldown(SkillSlot::R, 0.0f);
    skills.Cast(pet, SkillSlot::R, pet.position, player, units, combat, fx);
    pet.KnockOut(5.0f);
    skills.UpdateCharge(pet, 0.1f, player, units, combat, fx);
    Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R) == 0.0f, "KO cancels Owl R without cooldown");
    pet.Revive();
    // Existing F still freezes at the END, never on creation. Basic remains homing
    // with its existing 25% / 1.5s passive; Q is still piercing.
    pet.Upgrade(SkillSlot::F); pet.Upgrade(SkillSlot::Q);
    Unit* target = units.Get(0);
    target->status.Clear(); target->position = pet.position;
    skills.Cast(pet, SkillSlot::F, pet.position, player, units, combat, fx);
    combat.Update(0.01f, world, units, &pet, fx);
    Check(!target->status.Has(StatusType::Freeze) && target->status.Has(StatusType::Chill), "Frozen Field starts with Chill only");
    for (int i = 0; i < 401; ++i) combat.Update(0.01f, world, units, &pet, fx);
    Check(target->status.Has(StatusType::Freeze) && combat.Zones().empty(), "Frozen Field freezes at four-second expiry");
    target->position = Add(pet.position, {100.0f, 0.0f});
    skills.PerformBasicAttack(pet, target->id, units, combat, fx);
    Check(!combat.Projectiles().empty() && combat.Projectiles().back().homingUnit == target->id &&
          std::fabs(combat.Projectiles().back().payload.slowPct - 0.25f) < 0.001f &&
          combat.Projectiles().back().payload.slowDuration == 1.5f, "Frost Feather retains homing and Chilling Touch values");
    skills.Cast(pet, SkillSlot::Q, target->position, player, units, combat, fx);
    Check(combat.Projectiles().back().pierce && combat.Projectiles().back().speed == 760.0f, "Ice Shard retains piercing and speed");
    target->status.Clear(); target->iceChillVisual = 0.0f;
    HitPayload poisonSlow;
    poisonSlow.element = Element::Poison; poisonSlow.slowPct = 0.2f; poisonSlow.slowDuration = 0.6f;
    combat.ApplyHit(target->id, poisonSlow, pet.position, units, fx);
    Check(target->status.Has(StatusType::Chill) && target->iceChillVisual == 0.0f, "Cobra slow does not acquire ice VFX");
}
void TestIceAudio() {
    std::printf("[Ice audio sample validity and audible energy]\n");
    const auto recipes = IceSoundRecipes();
    Check(recipes.size() == 16, "Ice recipes include separate fracture statuses without replacing F");
    for (const auto& recipe : recipes) {
        for (int v = 0; v < recipe.variations; ++v) {
            sfx::Rng rng(static_cast<std::uint32_t>(std::hash<std::string>{}(recipe.name)) + 7919u * static_cast<unsigned>(v + 1));
            const auto samples = recipe.render(rng, v);
            bool finite = !samples.empty();
            double energy = 0.0;
            float peak = 0.0f;
            for (float sample : samples) {
                finite = finite && std::isfinite(sample);
                energy += static_cast<double>(sample) * sample;
                peak = std::max(peak, std::fabs(sample));
            }
            const double rms = std::sqrt(energy / std::max<std::size_t>(1, samples.size()));
            Check(finite && peak <= 0.96f && rms >= 0.015, std::string(recipe.name) + " variant " + std::to_string(v) + " finite, unclipped, non-silent");
        }
    }
}


void TestRemainingUltimates(const PetDatabase& db) {
    std::printf("[Otter, Pangolin, Cheetah approved ultimates]\n");
    GameConfig cfg; LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world; world.Generate(cfg.world);
    SkillSystem skills; skills.Init(&db, &cfg.pets);
    Player player; player.Reset(cfg.player, cfg.progression, world.TrainingCenter());
    for (const char* id : {"otter", "pangolin", "cheetah"}) {
        Pet pet; pet.Init(db.Pet(id), cfg.pets);
        for (int rank = 0; rank < 3; ++rank) {
            UnitSystem units; units.SpawnTrainingGround(world, cfg.world.training);
            CombatSystem combat; EffectsSystem fx;
            const int level = rank == 0 ? 10 : rank == 1 ? 25 : 40;
            pet.SetLevel(level - 1);
            Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, std::string(id) + " rank level gate");
            pet.SetLevel(level); pet.StartCooldown(SkillSlot::R, 12);
            const int points = pet.AvailableSkillPoints();
            Check(pet.Upgrade(SkillSlot::R) && pet.AvailableSkillPoints() == points - 1 && pet.CooldownRemaining(SkillSlot::R) == 12,
                  "new R consumes one point and preserves cooldown");
            pet.StartCooldown(SkillSlot::R, 0); pet.position = world.TrainingCenter();
            const Vector2 origin = pet.position;
            for (const auto& view : units.Units()) {
                auto* u = units.Get(view.id); u->position = Add(origin, {2000,2000});
                u->hp = u->maxHp = 10000; u->status.Clear();
            }
            auto* target = units.Get(0); auto* outside = units.Get(1);
            target->position = Add(origin, {150,0}); outside->position = Add(origin, {-150,0});
            const SkillData* data = skills.Skill(pet, SkillSlot::R);
            const float expected = (data->Get("damage",rank) + data->Get("attackScaling",rank)*pet.Attack())*100/(100+target->defense);
            Check(skills.Cast(pet, SkillSlot::R, Add(origin,{300,0}), player,units,combat,fx) == CastResult::Cast,"new R starts charge");
            skills.UpdateCharge(pet,.34f,player,units,combat,fx);
            Check(pet.Charging() && target->hp == 10000 && combat.Projectiles().empty() && combat.Zones().empty(),"no damage or projectile before .35 second");
            skills.UpdateCharge(pet,.02f,player,units,combat,fx);
            Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R) == 55-rank*5,"new R fires and retains approved cooldown");
            if (std::string(id) == "otter") {
                Check(combat.Projectiles().size()==1 && combat.Projectiles()[0].radius==120,"Tidal wave width 240");
                combat.Update(.3f,world,units,&pet,fx);
                Check(std::fabs(10000-target->hp-expected)<.02f && outside->hp==10000,"wave sweeps forward and excludes targets behind");
                const float hp=target->hp;
                combat.Update(.1f,world,units,&pet,fx);
                Check(target->hp==hp,"piercing wave cannot hit the same enemy twice");
                combat.Update(1,world,units,&pet,fx);
                Check(combat.Projectiles().empty(),"wave ends at 560 range");
            } else if (std::string(id) == "pangolin") {
                Check(std::fabs(10000-target->hp-expected)<.02f && outside->hp==10000,"rupture damages the front cone only");
                const auto* stun=target->status.Find(StatusType::Shock);
                Check(stun && std::fabs(stun->duration-(1.0f+.2f*rank))<.001f,"rupture approved stun duration");
                Check(!pet.status.Has(StatusType::Fortify) && Distance(target->position,Add(origin,{150,0}))<.01f,"rupture adds neither DEF nor knockback");
            } else {
                Check(combat.Zones().size()==1 && combat.Zones()[0].radius==200,"storm retains chosen 200-radius area");
                combat.Update(5.01f,world,units,&pet,fx);
                Check(std::fabs(10000-target->hp-expected*(11+2*rank))<.03f,"isolated enemy receives exactly 11/13/15 pulses over five seconds");
                Check(outside->hp==10000 && combat.Zones().empty(),"storm excludes out-of-area enemy and expires");
            }
            combat.Clear(); pet.StartCooldown(SkillSlot::R,0);
            skills.Cast(pet,SkillSlot::R,Add(origin,{300,0}),player,units,combat,fx);
            pet.status.Apply(StatusType::Freeze,1,1);
            skills.UpdateCharge(pet,.1f,player,units,combat,fx);
            Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R)==2 && combat.Zones().empty() && combat.Projectiles().empty(),"new R hard-CC cancellation");
            pet.status.Clear(); pet.StartCooldown(SkillSlot::R,0);
        }
    }
}


void TestRemainingEdges(const PetDatabase& db) {
    GameConfig cfg; LoadGameConfig(Paths::Data("balance.json"),cfg);
    World world; world.Generate(cfg.world);
    UnitSystem units; units.SpawnTrainingGround(world,cfg.world.training);
    SkillSystem skills; skills.Init(&db,&cfg.pets);
    CombatSystem combat; EffectsSystem fx; Pet pet;
    Player player; player.Reset(cfg.player,cfg.progression,world.TrainingCenter());
    const Vector2 origin=world.TrainingCenter();
    auto resetTargets=[&]() {
        for(const auto& v:units.Units()) {auto* u=units.Get(v.id);u->position=Add(origin,{2000,2000});u->hp=u->maxHp=10000;u->alive=true;u->status.Clear();}
        combat.Clear();fx.Clear();
    };
    pet.Init(db.Pet("otter"),cfg.pets,40);pet.Upgrade(SkillSlot::R);pet.position=origin;
    player.TakeDamage(80);pet.TakeDamage((pet.MaxHp()-100)*(100+pet.Defense())/100);
    const float before=player.Hp();
    skills.Cast(pet,SkillSlot::R,Add(origin,{1000,0}),player,units,combat,fx);
    Check(player.Hp()==before && std::fabs(pet.Hp()-100)<.01f,"Tidal healing waits for charge release");
    pet.position=Add(origin,{0,50});
    skills.UpdateCharge(pet,.36f,player,units,combat,fx);
    const float heal=40+.4f*pet.Attack();
    Check(std::fabs(pet.Hp()-100-heal)<.01f && std::fabs(player.Hp()-std::min(player.MaxHp(),before+heal))<.01f,"Tidal heals pet and nearby player with ATK scaling");
    Check(combat.Projectiles()[0].velocity.x==600 && combat.Projectiles()[0].velocity.y==0,"Tidal direction stays locked under displacement");
    resetTargets();pet.StartCooldown(SkillSlot::R,0);pet.position=origin;
    player.SetPosition(Add(origin,{451,0}));player.TakeDamage(70);const float farHp=player.Hp();
    skills.Cast(pet,SkillSlot::R,Add(origin,{1000,0}),player,units,combat,fx);
    skills.UpdateCharge(pet,.36f,player,units,combat,fx);
    Check(player.Hp()==farHp,"Tidal heal excludes player beyond 450");
    auto* a=units.Get(0);auto* b=units.Get(1);auto* c=units.Get(2);
    a->position=Add(origin,{100,0});b->position=Add(origin,{300,0});c->position=Add(origin,{200,121+c->radius});
    combat.Update(1.0f,world,units,&pet,fx);
    Check(a->hp<10000 && b->hp<10000 && c->hp==10000,"Tidal swept strip pierces multiple targets while respecting width");
    resetTargets();
    for(const auto& prop:world.Props()) if(prop.active && prop.colliderRadius>0) {
        Projectile wave;wave.look=ProjectileLook::TidalWave;wave.element=Element::Water;wave.position=Add(prop.position,{-200,0});
        wave.velocity={600,0};wave.speed=600;wave.range=480;wave.radius=75;wave.payload.damage=50;
        a->position=Add(prop.position,{120,0});combat.Fire(wave);combat.Update(.65f,world,units,&pet,fx);
        Check(a->hp<10000 && combat.Projectiles().size()==1,"Tidal passes through solid obstacles");break;
    }
    resetTargets();pet.Init(db.Pet("cheetah"),cfg.pets,40);pet.Upgrade(SkillSlot::R);pet.position=origin;
    skills.Cast(pet,SkillSlot::R,Add(origin,{1000,0}),player,units,combat,fx);
    pet.position=Add(origin,{0,100});skills.UpdateCharge(pet,.36f,player,units,combat,fx);
    const Vector2 center=Add(origin,{380,0});
    Check(combat.Zones().size()==1 && Distance(combat.Zones()[0].position,center)<.01f,"storm point clamps at 380 and stays fixed under displacement");
    a->position=center;b->position=Add(center,{40,0});c->position=Add(center,{0,40});
    const float hit=(40+.3f*pet.Attack())*100/(100+a->defense);
    combat.Update(.01f,world,units,&pet,fx);
    Check(a->hp<10000 && b->hp<10000 && c->hp<10000,"storm pulse strikes all enemies");
    combat.Update(.5f,world,units,&pet,fx);
    Check(b->hp<10000 && c->hp<10000 && a->status.Has(StatusType::Shock),"storm pulses maintain stun");
    const float deadHp=c->hp; c->alive=false;
    combat.Update(.5f,world,units,&pet,fx);
    Check(std::fabs(10000-a->hp-3*hit)<.02f && c->hp==deadHp,"storm skips defeated targets");
    b->position=Add(center,{1000,0});const float bHp=b->hp;
    combat.Update(4,world,units,&pet,fx);
    Check(std::fabs(10000-a->hp-11*hit)<.03f && b->hp==bHp && combat.Zones().empty(),"storm rechecks moving targets and includes final pulse at five seconds");
}


void TestSharedShields(const PetDatabase& db) {
    GameConfig cfg; LoadGameConfig(Paths::Data("balance.json"),cfg);
    SkillSystem skills; skills.Init(&db,&cfg.pets);
    UnitSystem units; CombatSystem combat; EffectsSystem fx;
    for (const char* id : {"otter","pangolin"}) {
        Pet pet; pet.Init(db.Pet(id),cfg.pets,50); pet.position={1000,1000};
        Player player; player.Reset(cfg.player,cfg.progression,pet.position);
        const bool water=std::string(id)=="otter";
        const SkillSlot slot=water?SkillSlot::F:SkillSlot::E;
        for(int rank=0;rank<5;++rank) {
            pet.Upgrade(slot);pet.StartCooldown(slot,0);pet.status.Clear();player.Status().Clear();
            pet.Heal(pet.MaxHp());pet.TakeDamage(300);player.Heal(1000);player.TakeDamage(60);
            const float oldPet=pet.Hp(),oldPlayer=player.Hp();
            Check(skills.Cast(pet,slot,pet.position,player,units,combat,fx)==CastResult::Cast,"shared shield casts at every rank");
            const float shield=water?40+15*rank:50+20*rank;
            Check(std::fabs(player.Status().ShieldAmount()-shield)<.01f && std::fabs(pet.status.ShieldAmount()-shield*(water?.5f:1))<.01f,"both allies receive rank-correct shields");
            if(water) {
                const float heal=35+15*rank+.4f*pet.Attack();
                Check(std::fabs(pet.Hp()-std::min(pet.MaxHp(),oldPet+heal))<.01f && std::fabs(player.Hp()-std::min(player.MaxHp(),oldPlayer+heal))<.01f,"Bubble Shield heals both allies once, capped at max HP");
            } else Check(player.Status().Has(StatusType::Fortify) && pet.status.Has(StatusType::Fortify),"Earth Armor grants both allies Defense");
            const float hp=player.Hp();const float def=player.Defense();
            player.TakeDamage(20*(100+def)/100);
            Check(std::fabs(player.Hp()-hp)<.01f && std::fabs(player.Status().ShieldAmount()-(shield-20))<.01f,"post-armor damage consumes gray shield before health");
            player.TakeDamage((shield-20+10)*(100+def)/100);
            Check(player.Status().ShieldAmount()==0 && std::fabs(player.Hp()-(hp-10))<.01f,"burst damage breaks shield and spills remainder into health");
            pet.StartCooldown(slot,0);pet.status.Clear();player.Status().Clear();player.SetPosition({1451,1000});
            const float farHp=player.Hp();skills.Cast(pet,slot,pet.position,player,units,combat,fx);
            Check(player.Status().ShieldAmount()==0 && player.Hp()==farHp && !player.Status().Has(StatusType::Fortify),"shared skills exclude player outside 450");
            player.SetPosition(pet.position);
        }
    }
    Pet pet;pet.Init(db.Pet("pangolin"),cfg.pets,10);pet.Upgrade(SkillSlot::E);pet.position={1000,1000};
    Player player;player.Reset(cfg.player,cfg.progression,pet.position);
    skills.Cast(pet,SkillSlot::E,pet.position,player,units,combat,fx);
    for(int i=0;i<60;++i) {player.Status().Update(.1f);skills.UpdatePassiveAura(pet,player);}
    const auto* fortify=player.Status().Find(StatusType::Fortify);
    const auto* passive=skills.Passive(pet);
    Check(player.Status().ShieldAmount()==0 && fortify && std::fabs(fortify->strength-(passive->Get("defenseBonus",0)+9*passive->Get("defensePerLevel",0)))<.01f,"Earth shield expires and passive cannot keep stronger temporary DEF alive");
}

void TestRemainingAudio() {
    std::printf("[Remaining element audio sample validity and audible energy]\n");
    const auto recipes = RemainingSoundRecipes();
    Check(recipes.size() == 27, "Three elements have 27 original sound recipes");
    for (const auto& recipe : recipes) {
        for (int v = 0; v < recipe.variations; ++v) {
            sfx::Rng rng(static_cast<std::uint32_t>(std::hash<std::string>{}(recipe.name)) + 7919u * static_cast<unsigned>(v + 1));
            const auto samples = recipe.render(rng, v);
            bool finite = !samples.empty();
            double energy = 0.0;
            float peak = 0.0f;
            for (float sample : samples) {
                finite = finite && std::isfinite(sample);
                energy += static_cast<double>(sample) * sample;
                peak = std::max(peak, std::fabs(sample));
            }
            const double rms = std::sqrt(energy / std::max<std::size_t>(1, samples.size()));
            Check(finite && peak <= 0.96f && rms >= 0.015, std::string(recipe.name) + " variant " + std::to_string(v) + " finite, unclipped, non-silent");
        }
    }
}

void TestIceStatusAudio(const PetDatabase& db) {
    std::printf("[Owl Q/E/R fracture sounds and approved F status sounds]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    CollisionSystem collision;
    EffectsSystem fx;
    CombatSystem combat;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    Player player;
    Pet pet;
    pet.Init(db.Pet("snowy_owl"), cfg.pets, 40);
    pet.position = world.TrainingCenter();
    for (int i = 0; i < 4; ++i) pet.Upgrade(static_cast<SkillSlot>(i));
    for (const auto& view : units.Units()) units.Get(view.id)->position = Add(pet.position, {2000.0f, 2000.0f});
    Unit* target = units.Get(0);
    target->position = target->home = Add(pet.position, {100.0f, 0.0f});
    target->hp = target->maxHp = 10000.0f;
    auto hasSound = [&](const char* wanted) {
        const auto cues = fx.TakeSounds();
        return std::any_of(cues.begin(), cues.end(), [&](const SoundCue& cue) { return std::string(cue.name) == wanted; });
    };
    skills.Cast(pet, SkillSlot::Q, target->position, player, units, combat, fx);
    combat.Update(0.1f, world, units, &pet, fx);
    Check(hasSound("ice/fracture_chill"), "Q routes its chill to the dry fracture bank");
    combat.Clear(); target->status.Clear();
    skills.Cast(pet, SkillSlot::E, target->position, player, units, combat, fx);
    Check(hasSound("ice/fracture_chill"), "E routes its chill to the dry fracture bank");
    target->status.Clear();
    skills.Cast(pet, SkillSlot::R, target->position, player, units, combat, fx);
    skills.UpdateCharge(pet, 0.36f, player, units, combat, fx);
    Check(hasSound("ice/fracture_freeze") && target->brittleFreezeSound, "R freezes with the separate fracture sound");
    combat.Clear();
    units.Update(1.1f, world, collision, player, fx);
    Check(hasSound("ice/fracture_thaw") && !target->brittleFreezeSound, "R thaw uses the matching fracture and clears its sound flag");
    target->status.Clear(); target->position = target->home;
    skills.Cast(pet, SkillSlot::F, target->position, player, units, combat, fx);
    combat.Update(4.1f, world, units, &pet, fx);
    Check(hasSound("ice/freeze") && !target->brittleFreezeSound, "F still uses its approved Freeze sound after an R");
    units.Update(2.0f, world, collision, player, fx);
    Check(hasSound("ice/thaw"), "F still uses its approved thaw sound");
}

// D6: combat synchronization (effects follow gameplay events, nothing stays stuck).
int CountCue(const std::vector<SoundCue>& cues, const std::string& name) {
    int n = 0;
    for (const SoundCue& c : cues) n += name == c.name ? 1 : 0;
    return n;
}

void TestCombatSync(const PetDatabase& db) {
    std::printf("[D6 combat synchronization]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);

    // Petrify: one cue when the stone forms, none when it is only refreshed.
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    CombatSystem combat;
    EffectsSystem fx;
    HitPayload stone;
    stone.petrifyDuration = 1.0f;
    const int id = units.Units()[0].id;
    combat.ApplyHit(id, stone, units.Units()[0].position, units, fx);
    Check(CountCue(fx.TakeSounds(), "poison/petrify_on") == 1, "Petrify forms with one sound cue");
    combat.ApplyHit(id, stone, units.Units()[0].position, units, fx);
    Check(CountCue(fx.TakeSounds(), "poison/petrify_on") == 0, "refreshing Petrify does not replay the cue");

    // Knock-out and revive leave no cast, attack or hold state behind.
    PetRulesConfig rules;
    Pet pet;
    pet.Init(db.Pet("cheetah"), rules, 10);
    pet.castTimer = 0.3f;
    pet.castAnim = pet.attackAnim = 1.0f;
    pet.holdPosition = true;
    pet.KnockOut(5.0f);
    Check(pet.castTimer == 0.0f && pet.castAnim == 0.0f && pet.attackAnim == 0.0f, "a knock-out clears cast and attack poses");
    pet.holdPosition = true;
    pet.Revive();
    Check(pet.state == PetState::Follow && pet.resumeState == PetState::Follow && !pet.holdPosition,
          "a revived pet follows again");

    // Every Ultimate: learned in Base form, 0.35 s charge, hard CC and knock-out cancel rules.
    const char* ids[6] = {"red_fox", "snowy_owl", "otter", "pangolin", "cheetah", "cobra"};
    for (const char* petId : ids) {
        GameSession session;
        session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        session.StartNewRun(world, petId);
        session.DevAddPetLevels(9);
        Pet& p = session.ActivePet();
        const std::string name = petId;
        Check(p.Upgrade(SkillSlot::R), name + ": Base form learns R at Level 10");
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        in.aimWorld = {p.position.x + 200.0f, p.position.y};
        auto cast = [&]() {
            p.StartCooldown(SkillSlot::R, 0.0f);
            in.skillPressed[3] = true;
            Tap(session, world, in);
            in.skillPressed[3] = false;
        };
        cast();  // (R cooldowns at rank 1 are 21-60 s since the 2026-12-09 rebalance)
        Check(p.Charging() && std::fabs(p.chargeTotal - 0.35f) < 1e-4f && p.CooldownRemaining(SkillSlot::R) > 15.0f,
              name + ": R charges 0.35 s with its cooldown running");
        Run(session, world, in, 0.45f);
        Check(!p.Charging() && p.CooldownRemaining(SkillSlot::R) > 15.0f, name + ": R releases after the charge");
        Run(session, world, in, 1.0f);
        cast();
        p.status.Apply(StatusType::Shock, 0.5f, 1.0f);
        Run(session, world, in, 0.05f);
        Check(!p.Charging() && p.CooldownRemaining(SkillSlot::R) <= kChargeCancelCooldown + 1e-3f,
              name + ": hard CC cancels R with a 2 s cooldown");
        Run(session, world, in, 1.0f);
        cast();
        p.KnockOut(0.2f);
        Run(session, world, in, 0.05f);
        Check(!p.Charging() && p.CooldownRemaining(SkillSlot::R) <= 0.0f, name + ": a knock-out cancels R");
        Run(session, world, in, 0.4f);
        Check(!p.IsKnockedOut() && p.castTimer <= 0.0f && p.state != PetState::Casting && !p.dashing,
              name + ": revives ready to act");
        // A new run drops every projectile and zone of the old one.
        Run(session, world, in, 0.5f);
        cast();
        Run(session, world, in, 0.4f);
        session.StartNewRun(world, petId);
        Check(session.Combat().Zones().empty() && session.Combat().Projectiles().empty() &&
                  session.Effects().AliveParticles() == 0,
              name + ": a new run starts with no leftover skill effects");
    }

    bool shown = false;
    for (const SkillStatInfo& s : SkillStatRegistry()) shown = shown || (std::string(s.key) == "chargeTime" && s.showInTooltip);
    Check(shown, "Ultimate charge time is listed in tooltips");

    bool bounded = true, transparent = true;
    float previous = -2.0f;
    for (int i = -400; i <= 400; ++i) {
        const float x = static_cast<float>(i) / 100.0f;
        const float y = AudioSystem::SoftLimit(x);
        bounded = bounded && std::fabs(y) <= 1.0f && y >= previous;
        previous = y;
        if (std::fabs(x) <= 0.85f) transparent = transparent && y == x;
    }
    Check(bounded && transparent, "output limiter never exceeds full scale and leaves normal levels untouched");
}

void TestInfernoProjectile(const PetDatabase& db) {
    std::printf("[Inferno: projectile, swept impacts and 7-second burning area]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    EffectsSystem fx;
    CombatSystem combat;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    Player player;
    Pet fox;
    fox.Init(db.Pet("red_fox"), cfg.pets, 40);
    fox.Upgrade(SkillSlot::R); fox.Upgrade(SkillSlot::R); fox.Upgrade(SkillSlot::R);
    const Vector2 origin = world.TrainingCenter();
    fox.position = origin;
    for (const auto& view : units.Units()) {
        Unit* u = units.Get(view.id);
        u->position = Add(origin, {2000.0f, 2000.0f});
        u->hp = u->maxHp = 10000.0f;
    }
    Unit* target = units.Get(0);
    target->position = Add(origin, {300.0f, 0.0f});
    Unit* behind = units.Get(1);
    behind->position = Add(origin, {-180.0f, 0.0f});
    skills.Cast(fox, SkillSlot::R, target->position, player, units, combat, fx);
    skills.UpdateCharge(fox, 0.34f, player, units, combat, fx);
    Check(combat.Projectiles().empty() && combat.Zones().empty() && target->hp == 10000.0f, "Inferno charge has no early projectile or damage");
    skills.UpdateCharge(fox, 0.02f, player, units, combat, fx);
    Check(combat.Projectiles().size() == 1 && combat.Projectiles()[0].look == ProjectileLook::InfernoOrb && combat.Zones().empty(), "charged R launches a separate massive orb");
    Check(!combat.Projectiles().empty() && Length(combat.Projectiles()[0].velocity) * 0.7f >= combat.Projectiles()[0].range, "the orb is fast: its whole range in 0.7 s (owner, 2026-12-23)");
    for (int i = 0; i < 6 && combat.Zones().empty(); ++i) combat.Update(0.1f, world, units, &fox, fx);
    Check(combat.Projectiles().empty() && combat.Zones().size() == 1 && target->hp < 10000.0f, "first enemy contact detonates exactly once");
    Check(behind->hp == 10000.0f, "Inferno no longer explodes around the caster");
    if (!combat.Zones().empty()) {
        const auto& z = combat.Zones()[0];
        Check(z.visual == 4 && z.radius == 210.0f && z.duration == 7.0f && z.tick.damage == 8.0f,
              "rank3 impact uses radius210 and a seven-second damaging field");
        Check(std::fabs(z.position.x - (target->position.x - target->radius - 28.0f)) < 0.01f,
              "explosion is located at first surface contact");
    }
    const auto* burning = target->status.Find(StatusType::Inferno);
    Check(burning && burning->duration == 7.0f, "impact ignites the enemy for seven seconds");
    combat.Update(6.7f, world, units, &fox, fx);
    Check(!combat.Zones().empty(), "field is still present near the end of seven seconds");
    combat.Update(0.3f, world, units, &fox, fx);
    Check(combat.Zones().empty(), "burning field expires without permanent props or flames");

    // A single step crossing an enemy must still hit it, never tunnel.
    Projectile orb;
    orb.look = ProjectileLook::InfernoOrb; orb.element = Element::Fire;
    orb.position = origin; orb.velocity = {2000.0f, 0.0f}; orb.speed = 2000.0f;
    orb.radius = 28.0f; orb.range = 620.0f; orb.explodeRadius = 170.0f;
    orb.groundDuration = 7.0f; orb.groundDps = 8.0f;
    orb.payload.damage = 80.0f; orb.payload.element = Element::Fire;
    combat.Fire(orb);
    combat.Update(0.25f, world, units, &fox, fx);
    Check(combat.Projectiles().empty() && combat.Zones().size() == 1 && combat.Zones()[0].position.x < target->position.x,
          "swept projectile detects an enemy crossed in one long frame");
    combat.Clear();
    for (const auto& view : units.Units()) units.Get(view.id)->position = Add(origin, {2000.0f, 2000.0f});
    orb.range = 60.0f;
    combat.Fire(orb); combat.Update(0.25f, world, units, &fox, fx);
    Check(combat.Projectiles().empty() && combat.Zones().size() == 1 &&
          std::fabs(combat.Zones()[0].position.x - origin.x - 60.0f) < 0.01f, "a missed orb explodes at max range, not beyond it");
    combat.Clear();
    for (const auto& prop : world.Props()) {
        if (!prop.active || prop.colliderRadius <= 0.0f) continue;
        orb.position = Add(prop.position, {-prop.colliderRadius - 50.0f, 0.0f});
        orb.range = 620.0f;
        combat.Fire(orb); combat.Update(0.25f, world, units, &fox, fx);
        Check(combat.Projectiles().empty() && combat.Zones().size() == 1 && !combat.Zones()[0].burningProps.empty(),
              "solid obstacle stops the orb and nearby props receive timed ignition visuals");
        break;
    }
}
}  // namespace

// ---------------------------------------------------------------------------------------------
// D7 — final QA regression checks
// ---------------------------------------------------------------------------------------------
void TestD7Regression(const PetDatabase& db) {
    std::printf("[D7 final QA: Ultimate ranks, VFX quality, effect lifetimes, settings, sound cues]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    const char* ids[6] = {"red_fox", "snowy_owl", "otter", "pangolin", "cheetah", "cobra"};

    // R ranks 1 / 2 / 3 at Levels 10 / 25 / 40 for every pet, with earned Skill Points, in Base form.
    for (const char* petId : ids) {
        const std::string name = petId;
        GameSession session;
        session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        session.StartNewRun(world, petId);
        Pet& p = session.ActivePet();
        session.DevAddPetLevels(8);  // Level 9
        Check(p.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, name + ": R is locked at Level 9");
        session.DevAddPetLevels(1);  // Level 10
        Check(session.UpgradeSkill(SkillSlot::R) && p.SkillRank(SkillSlot::R) == 1, name + ": R rank 1 at Level 10");
        session.DevAddPetLevels(14);  // Level 24
        Check(p.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, name + ": R rank 2 waits for Level 25");
        session.DevAddPetLevels(1);
        Check(session.UpgradeSkill(SkillSlot::R) && p.SkillRank(SkillSlot::R) == 2, name + ": R rank 2 at Level 25");
        session.DevAddPetLevels(14);  // Level 39
        Check(p.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, name + ": R rank 3 waits for Level 40");
        session.DevAddPetLevels(1);
        Check(session.UpgradeSkill(SkillSlot::R) && p.SkillRank(SkillSlot::R) == 3, name + ": R rank 3 at Level 40");
        Check(p.CanUpgrade(SkillSlot::R) == UpgradeBlock::MaxRank, name + ": R stops at rank 3");
        // The 18-point budget covers Q5 + E5 + F5 + R3 exactly by Level 50.
        session.DevAddPetLevels(10);
        for (bool any = true; any;) {
            any = false;
            for (SkillSlot s : {SkillSlot::Q, SkillSlot::E, SkillSlot::F}) any = session.UpgradeSkill(s) || any;
        }
        Check(p.SkillRank(SkillSlot::Q) == 5 && p.SkillRank(SkillSlot::E) == 5 && p.SkillRank(SkillSlot::F) == 5 &&
                  p.AvailableSkillPoints() == 0 && p.SkillPointsEarned() == 18,
              name + ": 18 Skill Points fill Q/E/F to 5 and R to 3");
    }

    // VFX Quality never changes gameplay: the same casts deal the same damage at Low and Ultra,
    // and switching the quality every frame while the skills play changes nothing either.
    for (const char* petId : ids) {
        float hp[3] = {0.0f, 0.0f, 0.0f};
        int sounds[3] = {0, 0, 0};
        for (int q = 0; q < 3; ++q) {
            GameSession session;
            session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
            session.StartNewRun(world, petId);
            session.SetVfxQuality(q == 0 ? 0 : 3);
            const Vector2 c = world.TrainingCenter();
            session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
            std::vector<std::vector<SoundCue>> tap;
            session.DevTapSounds(&tap);
            GameSession::FrameInput in;
            in.castMode = CastMode::Instant;
            const Unit* target = nullptr;
            float best = 1e9f;
            for (const Unit& u : session.Units().Units()) {
                const float d = Distance(u.position, session.ActivePet().position);
                if (u.alive && u.kind == UnitKind::TrainingDummy && d < best) {
                    best = d;
                    target = &u;
                }
            }
            const Vector2 aim = target != nullptr ? target->position : c;
            int frame = 0;
            auto play = [&](float seconds) {
                if (q < 2) return Run(session, world, in, seconds);
                for (float t = 0.0f; t < seconds; t += kStep) {
                    session.SetVfxQuality(frame++ % 4);  // Low, Medium, High, Ultra in turn
                    Run(session, world, in, kStep);
                }
            };
            for (SkillSlot s : {SkillSlot::Q, SkillSlot::E, SkillSlot::F, SkillSlot::R}) {
                session.DevCast(s, aim);
                play(1.5f);
            }
            play(3.0f);
            for (const Unit& u : session.Units().Units()) hp[q] += u.hp;
            for (const auto& f : tap) sounds[q] += static_cast<int>(f.size());
        }
        Check(hp[0] == hp[1], std::string(petId) + ": Low and Ultra VFX deal identical damage");
        Check(sounds[0] == sounds[1] && sounds[0] > 0, std::string(petId) + ": Low and Ultra VFX send the same sound cues");
        Check(hp[2] == hp[1], std::string(petId) + ": changing VFX Quality during the skills changes no damage");
    }

    // Particles, decals and shockwaves expire; the pool never grows; emission follows time, not FPS.
    {
        EffectsSystem fx(256);
        VfxSpec spec;
        spec.sprite = VfxSprite::Spark;
        spec.lifeMin = spec.lifeMax = 0.5f;
        fx.Emit(spec, {0.0f, 0.0f}, 100);
        fx.Update(0.01f);
        Check(fx.AliveParticles() == 100, "emitted particles are alive");
        for (int i = 0; i < 60; ++i) fx.Update(1.0f / 60.0f);
        Check(fx.AliveParticles() == 0, "particles die at the end of their life");
        fx.Emit(spec, {0.0f, 0.0f}, 1000);
        fx.Update(0.01f);
        Check(fx.AliveParticles() <= fx.Capacity() && fx.Capacity() == 256, "the particle pool has a fixed size");
        // Long-lived particles survive a stream of short ones while the pool has free slots.
        fx.Clear();
        const long long cutBefore = fx.OverwrittenAlive();
        VfxSpec lasting = spec;
        lasting.lifeMin = lasting.lifeMax = 30.0f;
        fx.Emit(lasting, {0.0f, 0.0f}, 200);
        VfxSpec brief = spec;
        brief.lifeMin = brief.lifeMax = 0.05f;
        for (int i = 0; i < 100; ++i) {
            fx.Emit(brief, {0.0f, 0.0f}, 20);
            fx.Update(0.06f);
        }
        Check(fx.AliveParticles() == 200 && fx.OverwrittenAlive() == cutBefore, "a pool with free slots never cuts a live particle short");
        VfxDecal decal;
        decal.life = decal.maxLife = 0.3f;
        for (int i = 0; i < 100; ++i) fx.Decal(decal);
        VfxShockwave wave;
        wave.life = wave.maxLife = 0.3f;
        for (int i = 0; i < 100; ++i) fx.Shockwave(wave);
        Check(fx.Decals().size() <= 64 && fx.Shockwaves().size() <= 32, "decals and shockwaves are capped");
        fx.Update(0.31f);
        Check(fx.Decals().empty() && fx.Shockwaves().empty(), "decals and shockwaves expire");
        fx.Emit(spec, {0.0f, 0.0f}, 10);
        fx.Clear();
        fx.Update(0.0f);
        Check(fx.AliveParticles() == 0, "Clear removes every particle");
        int counts[2] = {0, 0};
        const float steps[2] = {1.0f / 30.0f, 1.0f / 240.0f};
        for (int k = 0; k < 2; ++k) {
            EffectsSystem rate(4096);
            spec.lifeMin = spec.lifeMax = 10.0f;
            float acc = 0.0f;
            for (float t = 0.0f; t < 2.0f - 1e-4f; t += steps[k]) {
                rate.EmitRate(spec, {0.0f, 0.0f}, 100.0f, steps[k], acc);
                rate.Update(steps[k]);
            }
            counts[k] = rate.AliveParticles();
        }
        Check(std::abs(counts[0] - counts[1]) <= 2 && std::abs(counts[0] - 200) <= 2,
              "continuous emitters give the same amount at 30 and 240 FPS");
    }

    // Settings: saved values come back; broken or out-of-range files fall back safely.
    {
        // A folder with accents: Windows user names have them, and the settings live under the user folder.
        const std::filesystem::path path = std::filesystem::temp_directory_path() / std::filesystem::u8path("elymon_Tr\xC3\xB2 ch\xC6\xA1i") / "settings.json";
        GameSettings a;
        a.unlockFps = true;
        a.vfxQuality = VfxQuality::Low;
        a.screenShake = false;
        a.shakeIntensity = 0.25f;
        a.masterVolume = 0.4f;
        a.sfxVolume = 0.3f;
        a.musicVolume = 0.2f;
        a.castWithIndicator = false;
        a.antiAliasing = AntiAliasing::Fxaa;
        Check(SaveSettings(path, a), "settings are saved");
        GameSettings b;
        Check(LoadSettings(path, b) && b.unlockFps && b.vfxQuality == VfxQuality::Low && !b.screenShake && !b.castWithIndicator &&
                  b.antiAliasing == AntiAliasing::Fxaa &&
                  std::fabs(b.shakeIntensity - 0.25f) < 1e-4f && std::fabs(b.masterVolume - 0.4f) < 1e-4f &&
                  std::fabs(b.sfxVolume - 0.3f) < 1e-4f && std::fabs(b.musicVolume - 0.2f) < 1e-4f,
              "saved settings are restored");
        std::ofstream(path) << "{\"vfxQuality\": 9, \"masterVolume\": 5.0, \"sfxVolume\": \"loud\", \"shakeIntensity\": -1, \"antiAliasing\": 7}";
        GameSettings c;
        LoadSettings(path, c);
        Check(!c.unlockFps && c.vfxQuality == VfxQuality::Ultra && c.antiAliasing == AntiAliasing::Msaa && c.masterVolume == 1.0f && c.sfxVolume == GameSettings{}.sfxVolume &&
                  c.shakeIntensity == 0.0f,
              "out-of-range and wrong-type settings are clamped or ignored");
        std::ofstream(path) << "{ not json";
        GameSettings d;
        Check(!LoadSettings(path, d) && d.vfxQuality == GameSettings{}.vfxQuality, "a broken settings file keeps the defaults");
        std::filesystem::remove_all(path.parent_path());
        GameSettings e;
        e.masterVolume = 0.11f;
        Check(!LoadSettings(path, e) && e.masterVolume == 0.11f, "no settings file: nothing changes (the game then reads the old place)");
    }

    // Load time: the synthesized bank rendered on worker threads is identical, sample for sample,
    // to the single-threaded render (same seeds, same order of takes).
    {
        AudioSystem bank;
        RegisterSkillSounds(bank);
        const auto serial = AudioSystem::RenderRecipes(AudioSystem::MakeSynthJobs(bank.Recipes()), 1);
        const auto parallel = AudioSystem::RenderRecipes(AudioSystem::MakeSynthJobs(bank.Recipes()), 8);
        bool same = serial.size() == parallel.size() && !serial.empty();
        std::size_t samples = 0;
        for (std::size_t i = 0; same && i < serial.size(); ++i) {
            same = serial[i].name == parallel[i].name && serial[i].variation == parallel[i].variation &&
                   serial[i].buffer == parallel[i].buffer;
            samples += serial[i].buffer.size();
        }
        Check(same && samples > 0, "the sound bank rendered on 8 threads equals the single-threaded render (" +
                                       std::to_string(serial.size()) + " takes)");
    }

    // Sound cues: a cast never stacks the same unguarded sound in one frame. Cues with a minimum
    // interval (burn ticks, storm strikes on a group) are collapsed to one by the mixer itself,
    // so only cues without that guard can play twice at the same instant (louder, phasing).
    for (const char* petId : ids) {
        GameSession session;
        session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        session.StartNewRun(world, petId);
        const Vector2 c = world.TrainingCenter();
        session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
        std::vector<std::vector<SoundCue>> tap;
        session.DevTapSounds(&tap);
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        for (SkillSlot s : {SkillSlot::Q, SkillSlot::E, SkillSlot::F, SkillSlot::R}) {
            session.DevCast(s, {c.x, c.y});
            Run(session, world, in, 2.0f);
        }
        // Basic attacks (and the passive status they apply), Petrify and Freeze on one dummy.
        const int dummy = session.Units().Units()[0].id;
        session.DevAttack(dummy);
        Run(session, world, in, 3.0f);
        session.DevPetrify(dummy, 1.0f);
        Run(session, world, in, 1.2f);
        session.DevFreeze(dummy, 1.0f);
        Run(session, world, in, 1.2f);
        // Every cue name has a sound in the bank (a typo would be silent without any error).
        AudioSystem bank;
        RegisterSkillSounds(bank);
        std::string missing;
        for (const auto& frame : tap) {
            for (const SoundCue& cue : frame) {
                if (bank.Recipes().count(cue.name) == 0 && missing.find(cue.name) == std::string::npos) {
                    missing += std::string(" ") + cue.name;
                }
            }
        }
        Check(missing.empty() && !tap.empty(), std::string(petId) + ": every sound cue exists in the bank" + missing);
        int worst = 0;
        std::string worstName;
        for (const auto& frame : tap) {
            for (const SoundCue& cue : frame) {
                if (cue.minInterval > 0.0f) continue;
                int n = 0;
                for (const SoundCue& other : frame) n += other.minInterval <= 0.0f && std::string(other.name) == cue.name ? 1 : 0;
                if (n > worst) {
                    worst = n;
                    worstName = cue.name;
                }
            }
        }
        Check(worst <= 1, std::string(petId) + ": no unguarded sound is cued twice in one frame (worst " + worstName +
                              " x" + std::to_string(worst) + ")");
    }
}

// ---------------------------------------------------------------------------------------------
// Mythical Pets, Magma batch (2026-12-09, docs/MYTHICAL_PETS_DESIGN.md): Phoenix, Magma Chimera, Cerberus.
// Glacial batch (2026-12-10): Yeti, Glacial Qilin, Frost Wyrm (+ the Glacial freeze, TestGlacialFreeze).
// ---------------------------------------------------------------------------------------------
void TestMythicPets(const PetDatabase& db) {
    std::printf("\n== Mythical Pets: Magma (Phoenix, Magma Chimera, Cerberus), Glacial (Yeti, Glacial Qilin, Frost Wyrm), "
                "Tidal (Leviathan, Kraken, Hippocampus), Thunder (Thunderbird, Raiju, Storm Pegasus), "
                "Quake (Behemoth, World Turtle, Gargoyle), Venom (Hydra, Basilisk, Manticore) ==\n");
    const char* forms[18][2] = {{"phoenix", "red_fox"},     {"magma_chimera", "lion"},  {"cerberus", "african_wild_dog"},
                                {"yeti", "polar_bear"},     {"glacial_qilin", "reindeer"}, {"frost_wyrm", "snowy_owl"},
                                {"leviathan", "crocodile"}, {"kraken", "octopus"},     {"hippocampus", "otter"},
                                {"thunderbird", "golden_eagle"}, {"raiju", "cheetah"}, {"storm_pegasus", "peregrine_falcon"},
                                {"behemoth", "elephant"}, {"world_turtle", "pangolin"}, {"gargoyle", "rhinoceros"},
                                {"hydra", "cobra"}, {"basilisk", "komodo_dragon"}, {"manticore", "scorpion"}};
    // 1. Data: each Mythical belongs to the element of its Base Pet, is a pet of its own (own tag), is Magma or Glacial, drawn
    //    bigger, with six skills of its own that all run the Mythical effects ("m_" / "g_" fx) and have an icon.
    for (const auto& pair : forms) {
        const PetData* form = db.Pet(pair[0]);
        const PetData* base = db.Pet(pair[1]);
        Check(form != nullptr && base != nullptr, std::string(pair[0]) + " and its Base Pet are loaded");
        if (form == nullptr || base == nullptr) continue;
        Check(form->IsMythicalForm() && form->evolvesFrom == base->id && base->mythicalId == form->id && !base->IsMythicalForm() &&
                  db.BaseElement(*form) == base->element && db.MythicalsOf(base->element).size() == 3 && form->tag != base->tag,
              std::string(pair[0]) + " is one of the three Mythicals " + ElementName(base->element) + " pets unlock, with a tag of its own");
        const bool glacial = vfx::IsGlacialPet(form->id);
        const bool tidal = vfx::IsTidalPet(form->id);
        const bool thunder = vfx::IsThunderPet(form->id);
        const bool quake = vfx::IsQuakePet(form->id);
        const bool venom = vfx::IsVenomPet(form->id);
        const Element want = glacial ? Element::Glacial : tidal ? Element::Tidal : thunder ? Element::Thunder : quake ? Element::Quake
                           : venom ? Element::Venom : Element::Magma;
        const char* wantName = glacial ? "Glacial" : tidal ? "Tidal" : thunder ? "Thunder" : quake ? "Quake" : venom ? "Venom" : "Magma";
        Check(form->element == want && form->artScale >= 1.4f && form->radius >= base->radius && files::Exists(Paths::Assets("svg/pets/" + form->id + "/a/body.svg")),
              std::string(pair[0]) + " is " + wantName + ", has its rig and is drawn at Sub-Boss size (artScale " +
                  std::to_string(form->artScale) + ")");
        std::vector<std::string> kit = {form->basicAttack, form->passive};
        for (const std::string& k : form->skills) kit.push_back(k);
        bool allMythic = true, unique = true, icons = true;
        for (std::size_t i = 0; i < kit.size(); ++i) {
            const SkillData* sk = db.Skill(kit[i]);
            allMythic = allMythic && sk != nullptr && vfx::IsMythicFx(sk->fx) && sk->element == want && vfx::IsGlacialFx(sk->fx) == glacial &&
                        vfx::IsTidalFx(sk->fx) == tidal && vfx::IsThunderFx(sk->fx) == thunder && vfx::IsQuakeFx(sk->fx) == quake && vfx::IsVenomFx(sk->fx) == venom;
            for (std::size_t j = 0; j < i; ++j) unique = unique && kit[i] != kit[j];
            icons = icons && files::Exists(Paths::Assets("svg/icons/skills/" + kit[i] + ".svg"));
            const SkillData* baseSkill = i >= 2 ? db.Skill(base->skills[i - 2]) : nullptr;
            unique = unique && (baseSkill == nullptr || baseSkill->id != kit[i]);
        }
        Check(kit.size() == 6 && allMythic && unique, std::string(pair[0]) + ": six " + wantName + " skills of its own (Basic, Passive, Q, E, F, R)");
        Check(icons, std::string(pair[0]) + ": every skill has its icon");
    }
    Check(files::Exists(Paths::Assets("svg/icons/plates/magma_square.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/magma_round.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/magma_basic.svg")),
          "Magma icon plates exist");
    Check(files::Exists(Paths::Assets("svg/icons/plates/glacial_square.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/glacial_round.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/glacial_basic.svg")),
          "Glacial icon plates exist");
    Check(files::Exists(Paths::Assets("svg/icons/plates/tidal_square.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/tidal_round.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/tidal_basic.svg")),
          "Tidal icon plates exist");
    Check(files::Exists(Paths::Assets("svg/icons/plates/thunder_square.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/thunder_round.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/thunder_basic.svg")),
          "Thunder icon plates exist");
    Check(files::Exists(Paths::Assets("svg/icons/plates/quake_square.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/quake_round.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/quake_basic.svg")),
          "Quake icon plates exist");
    Check(files::Exists(Paths::Assets("svg/icons/plates/venom_square.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/venom_round.svg")) &&
              files::Exists(Paths::Assets("svg/icons/plates/venom_basic.svg")),
          "Venom icon plates exist");
    Check(files::Exists(Paths::Assets("svg/pets/hydra/a/neck.svg")) && files::Exists(Paths::Assets("svg/pets/hydra/a/head2.svg")) &&
              files::Exists(Paths::Assets("svg/pets/hydra/a/head3.svg")) && files::Exists(Paths::Assets("svg/pets/hydra/a/head4.svg")) && files::Exists(Paths::Assets("svg/pets/basilisk/a/crest.svg")) &&
              files::Exists(Paths::Assets("svg/pets/manticore/a/tail.svg")) && files::Exists(Paths::Assets("svg/vfx/venom/toxic_cloud.svg")),
          "Venom rigs: the Hydra has its neck and four different heads, the Basilisk its comb, the Manticore its scorpion tail; Venom VFX sprites exist");
    Check(files::Exists(Paths::Assets("svg/pets/gargoyle/a/wing.svg")) && files::Exists(Paths::Assets("svg/pets/behemoth/a/back.svg")) &&
              files::Exists(Paths::Assets("svg/pets/world_turtle/a/back.svg")) && files::Exists(Paths::Assets("svg/vfx/quake/stone_pillar.svg")),
          "Quake rigs: the Gargoyle has stone wings, the Behemoth its spikes, the World Turtle the mountain on its shell; Quake VFX sprites exist");
    Check(files::Exists(Paths::Assets("svg/pets/raiju/a/paw.svg")) && files::Exists(Paths::Assets("svg/pets/storm_pegasus/a/wing.svg")) &&
              files::Exists(Paths::Assets("svg/pets/thunderbird/a/wing.svg")),
          "Thunder rigs: the Raiju has paws, the Storm Pegasus and the Thunderbird have wings");
    Check(files::Exists(Paths::Assets("svg/pets/kraken/a/arm.svg")), "the Kraken has its arm part (drawn eight times, each on its own)");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    EquipmentConfig eq;
    LoadEquipmentConfig(Paths::Data("equipment.json"), eq);
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);

    // 2. Evolution at Lv 40: level, EXP and ranks are kept, HP refilled, one record for the species.
    {
        GameSession session;
        session.SetWildlife(&wdb);
        session.Init(cfg, eq, &db, world, nullptr);
        session.StartNewRun(world, "red_fox", "Evolver");
        session.DevClearWildlife();
        session.OwnPet("otter", 3);
        using B = PetSwapBlock;
        session.DevSetPetLevel(39);
        Run(session, world, {}, 0.5f);
        GameSession::MythicPicks picks = session.MythicalPicks(Element::Fire);
        Check(picks.ready == 0 && picks.owned == 0 && picks.nextPet == "red_fox" && picks.nextLevel == 39 &&
                  session.CanEquipPet("phoenix") == B::MythicLocked && session.EquipPet("phoenix", world) == B::MythicLocked &&
                  !session.UnlockMythical("phoenix", world) && !session.OwnsPetSpecies("phoenix"),
              "Lv 39: no pick yet, every Magma pet is locked");
        Check(session.PetSwapMessage(B::MythicLocked, "phoenix") == "Raise any Fire pet to Lv 40 to unlock Phoenix.",
              "...the reason names the element, not one pet: " + session.PetSwapMessage(B::MythicLocked, "phoenix"));
        std::size_t owned = session.PetCollection().size();
        session.DevAddPetLevels(1);
        Run(session, world, {}, 0.5f);
        picks = session.MythicalPicks(Element::Fire);
        Check(session.ActivePet().Data()->id == "red_fox" && session.ActivePet().Level() == 40 && picks.ready == 1 &&
                  session.PetCollection().size() == owned,
              "Lv 40: the Red Fox stays a Red Fox and earns one pick");
        Check(!session.UnlockMythical("yeti", world) && !session.UnlockMythical("lion", world) && !session.UnlockMythical("nothing", world) &&
                  session.MythicalPicks(Element::Ice).ready == 0,
              "a Fire pick opens neither a Glacial pet nor a Base Pet");
        // The owner's rule: whichever Magma pet the player likes, not the one the Red Fox used to become.
        session.TakeShakeTrauma();
        Check(session.UnlockMythical("cerberus", world) && session.ActivePet().Data()->id == "cerberus" && session.ActivePet().Level() == 40 &&
                  session.ActivePet().AvailableSkillPoints() == 0 && session.ActivePet().Hp() >= session.ActivePet().MaxHp() - 0.5f,
              "the Red Fox's pick unlocks Cerberus: at the player's side, Lv 40, no point left to spend, full HP");
        Run(session, world, {}, 0.4f);
        Check(session.TakeShakeTrauma() > 0.3f, "...with its own awakening blast, not the pet's that left");
        bool ranked = true;
        for (int i = 0; i < kSkillSlotCount; ++i) {
            const SkillSlot slot = static_cast<SkillSlot>(i);
            ranked = ranked && session.ActivePet().CanUpgrade(slot) != UpgradeBlock::None && session.ActivePet().SkillRank(slot) > 0;
        }
        Check(ranked, "...every skill at the best rank Lv 40 allows");
        Check(session.PetCollection().size() == owned + 1 && session.PetRecord("red_fox") != nullptr && session.PetRecord("red_fox")->level == 40 &&
                  session.PetRecord("red_fox")->evolution == EvolutionStage::Awakened && !session.IsActivePetSpecies("red_fox"),
              "...the Red Fox stays in the collection as a pet of its own");
        picks = session.MythicalPicks(Element::Fire);
        Check(picks.ready == 0 && picks.owned == 1 && picks.nextPet.empty() && !session.UnlockMythical("phoenix", world) &&
                  session.PetSwapMessage(B::MythicLocked, "phoenix") == "Raise another Fire pet to Lv 40 to unlock Phoenix.",
              "one Lv 40 pet, one Mythical: the pick is spent");
        // Two Lv 40 pets = two Mythicals ... and five of them still only the three there are.
        session.OwnPet("jaguar", 45);
        session.OwnPet("lion", 41);
        session.OwnPet("bengal_tiger", 32);
        picks = session.MythicalPicks(Element::Fire);
        Check(picks.ready == 1 && session.MythicalPicks(Element::Lightning).ready == 1, "a second Fire pet at Lv 40: one more pick; a Jaguar (no Mythical of its own) earns one too");
        session.ActivePet().chargeSlot = 0;
        Check(session.UnlockMythical("phoenix", world) && session.OwnsPetSpecies("phoenix") && session.ActivePet().Data()->id == "cerberus",
              "unlocked while the active pet is busy: it waits in the collection");
        session.ActivePet().chargeSlot = -1;
        picks = session.MythicalPicks(Element::Fire);
        Check(picks.ready == 0 && picks.nextPet == "bengal_tiger" && picks.nextLevel == 32, "next pick: the Bengal Tiger is the closest");
        session.OwnPet("african_wild_dog", 40);
        session.OwnPet("fire_salamander", 40);
        Check(session.MythicalPicks(Element::Fire).ready == 1 && session.UnlockMythical("magma_chimera", world) &&
                  session.MythicalPicks(Element::Fire).ready == 0,
              "never more picks than Mythicals left");
        // Save round trip: every pet and the spent picks come back.
        owned = session.PetCollection().size();
        const nlohmann::json save = session.CaptureSave(world);
        GameSession other;
        other.SetWildlife(&wdb);
        other.Init(cfg, eq, &db, world, nullptr);
        std::string err;
        Check(other.RestoreSave(save, world, &err) && other.ActivePet().Data()->id == session.ActivePet().Data()->id && other.PetCollection().size() == owned &&
                  other.OwnsPetSpecies("phoenix") && other.OwnsPetSpecies("red_fox") && other.MythicalPicks(Element::Fire).ready == 0 &&
                  other.MythicalPicks(Element::Fire).owned == 3 && other.MythicalPicks(Element::Lightning).ready == 1,
              "save / Continue keeps the Mythicals and the picks: " + err);
        // Swapping between a Mythical and the Base Pet it used to replace.
        Run(session, world, {}, 16.0f);
        Check(session.EquipPet("red_fox", world) == B::None && session.ActivePet().Data()->id == "red_fox", "the Red Fox can still be equipped");
        Run(session, world, {}, 16.0f);
        Check(session.EquipPet("phoenix", world) == B::None && session.ActivePet().Data()->id == "phoenix", "...and the Phoenix too");
    }
    // 2b. Saves up to 1.0.2: a Mythical was its Base Pet's record marked "mythical". Both come back, the pick counts as spent.
    {
        GameSession session;
        session.SetWildlife(&wdb);
        session.Init(cfg, eq, &db, world, nullptr);
        session.StartNewRun(world, "red_fox", "Old save");
        session.OwnPet("polar_bear", 43, true);
        session.DevSetPetLevel(40);
        nlohmann::json old = session.CaptureSave(world);
        old["pet"]["evolution"] = "mythical";
        old["pet"]["hp"] = 1234.0;
        old["pet"]["experience"] = 777;
        for (nlohmann::json& e : old["collection"]) {
            e["evolution"] = "mythical";
            if (e["id"] == "polar_bear") e["knockedOutFor"] = 30.0;
        }
        GameSession loaded;
        loaded.SetWildlife(&wdb);
        loaded.Init(cfg, eq, &db, world, nullptr);
        std::string err;
        const bool ok = loaded.RestoreSave(old, world, &err);
        const Pet& pet = loaded.ActivePet();
        Check(ok && pet.Valid() && pet.Data()->id == "phoenix" && pet.Level() == 40 && pet.Experience() == 777 && std::fabs(pet.Hp() - 1234.0f) < 1.0f &&
                  pet.SkillRank(SkillSlot::R) == 3,
              "old save: the active Phoenix keeps its level, EXP, HP and ranks: " + err);
        const GameSession::OwnedPetRecord* fox = loaded.PetRecord("red_fox");
        const GameSession::OwnedPetRecord* bear = loaded.PetRecord("polar_bear");
        const GameSession::OwnedPetRecord* yeti = loaded.PetRecord("yeti");
        Check(loaded.PetCollection().size() == 4 && fox != nullptr && fox->level == 40 && bear != nullptr && yeti != nullptr && yeti->level == 43 &&
                  yeti->knockedOutFor > 0.0f && bear->knockedOutFor == 0.0f && std::fabs(bear->hp - loaded.BuildPet(*bear).MaxHp()) < 0.01f &&
                  bear->evolution == EvolutionStage::Awakened,
              "old save: the Red Fox and the Polar Bear are back beside the Phoenix and the Yeti");
        Check(loaded.MythicalPicks(Element::Fire).ready == 0 && loaded.MythicalPicks(Element::Ice).ready == 0, "old save: no free pick on top");
        const nlohmann::json again = loaded.CaptureSave(world);
        GameSession twice;
        twice.SetWildlife(&wdb);
        twice.Init(cfg, eq, &db, world, nullptr);
        Check(twice.RestoreSave(again, world, &err) && twice.PetCollection().size() == 4 && twice.ActivePet().Data()->id == "phoenix",
              "saved again in the new shape and loaded: nothing doubled: " + err);
    }
    // 3. Every skill of the three forms casts, cues only sounds that exist, and Triple Bite bites three times.
    AudioSystem bank;
    RegisterSkillSounds(bank);
    RegisterBeastSounds(bank);
    RegisterMythicSounds(bank);
    Check(bank.Recipes().count("mythic/aura") == 1 && bank.Recipes().count("mythic/hellgate") == 1 && bank.Recipes().count("mythic/rebirth") == 1,
          "the Mythical sound recipes are registered");
    Check(bank.Recipes().count("glacial/aura") == 1 && bank.Recipes().count("glacial/shatter") == 1 && bank.Recipes().count("glacial/beam") == 1 &&
              bank.Recipes().count("glacial/yeti_roar") == 1 && bank.Recipes().count("glacial/storm_loop") == 1,
          "the Glacial sound recipes are registered");
    Check(bank.Recipes().count("tidal/aura") == 1 && bank.Recipes().count("tidal/tsunami") == 1 && bank.Recipes().count("tidal/whirl_loop") == 1 &&
              bank.Recipes().count("tidal/tentacle_slam") == 1 && bank.Recipes().count("tidal/neigh") == 1 &&
                  bank.Recipes().count("tidal/breaker_wall") == 1 && bank.Recipes().count("tidal/geyser") == 1 &&
                  bank.Recipes().count("tidal/spray_rain") == 1,
          "the Tidal sound recipes are registered");
    Check(bank.Recipes().count("thunder/aura") == 1 && bank.Recipes().count("thunder/clap") == 1 && bank.Recipes().count("thunder/clap_huge") == 1 &&
              bank.Recipes().count("thunder/roll") == 1 && bank.Recipes().count("thunder/strike") == 1 &&
              bank.Recipes().count("thunder/eagle_cry") == 1 && bank.Recipes().count("thunder/roar") == 1 && bank.Recipes().count("thunder/neigh") == 1,
          "the Thunder sound recipes are registered (thunderclap, rolling thunder, eagle cry, beast roar, war-horse neigh)");
    for (const auto& pair : forms) {
        const std::string petId = pair[0];
        GameSession session;
        session.Init(cfg, eq, &db, world, nullptr);
        session.StartNewRun(world, petId);
        const Vector2 c = world.TrainingCenter();
        session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
        Check(session.ActivePet().Data()->id == petId, petId + ": runs in the lab");
        std::vector<std::vector<SoundCue>> tap;
        session.DevTapSounds(&tap);
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        // The dummy nearest to the pet (unit-targeted skills like Triple Bite have a 320 range).
        const Unit* dummy = &session.Units().Units()[0];
        for (const Unit& u : session.Units().Units()) {
            if (u.alive && Distance(u.position, session.ActivePet().position) < Distance(dummy->position, session.ActivePet().position)) dummy = &u;
        }
        const int dummyId = dummy->id;
        const Vector2 dummyAt = dummy->position;
        for (SkillSlot s : {SkillSlot::Q, SkillSlot::E, SkillSlot::F, SkillSlot::R}) {
            session.DevCast(s, dummyAt);
            Tap(session, world, in);
            if (petId == "cerberus" && s == SkillSlot::Q) {
                std::size_t most = 0;
                for (float t = 0.0f; t < 1.5f; t += kStep) {
                    most = std::max(most, session.ActivePet().followUps.size());
                    Tap(session, world, in);
                }
                Check(most == 2, "Cerberus Triple Bite: two more bites follow the first (" + std::to_string(most) + " queued)");
                Check(session.ActivePet().followUps.empty(), "...and both land within the cast");
            }
            Run(session, world, in, 2.0f);
        }
        session.DevAttack(dummyId);
        Run(session, world, in, 3.0f);
        std::string missing;
        for (const auto& frame : tap) {
            for (const SoundCue& cue : frame) {
                if (bank.Recipes().count(cue.name) == 0 && missing.find(cue.name) == std::string::npos) missing += std::string(" ") + cue.name;
            }
        }
        Check(missing.empty() && !tap.empty(), petId + ": every sound cue exists in the bank" + missing);
    }
}

// Glacial freeze (owner 2026-12-10): Glacial skills freeze 3 s (bosses 2.5 s, not cut by the boss hard-CC
// reduction) and the ice shatters off the body when it ends. A boss gets 4 s of grace after a Glacial freeze.
// Every Mythical sound recipe (Magma + Glacial) renders real sound for each variation: not empty, no NaN,
// not silent, peak within the mixer's range. Untested by ear, so this is the only check the synthesis
// gets before the owner hears it (2026-12-10: the louder Volcanic Eruption added four recipes).
void TestMythicSoundSynthesis() {
    std::vector<SkillSoundRecipe> recipes = MythicSoundRecipes();
    for (auto& r : GlacialSoundRecipes()) recipes.push_back(r);
    for (auto& r : TidalSoundRecipes()) recipes.push_back(r);
    for (auto& r : ThunderSoundRecipes()) recipes.push_back(r);
    for (auto& r : QuakeSoundRecipes()) recipes.push_back(r);
    for (auto& r : VenomSoundRecipes()) recipes.push_back(r);
    int bad = 0;
    std::string firstBad;
    for (const auto& r : recipes) {
        for (int v = 0; v < std::max(1, r.variations); ++v) {
            sfx::Rng rng(1234u + static_cast<std::uint32_t>(v));
            const sfx::Buffer b = r.render(rng, v);
            float peak = 0.0f;
            bool finite = !b.empty();
            for (float s : b) {
                if (!std::isfinite(s)) { finite = false; break; }
                peak = std::max(peak, std::fabs(s));
            }
            if (!finite || peak < 0.05f || peak > 1.0001f) {
                ++bad;
                if (firstBad.empty()) firstBad = r.name;
            }
        }
    }
    Check(bad == 0, "every Mythical sound recipe renders a finite, audible buffer" + (firstBad.empty() ? std::string() : " (first bad: " + firstBad + ")"));
    bool found = true;
    for (const char* name : {"mythic/volcano_roar", "mythic/blast_chain", "mythic/lava_boil", "mythic/lava_glug"}) {
        bool here = false;
        for (const auto& r : recipes) here = here || std::string(r.name) == name;
        found = found && here;
    }
    Check(found, "Volcanic Eruption's rolling explosion, blast chain and lava boiling sounds exist");

    // Owner (2026-12-11): the Thunder skills sounded "electric", not like thunder. Guard the rebuild: the thunder
    // sounds carry their weight low (energy under ~400 Hz) far above the hiss and crackle over ~2.5 kHz, and they
    // last (the roll), they are not short zaps.
    auto bandEnergy = [](const sfx::Buffer& b, float lowHz, float highHz, float& low, float& high) {
        const float cl = 1.0f - std::exp(-6.2831853f * lowHz / static_cast<float>(sfx::kRate));
        const float ch = 1.0f - std::exp(-6.2831853f * highHz / static_cast<float>(sfx::kRate));
        float lp = 0.0f, lp2 = 0.0f, hpBase = 0.0f;
        low = high = 0.0f;
        for (float s : b) {
            lp += cl * (s - lp);
            lp2 += cl * (lp - lp2);
            hpBase += ch * (s - hpBase);
            low += lp2 * lp2;
            high += (s - hpBase) * (s - hpBase);
        }
    };
    int electric = 0;
    std::string firstElectric;
    for (const auto& r : ThunderSoundRecipes()) {
        const std::string name = r.name;
        if (name != "thunder/clap" && name != "thunder/clap_huge" && name != "thunder/strike" && name != "thunder/crack" &&
            name != "thunder/arc" && name != "thunder/claw" && name != "thunder/flash" && name != "thunder/bolt_hit") {
            continue;
        }
        sfx::Rng rng(77u);
        const sfx::Buffer b = r.render(rng, 0);
        float low = 0.0f, high = 0.0f;
        bandEnergy(b, 400.0f, 2500.0f, low, high);
        const float seconds = static_cast<float>(b.size()) / static_cast<float>(sfx::kRate);
        if (low < high * 4.0f || seconds < 1.0f) {
            ++electric;
            if (firstElectric.empty()) firstElectric = name;
        }
    }
    Check(electric == 0, "Thunder skill sounds are low, heavy thunder with a roll, not a bright electric zap" +
                             (firstElectric.empty() ? std::string() : " (first: " + firstElectric + ")"));

    // Owner (2026-12-11, second pass): the thunder still sounded "electric" on the laptop, and the Magma skills
    // should sound like a volcano erupting. Measured: the weight sat under 120 Hz, which a laptop speaker hardly
    // plays. Guard the fix: the booms carry a good share of their energy between 120 and 800 Hz (what a small
    // speaker plays) and almost none above 2.5 kHz.
    auto shares = [](const sfx::Buffer& b, float& mid, float& top) {
        auto c = [](float hz) { return 1.0f - std::exp(-6.2831853f * hz / static_cast<float>(sfx::kRate)); };
        const float c120 = c(120.0f), c800 = c(800.0f), c2500 = c(2500.0f);
        float a1 = 0, a2 = 0, b1 = 0, b2 = 0, d1 = 0, d2 = 0, total = 0, m = 0, h = 0;
        for (float s : b) {
            a1 += c120 * (s - a1); a2 += c120 * (a1 - a2);
            b1 += c800 * (s - b1); b2 += c800 * (b1 - b2);
            d1 += c2500 * (s - d1); d2 += c2500 * (d1 - d2);
            total += s * s;
            m += (b2 - a2) * (b2 - a2);
            h += (s - d2) * (s - d2);
        }
        mid = total > 0.0f ? m / total : 0.0f;
        top = total > 0.0f ? h / total : 1.0f;
    };
    int quiet = 0;
    std::string firstQuiet;
    auto booms = recipes;
    for (const auto& r : EnvironmentSoundRecipes()) booms.push_back(r);
    for (const auto& r : booms) {
        const std::string name = r.name;
        static const char* kHeavy[] = {"thunder/clap", "thunder/clap_huge", "thunder/strike", "thunder/crack", "thunder/arc",
                                       "thunder/claw", "thunder/flash", "thunder/bolt_hit", "thunder/talon", "mythic/explosion",
                                       "mythic/explosion_big", "mythic/orb_burst", "mythic/eruption", "mythic/eruption_big",
                                       "mythic/slam", "mythic/blast_chain", "mythic/volcano_roar", "mythic/claw_hit",
                                       "mythic/fang_hit", "mythic/bite", "mythic/feather_hit", "mythic/bolt_burst",
                                       // Quake (2026-12-11): the deep impacts, the quake and the collapse
                                       "quake/slam", "quake/stomp", "quake/impact", "quake/boulder", "quake/pillar",
                                       "quake/collapse", "quake/dive_crash", "quake/shell_burst", "quake/rumble", "quake/crack",
                                       "weather/thunder"};
        bool heavy = false;
        for (const char* k : kHeavy) heavy = heavy || name == k;
        if (!heavy) continue;
        sfx::Rng rng(91u);
        float mid = 0.0f, top = 0.0f;
        shares(r.render(rng, 0), mid, top);
        if (mid < 0.28f || top > 0.04f) {
            ++quiet;
            if (firstQuiet.empty()) firstQuiet = name + " (mid " + std::to_string(mid) + ", top " + std::to_string(top) + ")";
        }
    }
    Check(quiet == 0, "Thunder, volcanic blasts and quake impacts are heavy where a laptop speaker plays them (120-800 Hz), with no bright fizz" +
                          (firstQuiet.empty() ? std::string() : " (first: " + firstQuiet + ")"));
}

void TestGlacialFreeze(const PetDatabase& db) {
    std::printf("\n== Mythical Glacial: the freeze and the shatter ==\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    CollisionSystem collision;
    EffectsSystem fx;
    CombatSystem combat;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    Player player;
    Pet pet;
    pet.Init(db.Pet("frost_wyrm"), cfg.pets, 40);
    pet.position = world.TrainingCenter();
    for (int i = 0; i < 4; ++i) pet.Upgrade(static_cast<SkillSlot>(i));
    for (const auto& view : units.Units()) units.Get(view.id)->position = Add(pet.position, {2000.0f, 2000.0f});
    Unit* target = units.Get(0);
    target->position = target->home = Add(pet.position, {120.0f, 0.0f});
    target->hp = target->maxHp = 100000.0f;
    auto hasSound = [&](const char* wanted) {
        const auto cues = fx.TakeSounds();
        return std::any_of(cues.begin(), cues.end(), [&](const SoundCue& cue) { return std::string(cue.name) == wanted; });
    };
    const StatusEffect* frz = nullptr;
    // Frost Breath (Q, cone) freezes a normal target for 3 s, marked as a Glacial freeze (the ice tomb).
    fx.TakeSounds();
    skills.Cast(pet, SkillSlot::Q, target->position, player, units, combat, fx);
    combat.Update(0.05f, world, units, &pet, fx);
    frz = target->status.Find(StatusType::Freeze);
    Check(frz != nullptr && std::fabs(frz->duration - 3.0f) < 0.05f && frz->strength2 > 0.5f,
          "Frost Breath: a 3 s Glacial freeze on a normal target (" + std::to_string(frz != nullptr ? frz->duration : 0.0f) + " s)");
    Check(hasSound("glacial/freeze_on"), "...the ice closing over the body has its sound");
    units.Update(2.9f, world, collision, player, fx);
    Check(target->status.Has(StatusType::Freeze), "...still frozen at 2.9 s");
    fx.TakeSounds();
    units.Update(0.2f, world, collision, player, fx);
    Check(!target->status.Has(StatusType::Freeze) && hasSound("glacial/shatter"), "...then the ice shatters off the body");
    // A boss: 2.5 s, not reduced by the 70 % boss hard-CC cut; 4 s of grace afterwards.
    target->isBoss = true;
    target->status.Clear();
    Check(units.ApplyGlacialFreeze(target->id), "a boss can be Glacial-frozen");
    frz = target->status.Find(StatusType::Freeze);
    Check(frz != nullptr && std::fabs(frz->duration - 2.5f) < 0.05f, "...for 2.5 s (" + std::to_string(frz != nullptr ? frz->duration : 0.0f) + " s)");
    fx.TakeSounds();
    units.Update(2.6f, world, collision, player, fx);
    Check(!target->status.Has(StatusType::Freeze) && hasSound("glacial/shatter"), "...the boss's ice shatters at the end too");
    Check(!units.ApplyGlacialFreeze(target->id), "...and it cannot be frozen again right away (grace)");
    units.Update(4.1f, world, collision, player, fx);
    Check(units.ApplyGlacialFreeze(target->id), "...but can after 4 s");
    target->isBoss = false;
    target->status.Clear();
    // An ordinary Ice skill keeps the old freeze (no tomb, no shatter).
    HitPayload ice;
    ice.freezeDuration = 1.0f;
    ice.damage = 1.0f;
    Check(!ice.glacial, "an Ice hit is not Glacial");
}

// Mythical Tidal (2026-12-10): Maelstrom keeps dragging targets toward its centre and collapses in a final
// hit; Abyssal Bite's pressure blast splashes onto targets around the one bitten.
void TestTidalMechanics(const PetDatabase& db) {
    std::printf("\n== Mythical Tidal: whirlpool pull, collapse, bite splash ==\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    CollisionSystem collision;
    EffectsSystem fx;
    CombatSystem combat;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    Player player;
    Pet pet;
    pet.Init(db.Pet("leviathan"), cfg.pets, 40);
    pet.position = world.TrainingCenter();
    for (int i = 0; i < 4; ++i) pet.Upgrade(static_cast<SkillSlot>(i));
    for (const auto& view : units.Units()) units.Get(view.id)->position = units.Get(view.id)->home = Add(pet.position, {2000.0f, 2000.0f});
    Unit* target = units.Get(0);
    const Vector2 centre = Add(pet.position, {260.0f, 0.0f});
    target->position = target->home = Add(centre, {130.0f, 0.0f});
    target->hp = target->maxHp = 100000.0f;
    fx.TakeSounds();
    skills.Cast(pet, SkillSlot::F, centre, player, units, combat, fx);
    bool collapse = false;
    float before = 0.0f;
    for (float t = 0.0f; t < 1.2f; t += 0.05f) {
        combat.Update(0.05f, world, units, &pet, fx);
        units.Update(0.05f, world, collision, player, fx);
    }
    const float pulled = Distance(target->position, centre);
    Check(pulled < 110.0f, "Maelstrom drags a target toward its centre (130 -> " + std::to_string(pulled) + ")");
    before = target->hp;
    for (float t = 0.0f; t < 2.0f; t += 0.05f) {
        combat.Update(0.05f, world, units, &pet, fx);
        units.Update(0.05f, world, collision, player, fx);
        for (const SoundCue& cue : fx.TakeSounds()) collapse = collapse || std::string(cue.name) == "tidal/collapse";
    }
    Check(collapse && before - target->hp > 150.0f, "...then the whirlpool collapses in a final hit (" + std::to_string(before - target->hp) + " damage)");
    // Abyssal Bite: the bitten target and a target beside it both take damage.
    target->status.Clear();
    target->position = target->home = Add(pet.position, {200.0f, 0.0f});
    target->hp = 100000.0f;
    Unit* other = units.Get(1);
    other->position = other->home = Add(target->position, {70.0f, 0.0f});
    other->hp = other->maxHp = 100000.0f;
    skills.Cast(pet, SkillSlot::Q, target->position, player, units, combat, fx);
    for (float t = 0.0f; t < 0.4f; t += 0.05f) combat.Update(0.05f, world, units, &pet, fx);
    Check(target->hp < 100000.0f && other->hp < 100000.0f && other->hp > target->hp,
          "Abyssal Bite hurts the target and splashes a lesser blast onto the one beside it");
}

// Mythical Thunder (2026-12-10): the Wrath of the Storm ends in a thunderclap that hits, the Raiju's Rampage
// ends in a giant blow on the last target, the Storm Pegasus' cyclone drags enemies in. Thunder must be heard
// as real thunder: every strike cues a thunder sound (crack + boom + roll), never only a zap.
void TestThunderMechanics(const PetDatabase& db) {
    std::printf("\n== Mythical Thunder: storm, rampage finisher, cyclone pull ==\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    EquipmentConfig eq;
    LoadEquipmentConfig(Paths::Data("equipment.json"), eq);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    auto lab = [&](const std::string& petId, SkillSlot slot, float seconds, std::vector<std::string>& sounds, float& worstHp) {
        GameSession session;
        session.Init(cfg, eq, &db, world, nullptr);
        session.StartNewRun(world, petId);
        const Vector2 c = world.TrainingCenter();
        session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
        std::vector<std::vector<SoundCue>> tap;
        session.DevTapSounds(&tap);
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        const Unit* dummy = &session.Units().Units()[0];
        for (const Unit& u : session.Units().Units()) {
            if (u.alive && Distance(u.position, session.ActivePet().position) < Distance(dummy->position, session.ActivePet().position)) dummy = &u;
        }
        const int id = dummy->id;
        session.DevCast(slot, dummy->position);
        worstHp = 1.0f;
        for (float t = 0.0f; t < seconds; t += kStep) {
            Tap(session, world, in);
            for (const Unit& u : session.Units().Units()) {
                if (u.id == id && u.maxHp > 0.0f) worstHp = std::min(worstHp, u.hp / u.maxHp);
            }
        }
        for (const auto& frame : tap) {
            for (const SoundCue& cue : frame) sounds.push_back(cue.name);
        }
    };
    auto count = [](const std::vector<std::string>& v, const char* name) {
        return static_cast<int>(std::count(v.begin(), v.end(), std::string(name)));
    };
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("thunderbird", SkillSlot::R, 6.5f, s, hp);
        const int bolts = count(s, "thunder/clap");  // one for each bolt of the great storm (13 pulses at rank 3)
        Check(bolts >= 13 && count(s, "thunder/clap_huge") >= 1 && hp < 1.0f,
              "Wrath of the Storm: bolts strike one after another with thunder, then a huge thunderclap (" +
                  std::to_string(bolts) + " strikes, " + std::to_string(count(s, "thunder/clap_huge")) + " clap)");
    }
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("raiju", SkillSlot::R, 3.0f, s, hp);
        Check(count(s, "thunder/clap_huge") >= 1 && count(s, "thunder/roar") >= 1 && hp < 1.0f,
              "Thunder God Rampage ends in a giant blow: roar and thunderclap on the last target, damage dealt");
    }
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("storm_pegasus", SkillSlot::R, 4.5f, s, hp);
        Check(count(s, "thunder/clap_huge") >= 2 && count(s, "thunder/clap") >= 3 && hp < 1.0f,
              "Heaven's Thunder dives down in a giant bolt and a thunderclap that hits, rings of blasts race out, the sky splits again (" +
                  std::to_string(count(s, "thunder/clap_huge")) + " huge claps, " + std::to_string(count(s, "thunder/clap")) + " claps)");
        const SkillData* heaven = db.Skill("heavens_thunder");
        Check(heaven != nullptr && heaven->Get("pillars", 2) >= 10.0f && heaven->Get("pillarDamage", 2) > 0.0f,
              "Heaven's Thunder (owner 2026-12-13, more explosive): bolts keep striking round the crater after the landing (10 at rank 3)");
    }
    // Cyclone Wings drags a target toward its centre (same pull as the Tidal whirlpool).
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    CollisionSystem collision;
    EffectsSystem fx;
    CombatSystem combat;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    Player player;
    Pet pet;
    pet.Init(db.Pet("storm_pegasus"), cfg.pets, 40);
    pet.position = world.TrainingCenter();
    for (int i = 0; i < 4; ++i) pet.Upgrade(static_cast<SkillSlot>(i));
    for (const auto& view : units.Units()) units.Get(view.id)->position = units.Get(view.id)->home = Add(pet.position, {2000.0f, 2000.0f});
    Unit* target = units.Get(0);
    const Vector2 centre = Add(pet.position, {260.0f, 0.0f});
    target->position = target->home = Add(centre, {130.0f, 0.0f});
    target->hp = target->maxHp = 100000.0f;
    skills.Cast(pet, SkillSlot::F, centre, player, units, combat, fx);
    bool cyclone = false, whirlpool = false;
    for (float t = 0.0f; t < 1.2f; t += 0.05f) {
        combat.Update(0.05f, world, units, &pet, fx);
        units.Update(0.05f, world, collision, player, fx);
        for (const SoundCue& cue : fx.TakeSounds()) cyclone = cyclone || std::string(cue.name).rfind("thunder/cyclone", 0) == 0;
        for (const VfxField& f : fx.Fields()) whirlpool = whirlpool || f.shape == FieldShape::Swirl;
    }
    const float pulled = Distance(target->position, centre);
    Check(pulled < 115.0f && target->hp < 100000.0f && cyclone,
          "Cyclone Wings drags a target toward its centre and hurts it, with the roar of the cyclone (130 -> " + std::to_string(pulled) + ")");
    Check(!whirlpool, "Cyclone Wings: a standing funnel, no whirlpool seen from above on the ground (owner 2026-12-26)");
}

// Mythical Venom (2026-12-13): the toxic storm, the Death Stare, Plague Execution, the barrage of heads, the venom
// pool of Venom Strike and the waves of corrosion sound that come with every Venom poison tick.
// Owner 2026-12-23: every pool of lava the three Magma Mythicals leave burns whoever stands on it, and it hurts.
void TestLavaBurns(const PetDatabase& db) {
    std::printf("\n== Magma Mythicals: lava burns the enemies standing on it ==\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    EquipmentConfig eq;
    LoadEquipmentConfig(Paths::Data("equipment.json"), eq);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    const Vector2 c = world.TrainingCenter();
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    for (const auto& view : units.Units()) units.Get(view.id)->position = units.Get(view.id)->home = Add(c, {5000.0f, 5000.0f});
    Unit* walker = units.Get(0);  // it walks in after the blow: only the ground can set it alight
    walker->hp = walker->maxHp = 100000.0f;
    walker->defense = 0.0f;
    EffectsSystem quiet;
    const auto burns = [&](const GameSession& session, Vector2 at) {
        CombatSystem ground = session.Combat();
        walker->position = walker->home = at;
        walker->status.Clear();
        for (int i = 0; i < 33; ++i) ground.Update(1.0f / 60.0f, world, units, nullptr, quiet);
        const StatusEffect* fire = walker->status.Find(StatusType::Inferno);
        return fire != nullptr && fire->strength >= 100.0f;
    };
    std::set<std::string> left;  // which blows left lava
    std::string cold;
    bool spared = true;
    for (const char* pet : {"phoenix", "magma_chimera", "cerberus"}) {
        for (int slot = -1; slot < kSkillSlotCount; ++slot) {  // -1: basic attacks only
            GameSession session;
            session.Init(cfg, eq, &db, world, nullptr);
            session.StartNewRun(world, pet);
            session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
            GameSession::FrameInput in;
            in.castMode = CastMode::Instant;
            const Unit* dummy = &session.Units().Units()[0];
            for (const Unit& u : session.Units().Units()) {
                if (u.alive && Distance(u.position, session.ActivePet().position) < Distance(dummy->position, session.ActivePet().position)) dummy = &u;
            }
            if (slot >= 0) session.DevCast(static_cast<SkillSlot>(slot), dummy->position);
            const std::string key = std::string(pet) + (slot < 0 ? "" : SkillSlotKey(static_cast<SkillSlot>(slot)));
            for (int frame = 0; frame < 150; ++frame) {
                Tap(session, world, in);
                if (frame % 50 != 49) continue;
                std::vector<Vector2> pools;  // what is on the screen, seen where the drawing puts it
                for (const VfxField& f : session.Effects().Fields()) if (f.shape == FieldShape::Lava && f.age > 0.0f && f.age < f.life - 0.6f) pools.push_back(f.position);
                for (const GroundZone& z : session.Combat().Zones()) if (z.element == Element::Magma && z.remaining > 0.6f) pools.push_back(z.position);
                for (Vector2 at : pools) if (burns(session, at)) left.insert(key); else cold = key;
                if (!pools.empty()) spared = spared && !burns(session, Add(c, {0.0f, 1500.0f}));
            }
        }
    }
    std::string names;
    for (const std::string& k : left) names += k + " ";
    Check(cold.empty() && spared, "every pool of lava on the ground burns who steps in, nobody outside (" + cold + ")");
    Check(left.count("phoenixQ") + left.count("phoenixE") + left.count("phoenixF") + left.count("phoenixR") + left.count("magma_chimeraQ") + left.count("magma_chimeraF") +
              left.count("magma_chimeraR") + left.count("cerberusE") + left.count("cerberusR") == 9, "...after each of the nine skills that leave lava (" + names + ")");
    // How much: two pools over each other burn like one, about 120 a second, and the fire goes out 2 s after stepping off.
    CollisionSystem collision;
    Player player;
    CombatSystem combat;
    HitPayload fire;
    fire.element = Element::Magma;
    fire.infernoDps = db.Skill("flame_wings")->Get("infernoDps", 4);
    fire.infernoDuration = db.Skill("flame_wings")->Get("infernoDuration", 4);
    walker->position = walker->home = c;
    walker->status.Clear();
    walker->hp = walker->maxHp;
    combat.LeaveLava(c, 120.0f, 3.0f, fire, quiet);
    combat.LeaveLava(Add(c, {30.0f, 0.0f}), 120.0f, 3.0f, fire, quiet);
    const auto run = [&](float seconds) {
        const float before = walker->hp;
        for (float t = 0.0f; t < seconds; t += 1.0f / 60.0f) {
            combat.Update(1.0f / 60.0f, world, units, nullptr, quiet);
            units.Update(1.0f / 60.0f, world, collision, player, quiet);
        }
        return before - walker->hp;
    };
    const float inside = run(2.5f);
    walker->position = walker->home = Add(c, {600.0f, 0.0f});
    run(2.6f);
    const float after = run(1.5f);
    Check(inside > 230.0f && inside < 330.0f && after == 0.0f, "lava hurts (" + std::to_string(inside) + " in 2.5 s), pools never add up, and it stops after stepping off");
    // Real enemies: a wolf and a boss.
    WildlifeDatabase wdb;
    BossDatabase bdb;
    Check(wdb.Load(Paths::Data("wildlife.json")) && bdb.Load(Paths::Data("bosses.json")), "wildlife and bosses load for the lava test");
    GameSession session;
    session.SetWildlife(&wdb);
    session.SetBosses(&bdb);
    session.Init(cfg, eq, &db, world, nullptr);
    session.StartNewRun(world, "phoenix");
    session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
    session.DevSpawnBoss("brambleback", world);
    const int wolf = session.DevSpawnWild("wolf", {c.x, c.y + 300.0f});
    int boss = -1;
    for (const Boss& b : session.Bosses().Bosses()) if (b.def == bdb.IndexOf("brambleback")) boss = b.unit;
    UnitSystem mobs = session.Units();
    for (const Unit& u : session.Units().Units()) if (u.id != wolf && u.id != boss) mobs.Get(u.id)->alive = false;
    float burnt[2] = {0.0f, 0.0f};
    if (wolf >= 0 && boss >= 0) {
        combat.Clear();
        mobs.Get(boss)->damageTaken = 1.0f;  // it is still rising: nothing hurts it yet
        for (int id : {wolf, boss}) combat.LeaveLava(mobs.Get(id)->position, 120.0f, 3.0f, fire, quiet);
        for (int i = 0; i < 60; ++i) {
            combat.Update(1.0f / 60.0f, world, mobs, nullptr, quiet);
            mobs.Update(1.0f / 60.0f, world, collision, player, quiet);
        }
        burnt[0] = mobs.Get(wolf)->maxHp - mobs.Get(wolf)->hp;
        burnt[1] = mobs.Get(boss)->maxHp - mobs.Get(boss)->hp;
    }
    Check(burnt[0] > 40.0f && burnt[1] > 40.0f, "a wolf and a boss burn in it too (" + std::to_string(burnt[0]) + ", " + std::to_string(burnt[1]) + " in a second)");
}

void TestVenomMechanics(const PetDatabase& db) {
    std::printf("\n== Mythical Venom: toxic storm, Death Stare, Plague Execution, Serpent Barrage, venom pool, poison ticks ==\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    EquipmentConfig eq;
    LoadEquipmentConfig(Paths::Data("equipment.json"), eq);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    bool petrified = false, venomPoison = false, festered = false;
    int zoneStyle = -1;
    auto lab = [&](const std::string& petId, SkillSlot slot, float seconds, std::vector<std::string>& sounds, float& worstHp) {
        GameSession session;
        session.Init(cfg, eq, &db, world, nullptr);
        session.StartNewRun(world, petId);
        const Vector2 c = world.TrainingCenter();
        session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
        std::vector<std::vector<SoundCue>> tap;
        session.DevTapSounds(&tap);
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        const Unit* dummy = &session.Units().Units()[0];
        for (const Unit& u : session.Units().Units()) {
            if (u.alive && Distance(u.position, session.ActivePet().position) < Distance(dummy->position, session.ActivePet().position)) dummy = &u;
        }
        const int id = dummy->id;
        session.DevCast(slot, dummy->position);
        worstHp = 1.0f;
        petrified = venomPoison = festered = false;
        zoneStyle = -1;
        for (float t = 0.0f; t < seconds; t += kStep) {
            Tap(session, world, in);
            for (const Unit& u : session.Units().Units()) {
                if (u.id != id || u.maxHp <= 0.0f) continue;
                worstHp = std::min(worstHp, u.hp / u.maxHp);
                petrified = petrified || u.status.Has(StatusType::Petrify);
                const StatusEffect* p = u.status.Find(StatusType::Poison);
                venomPoison = venomPoison || (p != nullptr && p->strength2 > 0.5f);
                const StatusEffect* d = u.status.Find(StatusType::Decay);
                festered = festered || (d != nullptr && d->strength >= 0.45f);
            }
            for (const GroundZone& z : session.Combat().Zones()) {
                if (z.element == Element::Venom && z.remaining > 0.0f) zoneStyle = std::max(zoneStyle, static_cast<int>(z.style));
            }
        }
        for (const auto& frame : tap) {
            for (const SoundCue& cue : frame) sounds.push_back(cue.name);
        }
    };
    auto count = [](const std::vector<std::string>& v, const char* name) {
        return static_cast<int>(std::count(v.begin(), v.end(), std::string(name)));
    };
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("hydra", SkillSlot::R, 5.0f, s, hp);
        Check(count(s, "venom/heads_rise") >= 1 && count(s, "venom/burst_big") >= 1 && count(s, "venom/storm_loop") >= 1 && venomPoison && hp < 1.0f,
              "Eternal Venom: the heads rear up, a toxic storm breaks over the area and soaks the target in Venom poison");
    }
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("basilisk", SkillSlot::R, 6.0f, s, hp);
        Check(count(s, "venom/gaze_charge") >= 1 && count(s, "venom/stare") >= 1 && petrified && zoneStyle == venom_zone::kStare && hp < 1.0f,
              "Death Stare: the eyes charge, the stare turns the target to stone and crushes the area");
        Check(count(s, "venom/burst_big") >= 1, "Death Stare ends in a violent venom burst");
    }
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("manticore", SkillSlot::R, 4.0f, s, hp);
        Check(count(s, "venom/roar") >= 1 && count(s, "venom/plague") >= 1 && count(s, "venom/spike_land") >= 3 && venomPoison && hp < 1.0f,
              "Plague Execution: a roar and a leap, giant venom spikes rain down, the stinger dive bursts in venom (" +
                  std::to_string(count(s, "venom/spike_land")) + " spikes)");
    }
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("basilisk", SkillSlot::Q, 3.0f, s, hp);
        Check(petrified && count(s, "venom/gaze") >= 1, "Petrifying Gaze holds the target still for a moment");
    }
    // Owner 2026-12-16: the Venom pets hit far too hard; their damage is cut and one skill each festers the
    // wound (healing reduction, Decay): Hydra Q, Basilisk F, Manticore Q. Poison stacks capped at 5 (R 6).
    for (const auto& [petId, slot] : {std::pair<const char*, SkillSlot>{"hydra", SkillSlot::Q}, {"manticore", SkillSlot::Q}}) {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab(petId, slot, 1.5f, s, hp);
        Check(festered && hp < 1.0f, std::string(petId) + ": its venom festers the wound (healing reduction)");
    }
    {
        int worstStacks = 0;
        for (const char* petId : {"hydra", "basilisk", "manticore"}) {
            const PetData* pd = db.Pet(petId);
            for (const std::string& id : {pd->passive, pd->skills[0], pd->skills[1], pd->skills[2], pd->skills[3]}) {
                const SkillData* sd = db.Skill(id);
                if (sd != nullptr && sd->Has("maxStacks")) worstStacks = std::max(worstStacks, static_cast<int>(sd->Get("maxStacks", 4)));
            }
        }
        Check(worstStacks > 0 && worstStacks <= 6, "Venom poison stacks capped at 6 (" + std::to_string(worstStacks) + ")");
    }
    // Systems directly: the barrage of heads and the venom pool.
    auto setup = [&](const char* petId, UnitSystem& units, Pet& pet) {
        units.SpawnTrainingGround(world, cfg.world.training);
        pet.Init(db.Pet(petId), cfg.pets, 40);
        pet.position = world.TrainingCenter();
        for (int i = 0; i < 4; ++i) pet.Upgrade(static_cast<SkillSlot>(i));
        for (const auto& view : units.Units()) units.Get(view.id)->position = units.Get(view.id)->home = Add(pet.position, {2000.0f, 2000.0f});
    };
    Player player;
    {  // Serpent Barrage: the heads bite several enemies around the Hydra
        UnitSystem units;
        EffectsSystem fx;
        CombatSystem combat;
        SkillSystem skills;
        skills.Init(&db, &cfg.pets);
        Pet pet;
        setup("hydra", units, pet);
        const int n = std::min<int>(3, static_cast<int>(units.Units().size()));
        for (int i = 0; i < n; ++i) {
            Unit* u = units.Get(units.Units()[static_cast<std::size_t>(i)].id);
            u->position = u->home = Add(pet.position, {120.0f + 60.0f * static_cast<float>(i), -60.0f + 60.0f * static_cast<float>(i)});
            u->hp = u->maxHp = 100000.0f;
        }
        skills.Cast(pet, SkillSlot::E, units.Units()[0].position, player, units, combat, fx);
        int hurt = 0;
        for (int i = 0; i < n; ++i) hurt += units.Units()[static_cast<std::size_t>(i)].hp < 100000.0f ? 1 : 0;
        Check(n >= 3 && hurt >= 3, "Serpent Barrage: the heads strike every enemy around the Hydra (" + std::to_string(hurt) + " hit)");
    }
    {  // Corrosive Tail: the Basilisk's festering splash (healing reduction)
        UnitSystem units;
        EffectsSystem fx;
        CombatSystem combat;
        SkillSystem skills;
        skills.Init(&db, &cfg.pets);
        Pet pet;
        setup("basilisk", units, pet);
        Unit* u = units.Get(units.Units()[0].id);
        u->position = u->home = Add(pet.position, {120.0f, 0.0f});
        u->hp = u->maxHp = 100000.0f;
        skills.Cast(pet, SkillSlot::F, u->position, player, units, combat, fx);
        const StatusEffect* d = units.Get(units.Units()[0].id)->status.Find(StatusType::Decay);
        Check(d != nullptr && d->strength >= 0.45f, "basilisk: Corrosive Tail festers the wound (healing reduction)");
    }
    {  // Venom poison: every tick answers with a wave of corrosion, heavier as the stacks pile up
        UnitSystem units;
        EffectsSystem fx;
        CollisionSystem collision;
        Pet pet;
        setup("manticore", units, pet);
        Unit* u = units.Get(units.Units()[0].id);
        u->position = u->home = Add(pet.position, {200.0f, 0.0f});
        u->hp = u->maxHp = 100000.0f;
        int light = 0, heavy = 0, surge = 0;
        for (float t = 0.0f; t < 6.0f; t += 0.05f) {
            if (std::fmod(t, 0.5f) < 0.05f) units.ApplyStatus(u->id, StatusType::Poison, 4.0f, 20.0f, 1.0f, 10);
            units.Update(0.05f, world, collision, player, fx);
            for (const SoundCue& cue : fx.TakeSounds()) {
                const std::string n = cue.name;
                light += n == "venom/corrode_hit";
                heavy += n == "venom/corrode_heavy";
                surge += n == "venom/corrode_surge";
            }
        }
        // Classic Poison (Cobra) keeps its own tick, without the Venom corrosion.
        Unit* v = units.Get(units.Units()[1].id);
        v->position = v->home = Add(pet.position, {-200.0f, 0.0f});
        v->hp = v->maxHp = 100000.0f;
        int classic = 0;
        units.ApplyStatus(v->id, StatusType::Poison, 3.0f, 20.0f, 0.0f, 4);
        u->status.Clear();
        for (float t = 0.0f; t < 2.0f; t += 0.05f) {
            units.Update(0.05f, world, collision, player, fx);
            for (const SoundCue& cue : fx.TakeSounds()) classic += std::string(cue.name).rfind("venom/corrode", 0) == 0;
        }
        Check(light >= 1 && heavy >= 2 && surge >= 3 && u->hp < 100000.0f && classic == 0,
              "Venom poison eats in tick after tick, the corrosion sound growing with the stacks (" + std::to_string(light) + " light, " +
                  std::to_string(heavy) + " heavy, " + std::to_string(surge) + " surging); classic Poison keeps its own sound");
    }
    {  // Venom Strike: the dash leaves a small pool of venom where it bit
        GameSession session;
        session.Init(cfg, eq, &db, world, nullptr);
        session.StartNewRun(world, "basilisk");
        const Vector2 c = world.TrainingCenter();
        session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        session.DevCast(SkillSlot::E, Add(session.ActivePet().position, {300.0f, 0.0f}));
        bool pool = false;
        for (float t = 0.0f; t < 1.5f; t += kStep) {
            Tap(session, world, in);
            for (const GroundZone& z : session.Combat().Zones()) pool = pool || (z.element == Element::Venom && z.style == venom_zone::kPool && z.remaining > 0.0f);
        }
        Check(pool, "Venom Strike leaves a small pool of venom where it lands");
    }
}

void TestQuakeMechanics(const PetDatabase& db) {
    std::printf("\n== Mythical Quake: fortress aura, shell, walls, pillars, Worldbreaker ==\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    EquipmentConfig eq;
    LoadEquipmentConfig(Paths::Data("equipment.json"), eq);
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    // Ultimates beside the practice targets: the right sounds play and the nearest dummy is hurt. `ruins` = the longest
    // a visual-only ruins zone (owner 2026-12-13) stayed alive, measured from the cast; `inertHurt` = it hit nobody.
    float ruins = 0.0f;
    auto lab = [&](const std::string& petId, SkillSlot slot, float seconds, std::vector<std::string>& sounds, float& worstHp) {
        GameSession session;
        session.Init(cfg, eq, &db, world, nullptr);
        session.StartNewRun(world, petId);
        const Vector2 c = world.TrainingCenter();
        session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
        std::vector<std::vector<SoundCue>> tap;
        session.DevTapSounds(&tap);
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        const Unit* dummy = &session.Units().Units()[0];
        for (const Unit& u : session.Units().Units()) {
            if (u.alive && Distance(u.position, session.ActivePet().position) < Distance(dummy->position, session.ActivePet().position)) dummy = &u;
        }
        const int id = dummy->id;
        session.DevCast(slot, dummy->position);
        worstHp = 1.0f;
        ruins = 0.0f;
        for (float t = 0.0f; t < seconds; t += kStep) {
            Tap(session, world, in);
            for (const Unit& u : session.Units().Units()) {
                if (u.id == id && u.maxHp > 0.0f) worstHp = std::min(worstHp, u.hp / u.maxHp);
            }
            for (const GroundZone& z : session.Combat().Zones()) {
                if (z.inert && z.style == quake_zone::kRuins && z.remaining > 0.0f) ruins = t;
            }
        }
        for (const auto& frame : tap) {
            for (const SoundCue& cue : frame) sounds.push_back(cue.name);
        }
    };
    auto count = [](const std::vector<std::string>& v, const char* name) {
        return static_cast<int>(std::count(v.begin(), v.end(), std::string(name)));
    };
    // Owner 2026-12-23: the broken ground, blocks and spikes of the three Ultimates stay about 7 s (the Behemoth's from its
    // last blow, 3 s in), as a visual-only zone (the damage numbers are unchanged).
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("behemoth", SkillSlot::R, 12.0f, s, hp);
        Check(ruins > 9.0f && ruins < 11.5f, "Worldbreaker: the broken ground stays about 7 s after the last blow (" + std::to_string(ruins) + " s)");
        lab("world_turtle", SkillSlot::R, 12.0f, s, hp);
        Check(ruins > 6.0f && ruins < 8.5f, "Continental Collapse: the deformed battlefield and its blocks stay about 7 s (" + std::to_string(ruins) + " s)");
        lab("gargoyle", SkillSlot::R, 10.0f, s, hp);
        Check(ruins > 6.0f && ruins < 8.5f, "Colossus Awakening: the shattered ground and the pillars stay about 7 s (" + std::to_string(ruins) + " s)");
    }
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("behemoth", SkillSlot::R, 5.0f, s, hp);
        Check(count(s, "quake/boulder") >= 6 && count(s, "quake/collapse") >= 1 && hp < 1.0f,
              "Worldbreaker: boulders burst up one after another, then everything collapses in one blast (" +
                  std::to_string(count(s, "quake/boulder")) + " boulders, " + std::to_string(count(s, "quake/collapse")) + " collapse)");
    }
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("gargoyle", SkillSlot::R, 4.0f, s, hp);
        Check(count(s, "quake/dive_crash") >= 1 && count(s, "quake/pillar") >= 4 && hp < 1.0f,
              "Colossus Awakening: a crashing dive, then stone pillars erupt one after another (" + std::to_string(count(s, "quake/pillar")) + " pillars)");
    }
    {
        std::vector<std::string> s;
        float hp = 1.0f;
        lab("world_turtle", SkillSlot::R, 2.0f, s, hp);
        Check(count(s, "quake/collapse") >= 1 && count(s, "quake/crack") >= 2 && hp < 1.0f,
              "Continental Collapse: strata break and heave up all round, the blast hurts");
    }
    // Systems directly: the riding fortress aura, the shell, the walls.
    auto setup = [&](const char* petId, UnitSystem& units, Pet& pet) {
        units.SpawnTrainingGround(world, cfg.world.training);
        pet.Init(db.Pet(petId), cfg.pets, 40);
        pet.position = world.TrainingCenter();
        for (int i = 0; i < 4; ++i) pet.Upgrade(static_cast<SkillSlot>(i));
        for (const auto& view : units.Units()) units.Get(view.id)->position = units.Get(view.id)->home = Add(pet.position, {2000.0f, 2000.0f});
    };
    CollisionSystem collision;
    Player player;
    {  // Stone Fortress: the grinding aura rides with the Behemoth and hurts what stands next to it
        UnitSystem units;
        EffectsSystem fx;
        CombatSystem combat;
        SkillSystem skills;
        skills.Init(&db, &cfg.pets);
        Pet pet;
        setup("behemoth", units, pet);
        skills.Cast(pet, SkillSlot::F, pet.position, player, units, combat, fx);
        bool follow = false;
        for (const GroundZone& z : combat.Zones()) follow = follow || (z.followPet && z.element == Element::Quake);
        pet.position = Add(pet.position, {400.0f, 0.0f});
        Unit* target = units.Get(0);
        target->position = target->home = Add(pet.position, {90.0f, 0.0f});
        target->hp = target->maxHp = 100000.0f;
        for (float t = 0.0f; t < 1.0f; t += 0.05f) {
            combat.Update(0.05f, world, units, &pet, fx);
            units.Update(0.05f, world, collision, player, fx);
        }
        bool moved = false;
        for (const GroundZone& z : combat.Zones()) moved = moved || (z.followPet && Distance(z.position, pet.position) < 1.0f);
        Check(follow && moved && target->hp < 100000.0f && pet.status.ShieldAmount() > 0.0f,
              "Stone Fortress: a shield, and a grinding aura that rides with the Behemoth and hurts what stands next to it");
    }
    {  // Fortress Shell: the turtle holds still in its shell, then bursts out and hits what is around
        UnitSystem units;
        EffectsSystem fx;
        CombatSystem combat;
        SkillSystem skills;
        skills.Init(&db, &cfg.pets);
        Pet pet;
        setup("world_turtle", units, pet);
        Unit* target = units.Get(0);
        target->position = target->home = Add(pet.position, {120.0f, 0.0f});
        target->hp = target->maxHp = 100000.0f;
        skills.Cast(pet, SkillSlot::E, pet.position, player, units, combat, fx);
        const bool shelled = pet.shellTimer > 2.0f && pet.status.ShieldAmount() > 0.0f;
        float before = target->hp;
        bool burst = false;
        for (float t = 0.0f; t < 3.6f; t += 0.05f) {
            combat.Update(0.05f, world, units, &pet, fx);
            units.Update(0.05f, world, collision, player, fx);
            pet.shellTimer = std::max(0.0f, pet.shellTimer - 0.05f);
            for (const SoundCue& cue : fx.TakeSounds()) burst = burst || std::string(cue.name) == "quake/shell_burst";
        }
        Check(shelled && burst && target->hp < before, "Fortress Shell: withdrawn and shielded, then it bursts out of the shell and hits what is around");
    }
    {  // Earth Guardian: the walls shove enemies inside out through the ring and keep them out
        UnitSystem units;
        EffectsSystem fx;
        CombatSystem combat;
        SkillSystem skills;
        skills.Init(&db, &cfg.pets);
        Pet pet;
        setup("world_turtle", units, pet);
        Unit* target = units.Get(0);
        target->position = target->home = Add(pet.position, {60.0f, 0.0f});
        target->hp = target->maxHp = 100000.0f;
        target->kind = UnitKind::MovingTarget;  // an enemy walking about inside the ring (not a dummy on a spring)
        target->patrolA = target->patrolB = target->home;
        skills.Cast(pet, SkillSlot::F, pet.position, player, units, combat, fx);
        float radius = 0.0f;
        for (const GroundZone& z : combat.Zones()) if (z.wall) radius = z.radius;
        float d = 0.0f;  // it keeps walking back in; the walls keep shoving it out
        for (float t = 0.0f; t < 1.5f; t += 0.05f) {
            combat.Update(0.05f, world, units, &pet, fx);
            units.Update(0.05f, world, collision, player, fx);
            d = std::max(d, Distance(target->position, pet.position));
        }
        Check(radius > 0.0f && d > radius, "Earth Guardian: the stone walls shove an enemy inside out through the ring (" + std::to_string(d) + " > " + std::to_string(radius) + ")");
    }
}

// ---------------------------------------------------------------------------------------------
// Phase 4A-1: terrain, Verdant Forest placement, terrain collision, environment sound.
// ---------------------------------------------------------------------------------------------
void TestTerrain() {
    std::printf("[Phase 4A terrain]\n");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg), "balance.json loads with the terrain block");
    Check(cfg.world.width == 61200.0f && cfg.world.height == 61200.0f, "world is 61200 x 61200 (2026-12-13: 1.5 times as wide and tall as 40800^2)");
    World a;
    World b;
    a.Generate(cfg.world);
    b.Generate(cfg.world);
    const Terrain& t = a.GetTerrain();
    Check(t.Valid() && t.Columns() == 1914 && t.Rows() == 1914, "terrain grid covers the map (1914 x 1914 samples)");
    Check(std::fabs(t.AreaScale() - 18.06f) < 0.05f, "map area is 18 times the 14400^2 world (2.25 times 40800^2)");
    Check(std::fabs(cfg.world.terrain.verdantRadius - 3700.0f * t.MapScale()) < 30.0f, "the Verdant Forest grows with the map (same share of it)");
    Check(t.WaterGrid() == b.GetTerrain().WaterGrid() && t.EdgeGrid() == b.GetTerrain().EdgeGrid() &&
              t.PathGrid() == b.GetTerrain().PathGrid() && t.FreeGrid() == b.GetTerrain().FreeGrid(),
          "same seed gives the same terrain");
    bool samePropsAB = a.Props().size() == b.Props().size();
    for (std::size_t i = 0; samePropsAB && i < a.Props().size(); ++i) {
        samePropsAB = a.Props()[i].kind == b.Props()[i].kind && a.Props()[i].position.x == b.Props()[i].position.x &&
                      a.Props()[i].position.y == b.Props()[i].position.y;
    }
    Check(samePropsAB, "same seed gives the same props");
    WorldConfig other = cfg.world;
    other.seed += 1;
    World c;
    c.Generate(other);
    Check(c.GetTerrain().WaterGrid() != t.WaterGrid(), "another seed gives another layout");

    // Spawn and the meadow beside it: dry, open, far from the edge.
    const Vector2 spawn = a.SpawnPoint();
    Check(t.Free(spawn) > 400.0f && t.Water(spawn) < -400.0f && t.Edge(spawn) > 2500.0f, "spawn is dry, open and central");
    Check(t.Free(a.TrainingCenter()) > cfg.world.training.radius && t.Water(a.TrainingCenter()) < -cfg.world.training.radius,
          "the meadow by the camp stays dry and walkable");
    Check(a.BiomeAt(spawn) == Biome::VerdantForest, "spawn is in the Verdant Forest");

    // Map layout: the five other biomes around the forest (Phase 4A-2 builds them).
    const float out = cfg.world.terrain.verdantRadius * 1.45f;
    Check(a.BiomeAt(Add(spawn, {0.0f, -out})) == Biome::FrozenTundra, "north is Frozen Tundra");
    Check(a.BiomeAt(Add(spawn, {out, 0.0f})) == Biome::GoldenDunes, "east is Golden Dunes");
    Check(a.BiomeAt(Add(spawn, {-out, 0.0f})) == Biome::ShadowWoods, "west is Shadow Woods");
    Check(a.BiomeAt(Add(spawn, Scale(FromAngle(0.85f), out))) == Biome::AzureCoast, "south-east is Azure Coast");
    Check(a.BiomeAt(Add(spawn, Scale(FromAngle(2.45f), out))) == Biome::InfernoHighlands, "south-west is Inferno Highlands");

    // Water features.
    int verdantLakes = 0;
    for (const Terrain::Lake& l : t.Lakes()) verdantLakes += l.biome == Biome::VerdantForest ? 1 : 0;
    Check(verdantLakes == static_cast<int>(std::lround(static_cast<float>(cfg.world.terrain.lakeCount) * t.AreaScale())),
          "every Verdant lake found a place (count grows with the map)");
    Check(t.River().size() > 40, "the river is a long, smooth line");
    Check(static_cast<int>(t.Fords().size()) >= cfg.world.terrain.fordCount, "the river has its fords");
    bool fordsWalkable = true;
    for (const Terrain::Ford& f : t.Fords()) fordsWalkable = fordsWalkable && t.Free(f.center) > 40.0f;
    Check(fordsWalkable, "every ford can be walked across");
    for (const Terrain::Lake& l : t.Lakes()) {
        if (l.biome == Biome::VerdantForest) Check(t.Free(l.center) < 0.0f && t.Water(l.center) > 60.0f, "lake centres are deep water");
    }
    Check(Distance(spawn, t.Lakes()[0].center) < cfg.world.terrain.lakeMinSpawnDistance + 650.0f + 1.0f,
          "the first lake is close to the camp");

    // Props respect the terrain.
    int wetSolids = 0, outsideSolids = 0, wallInside = 0, onTrail = 0;
    for (const WorldProp& p : a.Props()) {
        if (IsSolidPlacement(p.kind)) {
            if (t.Water(p.position) > 0.0f) ++wetSolids;
            if (t.Edge(p.position) < 0.0f) ++outsideSolids;
            if (p.colliderRadius > 0.0f && p.kind != PropKind::Tree && t.Path(p.position) < 0.0f) ++onTrail;
        }
        if (p.kind == PropKind::WallTree && (t.Edge(p.position) > 41.0f || p.colliderRadius > 0.0f)) ++wallInside;
    }
    Check(wetSolids == 0, "no tree, rock, log or bush stands in water");
    Check(outsideSolids == 0, "no solid prop in the world border");
    Check(onTrail == 0, "rocks and logs stay off the trails");
    Check(wallInside == 0, "deep-forest canopies sit on the world border and have no collider");
    Check(a.CountOf(PropKind::WallTree) > 60, "the Shadow Woods border is lined with deep forest");
    Check(a.CountOf(PropKind::Reed) > 100 && a.CountOf(PropKind::LilyPad) > 30, "shores have reeds and lily pads");
    int nearWood = 0, nearStone = 0;
    for (const WorldProp& p : a.Props()) {
        const float d = Distance(p.position, spawn);
        if ((p.kind == PropKind::Tree || p.kind == PropKind::Log) && d < 1500.0f) ++nearWood;
        if (p.kind == PropKind::Rock && d < 1800.0f) ++nearStone;
    }
    Check(nearWood >= 12 && nearStone >= 5, "Wood and Stone near the camp (" + std::to_string(nearWood) + " / " +
                                                std::to_string(nearStone) + ")");
    Check(a.CountOf(PropKind::Tree) >= cfg.world.greenForest.trees.count * 9 / 10 &&
              a.CountOf(PropKind::Rock) >= cfg.world.greenForest.rocks.count * 9 / 10,
          "resource node counts kept (>= 90% of balance.json)");

    // Reachability: flood fill of the grid where the player fits, from the spawn.
    const int cols = t.Columns(), rows = t.Rows();
    const float cell = t.CellSize();
    const float playerRadius = cfg.player.radius;
    std::vector<std::uint8_t> seen(static_cast<std::size_t>(cols * rows), 0);
    std::vector<int> stack{static_cast<int>(spawn.y / cell) * cols + static_cast<int>(spawn.x / cell)};
    int walkable = 0, reached = 0;
    for (std::size_t i = 0; i < seen.size(); ++i) walkable += t.FreeGrid()[i] > playerRadius ? 1 : 0;
    while (!stack.empty()) {
        const int i = stack.back();
        stack.pop_back();
        if (seen[static_cast<std::size_t>(i)] || t.FreeGrid()[static_cast<std::size_t>(i)] <= playerRadius) continue;
        seen[static_cast<std::size_t>(i)] = 1;
        ++reached;
        const int x = i % cols, y = i / cols;
        if (x > 0) stack.push_back(i - 1);
        if (x + 1 < cols) stack.push_back(i + 1);
        if (y > 0) stack.push_back(i - cols);
        if (y + 1 < rows) stack.push_back(i + cols);
    }
    std::printf("  walkable cells %d, reached from the camp %d (%.1f%%)\n", walkable, reached,
                100.0 * reached / std::max(1, walkable));
    Check(reached >= walkable * 97 / 100, "almost all walkable ground is connected to the camp (fords work)");
    bool bothBanks = true;
    for (const Terrain::Ford& f : t.Fords()) {
        for (float side : {-1.0f, 1.0f}) {
            const Vector2 bank = Add(f.center, Scale(f.across, side * (f.halfWidth + 120.0f)));
            const int i = static_cast<int>(bank.y / cell) * cols + static_cast<int>(bank.x / cell);
            bool any = false;
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx) any = any || seen[static_cast<std::size_t>(i + dy * cols + dx)];
            bothBanks = bothBanks && any;
        }
    }
    Check(bothBanks, "both banks of every ford are reachable");

    // Terrain collision: deep water and the forest edge push the player out.
    CollisionSystem collision;
    Vector2 inLake = t.Lakes()[0].center;
    for (int i = 0; i < 6; ++i) collision.ResolveCircle(a, inLake, playerRadius);
    Check(t.Free(inLake) >= playerRadius - 1.0f, "a player dropped in a lake ends on the shore");
    Vector2 outside{spawn.x, 150.0f};  // inside the northern border band
    for (int i = 0; i < 12; ++i) collision.ResolveCircle(a, outside, playerRadius);
    Check(t.Free(outside) >= playerRadius - 1.0f, "the world border pushes the player back inside");
    Check(collision.Overlaps(a, t.Lakes()[0].center, playerRadius), "deep water counts as an obstacle for spawning checks");

    // Walking into the first lake from the camp never sinks into deep water.
    Vector2 pos = spawn;
    const Vector2 dir = Normalize(Sub(t.Lakes()[0].center, spawn));
    float worst = 0.0f;
    for (int frame = 0; frame < 60 * 20; ++frame) {
        pos = Add(pos, Scale(dir, 280.0f / 60.0f));
        collision.ResolveCircle(a, pos, playerRadius);
        worst = std::max(worst, playerRadius - t.Free(pos));
    }
    Check(worst < 1.5f, "walking into the lake slides along the shore");
}

// Day & night and weather (2026-12-22): timing, smoothness, readable nights, staged weather, settings.
void TestDayNightWeather() {
    std::printf("[Day & night, weather]\n");
    EnvironmentConfig cfg;
    Check(LoadEnvironmentConfig(Paths::Data("environment.json"), cfg), "data/environment.json loads");
    Check(std::fabs(cfg.DayLength() - 900.0f) < 0.01f && cfg.sunrise == 120.0f && cfg.day == 360.0f && cfg.sunset == 120.0f && cfg.night == 300.0f,
          "a day lasts 15 minutes: 2 sunrise, 6 day, 2 sunset, 5 night");

    float jump = 0.0f, darkest = 1.0f;
    Vector3 last = EnvironmentSystem::AmbientAt(cfg.DayLength() - 0.1f, cfg);
    for (float t = 0.0f; t < cfg.DayLength(); t += 0.1f) {
        const Vector3 a = EnvironmentSystem::AmbientAt(t, cfg);
        jump = std::max({jump, std::fabs(a.x - last.x), std::fabs(a.y - last.y), std::fabs(a.z - last.z)});
        darkest = std::min(darkest, a.x * 0.299f + a.y * 0.587f + a.z * 0.114f);
        last = a;
    }
    Check(jump < 0.003f, "the light never jumps, also where the day starts over");
    Check(darkest >= 0.42f, "the night stays bright enough to play");

    const std::array<float, kBiomes> forest{1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    auto after = [&](float dt, int steps) {
        EnvironmentSystem e;
        e.SetConfig(cfg);
        e.Reset(5u);
        for (int i = 0; i < steps; ++i) e.Update(dt, forest, true, true);
        return e.State().clock;
    };
    Check(std::fabs(after(1.0f / 30.0f, 6000) - after(1.0f / 240.0f, 48000)) < 0.5f, "the day runs at the same speed at 30 and 240 FPS");

    // Two hours of weather in every biome at once, the camera standing in all six.
    std::array<float, kBiomes> everywhere{};
    everywhere.fill(1.0f / static_cast<float>(kBiomes));
    EnvironmentSystem sky;
    sky.SetConfig(cfg);
    sky.Reset(11u);
    std::array<Weather, kBiomes> now{};
    std::array<float, kBiomes> held{};
    std::array<std::set<Weather>, kBiomes> seen;
    for (int b = 0; b < kBiomes; ++b) now[static_cast<std::size_t>(b)] = sky.WeatherOf(static_cast<Biome>(b));
    bool staged = true, lengths = true, bounded = true;
    float lookJump = 0.0f, lastRain = 0.0f;
    const float dt = 0.1f;
    for (int i = 0; i < 72000; ++i) {
        sky.Update(dt, everywhere, true, true);
        const EnvironmentState& s = sky.State();
        if (i > 0) lookJump = std::max(lookJump, std::fabs(s.weather.rain - lastRain));
        lastRain = s.weather.rain;
        bounded = bounded && s.fog.w <= 0.6f && s.weather.rain <= 1.0f && s.weather.snow <= 1.0f && s.ambient.x * 0.299f + s.ambient.y * 0.587f + s.ambient.z * 0.114f >= 0.419f;
        for (int b = 0; b < kBiomes; ++b) {
            const std::size_t k = static_cast<std::size_t>(b);
            const Weather w = sky.WeatherOf(static_cast<Biome>(b));
            held[k] += dt;
            if (w == now[k]) continue;
            staged = staged && EnvironmentSystem::StepToward(now[k], w) == w;
            lengths = lengths && (now[k] == Weather::Clear || held[k] <= cfg.spellMax + 0.2f) && (i < 3000 || held[k] >= cfg.stepMin - 0.2f);
            seen[k].insert(w);
            now[k] = w;
            held[k] = 0.0f;
        }
    }
    Check(staged, "weather moves one stage at a time");
    Check(EnvironmentSystem::StepToward(Weather::Clear, Weather::HeavyRain) == Weather::Rain && EnvironmentSystem::StepToward(Weather::Thunderstorm, Weather::Clear) == Weather::HeavyRain &&
              EnvironmentSystem::StepToward(Weather::Clear, Weather::Blizzard) == Weather::Snow,
          "clear sky never turns straight into a storm, nor back");
    Check(lengths, "every stage and spell keeps to its configured length");
    Check(bounded, "fog, rain, snow and darkness stay within bounds in every mix");
    Check(lookJump < 0.02f, "rain swells and fades instead of switching");
    {
        EnvironmentSystem storm;
        storm.SetConfig(cfg);
        storm.Reset(3u);
        storm.DevForceWeather(Weather::Thunderstorm);
        int flashes = 0, claps = 0;
        float since = 1000.0f, shortest = 1000.0f, last2 = 0.0f;
        for (int i = 0; i < 6000; ++i) {
            storm.Update(dt, forest, true, true);
            claps += storm.TakeThunder() > 0.0f ? 1 : 0;
            since += dt;
            if (storm.State().flash > last2) {
                ++flashes;
                shortest = std::min(shortest, since);
                since = 0.0f;
            }
            last2 = storm.State().flash;
        }
        Check(flashes > 20 && std::abs(flashes - claps) <= 1 && shortest >= cfg.thunderMin - 0.2f, "every flash has its thunder, and lightning never flickers");
    }
    auto only = [&](Biome b, std::set<Weather> allowed) {
        for (Weather w : seen[static_cast<std::size_t>(b)]) {
            if (allowed.count(w) == 0) return false;
        }
        return !seen[static_cast<std::size_t>(b)].empty();
    };
    using W = Weather;
    Check(only(Biome::VerdantForest, {W::Clear, W::Rain, W::Fog}) && only(Biome::FrozenTundra, {W::Clear, W::Snow, W::Blizzard, W::Fog}) &&
              only(Biome::ShadowWoods, {W::Clear, W::Fog, W::LightRain}) && only(Biome::GoldenDunes, {W::Clear, W::HeatHaze}) &&
              only(Biome::AzureCoast, {W::Clear, W::Rain, W::HeavyRain, W::Thunderstorm}) && only(Biome::InfernoHighlands, {W::Clear, W::Ashfall, W::HeatHaze}),
          "each biome only has its own weathers");

    // Switched off: steady daylight and still air, while the clock keeps its place.
    for (int i = 0; i < 300; ++i) sky.Update(dt, everywhere, false, false);
    const EnvironmentState& off = sky.State();
    Check(off.night == 0.0f && off.ambient.x > 0.99f && off.weather.rain < 0.01f && off.weather.fog < 0.01f, "both switches off: plain daylight, no weather");

    GameSettings a;
    a.graphics = {VfxQuality::Low, false, true, false, true, false, true, false, false};
    const std::string path = Paths::Saves("graphics_settings_test.json");
    GameSettings b;
    Check(SaveSettings(path, a) && LoadSettings(path, b) && b.graphics.quality == VfxQuality::Low && !b.graphics.lighting && b.graphics.bloom && !b.graphics.shadows &&
              b.graphics.fog && !b.graphics.weather && b.graphics.particles && !b.graphics.post && !b.graphics.dayNight,
          "the Lighting & Weather settings are saved and restored");
    std::filesystem::remove(path);
}

void TestEnvironmentAudio() {
    std::printf("[Phase 4A environment sound]\n");
    const auto recipes = EnvironmentSoundRecipes();
    Check(recipes.size() == 19, "Verdant + biome beds, calls, discovery, biome-shift, weather and night sounds");
    for (const auto& recipe : recipes) {
        for (int v = 0; v < recipe.variations; ++v) {
            sfx::Rng rng(static_cast<std::uint32_t>(std::hash<std::string>{}(recipe.name)) + 7919u * static_cast<unsigned>(v + 1));
            const auto samples = recipe.render(rng, v);
            bool finite = !samples.empty();
            double energy = 0.0;
            float peak = 0.0f;
            for (float sample : samples) {
                finite = finite && std::isfinite(sample);
                energy += static_cast<double>(sample) * sample;
                peak = std::max(peak, std::fabs(sample));
            }
            const double rms = std::sqrt(energy / std::max<std::size_t>(1, samples.size()));
            Check(finite && peak <= 0.96f && rms >= 0.01, std::string(recipe.name) + " variant " + std::to_string(v) +
                                                              " finite, unclipped, non-silent");
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Phase 4A-2: the five outer biomes, their water, scenery, the world border and exploration.
// ---------------------------------------------------------------------------------------------
void TestBiomes() {
    std::printf("[Phase 4A-2 biomes]\n");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg), "balance.json loads");
    World world;
    world.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();

    // Weights: every sample sums to 1; each biome owns a real share of the map.
    double share[6] = {0, 0, 0, 0, 0, 0};
    bool sums = true;
    for (std::size_t i = 0; i < t.FreeGrid().size(); i += 37) {
        float sum = 0.0f;
        for (int b = 0; b < 6; ++b) {
            const float w = t.RegionGrid(b)[i];
            sum += w;
            share[b] += w;
        }
        sums = sums && std::fabs(sum - 1.0f) < 0.01f;
    }
    Check(sums, "biome weights sum to 1 everywhere (smooth transitions)");

    // Owner 2026-12-18: patches of one biome turned up inside another. Every region must be one connected
    // piece (4-neighbour flood fill over the strongest region of each cell).
    {
        const int cols = t.Columns(), rows = t.Rows();
        std::vector<int> owner(static_cast<std::size_t>(cols * rows));
        for (std::size_t i = 0; i < owner.size(); ++i) {
            int best = 0;
            for (int r = 1; r < 6; ++r) {
                if (t.RegionGrid(r)[i] > t.RegionGrid(best)[i]) best = r;
            }
            owner[i] = best;
        }
        std::vector<int> seen(owner.size(), 0);
        int pieces[6] = {0, 0, 0, 0, 0, 0};
        std::vector<int> stack;
        for (std::size_t s = 0; s < owner.size(); ++s) {
            if (seen[s]) continue;
            ++pieces[owner[s]];
            seen[s] = 1;
            stack.assign(1, static_cast<int>(s));
            while (!stack.empty()) {
                const int c = stack.back();
                stack.pop_back();
                const int cx = c % cols, cy = c / cols;
                const int nb[4][2] = {{cx + 1, cy}, {cx - 1, cy}, {cx, cy + 1}, {cx, cy - 1}};
                for (const auto& n : nb) {
                    if (n[0] < 0 || n[1] < 0 || n[0] >= cols || n[1] >= rows) continue;
                    const int j = n[1] * cols + n[0];
                    if (seen[static_cast<std::size_t>(j)] || owner[static_cast<std::size_t>(j)] != owner[s]) continue;
                    seen[static_cast<std::size_t>(j)] = 1;
                    stack.push_back(j);
                }
            }
        }
        for (int r = 0; r < 6; ++r) {
            Check(pieces[r] == 1, std::string(BiomeDisplayName(static_cast<Biome>(r))) + " region is one piece (found " +
                                      std::to_string(pieces[r]) + ")");
        }
    }
    for (int b = 0; b < 6; ++b) {
        Check(share[b] > 0.05 * (static_cast<double>(t.FreeGrid().size()) / 37.0),
              std::string(BiomeDisplayName(static_cast<Biome>(b))) + " covers at least 5% of the map");
    }

    // Landmarks: dry, open, inside their biome, at the end of a trail.
    for (int b = 1; b < 6; ++b) {
        const Biome biome = static_cast<Biome>(b);
        const Vector2 l = t.Landmark(biome);
        Check(t.BiomeWeight(l, biome) > 0.8f && t.Free(l) > 120.0f && t.Water(l) < -100.0f,
              std::string(BiomeDisplayName(biome)) + " landmark is dry open ground in its biome");
        Check(t.Path(l) < 10.0f, std::string(BiomeDisplayName(biome)) + " has a trail from the camp");
    }

    // Water of each biome behaves as designed.
    int frozen = 0, lava = 0, swamp = 0, oasis = 0;
    for (const Terrain::Lake& l : t.Lakes()) {
        switch (l.biome) {
            case Biome::FrozenTundra:
                ++frozen;
                Check(t.LiquidAt(l.center) == Terrain::Liquid::Ice && t.Free(l.center) < 0.0f,
                      "frozen lakes look like ice but block like water (R2: collision never changes on a shift)");
                break;
            case Biome::InfernoHighlands:
                ++lava;
                Check(t.LiquidAt(l.center) == Terrain::Liquid::Lava && t.Free(l.center) < 0.0f, "lava blocks the way");
                break;
            case Biome::ShadowWoods:
                ++swamp;
                Check(t.LiquidAt(l.center) == Terrain::Liquid::Swamp, "Shadow Woods pools are swamp water");
                break;
            case Biome::GoldenDunes:
                ++oasis;
                Check(t.LiquidAt(l.center) == Terrain::Liquid::Water && t.Free(l.center) < 0.0f, "oases are deep water");
                break;
            default: break;
        }
    }
    Check(frozen >= 2 && lava >= 3 && swamp >= 3 && oasis >= 1, "every outer biome has its own water");
    Check(!t.Islands().empty() && t.Islands().size() == t.Sandbars().size(), "the coast has islands, each with a sandbar");
    for (const Terrain::Lake& island : t.Islands()) {
        Check(t.Free(island.center) > cfg.player.radius && t.Water(island.center) < 0.0f, "islands are dry land you can walk on");
        int sea = 0;
        for (Vector2 dir : {Vector2{1.0f, 0.0f}, Vector2{-1.0f, 0.0f}, Vector2{0.0f, 1.0f}, Vector2{0.0f, -1.0f}}) {
            sea += t.LiquidAt(Add(island.center, Scale(dir, island.radius * 2.2f))) == Terrain::Liquid::Sea ? 1 : 0;
        }
        Check(sea >= 2, "islands sit in the sea");
    }
    const Vector2 corner{200.0f, 200.0f};
    Check(t.Edge(corner) < 0.0f && t.Free(corner) < 0.0f, "the world border closes the map corners");

    // Scenery: only in its own biome, solid pieces never in water, never in the border.
    int wrongBiome = 0, wet = 0, inBorder = 0;
    int perBiome[6] = {0, 0, 0, 0, 0, 0};
    for (const WorldProp& p : world.Props()) {
        if (p.kind != PropKind::Scenery) continue;
        const SceneryDef& def = Scenery(p.style);
        ++perBiome[static_cast<int>(def.biome)];
        if (t.BiomeWeight(p.position, def.biome) < 0.44f) ++wrongBiome;
        if (def.water == SceneryWater::Dry && t.Water(p.position) > 0.0f) ++wet;
        if (p.colliderRadius > 0.0f && t.Edge(p.position) < 0.0f) ++inBorder;
    }
    Check(wrongBiome == 0, "scenery grows only in its own biome");
    Check(wet == 0, "dry-land scenery never stands in water");
    Check(inBorder == 0, "no solid scenery inside the world border");
    for (int b = 1; b < 6; ++b) {
        Check(perBiome[b] > 300, std::string(BiomeDisplayName(static_cast<Biome>(b))) + " is furnished (" + std::to_string(perBiome[b]) + " pieces)");
    }
    // Phase 4G: the boss clearing takes a few of them away (about 2 % of the biome's area).
    const int trees = static_cast<int>(static_cast<float>(cfg.world.greenForest.trees.count) * t.AreaScale() + 0.5f);
    const int rocks = static_cast<int>(static_cast<float>(cfg.world.greenForest.rocks.count) * t.AreaScale() + 0.5f);
    Check(world.CountOf(PropKind::Tree) <= trees && world.CountOf(PropKind::Tree) >= trees * 96 / 100 && world.CountOf(PropKind::Rock) <= rocks &&
              world.CountOf(PropKind::Rock) >= rocks * 96 / 100,
          "Verdant resource nodes keep their density on the bigger map (" + std::to_string(world.CountOf(PropKind::Tree)) + " trees, " +
              std::to_string(world.CountOf(PropKind::Rock)) + " rocks)");

    // Exploration: new run knows only the camp; walking into a biome discovers it.
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), nullptr, world, nullptr);
    session.StartNewRun(world);
    Check(session.Discovered(Biome::VerdantForest) && !session.Discovered(Biome::FrozenTundra), "a new run knows only the Verdant Forest");
    const int revision = session.ExploredRevision();
    session.DevTeleport(t.Landmark(Biome::FrozenTundra), world);
    GameSession::FrameInput in;
    session.Update(1.0f / 60.0f, in, world);
    Check(session.Discovered(Biome::FrozenTundra), "reaching the Tundra discovers it");
    Check(session.ExploredRevision() > revision, "walking reveals the map");
    bool banner = false;
    for (const auto& n : session.Notifications().Items()) banner = banner || n.text.find("Frozen Tundra") != std::string::npos;
    Check(banner, "a discovery banner names the biome");
}

// The shift as it was before 2026-12-24: every prop of the map, every frame. The fast one must match it prop by prop.
struct PlainShift {
    struct Prop {
        WorldProp p;
        float fade = 1.0f;
    };
    std::vector<Prop> props;
    std::size_t statics = 0;

    bool Clear(const World& world, std::size_t i, const std::vector<ClearCircle>& occupied, bool settling) const {
        const WorldProp& p = props[i].p;
        for (const ClearCircle& c : occupied) {
            if (Distance(c.center, p.position) <= c.radius + p.colliderRadius + 6.0f) return false;
        }
        std::vector<int> near;
        world.QueryColliders(p.position, p.colliderRadius, near);
        for (int id : near) {
            const WorldProp& o = props[static_cast<std::size_t>(id)].p;
            if (static_cast<std::size_t>(id) != i && o.active && (settling || o.shift != PropShift::Growing) &&
                Distance(o.position, p.position) < o.colliderRadius + p.colliderRadius) {
                return false;
            }
        }
        return true;
    }
    void Update(const World& world, const std::vector<ClearCircle>& occupied, Vector2 player, const std::function<bool(int)>& busy) {
        for (std::size_t i = statics; i < props.size(); ++i) {
            WorldProp& p = props[i].p;
            if (p.shift == PropShift::None || p.shift == PropShift::Lingering) continue;
            const float local = world.GetTerrain().LocalShift(p.position);
            if (p.shift == PropShift::Withering) {
                if (IsResourceProp(p) && busy(static_cast<int>(i)) && Distance(p.position, player) < 1600.0f) {
                    p.shift = PropShift::Lingering;
                    props[i].fade = 1.0f;
                    continue;
                }
                props[i].fade = !p.active && local < 0.5f ? 0.0f : 1.0f - local;  // used up already: nothing to draw
                if (local >= 0.5f) p.active = false;
            } else {
                props[i].fade = local;
                if (local >= 0.5f && !p.active) {
                    if (p.colliderRadius <= 0.0f || Clear(world, i, occupied, false)) p.active = true;
                    else props[i].fade = std::min(local, 0.3f);
                }
            }
        }
    }
    std::vector<int> Compact() {
        std::vector<int> remap(props.size(), -1);
        std::vector<Prop> kept;
        for (std::size_t i = 0; i < props.size(); ++i) {
            if (props[i].p.shift == PropShift::Withering) continue;
            remap[i] = static_cast<int>(kept.size());
            kept.push_back(props[i]);
        }
        props = std::move(kept);
        return remap;
    }
    std::vector<int> End() {
        for (std::size_t i = statics; i < props.size(); ++i) {
            WorldProp& p = props[i].p;
            if (p.shift == PropShift::Growing && (p.active || p.colliderRadius <= 0.0f)) {
                p.shift = PropShift::None;
                p.active = true;
                props[i].fade = 1.0f;
            }
        }
        return Compact();
    }
    std::vector<int> Settle(const World& world, const std::vector<ClearCircle>& occupied, Vector2 player, const std::function<bool(int)>& busy) {
        bool remove = false;
        for (std::size_t i = statics; i < props.size(); ++i) {
            WorldProp& p = props[i].p;
            if (p.shift == PropShift::Lingering) {
                if (!(p.active && busy(static_cast<int>(i)) && Distance(p.position, player) < 1600.0f)) {
                    p.shift = PropShift::Withering;
                    remove = true;
                }
            } else if (p.shift == PropShift::Growing && Clear(world, i, occupied, true)) {
                p.shift = PropShift::None;
                p.active = true;
                props[i].fade = 1.0f;
            }
        }
        return remove ? Compact() : std::vector<int>{};
    }
    // Number of props that differ from the world's own.
    int Differences(const World& world) const {
        if (props.size() != world.Props().size()) return -1;
        int n = 0;
        for (std::size_t i = 0; i < props.size(); ++i) {
            const WorldProp& a = props[i].p;
            const WorldProp& b = world.Props()[i];
            if (a.shift != b.shift || a.active != b.active || a.kind != b.kind || a.position.x != b.position.x || a.position.y != b.position.y ||
                std::fabs(props[i].fade - world.FadeOf(b)) > 1e-6f) {
                ++n;
            }
        }
        return n;
    }
};

void TestShiftMatchesPlain() {
    std::printf("[Biome shift, prop by prop]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();
    std::mt19937 rng(77);
    auto roll = [&](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); };
    for (int k = 1; k <= 2; ++k) {
        const BiomeAssignment next = world.AssignmentFor(k);
        world.BeginShift(World::BuildEcology(world.Config(), t, world.SpawnPoint(), world.StaticProps(), world.ProtectedAreas(), next, k), next);
        PlainShift plain;
        plain.statics = static_cast<std::size_t>(world.StaticCount());
        for (const WorldProp& p : world.Props()) plain.props.push_back({p, 1.0f});
        // Walkers over the whole map, some big; the player beside a few nodes being harvested.
        std::vector<ClearCircle> occupied;
        for (int i = 0; i < 6000; ++i) occupied.push_back({{roll(0.0f, cfg.world.width), roll(0.0f, cfg.world.height)}, i % 50 == 0 ? 260.0f : roll(20.0f, 60.0f)});
        const Vector2 player = Add(world.SpawnPoint(), {roll(-900.0f, 900.0f), roll(-900.0f, 900.0f)});
        std::vector<int> nodes;  // every resource node round the player, old and new
        for (std::size_t i = plain.statics; i < world.Props().size(); ++i) {
            if (IsResourceProp(world.Props()[i]) && Distance(world.Props()[i].position, player) < 1700.0f) nodes.push_back(static_cast<int>(i));
        }
        int worst = 0, step = 0;
        auto busy = [&](int id) { return id % 7 == step / 12; };  // changes hands during the shift
        for (step = 0; step <= 60; ++step) {
            // Harvested to the end, and grown back, in the middle of the shift.
            for (int i = 0; i < 4 && !nodes.empty(); ++i) {
                const int id = nodes[static_cast<std::size_t>(roll(0.0f, static_cast<float>(nodes.size()) - 0.01f))];
                const bool active = roll(0.0f, 1.0f) < 0.5f;
                world.SetPropActive(id, active);
                plain.props[static_cast<std::size_t>(id)].p.active = active;
            }
            for (ClearCircle& c : occupied) c.center = Add(c.center, {roll(-20.0f, 20.0f), roll(-20.0f, 20.0f)});
            world.UpdateShift(static_cast<float>(step) / 60.0f, occupied, player, busy);
            plain.Update(world, occupied, player, busy);
            const int d = plain.Differences(world);
            worst = d < 0 || d > worst ? d : worst;
            if (worst < 0) break;
        }
        const std::string tag = "shift " + std::to_string(k);
        int waiting = 0, lingering = 0;
        for (const auto& p : plain.props) {
            waiting += p.p.shift == PropShift::Growing && !p.p.active ? 1 : 0;
            lingering += p.p.shift == PropShift::Lingering ? 1 : 0;
        }
        Check(worst == 0, tag + ": every frame is the same as going through the whole map (" + std::to_string(worst) + " props differ)");
        Check(waiting > 0 && lingering > 0, tag + ": the comparison met blocked saplings and lingering nodes (" + std::to_string(waiting) + ", " +
                                                std::to_string(lingering) + ")");
        Check(world.EndShift() == plain.End() && plain.Differences(world) == 0, tag + ": the end is the same");
        bool same = true;
        for (int i = 0; i < 6; ++i) {
            for (ClearCircle& c : occupied) c.center = Add(c.center, {roll(-60.0f, 60.0f), roll(-60.0f, 60.0f)});
            step = i * 12;
            // The plain version asks the world's grid for neighbours, so it goes first.
            const std::vector<int> expected = plain.Settle(world, occupied, player, busy);
            same = same && world.SettleShift(occupied, player, busy) == expected && plain.Differences(world) == 0;
        }
        Check(same, tag + ": settling afterwards is the same");
        world.SettleShift({}, player, [](int) { return false; });
        world.SettleShift({}, player, [](int) { return false; });
    }
}

// ---------------------------------------------------------------------------------------------
// Phase 4A: Dynamic Biome Rotation (owner decisions R1-R8, 2026-11-29).
// ---------------------------------------------------------------------------------------------
void TestBiomeRotation() {
    std::printf("[Phase 4A biome rotation]\n");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg), "balance.json loads with biomeRotation");
    Check(cfg.world.rotation.intervalSeconds == 720.0f && cfg.world.rotation.warningSeconds == 60.0f &&
              cfg.world.rotation.transitionSeconds >= 5.0f && cfg.world.rotation.transitionSeconds <= 8.0f,
          "default rotation: 12 min, 60 s warning, 5-8 s transition");
    World world;
    world.Generate(cfg.world);
    World twin;
    twin.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();

    // Layouts: always all six biomes, Coast pinned to the sea, every other biome moves each shift.
    bool permutation = true, coastPinned = true, everyoneMoves = true, deterministic = true;
    Check(world.AssignmentFor(0) == IdentityAssignment(), "layout 0 is the original map");
    for (int k = 1; k <= 24; ++k) {
        const BiomeAssignment a = world.AssignmentFor(k);
        const BiomeAssignment prev = world.AssignmentFor(k - 1);
        int seen[6] = {0, 0, 0, 0, 0, 0};
        for (Biome b : a) ++seen[static_cast<int>(b)];
        for (int c : seen) permutation = permutation && c == 1;
        coastPinned = coastPinned && a[kCoastRegion] == Biome::AzureCoast;
        for (int r = 0; r < kRegionCount; ++r) {
            if (r != kCoastRegion) everyoneMoves = everyoneMoves && a[static_cast<std::size_t>(r)] != prev[static_cast<std::size_t>(r)];
        }
        deterministic = deterministic && a == twin.AssignmentFor(k);
    }
    Check(permutation, "every layout keeps all six biomes (no biome ever disappears)");
    Check(coastPinned, "Azure Coast stays with the sea (R1)");
    Check(everyoneMoves, "each shift moves every other biome to another region (R4)");
    Check(deterministic, "layouts follow the world seed");

    // Every layout: ecology in the right biome, protected areas clear, Wood and Stone near the camp.
    const std::vector<ClearCircle> areas = world.ProtectedAreas();
    for (int k = 1; k <= 3; ++k) {
        const BiomeAssignment a = world.AssignmentFor(k);
        const std::vector<WorldProp> eco =
            World::BuildEcology(world.Config(), t, world.SpawnPoint(), world.StaticProps(), areas, a, k);
        int wrong = 0, inProtected = 0, wet = 0, wood = 0, stone = 0;
        for (const WorldProp& p : eco) {
            const Biome own = p.kind == PropKind::Scenery    ? Scenery(p.style).biome
                              : p.kind == PropKind::WallTree ? Biome::ShadowWoods
                                                             : Biome::VerdantForest;
            if (t.BiomeWeightFor(p.position, own, a) < 0.44f) ++wrong;
            if (p.colliderRadius > 0.0f && t.Water(p.position) > 0.0f) ++wet;
            for (const ClearCircle& c : areas) {
                if (IsSolidProp(p) && Distance(p.position, c.center) < c.radius + p.radius * 0.5f) ++inProtected;
            }
            if (IsResourceProp(p) && Distance(p.position, world.SpawnPoint()) < 2200.0f) {
                const bool isStone = p.kind == PropKind::Rock || (p.kind == PropKind::Scenery && Scenery(p.style).resource == SceneryResource::Rock);
                (isStone ? stone : wood) += 1;
            }
        }
        const std::string tag = "layout " + std::to_string(k) + " (camp = " + BiomeDisplayName(a[0]) + ")";
        Check(wrong == 0, tag + ": every prop grows in its own biome");
        Check(inProtected == 0, tag + ": camp, its meadow and landmarks stay clear");
        Check(wet == 0, tag + ": no obstacle in water");
        Check(wood >= 8 && stone >= 4, tag + ": Wood and Stone near the camp (" + std::to_string(wood) + " / " + std::to_string(stone) + ", R3)");
    }

    // A shift never changes collision, keeps old busy nodes, and never drops an obstacle on a player.
    const std::vector<float> freeBefore = t.FreeGrid();
    int nodeId = -1;
    for (int i = world.StaticCount(); i < static_cast<int>(world.Props().size()); ++i) {
        const WorldProp& p = world.Props()[static_cast<std::size_t>(i)];
        if (p.kind == PropKind::Tree) {
            nodeId = i;
            break;
        }
    }
    Check(nodeId >= 0, "the first layout has trees");
    const Vector2 nodePos = world.Props()[static_cast<std::size_t>(nodeId)].position;
    const BiomeAssignment next = world.AssignmentFor(1);
    world.BeginShift(World::BuildEcology(world.Config(), t, world.SpawnPoint(), world.StaticProps(), areas, next, 1), next);
    Check(t.Shifting() && t.BiomeWeight(world.SpawnPoint(), next[0]) < 0.01f, "a shift starts from the old layout");
    // Stand somewhere new obstacles may grow: nothing solid may appear under the player.
    const Vector2 stand = Add(world.SpawnPoint(), {1400.0f, -900.0f});
    auto busy = [nodeId](int id) { return id == nodeId; };
    for (int step = 0; step <= 20; ++step) {
        world.UpdateShift(static_cast<float>(step) / 20.0f, {{stand, 40.0f}}, nodePos, busy);
        if (step == 10) Check(t.ShiftProgress() > 0.45f && t.ShiftProgress() < 0.55f, "the shift advances with its progress");
    }
    Check(world.Props()[static_cast<std::size_t>(nodeId)].shift == PropShift::Lingering, "a tree being chopped next to the player lingers");
    std::vector<int> remap = world.EndShift();
    Check(t.FreeGrid() == freeBefore, "terrain collision is identical before and after a shift (R2)");
    Check(t.Assignment() == next && !t.Shifting(), "the new layout is in place after the shift");
    Check(remap.size() > static_cast<std::size_t>(nodeId) && remap[static_cast<std::size_t>(nodeId)] >= 0, "the lingering tree survived the shift");
    int blocking = 0;
    for (const WorldProp& p : world.Props()) {
        if (p.active && p.colliderRadius > 0.0f && Distance(p.position, stand) < p.colliderRadius + 40.0f) ++blocking;
    }
    Check(blocking == 0, "no new obstacle appeared on top of the player");
    const int lingerId = remap[static_cast<std::size_t>(nodeId)];
    remap = world.SettleShift({}, nodePos, [](int) { return false; });  // the player stopped chopping
    Check(!remap.empty() && remap[static_cast<std::size_t>(lingerId)] < 0, "the lingering tree goes once it is no longer used");
    for (int i = 0; i < 5 && !world.Settled(); ++i) world.SettleShift({}, world.SpawnPoint(), [](int) { return false; });
    Check(world.Settled(), "the world settles after a shift");

    // Full shift through the session: world time only, discovery/notifications, resources rebuilt.
    GameConfig quick = cfg;
    quick.world.rotation.intervalSeconds = 30.0f;
    quick.world.rotation.warningSeconds = 10.0f;
    quick.world.rotation.transitionSeconds = 2.0f;
    World w2;
    w2.Generate(quick.world);
    GameSession session;
    session.Init(quick, EquipmentConfig::Defaults(), nullptr, w2, nullptr);
    session.StartNewRun(w2);
    GameSession::FrameInput in;
    const float before = session.SecondsToShift();
    for (int i = 0; i < 120; ++i) session.Update(0.0f, in, w2);
    Check(session.SecondsToShift() == before, "the rotation timer only runs on world time");
    bool sawWarning = false, sawShifting = false, entering = false, warned = false;
    for (int i = 0; i < 60 * 34; ++i) {
        session.Update(1.0f / 60.0f, in, w2);
        sawWarning = sawWarning || session.RotationPhase() == GameSession::ShiftPhase::Warning;
        sawShifting = sawShifting || session.RotationPhase() == GameSession::ShiftPhase::Shifting;
        for (const auto& n : session.Notifications().Items()) {
            entering = entering || n.text.rfind("Entering ", 0) == 0;
            warned = warned || n.text.find("about to shift") != std::string::npos;
        }
    }
    Check(sawWarning && sawShifting, "calm -> warning -> shifting -> calm");
    Check(session.RotationIndex() == 1 && session.RotationPhase() == GameSession::ShiftPhase::Calm, "one shift happened");
    Check(w2.GetTerrain().Assignment() == w2.AssignmentFor(1), "the world shows layout 1");
    const int resourceProps = static_cast<int>(std::count_if(w2.Props().begin(), w2.Props().end(), IsResourceProp));
    Check(static_cast<int>(session.Resources().Nodes().size()) == resourceProps, "every resource prop of the new layout has its node");
    Check(warned && entering, "warning and 'Entering <biome>' banners");
    session.StartNewRun(w2);
    Check(session.RotationIndex() == 0 && w2.GetTerrain().Assignment() == IdentityAssignment(), "a new game starts from layout 0");
}

// ---------------------------------------------------------------------------
// Phase 4B: wildlife, rewards, Player Death & Respawn
// ---------------------------------------------------------------------------

const Unit* WildUnit(const GameSession& s, int id) {
    const Unit* u = s.Units().Get(id);
    return (u != nullptr && u->kind == UnitKind::Wild && u->alive) ? u : nullptr;
}

// A free Verdant spot away from the camp, its meadow and water (isolated AI checks).
Vector2 WildTestSpot(const World& world) {
    const Terrain& t = world.GetTerrain();
    const Vector2 camp = world.SpawnPoint();
    for (int i = 0; i < 64; ++i) {
        const float a = static_cast<float>(i) * 0.39f;
        for (float r : {1300.0f, 1700.0f, 2100.0f}) {
            const Vector2 p{camp.x + std::cos(a) * r, camp.y + std::sin(a) * r};
            bool open = t.Free(p) > 420.0f && world.BiomeAt(p) == Biome::VerdantForest &&
                        elymon::math::Distance(p, world.TrainingCenter()) > 900.0f;
            for (int k = 0; k < 16 && open; ++k) {  // no water nearby in any direction
                const float b = static_cast<float>(k) * 0.3927f;
                open = t.Free({p.x + std::cos(b) * 500.0f, p.y + std::sin(b) * 500.0f}) > 60.0f;
            }
            if (open) return p;
        }
    }
    return {camp.x + 1300.0f, camp.y};
}

void TestWildlife(PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[Phase 4B wildlife]\n");
    WildlifeDatabase wdb;
    Check(wdb.Load(Paths::Data("wildlife.json")), "wildlife.json loads");
    Check(wdb.Species().size() == 42, "42 wild species are listed (27 + 15 Base Pet wild forms)");
    int enabled = 0, tameable = 0;
    int perBiomeSpecies[6] = {0, 0, 0, 0, 0, 0};
    bool artFiles = true, numbersSane = true;
    for (const WildSpecies& s : wdb.Species()) {
        tameable += s.tame.empty() ? 0 : 1;
        numbersSane = numbersSane && s.hp > 0.0f && s.exp > 0 && s.runSpeed >= s.speed && s.respawn >= 5.0f;
        if (!s.enabled) continue;
        ++enabled;
        ++perBiomeSpecies[static_cast<int>(s.biome)];
        for (const char* part : {"body", "head", "eye_open", "eye_closed", "eye_focus"}) {
            artFiles = artFiles && files::Exists(Paths::Assets("svg/pets/" + s.art + "/a/" + part + ".svg"));
        }
    }
    Check(enabled == 42, "4B-2 + Base Pets: all 42 species spawn");
    bool everyBiome = true;
    for (int b = 0; b < 6; ++b) everyBiome = everyBiome && perBiomeSpecies[b] >= 3;
    Check(everyBiome, "every biome has at least three species");
    bool wildForms = true;
    for (const WildSpecies& s : wdb.Species()) wildForms = wildForms && (s.tame.empty() || s.enabled);
    Check(wildForms, "the six tameable wild forms all live in the world");
    {
        // Owner 2026-12-09: where the 24 Base Pets' wild forms live and how they treat the player.
        struct Home { const char* id; std::vector<Biome> biomes; WildBehavior behavior; };
        const Biome D = Biome::GoldenDunes, V = Biome::VerdantForest, T = Biome::FrozenTundra, S = Biome::ShadowWoods,
                    C = Biome::AzureCoast;
        const WildBehavior A = WildBehavior::Aggressive, N = WildBehavior::Neutral, P = WildBehavior::Passive;
        const std::vector<Home> homes = {
            {"wild_painted_dog", {D, V}, A}, {"lion", {D}, A}, {"golden_eagle", {D}, N}, {"rhino", {D}, A},
            {"elephant", {D}, N}, {"armadillo", {D}, P}, {"scorpion", {D, S}, A}, {"tiger", {V}, A},
            {"reindeer", {V, T}, P}, {"jaguar", {V}, A}, {"peregrine", {V}, N}, {"komodo", {V, S}, A},
            {"arctic_fox", {T}, P}, {"polar_bear", {T}, A}, {"snow_leopard", {T}, N}, {"tarantula", {S}, A},
            {"dart_frog", {S}, N}, {"sea_turtle", {C}, P}, {"electric_eel", {C}, N}, {"crocodile", {C}, A},
            {"octopus", {C}, N}, {"blue_crab", {C}, N}};
        bool placed = true, tempered = true;
        std::string wrong;
        for (const Home& h : homes) {
            const WildSpecies* s = wdb.Find(h.id);
            bool ok = s != nullptr && s->enabled && s->biomes.size() == h.biomes.size() && s->biome == h.biomes.front();
            for (Biome b : h.biomes) ok = ok && s->LivesIn(b);
            placed = placed && ok;
            tempered = tempered && s != nullptr && s->behavior == h.behavior;
            if (!ok || s == nullptr || s->behavior != h.behavior) wrong += std::string(" ") + h.id;
        }
        Check(placed, "the Base Pets' wild forms live in the owner's biomes (two for Wild Dog, Scorpion, Komodo, Reindeer)" + wrong);
        Check(tempered, "aggressive / defends itself / flees as the owner sorted them" + wrong);
        bool calm = true;
        for (const char* id : {"armadillo", "reindeer", "sea_turtle"}) {
            const WildSpecies* s = wdb.Find(id);
            calm = calm && s->damage == 0.0f && s->attack == WildAttack::None;
        }
        Check(calm, "the gentle ones (Armadillo, Reindeer, Sea Turtle) never fight back");
        bool plain = true;
        for (const char* id : {"electric_eel", "octopus", "dart_frog", "tarantula"}) plain = plain && !IsRangedAttack(wdb.Find(id)->attack);
        Check(plain, "untamed wild forms have no elemental shots: the eel, octopus, frog and tarantula bite");
        const WildSpecies* ele = wdb.Find("elephant");
        const WildSpecies* rhino = wdb.Find("rhino");
        const WildSpecies* dog = wdb.Find("wild_painted_dog");
        Check(ele->hp > rhino->hp && rhino->hp > wdb.Find("lion")->hp && rhino->defense > wdb.Find("lion")->defense &&
                  dog->hp < wdb.Find("wolf")->hp && dog->packMax >= 4 && wdb.Find("peregrine")->hp < wdb.Find("golden_eagle")->hp,
              "sizes from nature: elephant > rhino > lion, the rhino's hide is thickest, wild dogs are small but hunt in packs of 4");
        WildlifeDatabase multi;
        Check(multi.Load(Paths::Data("wildlife.json")) && multi.Find("komodo")->biomes.size() == 2 &&
                  multi.Find("lion")->biomes.size() == 1 && multi.Find("lion")->biomes.front() == Biome::GoldenDunes,
              "\"biomes\" lists load; a single \"biome\" still works");
    }
    bool elitesRare = true, elitesTough = true;
    for (const char* id : {"bear", "tiger", "lion"}) {
        const WildSpecies* e = wdb.Find(id);
        elitesRare = elitesRare && e != nullptr && e->elite && e->perRegion < wdb.Find("wolf")->perRegion &&
                     e->perRegion < wdb.Find("wild_boar")->perRegion && e->respawn > wdb.Find("wolf")->respawn;
        elitesTough = elitesTough && e != nullptr && e->hp > 3.0f * wdb.Find("wolf")->hp && e->exp > 3 * wdb.Find("wolf")->exp;
    }
    Check(elitesRare, "Bear, Tiger and Lion are rarer than Wild Boar and Wolf");
    bool elitesFound = true;  // owner 2026-12-26: less searching for the hostile elites
    for (const WildSpecies& e : wdb.Species()) {
        if (e.elite && e.behavior == WildBehavior::Aggressive) elitesFound = elitesFound && e.perRegion >= 2 && e.respawn <= 180.0f;
    }
    Check(elitesFound, "every hostile elite has at least two nests per reference region and is back within 3 minutes");
    Check(elitesTough, "...and much tougher, with bigger rewards");
    Check(wdb.Find("tiger")->attack == WildAttack::Pounce, "the Tiger pounces");
    Check(artFiles, "every spawning species has its own SVG rig");
    Check(numbersSane, "species numbers are valid (HP, EXP, speeds, respawn)");
    Check(tameable == 30, "wild forms of all 30 Base Pets are tameable (6 starters + 24 new)");
    Check(wdb.Find("wild_fox") != nullptr && wdb.Find("wild_fox")->tame == "red_fox", "Wild Fox awakens into the Red Fox (4E)");
    bool soundsOk = true;
    int recipes = 0;
    for (const SkillSoundRecipe& rec : WildlifeSoundRecipes()) {
        for (int v = 0; v < rec.variations; ++v) {
            sfx::Rng rng(1234u + static_cast<unsigned>(v));
            const sfx::Buffer buf = rec.render(rng, v);
            float peak = 0.0f;
            bool finite = true;
            for (float x : buf) {
                finite = finite && std::isfinite(x);
                peak = std::max(peak, std::fabs(x));
            }
            soundsOk = soundsOk && finite && peak > 0.05f && peak <= 1.0f && !buf.empty();
            ++recipes;
        }
    }
    Check(soundsOk && recipes >= 14, "wildlife / death sounds render clean, audible and unclipped");
    Check(wdb.Find("wolf") != nullptr && wdb.Find("wolf")->behavior == WildBehavior::Aggressive &&
              wdb.Find("wild_boar")->behavior == WildBehavior::Neutral && wdb.Find("rabbit")->behavior == WildBehavior::Passive,
          "behaviours: rabbit passive, boar neutral, wolf aggressive");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    const WildlifeSystem& wl = session.Wildlife();
    const WildlifeRules& rules = wdb.Rules();
    const Terrain& t = world.GetTerrain();
    const Vector2 camp = world.SpawnPoint();

    // --- Spawning: nests in their biome's region, away from the camp, never in water ---
    const int alive = wl.AliveCount(session.Units());
    // Phase 4H: four times the land, the same density (about 2 000 animals, most of them asleep far away).
    // 2026-12-13: the map is 1.5 times as wide and tall (2.25 times the land), the same density: about 6 000 animals.
    // 2026-12-25: plus the life of the open sea.
    // 2026-12-26 (owner): the animals the NPC quests ask for are easier to find, about 7 900 in all.
    Check(alive >= 3400 && alive <= 9000, "a new run fills the nests of all six biomes (" + std::to_string(alive) + " animals)");
    bool inBiome = true, campClear = true, wolvesFar = true, dry = true, sea = true;
    int nearShore = 0, farOut = 0, byBoss[2] = {0, 0};
    std::vector<int> seaKinds;
    for (const WildlifeSystem::Nest& n : wl.Nests()) {
        const WildSpecies* s = wl.Species(n.species);
        if (n.sea) {
            sea = sea && s->swims && t.LiquidAt(n.center) == Terrain::Liquid::Sea && t.SeaFree(n.center) >= 180.0f &&
                  Distance(n.center, t.BossSite(kCoastRegion)) >= Terrain::kBossArenaClear && Distance(n.center, t.SeaLair()) >= Terrain::kBossArenaClear;
            nearShore += t.Water(n.center) < 700.0f ? 1 : 0;
            farOut += t.Water(n.center) > 2000.0f ? 1 : 0;
            byBoss[0] += Distance(n.center, t.BossSite(kCoastRegion)) < 1400.0f ? 1 : 0;
            byBoss[1] += Distance(n.center, t.SeaLair()) < 1400.0f ? 1 : 0;
            if (std::find(seaKinds.begin(), seaKinds.end(), n.species) == seaKinds.end()) seaKinds.push_back(n.species);
            continue;
        }
        inBiome = inBiome && s->LivesIn(t.Assignment()[static_cast<std::size_t>(n.region)]) && t.RegionWeight(n.center, n.region) >= 0.85f;
        campClear = campClear && Distance(n.center, camp) >= rules.campSafeRadius;
        if (s->behavior == WildBehavior::Aggressive) wolvesFar = wolvesFar && Distance(n.center, camp) >= rules.aggressiveCampDistance;
        if (s->elite) wolvesFar = wolvesFar && Distance(n.center, camp) >= rules.eliteCampDistance;
        dry = dry && t.Free(n.center) > 0.0f;
    }
    Check(inBiome, "every nest lies in a region that shows its species' biome");
    {
        int dogV = 0, dogD = 0, komodoV = 0, komodoS = 0;
        for (const WildlifeSystem::Nest& n : wl.Nests()) {
            const std::string& id = wl.Species(n.species)->id;
            const Biome b = t.Assignment()[static_cast<std::size_t>(n.region)];
            dogV += (id == "wild_painted_dog" && b == Biome::VerdantForest) ? 1 : 0;
            dogD += (id == "wild_painted_dog" && b == Biome::GoldenDunes) ? 1 : 0;
            komodoV += (id == "komodo" && b == Biome::VerdantForest) ? 1 : 0;
            komodoS += (id == "komodo" && b == Biome::ShadowWoods) ? 1 : 0;
        }
        Check(dogV > 0 && dogD > 0 && komodoV > 0 && komodoS > 0, "two-biome species get nests in both biomes (wild dogs " +
                                                                    std::to_string(dogV) + "+" + std::to_string(dogD) + ")");
    }
    Check(campClear, "no nest inside the camp safe zone");
    Check(wolvesFar, "aggressive nests keep the larger distance from the camp, big beasts even more");
    int wolfNests = 0, bearNests = 0, tigerNests = 0;
    for (const WildlifeSystem::Nest& n : wl.Nests()) {
        const std::string& id = wl.Species(n.species)->id;
        wolfNests += id == "wolf" ? 1 : 0;
        bearNests += id == "bear" ? 1 : 0;
        tigerNests += id == "tiger" ? 1 : 0;
    }
    Check(bearNests >= 1 && tigerNests >= 1 && std::max(bearNests, tigerNests) < wolfNests,
          "each big beast has fewer nests than wolves (" + std::to_string(bearNests) + ", " + std::to_string(tigerNests) + " vs " +
              std::to_string(wolfNests) + ")");
    Check(dry, "no land nest in water, lava or past the world border");
    Check(sea && seaKinds.size() == 5 && nearShore >= 20 && farOut >= 20,
          "five kinds of sea life swim in the open sea, by the shore (" + std::to_string(nearShore) + ") and far out (" + std::to_string(farOut) + ")");
    Check(byBoss[0] >= 8 && byBoss[1] >= 8, "both sea bosses have life around them, none in the middle of the arena (" + std::to_string(byBoss[0]) + ", " +
                                                 std::to_string(byBoss[1]) + ")");
    {
        // They swim back and forth: watch the ones round the Kraken's water for a while.
        GameSession::FrameInput still;
        GameSession swim;
        swim.SetWildlife(&wdb);
        swim.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        swim.StartNewRun(world, "otter");
        swim.DevTeleport(Add(t.BossSite(kCoastRegion), {0.0f, 1000.0f}), world);
        std::vector<std::pair<int, float>> path;
        std::vector<Vector2> last;
        for (const Unit& u : swim.Units().Units()) {
            if (u.kind != UnitKind::Wild || !u.alive || u.nest < 0 || !swim.Wildlife().Nests()[static_cast<std::size_t>(u.nest)].sea) continue;
            if (Distance(u.position, swim.GetPlayer().Position()) > 2000.0f) continue;
            path.push_back({u.id, 0.0f});
            last.push_back(u.position);
        }
        bool wet = true;
        for (int i = 0; i < 60 * 15; ++i) {
            swim.GetPlayer().Heal(1000.0f);
            swim.Update(1.0f / 60.0f, still, world);
            for (std::size_t k = 0; k < path.size(); ++k) {
                const Unit* u = swim.Units().Get(path[k].first);
                if (u == nullptr || !u->alive) continue;
                path[k].second += Distance(u->position, last[k]);
                last[k] = u->position;
                wet = wet && t.SeaFree(u->position) > 0.0f;
            }
        }
        int swam = 0;
        for (const auto& p : path) swam += p.second > 300.0f ? 1 : 0;
        Check(path.size() >= 6 && wet && swam * 10 >= static_cast<int>(path.size()) * 9,
              "sea life keeps swimming and stays in the water (" + std::to_string(swam) + " of " + std::to_string(path.size()) + ")");
    }

    // --- Level of detail: far animals sleep ---
    GameSession::FrameInput idle;
    Run(session, world, idle, 0.2f);
    bool farAsleep = true;
    int dormant = 0;
    for (const Unit& u : session.Units().Units()) {
        if (u.kind != UnitKind::Wild || !u.alive) continue;
        if (Distance(u.position, session.GetPlayer().Position()) > rules.lazyRange + 1.0f) farAsleep = farAsleep && u.dormant;
        dormant += u.dormant ? 1 : 0;
    }
    session.DevTeleport(world.GetTerrain().Landmark(Biome::FrozenTundra), world);
    Run(session, world, idle, 0.2f);
    int awake = 0;
    for (const Unit& u : session.Units().Units()) {
        if (u.kind == UnitKind::Wild && u.alive && Distance(u.position, session.GetPlayer().Position()) > rules.lazyRange + 1.0f) {
            awake += u.dormant ? 0 : 1;
        }
    }
    Check(farAsleep && awake == 0, "animals beyond the lazy range sleep (no AI cost)");

    // --- Isolated AI checks (no nests around) ---
    const Vector2 spot = WildTestSpot(world);
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    const Vector2 P = session.GetPlayer().Position();

    // Passive: the rabbit stays calm while the player walks up to it, and runs once attacked.
    const int rabbit = session.DevSpawnWild("rabbit", {P.x + 160.0f, P.y});
    GameSession::FrameInput walk;
    walk.move = {1.0f, 0.0f};
    walk.aimWorld = {P.x + 400.0f, P.y};
    Run(session, world, walk, 0.3f);
    const Unit* r = WildUnit(session, rabbit);
    Check(r != nullptr && r->wildState != WildState::Flee, "a rabbit does not run from a player walking up to it");
    const int deer = session.DevSpawnWild("deer", {P.x - 200.0f, P.y + 60.0f});
    Run(session, world, idle, 0.5f);
    const Unit* dr = WildUnit(session, deer);
    Check(dr != nullptr && dr->wildState != WildState::Flee, "...nor does a deer next to the player and the pet");
    session.DevDamageWild(rabbit, 5.0f, true);
    Run(session, world, idle, 0.1f);
    r = WildUnit(session, rabbit);
    Check(r != nullptr && r->wildState == WildState::Flee, "an attacked rabbit flees");
    const float gapBefore = r != nullptr ? Distance(r->position, session.GetPlayer().Position()) : 0.0f;
    Run(session, world, idle, 1.0f);
    r = WildUnit(session, rabbit);
    Check(r != nullptr && Distance(r->position, session.GetPlayer().Position()) > gapBefore + 100.0f, "...and outruns them");

    // Neutral: the boar ignores the player until hit, then fights back.
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    // On the side away from the pet: the charge must reach the player, not the pet standing in between.
    const float boarSide = session.ActivePet().position.x > session.GetPlayer().Position().x ? -1.0f : 1.0f;
    const int boar = session.DevSpawnWild("wild_boar", {P.x + 260.0f * boarSide, P.y});
    Run(session, world, idle, 2.0f);
    const Unit* b = WildUnit(session, boar);
    Check(b != nullptr && b->wildState != WildState::Chase && b->wildState != WildState::Attack, "a calm boar leaves the player alone");
    const float hpBefore = session.GetPlayer().Hp();
    session.DevDamageWild(boar, 10.0f, true);
    Run(session, world, idle, 0.1f);
    b = WildUnit(session, boar);
    Check(b != nullptr && (b->wildState == WildState::Chase || b->wildState == WildState::Attack) && b->threat == 1,
          "a hit boar turns on the player");
    bool telegraphed = false;
    for (float time = 0.0f; time < 6.0f && session.GetPlayer().Hp() >= hpBefore; time += kStep) {
        Run(session, world, idle, kStep);
        if (const Unit* u = WildUnit(session, boar)) telegraphed = telegraphed || u->windup > 0.0f;
    }
    Check(session.GetPlayer().Hp() < hpBefore, "the boar's attack hurts the player");
    Check(telegraphed, "attacks wind up first (telegraph)");
    // Leash: the player runs far away, the boar gives up and heals on its way home.
    session.DevTeleport({P.x - 1500.0f, P.y}, world);
    Run(session, world, idle, 3.0f);
    b = WildUnit(session, boar);
    Check(b != nullptr && b->threat == 0 && b->wildState != WildState::Chase, "past its leash / reach the boar gives up");
    Run(session, world, idle, 4.0f);
    b = WildUnit(session, boar);
    Check(b != nullptr && b->hp > b->maxHp - 10.0f + 0.01f, "...and recovers on the way home");

    // Aggressive: a wolf hunts the player outside the camp, never inside it.
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    session.GetPlayer().Heal(1000.0f);
    const int wolf = session.DevSpawnWild("wolf", {P.x + 300.0f, P.y + 40.0f});
    Run(session, world, idle, 0.5f);
    const Unit* w = WildUnit(session, wolf);
    Check(w != nullptr && (w->wildState == WildState::Chase || w->wildState == WildState::Attack), "a wolf chases a player it sees");
    session.DevClearWildlife();
    session.DevTeleport(camp, world);
    const Vector2 c = session.GetPlayer().Position();
    const int campWolf = session.DevSpawnWild("wolf", {c.x + 300.0f, c.y});
    Run(session, world, idle, 1.5f);
    w = WildUnit(session, campWolf);
    Check(w != nullptr && w->wildState != WildState::Chase && w->wildState != WildState::Attack, "the camp is safe from aggressive animals");

    // Ranged: the Cinder Toad spits embers from a distance, the Spider's web slows.
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    session.GetPlayer().Heal(1000.0f);
    const int toad = session.DevSpawnWild("cinder_toad", {P.x + 280.0f, P.y});
    bool shot = false, kept = true;
    const float hpToad = session.GetPlayer().Hp() + session.ActivePet().Hp();
    for (float time = 0.0f; time < 6.0f; time += kStep) {
        Run(session, world, idle, kStep);
        shot = shot || !session.Wildlife().Shots().empty();
        if (const Unit* tu = WildUnit(session, toad); tu != nullptr && time > 2.0f) {
            kept = kept && Distance(tu->position, session.GetPlayer().Position()) > 120.0f;
        }
    }
    Check(shot, "a Cinder Toad spits from range");
    Check(session.GetPlayer().Hp() + session.ActivePet().Hp() < hpToad, "...and the ember glob hurts (player or the pet in its way)");
    Check(kept, "shooters keep their distance instead of closing in");
    session.DevClearWildlife();
    session.Respawn(world);
    session.DevTeleport(spot, world);
    session.GetPlayer().Heal(1000.0f);
    session.DevSpawnWild("spider", {P.x + 260.0f, P.y + 30.0f});
    bool slowed = false;
    for (float time = 0.0f; time < 6.0f && !slowed; time += kStep) {
        Run(session, world, idle, kStep);
        slowed = session.GetPlayer().Status().Has(StatusType::Chill) || session.ActivePet().status.Has(StatusType::Chill);
    }
    Check(slowed, "a Spider's web slows whoever it hits");

    // Frozen water (2026-12-05): a wolf chases the player out onto a frozen lake instead of stopping at the shore.
    {
        Vector2 ice{};
        bool found = false;
        for (const Terrain::Lake& l : t.Lakes()) {
            if (!found && l.radius > 260.0f && t.LiquidAt(l.center) == Terrain::Liquid::Ice && t.Water(l.center) > 200.0f) {
                ice = l.center;
                found = true;
            }
        }
        Check(found, "a frozen lake to test on");
        session.DevClearWildlife();
        session.Respawn(world);
        session.DevTeleport(ice, world);
        session.GetPlayer().Heal(1000.0f);
        const Vector2 at = session.GetPlayer().Position();
        Vector2 shore = at;
        for (float d = 0.0f; d < 1500.0f && t.Water(shore) > -40.0f; d += 20.0f) shore = {at.x + d, at.y};
        // Stand within the wolf's sight (detect 440) on a big lake, still well out on the ice.
        if (const Vector2 nearer{shore.x - 340.0f, at.y}; nearer.x > at.x && t.Water(nearer) > 150.0f) {
            session.DevTeleport(nearer, world);
        }
        const int w = session.DevSpawnWild("wolf", shore);
        float closest = Distance(shore, at), onto = -1e9f;
        for (float time = 0.0f; time < 6.0f; time += kStep) {
            Run(session, world, idle, kStep);
            if (const Unit* u = session.Units().Get(w)) {
                closest = std::min(closest, Distance(u->position, session.GetPlayer().Position()));
                onto = std::max(onto, t.Water(u->position));
            }
        }
        Check(found && onto > 120.0f && closest < 220.0f, "a wolf follows the player onto the ice (closest " + std::to_string(static_cast<int>(closest)) + ", " + std::to_string(static_cast<int>(onto)) + " onto the ice, start " + std::to_string(static_cast<int>(Distance(shore, at))) + ")");
    }

    // Swimming (owner 2026-12-17): every wild animal swims lakes and rivers at the player's 20 % swim speed;
    // the Golden Eagle and the Peregrine Falcon fly over water at full speed. Lava still blocks.
    {
        Check(Terrain::kSwimSpeed == GameSession::kSwimSpeed, "wild animals swim at the player's swim speed (20 %)");
        Check(wdb.Find("golden_eagle")->flies && wdb.Find("peregrine")->flies && !wdb.Find("tiger")->flies &&
                  wdb.Find("snow_owl")->flies,
              "the Golden Eagle, the Peregrine Falcon and the Snow Owl fly over water (owner 2026-12-19)");
        Vector2 lake{};
        bool found = false;
        for (const Terrain::Lake& l : t.Lakes()) {
            if (!found && l.radius > 260.0f && t.LiquidAt(l.center) == Terrain::Liquid::Water && t.SwimDepth(l.center) >= 1.0f &&
                !t.DeepSea(l.center)) {
                lake = l.center;
                found = true;
            }
        }
        Check(found, "an open lake to swim in");
        // Each animal starts on the shore, is provoked, and follows the player out into the middle of the lake.
        auto chase = [&](const char* species, float seconds, float& maxSwimSpeed, float& maxOverWater, bool& anySwim, bool& flewDry,
                         float& closest, float& start) {
            session.DevClearWildlife();
            session.Respawn(world);
            session.DevTeleport(lake, world);
            session.GetPlayer().Heal(1000.0f);
            const Vector2 at = session.GetPlayer().Position();
            Vector2 shore = at;
            for (float d = 0.0f; d < 1500.0f && t.Water(shore) > -40.0f; d += 20.0f) shore = {at.x + d, at.y};
            const int id = session.DevSpawnWild(species, shore);
            session.DevDamageWild(id, 1.0f, true);
            start = closest = Distance(shore, at);
            float swimFor = 0.0f, sinceDash = 1.0f;
            for (float time = 0.0f; time < seconds; time += kStep) {
                Run(session, world, idle, kStep);
                session.GetPlayer().Heal(1000.0f);
                const Unit* u = session.Units().Get(id);
                if (u == nullptr || !u->alive) break;
                closest = std::min(closest, Distance(u->position, session.GetPlayer().Position()));
                anySwim = anySwim || u->swimming;
                swimFor = u->swimming ? swimFor + kStep : 0.0f;
                sinceDash = u->dash > 0.0f ? 0.0f : sinceDash + kStep;  // a pounce lunges (also slowed in water)
                if (swimFor > 0.6f && sinceDash > 0.3f) maxSwimSpeed = std::max(maxSwimSpeed, Length(u->velocity));
                if (t.SwimDepth(u->position) >= 1.0f) {
                    maxOverWater = std::max(maxOverWater, Length(u->velocity));
                    flewDry = flewDry && !u->swimming && u->footSpeed == 1.0f;
                }
            }
        };
        float tigerSwim = 0.0f, tigerOver = 0.0f, tigerClosest = 0.0f, tigerStart = 0.0f;
        bool tigerSwam = false, tigerDry = true;
        chase("tiger", 10.0f, tigerSwim, tigerOver, tigerSwam, tigerDry, tigerClosest, tigerStart);
        const float tigerRun = wdb.Find("tiger")->runSpeed;
        Check(found && tigerSwam && tigerClosest < tigerStart - 150.0f,
              "a tiger swims out after the player instead of stopping at the shore (closest " + std::to_string(static_cast<int>(tigerClosest)) +
                  ", start " + std::to_string(static_cast<int>(tigerStart)) + ")");
        Check(tigerSwim > 0.0f && tigerSwim < tigerRun * 0.3f,
              "...and swims slowly (" + std::to_string(static_cast<int>(tigerSwim)) + " / run " + std::to_string(static_cast<int>(tigerRun)) + ")");
        float falconSwim = 0.0f, falconOver = 0.0f, falconClosest = 0.0f, falconStart = 0.0f;
        bool falconSwam = false, falconDry = true;
        chase("peregrine", 6.0f, falconSwim, falconOver, falconSwam, falconDry, falconClosest, falconStart);
        const float falconRun = wdb.Find("peregrine")->runSpeed;
        Check(found && !falconSwam && falconDry && falconOver > falconRun * 0.6f,
              "a Peregrine Falcon flies over the lake at full speed, never swimming (" + std::to_string(static_cast<int>(falconOver)) + " / run " +
                  std::to_string(static_cast<int>(falconRun)) + ")");
        // Lava: a wild animal standing in it is pushed out (same rule as the player).
        bool lavaBlocks = false;
        for (const Terrain::Lake& l : t.Lakes()) {
            if (lavaBlocks || t.LiquidAt(l.center) != Terrain::Liquid::Lava) continue;
            Vector2 q = l.center;
            lavaBlocks = CollisionSystem::PushOutOfTerrain(world, q, 30.0f, CollisionSystem::Mode::Walker);
        }
        Check(lavaBlocks, "lava still blocks wild animals");
    }

    // --- Rewards: kill EXP 100 % or assist 60 %, never both; Gold; player EXP ---
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    Pet& pet = session.ActivePet();
    const int petExp0 = pet.Experience();
    const int gold0 = session.GetPlayer().Items().gold;
    const int playerExp0 = session.GetPlayer().Experience();
    const int r1 = session.DevSpawnWild("rabbit", {P.x + 400.0f, P.y + 300.0f});
    session.DevDamageWild(r1, 9999.0f, false);  // the pet's kill
    const int killExp = static_cast<int>(std::lround(15.0f * rules.petKillExp));
    const int assistExp = static_cast<int>(std::lround(15.0f * rules.petAssistExp));
    Check(rules.playerKillExp == 2.0f && rules.petKillExp == 2.5f && rules.petAssistExp == 1.5f,
          "faster pacing: player 200 %, pet kill 250 %, pet assist 150 % of the animal's EXP");
    Check(pet.Experience() == petExp0 + killExp, "pet kill: 250 % EXP (+" + std::to_string(killExp) + ")");
    Check(session.GetPlayer().Items().gold == gold0 + 1, "kill gives the species' Gold (+1)");
    Check(session.GetPlayer().Experience() == playerExp0 + 30, "kill gives the player 200 % of the species' EXP (+30)");
    const int r2 = session.DevSpawnWild("rabbit", {P.x + 400.0f, P.y + 300.0f});
    session.DevDamageWild(r2, 5.0f, false);     // the pet helps...
    session.DevDamageWild(r2, 9999.0f, true);   // ...the player finishes it
    Check(pet.Experience() == petExp0 + killExp + assistExp, "assist: 150 % EXP (+" + std::to_string(assistExp) + "), not kill EXP as well");
    const int r3 = session.DevSpawnWild("rabbit", {P.x + 400.0f, P.y + 300.0f});
    Run(session, world, idle, 11.0f);  // assist window long gone
    session.DevDamageWild(r3, 9999.0f, true);
    Check(pet.Experience() == petExp0 + killExp + assistExp, "no pet EXP for a kill it had no part in");
    Check(!session.SupportPet(), "Red Fox (Fire) is not a support pet: its assist stays at 150 %");
    // Support pets (Water / Earth): an assist pays the full kill EXP (owner, 2026-12-05).
    for (const char* support : {"otter", "pangolin"}) {
        GameSession s2;
        s2.SetWildlife(&wdb);
        s2.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        s2.StartNewRun(world, support);
        s2.DevClearWildlife();
        s2.DevTeleport(spot, world);
        Pet& sp = s2.ActivePet();
        const int sp0 = sp.Experience();
        const int a = s2.DevSpawnWild("rabbit", {P.x + 400.0f, P.y + 300.0f});
        s2.DevDamageWild(a, 5.0f, false);
        s2.DevDamageWild(a, 9999.0f, true);
        Check(s2.SupportPet() && sp.Experience() == sp0 + killExp,
              std::string(support) + " (support): assist pays the kill EXP (+" + std::to_string(killExp) + ")");
    }

    // --- Player death: penalty once, Death Screen data, respawn at camp ---
    session.DevClearWildlife();
    session.DevGrantResources(100);
    session.Craft(ToolKind::Axe);
    session.DevAddLevels(5, world);
    const int petLevel = pet.Level();
    const int levelBefore = session.GetPlayer().Level();
    session.GetPlayer().TakeDamage(1.0e6f);  // non-lethal (sparring dummy) stops at 1 HP
    Check(session.GetPlayer().Hp() >= 1.0f && !session.GetPlayer().IsDead(), "non-lethal damage never kills");
    session.GetPlayer().TakeDamage(1.0e6f, true);
    Tap(session, world, idle);
    Check(session.PlayerDead(), "lethal damage at 0 HP kills the player");
    const GameSession::DeathReport& d = session.LastDeath();
    Check(d.level == levelBefore && d.items.Count(ItemId::Wood) >= 1 && d.tools.size() == 1, "the Death Screen lists what was lost");
    const Player& pl = session.GetPlayer();
    Check(pl.Level() == 1 && pl.Experience() == 0, "death: Player Level 1, EXP 0");
    Check(pl.Items().Count(ItemId::Wood) == 0 && pl.Items().Count(ItemId::Stone) == 0 && pl.Items().gold == 0 && pl.Items().Count(ItemId::Apple) == 0 &&
              pl.Items().Count(ItemId::ElementalShard) == 0,
          "death: inventory and Gold lost");
    Check(!session.Equipment().Owns(ToolKind::Axe), "death: crafted tools lost");
    Check(session.Equipment().OwnsItem(HeldItem::Feeder), "the Apple Crossbow (starter item) stays");
    Check(pet.Level() == petLevel, "the pet keeps its level");
    const float shiftBefore = session.SecondsToShift();
    Run(session, world, idle, 2.0f);
    session.DevKillPlayer();
    Check(session.Deaths() == 1 && session.SecondsToShift() == shiftBefore, "dead: the world waits, the penalty is applied once");
    session.Respawn(world);
    Check(!session.PlayerDead() && session.GetPlayer().IsFullHealth(), "respawn: alive with full HP");
    Check(Distance(session.GetPlayer().Position(), camp) < 200.0f, "respawn: at the camp");
    Check(session.RespawnProtection() > 4.9f, "respawn protection starts (aggressive animals ignore the player)");
    Check(session.Equipment().SelectedItem() == HeldItem::Hands, "respawn: bare hands selected");

    // --- Biome rotation: animals of a biome that left a region go away, the new biome fills in ---
    GameSession rot;
    World world2;
    world2.Generate(cfg.world);
    rot.SetWildlife(&wdb);
    rot.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
    rot.StartNewRun(world2, "otter");
    int bondingFox = -1;
    for (const Unit& animal : rot.Units().Units()) {
        if (animal.kind != UnitKind::Wild || animal.nest < 0 || !animal.alive) continue;
        const auto* species = rot.Wildlife().SpeciesOf(animal);
        if (!species || species->tame != "red_fox") continue;
        bondingFox = animal.id;
        const_cast<Unit&>(animal).bondGoal = 5;
        rot.DevTeleport(animal.position, world2);
        rot.GetPlayer().Items().Slot(7) = {ItemId::Berries, 2};
        rot.SelectSlot(7);
        Tap(rot, world2, {});
        GameSession::FrameInput feed;
        feed.usePressed = true;
        feed.aimWorld = rot.Units().Get(bondingFox)->position;
        Tap(rot, world2, feed);
        break;
    }
    Check(bondingFox >= 0 && rot.Units().Get(bondingFox)->tameTrust > 0.f, "fed a real nested fox before rotation");
    rot.DevForceShift(world2);
    Run(rot, world2, idle, cfg.world.rotation.transitionSeconds + 0.5f);
    const Terrain& t2 = world2.GetTerrain();
    const Unit* bonding = rot.Units().Get(bondingFox);
    Check(bonding && bonding->alive && bonding->tameTrust > 0.f && bonding->wildState != WildState::Leaving,
          "rotation preserves a nearby fox's ongoing bond");
    if (bonding && bonding->alive) {
        GameSession::FrameInput feed;
        feed.usePressed = true;
        feed.aimWorld = bonding->position;
        Tap(rot, world2, feed);
        Check(rot.GetPlayer().Items().Count(ItemId::Berries) == 0 && bonding->tameTrust > 0.3f,
              "the same fox can still be fed after its biome moves");
        rot.DevTeleport(camp, world2);
        Run(rot, world2, idle, 1.0f);
    }
    bool nestsMatch = true;
    int strays = 0;
    for (const WildlifeSystem::Nest& n : rot.Wildlife().Nests()) {
        const bool matches = rot.Wildlife().Species(n.species)->LivesIn(t2.Assignment()[static_cast<std::size_t>(n.region)]);
        if (!n.retired) nestsMatch = nestsMatch && matches;
    }
    for (const Unit& u : rot.Units().Units()) {
        if (u.kind != UnitKind::Wild || !u.alive || u.nest < 0) continue;
        const WildlifeSystem::Nest& n = rot.Wildlife().Nests()[static_cast<std::size_t>(u.nest)];
        if (n.retired && u.wildState != WildState::Leaving && u.wildState != WildState::Chase && u.wildState != WildState::Attack) ++strays;
    }
    Check(nestsMatch, "after a shift every active nest matches its region's new biome");
    Check(strays == 0, "animals of a biome that moved away are leaving (or finishing a fight)");
    Run(rot, world2, idle, 3.0f);
    int leftovers = 0;
    for (const Unit& u : rot.Units().Units()) {
        if (u.kind == UnitKind::Wild && u.alive && u.nest >= 0 && rot.Wildlife().Nests()[static_cast<std::size_t>(u.nest)].retired) ++leftovers;
    }
    Check(leftovers == 0, "...and are gone a few seconds later (out of sight or a soft poof)");
    Run(rot, world2, idle, 32.0f);
    int newcomers = 0;
    for (const Unit& u : rot.Units().Units()) newcomers += (u.kind == UnitKind::Wild && u.alive) ? 1 : 0;
    Check(newcomers >= 30, "the biome's new home fills up out of sight (" + std::to_string(newcomers) + " animals)");
}

// ---------------------------------------------------------------------------
// Phase 4C-1: items, inventory, hotbar, loot bags, food, Bow and Arrows
// ---------------------------------------------------------------------------
void TestShopTransactions() {
    Inventory inventory;
    // Fixture prices exercise the transaction rules independently of game balance.
    const ShopOffer lot{ItemId::Arrow, 4, 11, 3};
    inventory.gold = 10;
    Check(Trade(inventory, lot, TradeSide::Buy) == TradeResult::InsufficientGold &&
          inventory.gold == 10 && inventory.Count(lot.item) == 0, "failed purchase preserves wallet and items");
    inventory.gold = 11;
    Check(Trade(inventory, lot, TradeSide::Buy) == TradeResult::Success &&
          inventory.gold == 0 && inventory.Count(lot.item) == 4, "buy one full lot with exact change");
    Check(Trade(inventory, lot, TradeSide::Sell) == TradeResult::Success &&
          inventory.gold == 3 && inventory.Count(lot.item) == 0, "sell the lot once");
    Check(Trade(inventory, lot, TradeSide::Sell) == TradeResult::InsufficientItems &&
          inventory.gold == 3, "selling again cannot duplicate Gold");
    for (int i = 0; i < Inventory::kSlots; ++i) inventory.Slot(i) = {ItemId::Hide, 1};
    const int partial = GetItemInfo(lot.item).stack - 2;
    inventory.Slot(0) = {lot.item, partial};
    inventory.gold = std::numeric_limits<int>::max();
    Check(Trade(inventory, lot, TradeSide::Buy) == TradeResult::InsufficientSpace &&
          inventory.Slot(0).count == partial && inventory.gold == std::numeric_limits<int>::max(), "partial lot never charged");
    Check(Trade(inventory, lot, TradeSide::Sell) == TradeResult::BalanceFull &&
          inventory.Slot(0).count == partial, "sale cannot overflow wallet");
    Check(Trade(inventory, {ItemId::Hide, 1, 0, 1}, TradeSide::Buy) == TradeResult::Unavailable,
          "sell-only offers cannot be taken for free");
}

void TestInventory(PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[Phase 4C-1 inventory and items]\n");
    // --- The container ---
    Inventory inv;
    Check(Inventory::kSlots == 81 && Inventory::kHotbar == 9, "one 81-slot container: hotbar 0-8 + backpack 9-80");
    Check(inv.Add(ItemId::Sword, 1) == 0 && inv.Slot(0).id == ItemId::Sword, "a crafted Sword goes to its home slot (key 1)");
    inv.Add(ItemId::AppleCrossbow, 1);
    Check(inv.Slot(5).id == ItemId::AppleCrossbow, "the Apple Crossbow sits on key 6 as before");
    inv.Add(ItemId::Apple, 3);
    Check(inv.Slot(4).id == ItemId::Apple && inv.Count(ItemId::Apple) == 3, "Apples land on key 5");
    inv.Add(ItemId::Wood, 1500);
    Check(inv.Slot(9).id == ItemId::Wood && inv.Slot(9).count == 999 && inv.Slot(10).count == 501 && inv.Count(ItemId::Wood) == 1500,
          "materials go to the backpack in stacks of 999");
    Check(inv.Remove(ItemId::Wood, 600) == 600 && inv.Count(ItemId::Wood) == 900, "removing takes from the stacks");
    inv.Add(ItemId::Meat, 3);
    Check(inv.Slot(7).id == ItemId::Meat, "food prefers a free hotbar slot (key 8)");
    inv.Move(7, 20);
    Check(inv.Slot(7).Empty() && inv.Slot(20).id == ItemId::Meat, "drag: move to an empty slot");
    inv.Add(ItemId::Meat, 2);
    inv.Move(7, 20);
    Check(inv.Slot(20).count == 5, "drag onto the same item merges");
    inv.Move(20, 0);
    Check(inv.Slot(0).id == ItemId::Meat && inv.Slot(20).id == ItemId::Sword, "drag onto another item swaps");
    inv.Move(20, 0);
    Check(inv.QuickMove(9) && inv.Count(ItemId::Wood) == 900, "Shift-click moves a stack between backpack and hotbar");
    const int splitTo = inv.Split(4);
    Check(splitTo >= 0 && inv.Slot(4).count == 2 && inv.Slot(splitTo).count == 1, "right click splits a stack in half");
    Inventory messy;
    messy.Slot(20) = ItemStack{ItemId::Wood, 5};
    messy.Slot(12) = ItemStack{ItemId::Wood, 7};
    messy.Slot(15) = ItemStack{ItemId::Stone, 3};
    messy.Slot(30) = ItemStack{ItemId::Hide, 2};
    messy.SortBackpack();
    Check(messy.Slot(9).id == ItemId::Wood && messy.Slot(9).count == 12 && messy.Slot(10).id == ItemId::Stone &&
              messy.Slot(11).id == ItemId::Hide && messy.Slot(12).Empty(),
          "Sort merges backpack stacks and groups them by kind");
    Inventory full;
    for (int i = 0; i < Inventory::kSlots; ++i) full.Add(ItemId::Hide, 99);
    Check(full.Full() && full.Add(ItemId::Stone, 10) == 10, "a full inventory refuses (the session drops a bag instead)");
    // The slots added on 2026-12-26 behave like the old ones.
    Inventory wide;
    for (int i = 0; i < Inventory::kSlots; ++i) wide.Slot(i) = ItemStack{static_cast<ItemId>(1 + i % (kItemCount - 1)), 1};
    wide.Slot(80) = ItemStack{ItemId::Meat, GetItemInfo(ItemId::Meat).stack - 1};
    wide.Slot(33) = ItemStack{ItemId::Meat, 3};
    wide.Move(33, 80);
    Check(wide.Slot(80).count == GetItemInfo(ItemId::Meat).stack && wide.Slot(33).count == 2, "a merge in the last slot stops at the stack limit");
    wide.Move(80, 40);
    Check(wide.Slot(40).id == ItemId::Meat && !wide.Slot(80).Empty(), "stacks swap between the new rows");
    std::array<int, kItemCount> before{};
    for (int i = 1; i < kItemCount; ++i) before[static_cast<std::size_t>(i)] = wide.Count(static_cast<ItemId>(i));
    wide.SortBackpack();
    bool kept = true;
    for (int i = 1; i < kItemCount; ++i) kept = kept && wide.Count(static_cast<ItemId>(i)) == before[static_cast<std::size_t>(i)];
    for (int i = 0; i < Inventory::kSlots; ++i) kept = kept && wide.Slot(i).count <= GetItemInfo(wide.Slot(i).id).stack;
    Check(kept, "Sort keeps every item of a full 81-slot bag, no stack over its limit");
    Check(ItemFromKey("silk") == ItemId::Silk && GetItemInfo(ItemId::Arrow).stack == 99, "item table: keys and stack sizes");

    // --- In a run ---
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    session.DevClearWildlife();
    Player& player = session.GetPlayer();
    GameSession::FrameInput idle;
    Check(player.Items().Slot(5).id == ItemId::AppleCrossbow && session.SelectedSlot() == 3 &&
              session.Equipment().SelectedItem() == HeldItem::Hands,
          "new run: Apple Crossbow on key 6, empty key 4 in hand (bare hands)");
    GameSession::FrameInput key1 = idle;
    key1.selectItem = 0;
    Tap(session, world, key1);
    Check(session.SelectedSlot() == 3, "key 1 before crafting a Sword: locked hint, hands stay");
    player.Items().Set(ItemId::Wood, 30);
    session.Craft(ToolKind::Axe);
    Check(player.Items().Slot(1).id == ItemId::Axe && session.SelectedSlot() == 1 && session.Equipment().Selected() == ToolKind::Axe,
          "a crafted Axe lands on key 2 and goes into the hand");
    GameSession::FrameInput key9 = idle;
    key9.selectItem = 8;
    Tap(session, world, key9);
    Check(session.SelectedSlot() == 8 && session.Equipment().SelectedItem() == HeldItem::Hands, "key 9 selects slot 9 (empty: hands)");

    // Food.
    player.Items().Add(ItemId::Meat, 2);
    player.TakeDamage(60.0f);
    const float hp0 = player.Hp();
    int meatSlot = -1;
    for (int i = 0; i < Inventory::kHotbar; ++i) {
        if (player.Items().Slot(i).id == ItemId::Meat) meatSlot = i;
    }
    GameSession::FrameInput eat = idle;
    eat.selectItem = meatSlot;
    Tap(session, world, eat);
    eat.selectItem = -1;
    eat.usePressed = true;
    Tap(session, world, eat);
    Check(meatSlot >= 0 && player.Hp() > hp0 + 20.0f && player.Items().Count(ItemId::Meat) == 1, "eating Meat heals and uses one");

    const auto offers = LoadShopOffers(Paths::Data("economy.json"));
    Check(offers.size() == 59, "shop loads the Starfall Glaive, the Saddle, the ElemenStaff, the 7 weapons, the 20 armour pieces, the six attuned element shards, supplies, taming foods, water gear, the Serpent Fang, the Execution Cleaver and sell-only materials");
    for (auto food : {ItemId::Berries, ItemId::Fish, ItemId::FrostBerry, ItemId::GlowGrub, ItemId::DesertEgg, ItemId::CactusFruit})
        Check(std::any_of(offers.begin(), offers.end(), [food](const ShopOffer& o) {
            return o.item == food && o.buyGold > 0;
        }), "taming food available at the shop: " + GetItemInfo(food).name);
    auto salve = std::find_if(offers.begin(), offers.end(), [](const ShopOffer& o) { return o.item == ItemId::HealingSalve; });
    if (salve != offers.end()) {
        player.Items().gold = 30;
        Check(session.TradeAtShop(*salve, TradeSide::Buy) == TradeResult::Success && player.Items().gold == 0,
              "buy a Healing Salve at the catalog price");
        for (int i = 0; i < Inventory::kHotbar; ++i) {
            if (player.Items().Slot(i).id == ItemId::HealingSalve) session.SelectSlot(i);
        }
        Run(session, world, idle, cfg.items.appleCooldown + 0.1f);
        player.TakeDamage(player.Hp() - 5.0f);
        const float before = player.Hp();
        Tap(session, world, eat);
        const float expect = std::min(static_cast<float>(cfg.items.salveHeal), player.MaxHp() - before);
        Check(cfg.items.salveHeal == 150 && std::abs(player.Hp() - before - expect) < 0.1f &&
                  !player.Items().Has(ItemId::HealingSalve) && player.Items().Count(ItemId::Meat) == 1,
              "hotbar salve restores 150 HP (owner 2026-12-09) and consumes only salve");
    }
    {
        // Owner 2026-12-09: G next to the pet feeds it one Meat = +70 HP.
        Pet& pet = session.ActivePet();
        pet.position = Add(player.Position(), {player.Radius() + pet.Radius() + 60.0f, 0.0f});
        pet.TakeDamage(pet.MaxHp() * 0.8f);
        player.Items().Add(ItemId::Meat, 2);
        const int meat = player.Items().Count(ItemId::Meat);
        const float before = pet.Hp();
        Check(cfg.items.petMeatHeal == 70 && session.PetWithinMeatReach() && session.FeedPetMeat() &&
                  std::abs(pet.Hp() - std::min(pet.MaxHp(), before + 70.0f)) < 0.1f && player.Items().Count(ItemId::Meat) == meat - 1,
              "G next to the pet: one Meat heals it 70 HP");
        pet.Heal(pet.MaxHp());
        Check(!session.FeedPetMeat() && player.Items().Count(ItemId::Meat) == meat - 1, "a pet at full health does not eat (no Meat lost)");
        pet.TakeDamage(30.0f);
        pet.position = Add(player.Position(), {player.Radius() + pet.Radius() + 400.0f, 0.0f});
        Check(!session.PetWithinMeatReach() && !session.FeedPetMeat() && player.Items().Count(ItemId::Meat) == meat - 1,
              "too far from the pet: nothing happens");
        pet.position = Add(player.Position(), {player.Radius() + pet.Radius() + 30.0f, 0.0f});
        player.Items().Remove(ItemId::Meat, 99);
        Check(!session.FeedPetMeat(), "no Meat: the pet is not fed");
    }

    // Loot bags (Q6).
    while (!player.Items().Full()) player.Items().Add(ItemId::Shell, 99);
    const Vector2 here = player.Position();
    session.GiveItem(ItemId::Fang, 4, {here.x + 600.0f, here.y});
    Check(session.Bags().size() == 1 && session.Bags()[0].items.size() == 1 && session.Bags()[0].items[0].count == 4,
          "inventory full: the rest drops as a bag (nothing lost)");
    player.Items().Remove(ItemId::Shell, 99 * 4);
    session.DevTeleport({here.x + 600.0f, here.y}, world);
    Run(session, world, idle, 1.5f);
    Check(session.Bags().empty() && player.Items().Count(ItemId::Fang) == 4, "walking over the bag picks it up");
    while (!player.Items().Full()) player.Items().Add(ItemId::Shell, 99);
    session.GiveItem(ItemId::Silk, 1, {here.x + 2000.0f, here.y});
    Run(session, world, idle, cfg.items.bagLifetime + 1.0f);
    Check(session.Bags().empty(), "a bag nobody picks up disappears after its lifetime");
    player.Items().Remove(ItemId::Shell, 99 * Inventory::kSlots);

    // Bow and Arrows.
    session.DevTeleport(here, world);
    player.Items().Set(ItemId::Wood, 200);
    player.Items().Set(ItemId::Stone, 50);
    Check(session.CraftItem(ItemId::Bow) == CraftResult::LevelTooLow, "the Bow needs Level 5");
    session.DevAddLevels(4, world);
    Check(session.CraftItem(ItemId::Bow) == CraftResult::Crafted && player.Items().Slot(6).id == ItemId::Bow, "Bow crafted, on key 7");
    Check(player.Items().Count(ItemId::Wood) == 200 - cfg.items.bowWood && player.Items().Count(ItemId::Stone) == 50 - cfg.items.bowStone,
          "the Bow costs its Wood and Stone");
    Check(session.CraftItem(ItemId::Bow) == CraftResult::AlreadyOwned, "only one Bow");
    Check(session.CraftItem(ItemId::Arrow) == CraftResult::Crafted && player.Items().Count(ItemId::Arrow) == cfg.items.arrowYield,
          "one craft makes a bundle of Arrows");
    GameSession::FrameInput key7 = idle;
    key7.selectItem = 6;
    Tap(session, world, key7);
    Check(session.Equipment().SelectedItem() == HeldItem::Bow, "key 7: the Bow in hand");
    const Vector2 p = player.Position();
    const int rabbit = session.DevSpawnWild("rabbit", {p.x + 300.0f, p.y});
    GameSession::FrameInput draw = idle;
    draw.useHeld = true;
    draw.aimWorld = {p.x + 300.0f, p.y};
    for (float t = 0.0f; t < cfg.items.bowDrawTime + 0.1f; t += kStep) session.Update(kStep, draw, world);
    Check(session.BowDraw() >= 1.0f, "holding the button draws the bow to full");
    GameSession::FrameInput release = idle;
    release.aimWorld = draw.aimWorld;
    Tap(session, world, release);
    Check(session.Arrows().size() == 1 && player.Items().Count(ItemId::Arrow) == cfg.items.arrowYield - 1, "release: one Arrow flies");
    const Unit* r0 = session.Units().Get(rabbit);
    const float rabbitHp = r0 != nullptr ? r0->hp : 0.0f;
    Run(session, world, release, 0.6f);
    const Unit* r1 = session.Units().Get(rabbit);
    Check(r1 != nullptr && (!r1->alive || r1->hp < rabbitHp), "the Arrow hits the animal");
    player.Items().Remove(ItemId::Arrow, 99);
    for (float t = 0.0f; t < 0.5f; t += kStep) session.Update(kStep, draw, world);
    Check(session.BowDraw() == 0.0f, "no Arrows: the bow does not draw");

    // Drops.
    session.DevClearWildlife();
    const int deer = session.DevSpawnWild("deer", {p.x + 300.0f, p.y + 200.0f});
    const int meatBefore = player.Items().Count(ItemId::Meat);
    session.DevDamageWild(deer, 9999.0f, true);
    Check(player.Items().Count(ItemId::Meat) >= meatBefore + 1, "a defeated Deer leaves Meat");
    bool allDrops = true;
    for (const WildSpecies& s : wdb.Species()) allDrops = allDrops && !s.drops.empty();
    Check(allDrops && wdb.Errors().empty(), "every species has a drop table of known items");

    // Death keeps only the starter item.
    session.DevKillPlayer();
    Check(player.Items().Count(ItemId::Bow) == 0 && player.Items().Count(ItemId::Wood) == 0 && player.Items().Slot(5).id == ItemId::AppleCrossbow,
          "death: the Bow and every item are lost, the Apple Crossbow comes back");
    session.Respawn(world);
    Check(session.SelectedSlot() == 3 && session.Equipment().SelectedItem() == HeldItem::Hands, "respawn: bare hands");
}

void TestBuildings(PetDatabase& db) {
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    Check(LoadBuildingsConfig(Paths::Data("buildings.json"), cfg.buildings), "load building recipes and rules");
    World world;
    world.Generate(cfg.world);
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.DevClearWildlife();
    auto& player = session.GetPlayer();
    auto& inv = player.Items();
    const Vector2 home = world.SpawnPoint();
    const Vector2 chestPoint = Add(home,{92,0});
    Check(!session.PlaceBuilding(world,BuildingKind::Chest,chestPoint), "building requires resources");
    session.DevGrantResources(500);
    const int wood = inv.Count(ItemId::Wood);
    Check(!session.PlaceBuilding(world,BuildingKind::Wall,home) && inv.Count(ItemId::Wood)==wood,
          "invalid placement never spends materials or blocks respawn");
    Check(session.PlaceBuilding(world,BuildingKind::Chest,chestPoint), "place a chest on dry ground");
    if (world.Buildings().empty()) return;
    const int chest = world.Buildings().front().id;
    Check(session.NearbyChest(world)==chest && inv.Count(ItemId::Wood)==wood-40, "nearby chest has an ID and exact recipe cost");
    Check(!session.PlaceBuilding(world,BuildingKind::Spike,chestPoint), "cannot overlap a chest");
    inv.Slot(14) = {ItemId::Feather,12};
    session.TransferChest(world,chest,true,14);
    Check(inv.Slot(14).Empty() && world.FindBuilding(chest)->contents[0].count==12,"deposit into chest");
    session.TransferChest(world,chest,false,0);
    Check(inv.Count(ItemId::Feather)==12 && world.FindBuilding(chest)->contents[0].Empty(),"withdraw the same stack");
    {   // 48 stacks: every slot takes one, the 49th stays in the bag; the last slot gives its stack back.
        const int feathers = GetItemInfo(ItemId::Feather).stack;
        int stored = 0;
        for (int i = 0; i < 49; ++i) {
            inv.Slot(14) = {ItemId::Feather,feathers};
            session.TransferChest(world,chest,true,14);
            stored += inv.Slot(14).Empty() ? 1 : 0;
        }
        Check(stored==48 && inv.Slot(14).count==feathers && world.BuildingSpecOf(BuildingKind::Chest).storageSlots==48 &&
              world.FindBuilding(chest)->contents[47].count==feathers, "the chest holds 48 stacks");
        inv.Slot(14) = {};
        const int before = inv.Count(ItemId::Feather);
        session.TransferChest(world,chest,false,47);
        Check(inv.Count(ItemId::Feather)==before+feathers && world.FindBuilding(chest)->contents[47].Empty(), "the last slot gives its stack back");
        inv.Remove(ItemId::Feather,inv.Count(ItemId::Feather));
    }
    for (auto& stack : world.Buildings()[0].contents) stack = {ItemId::Feather,GetItemInfo(ItemId::Feather).stack};
    inv.Slot(14) = {ItemId::Stone,8};
    session.TransferChest(world,chest,true,14);
    Check(inv.Slot(14).count==8,"a full chest leaves the source intact");
    world.Buildings()[0].contents = {};
    session.TransferChest(world,chest,true,14);
    session.DevForceShift(world);
    Run(session,world,{},7);
    Check(world.FindBuilding(chest) && world.FindBuilding(chest)->contents[0].count==8 &&
          world.FindBuilding(chest)->hp==200, "rotation preserves the chest, HP and contents");
    session.DevKillPlayer();
    session.Respawn(world);
    Check(world.FindBuilding(chest)->contents[0].count==8 && !inv.Has(ItemId::Stone), "chest survives death with all stored items");
    Check(session.RemoveBuilding(world,chest) && inv.Count(ItemId::Wood)==20 && inv.Count(ItemId::Stone)==5 &&
          !world.FindBuilding(chest) && !session.Bags().empty() && session.Bags().back().items[0].count==8,
          "removal gives half materials and spills stored items once");
    Check(!session.RemoveBuilding(world,chest), "a second removal gives no refund");
    session.DevGrantResources(500);
    Check(session.PlaceBuilding(world,BuildingKind::Windmill,chestPoint),"build a windmill");
    if (world.Buildings().empty()) return;
    world.Buildings().front().millSeconds = 59.99f;
    const int gold = inv.gold;
    session.Update(0,{},world);
    Check(inv.gold==gold,"stopped game time produces no gold");
    session.Update(0.02f,{},world);
    Check(inv.gold==gold+6 && world.Buildings().front().millSeconds<0.02f,"mill pays once and carries the remainder");
    CollisionSystem collision;
    Check(collision.Overlaps(world,chestPoint,12),"solid building blocks movement");
    session.RemoveBuilding(world,world.Buildings()[0].id);
    Check(session.PlaceBuilding(world,BuildingKind::Spike,chestPoint) && !collision.Overlaps(world,chestPoint,12),
          "spikes are a walkable trap");
    const int animal = session.DevSpawnWild("rabbit",chestPoint);
    const Unit* rabbit = session.Units().Get(animal);
    if (!rabbit) { Check(false,"spawn spike target"); return; }
    const float fullHp = rabbit->hp;
    Tap(session,world,{});
    const float hitHp = rabbit->hp;
    Tap(session,world,{});
    Check(hitHp<fullHp && rabbit->hp==hitHp,"spikes hit wildlife with a per-animal cooldown");
    session.DevClearWildlife();
    session.RemoveBuilding(world,world.Buildings()[0].id);
    session.PlaceBuilding(world,BuildingKind::Chest,chestPoint);
    if (world.Buildings().empty()) return;
    auto& fragile = world.Buildings()[0];
    fragile.hp = 1;
    fragile.contents[0] = {ItemId::Ember,3};
    const auto bagCount = session.Bags().size();
    session.DevSpawnWild("wolf",chestPoint);
    Run(session,world,{},0.2f);
    Check(!world.Buildings().empty() && world.Buildings()[0].hp==1,"building bite winds up before dealing damage");
    Run(session,world,{},0.3f);
    Check(world.Buildings().empty() && session.Bags().size()==bagCount+1 &&
          session.Bags().back().items[0].id==ItemId::Ember,"aggressive wildlife breaks a chest and spills its contents");
    session.DevClearWildlife();
    Check(session.PlaceBuilding(world,BuildingKind::Wall,chestPoint), "build a wall in the cleared space");
    session.StartNewRun(world);
    Check(world.Buildings().empty() && session.Bags().empty(),"new game clears structures and dropped contents");
}

// Demo Save System (Phase 4C-3): SaveManager file handling + GameSession capture / restore.
int TotalItems(const GameSession& s, const World& w, ItemId id) {
    int n = s.GetPlayer().Items().Count(id);
    for (const Building& b : w.Buildings())
        for (const ItemStack& st : b.contents) n += st.id == id ? st.count : 0;
    for (const auto& bag : s.Bags())
        for (const ItemStack& st : bag.items) n += st.id == id ? st.count : 0;
    return n;
}

std::string ReadAll(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void WriteAll(const std::filesystem::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
}

void TestSaveSystem(PetDatabase& db) {
    std::printf("[SaveSystem]\n");
    namespace fs = std::filesystem;
    using nlohmann::json;
    const fs::path dir = fs::temp_directory_path() / "elymon_save_tests";
    std::error_code ec;
    fs::remove_all(dir, ec);

    // --- SaveManager: envelope, atomic write, backup, damaged / incompatible files ---
    SaveManager saves(dir);
    Check(!saves.HasSave() && saves.Load().status == SaveManager::LoadStatus::Missing, "no save at first");
    json first{{"value", 1}};
    json legacy = json::parse(SaveManager::Envelope(first));
    legacy["version"] = 1;
    json legacyData;
    Check(SaveManager::Validate(legacy.dump(), &legacyData, nullptr) == SaveManager::LoadStatus::Ok &&
          legacyData == first, "read the 4C v1 envelope unchanged");
    Check(saves.Write(first) && saves.HasSave(), "write a save");
    Check(!fs::exists(dir / "slot1.json.tmp") && !fs::exists(dir / "slot1.json.bak"), "no temp file left; no backup of nothing");
    Check(saves.Write(json{{"value", 2}}) && fs::exists(saves.BackupPath()), "second write keeps the previous save as backup");
    SaveManager::LoadResult loaded = saves.Load();
    Check(loaded.status == SaveManager::LoadStatus::Ok && loaded.data["value"] == 2, "load the newest save");
    std::string text = ReadAll(saves.SavePath());
    const std::size_t at = text.find("\"value\": 2");
    if (at != std::string::npos) text[at + 9] = '7';  // a value edited / damaged on disk
    WriteAll(saves.SavePath(), text);
    loaded = saves.Load();
    Check(loaded.status == SaveManager::LoadStatus::RestoredFromBackup && loaded.data["value"] == 1 && !loaded.message.empty(),
          "checksum catches a damaged save; the last good backup loads");
    Check(fs::exists(dir / "slot1.corrupt.json") && !fs::exists(saves.SavePath()), "the damaged file is kept aside, not deleted");
    Check(saves.Write(json{{"value", 3}}) && saves.Load().data["value"] == 3 && ReadAll(saves.BackupPath()).find("\"value\": 1") != std::string::npos,
          "after a damaged main file the valid backup is not overwritten by nothing");
    WriteAll(saves.SavePath(), "{\"format\":\"elymon-save\",\"version\":99,\"checksum\":\"0\",\"data\":{}}");
    std::string detail;
    Check(SaveManager::Validate(ReadAll(saves.SavePath()), nullptr, &detail) == SaveManager::LoadStatus::Incompatible,
          "a newer save version is reported as incompatible");
    loaded = saves.Load();
    Check(loaded.status == SaveManager::LoadStatus::RestoredFromBackup && fs::exists(dir / "slot1.incompatible.json"),
          "incompatible save moved aside, backup used");
    fs::remove(saves.BackupPath(), ec);
    WriteAll(saves.SavePath(), "{ not json");
    loaded = saves.Load();
    Check(loaded.status == SaveManager::LoadStatus::Corrupt && !loaded.Loaded() && !saves.HasSave(),
          "garbage with no backup: reported, nothing loads");
    {  // Auto-save writes on a worker: later calls wait for it, a burst keeps the newest, quitting mid-write loses nothing.
        const fs::path later = dir / "later";
        json big;
        for (int i = 0; i < 20000; ++i) big["cells"].push_back(i * 0.37f);
        {
            SaveManager w(later);
            Check(!w.TakeLaterResult().has_value(), "nothing to report before a worker save");
            for (int i = 1; i <= 8; ++i) {
                big["value"] = i;
                w.WriteLater(big);
            }
            const SaveManager::LoadResult now = w.Load();
            Check(now.status == SaveManager::LoadStatus::Ok && now.data == big, "loading right after a burst of worker saves gives the newest");
            const auto told = w.TakeLaterResult();
            Check(told.has_value() && told->empty() && !w.TakeLaterResult().has_value() && w.HasSave(), "a worker save reports once");
            big["value"] = 9;
            w.WriteLater(big);
            big["value"] = 10;
            Check(w.Write(big) && w.Load().data == big && w.LoadBackup().data["value"] == 9, "a normal save waits for the worker save and follows it");
            big["value"] = 11;
            w.WriteLater(big);
        }  // closed at once
        SaveManager again(later);
        Check(again.Load().data == big && !fs::exists(later / "slot1.json.tmp"), "a save under way is finished when the game closes");
        SaveManager blocked(later / "slot1.json");  // a file where the folder should be
        blocked.WriteLater(big);
        Check(!blocked.HasSave() && !blocked.TakeLaterResult().value_or("").empty(), "a failed worker save says why");
    }
    Check(SaveManager::Validate(SaveManager::Envelope(json{{"a", 0.1f}, {"b", std::vector<int>{1, 2}}}), nullptr, nullptr) ==
              SaveManager::LoadStatus::Ok, "floats round-trip through the checksum");
    fs::remove_all(dir, ec);

    // --- A full run: progress, items, pet, buildings, chest, windmill, bags, rotation, fog ---
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    LoadBuildingsConfig(Paths::Data("buildings.json"), cfg.buildings);
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox", "Tester");
    session.DevClearWildlife();
    session.DevAddLevels(5, world);
    session.DevAddPetLevels(11);
    session.UpgradeSkill(SkillSlot::Q);
    session.UpgradeSkill(SkillSlot::E);
    session.ActivePet().AddExperience(17);
    session.GetPlayer().AddExperience(23);
    session.DevGrantResources(400);
    session.CraftItem(ItemId::Bow);
    session.CraftItem(ItemId::Arrow);
    Player& player = session.GetPlayer();
    player.Items().Add(ItemId::Meat, 4);
    player.Items().Add(ItemId::Feather, 7);
    for (int i = 33; i < Inventory::kSlots; ++i) player.Items().Slot(i) = ItemStack{static_cast<ItemId>(1 + i % (kItemCount - 1)), 1};  // the 48 slots of 2026-12-26
    player.Items().Slot(80) = {ItemId::Ember, 42};
    const Vector2 home = world.SpawnPoint();
    Check(session.PlaceBuilding(world, BuildingKind::Chest, Add(home, {92, 0})), "save test: place a chest");
    Check(session.PlaceBuilding(world, BuildingKind::Windmill, Add(home, {0, -150})), "save test: place a windmill");
    Check(session.PlaceBuilding(world, BuildingKind::Wall, Add(home, {-200, 230})), "save test: place a wall");
    for (Building& b : world.Buildings()) {
        if (b.kind == BuildingKind::Chest) b.contents[3] = {ItemId::Hide, 9}, b.contents[47] = {ItemId::Feather, 5};
        if (b.kind == BuildingKind::Windmill) b.millSeconds = 31.5f;
        if (b.kind == BuildingKind::Wall) b.hp = 123.0f;
    }
    player.Items().gold = 351;
    Check(session.TradeAtShop({ItemId::HealingSalve,1,30,10}, TradeSide::Buy) == TradeResult::Success,
          "trade before saving and rotating");
    session.GiveItem(ItemId::Stone, 0, home);  // no-op
    // A shift, then part of the next interval.
    session.DevForceShift(world);
    Run(session, world, {}, 7.0f);
    Run(session, world, {}, 3.0f);
    session.DevTeleport(Add(home, {600, 300}), world);
    Run(session, world, {}, 0.5f);
    session.SelectSlot(4);
    const json saved = session.CaptureSave(world);

    // Through the real file.
    SaveManager files(dir);
    Check(files.Write(saved), "write the run");
    const SaveManager::LoadResult back = files.Load();
    Check(back.status == SaveManager::LoadStatus::Ok && back.data == saved, "the run reads back unchanged");

    World world2;
    world2.Generate(cfg.world);
    GameSession other;
    other.SetWildlife(&wdb);
    other.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
    std::string error;
    Check(other.RestoreSave(back.data, world2, &error), "restore the run: " + error);
    const json again = other.CaptureSave(world2);
    Check(again == saved, "capture after restore equals the save (nothing lost, nothing added)");
    if (again != saved) {
        for (auto it = saved.begin(); it != saved.end(); ++it)
            if (again.value(it.key(), json()) != it.value()) std::printf("    differs: %s\n", it.key().c_str());
        const json a = saved.flatten(), b = again.flatten();
        int shown = 0;
        for (auto it = a.begin(); it != a.end() && shown < 8; ++it) {
            if (!b.contains(it.key()) || b[it.key()] != it.value()) {
                std::printf("    %s: %s -> %s\n", it.key().c_str(), it.value().dump().c_str(),
                            b.contains(it.key()) ? b[it.key()].dump().c_str() : "(missing)");
                ++shown;
            }
        }
    }
    const Player& p2 = other.GetPlayer();
    Check(p2.Level() == player.Level() && p2.Experience() == player.Experience() && std::abs(p2.Hp() - player.Hp()) < 0.01f,
          "player level, EXP and HP");
    Check(Distance(p2.Position(), player.Position()) < 1.0f && p2.Name() == "Tester", "player position and name");
    Check(p2.Items().gold == 321 && p2.Items().Has(ItemId::HealingSalve) && other.SelectedSlot() == 4,
          "purchased salve, Gold and the hand slot survive rotation and load");
    bool sameSlots = true;
    for (int i = 0; i < Inventory::kSlots; ++i) {
        sameSlots = sameSlots && p2.Items().Slot(i).id == player.Items().Slot(i).id && p2.Items().Slot(i).count == player.Items().Slot(i).count;
    }
    Check(sameSlots && p2.Items().Has(ItemId::Bow) && p2.Items().Has(ItemId::Arrow), "hotbar and backpack slot by slot (Bow, Arrows)");
    Check(p2.Items().Slot(80).id == ItemId::Ember && p2.Items().Slot(80).count == 42, "the last of the 81 slots is saved");
    {   // A save from before the expansion: only slots 0-32. Same items in the same places, the new slots empty.
        json old = saved;
        json& slots = old["inventory"];
        for (auto it = slots.begin(); it != slots.end();) it = (*it)[0].get<int>() >= 33 ? slots.erase(it) : std::next(it);
        const std::size_t stacks = slots.size();
        bool ok = other.RestoreSave(old, world2, &error);
        int used = 0;
        for (int i = 0; i < Inventory::kSlots; ++i) {
            const ItemStack& a = other.GetPlayer().Items().Slot(i);
            const ItemStack& b = player.Items().Slot(i);
            used += a.Empty() ? 0 : 1;
            ok = ok && (i < 33 ? a.id == b.id && a.count == b.count : a.Empty());
        }
        Check(ok && used == static_cast<int>(stacks) && other.CaptureSave(world2)["inventory"] == slots, "a 33-slot save loads: nothing lost, doubled or moved");
        json bad = saved;
        bad["inventory"].push_back(json::array({Inventory::kSlots, "wood", 1}));
        Check(!other.RestoreSave(bad, world2, &error), "a slot past the last one is refused");
        Check(other.RestoreSave(saved, world2, &error), "back to the full save");
    }
    Check(other.Equipment().Owns(ToolKind::Sword) == session.Equipment().Owns(ToolKind::Sword), "equipment follows the inventory");
    const Pet& pet2 = other.ActivePet();
    const Pet& pet1 = session.ActivePet();
    Check(pet2.Valid() && pet2.Data()->id == "red_fox" && pet2.Level() == pet1.Level() && pet2.Experience() == pet1.Experience(),
          "pet species, level and EXP");
    Check(pet2.SkillRank(SkillSlot::Q) == 1 && pet2.SkillRank(SkillSlot::E) == 1 &&
              pet2.AvailableSkillPoints() == pet1.AvailableSkillPoints() && std::abs(pet2.Hp() - pet1.Hp()) < 0.01f,
          "pet skill ranks, skill points and HP");
    Check(world2.Buildings().size() == 3, "three buildings restored");
    for (const Building& b : world2.Buildings()) {
        const Building* o = world.FindBuilding(b.id);
        Check(o != nullptr && o->kind == b.kind && Distance(o->position, b.position) < 0.01f && o->hp == b.hp,
              std::string("building kept: ") + world2.BuildingSpecOf(b.kind).name);
    }
    {
        // 2026-12-18: terrain generation can change under a save (the biome border fix); a building that now
        // stands in a lake moves ashore on load, the others stay put.
        json wetSave = back.data;
        const Terrain::Lake& lake = world2.GetTerrain().Lakes().front();
        for (json& e : wetSave["buildings"]) {
            if (e["kind"] == "windmill") {
                e["x"] = lake.center.x;
                e["y"] = lake.center.y;
            }
        }
        World world3;
        world3.Generate(cfg.world);
        GameSession wet;
        wet.SetWildlife(&wdb);
        wet.Init(cfg, EquipmentConfig::Defaults(), &db, world3, nullptr);
        std::string wetError;
        Check(wet.RestoreSave(wetSave, world3, &wetError), "restore a save whose windmill stands in a lake: " + wetError);
        bool ashore = false, othersKept = true;
        float wetAt = world3.GetTerrain().Water(lake.center), dryAt = 0.0f;
        for (const Building& b : world3.Buildings()) {
            if (b.kind == BuildingKind::Windmill) { dryAt = world3.GetTerrain().Water(b.position); ashore = dryAt < 0.0f; }
            else if (const Building* o = world.FindBuilding(b.id)) othersKept = othersKept && Distance(o->position, b.position) < 0.01f;
        }
        Check(ashore && othersKept, "the windmill moves ashore, the other buildings stay put (water " + std::to_string(static_cast<int>(wetAt)) + " -> " + std::to_string(static_cast<int>(dryAt)) + (othersKept ? "" : ", others moved") + ")");
    }
    Check(TotalItems(other, world2, ItemId::Hide) == TotalItems(session, world, ItemId::Hide) &&
              TotalItems(other, world2, ItemId::Wood) == TotalItems(session, world, ItemId::Wood) &&
              TotalItems(other, world2, ItemId::Feather) == TotalItems(session, world, ItemId::Feather),
          "item totals (inventory + chests + bags) unchanged");
    Check(other.RotationIndex() == 1 && std::abs(other.SecondsToShift() - session.SecondsToShift()) < 0.01f &&
              world2.GetTerrain().Assignment() == world2.AssignmentFor(1), "biome layout, rotation index and time left");
    Check(other.Explored() == session.Explored() && other.Discovered(Biome::VerdantForest), "World Map fog and discoveries");
    for (const WorldProp& prop : world2.Props()) {
        if (prop.colliderRadius <= 0.0f) continue;
        for (const Building& b : world2.Buildings()) {
            if (Distance(prop.position, b.position) < world2.BuildingSpecOf(b.kind).radius + prop.colliderRadius - 1.0f) {
                Check(false, "a rebuilt prop overlaps a building");
            }
        }
    }

    // Closed game = no time: loading pays nothing and the rotation clock stands still until play resumes.
    const Building* mill = nullptr;
    for (const Building& b : world2.Buildings()) if (b.kind == BuildingKind::Windmill) mill = &b;
    float savedMill = -1.0f;
    for (const Building& b : world.Buildings()) if (b.kind == BuildingKind::Windmill) savedMill = b.millSeconds;
    Check(mill != nullptr && savedMill > 31.5f && std::abs(mill->millSeconds - savedMill) < 0.01f && p2.Items().gold == 321,
          "windmill: progress kept, no income while closed");
    const float before = other.SecondsToShift();
    other.Update(0.0f, {}, world2);
    Check(other.SecondsToShift() == before, "rotation timer does not move without game time");
    Run(other, world2, {}, 29.0f);
    Check(other.GetPlayer().Items().gold == 327, "windmill pays once in the next 29 s of play");

    // Loading twice never doubles anything.
    Check(other.RestoreSave(saved, world2, &error) && other.RestoreSave(saved, world2, &error) &&
              world2.Buildings().size() == 3 && TotalItems(other, world2, ItemId::Hide) == 9 && other.GetPlayer().Items().gold == 321,
          "repeated loads do not duplicate buildings, items or Gold");

    // A damaged save never half-loads.
    json bad = saved;
    bad["inventory"].push_back(json::array({30, "dragon_egg", 1}));
    const int levelBefore = other.GetPlayer().Level();
    Check(!other.RestoreSave(bad, world2, &error) && !error.empty() && other.GetPlayer().Level() == levelBefore &&
              world2.Buildings().size() == 3, "unknown item: rejected, current run untouched");
    bad = saved;
    bad["buildings"].push_back(bad["buildings"][0]);
    Check(!other.RestoreSave(bad, world2, &error), "a building listed twice is rejected (no duplication)");
    bad = saved;
    bad["inventory"][0][2] = 5000;
    Check(!other.RestoreSave(bad, world2, &error), "a stack above its limit is rejected");
    bad = saved;
    bad["world"]["seed"] = 12345u;
    Check(!other.RestoreSave(bad, world2, &error), "a save of another world seed is not applied to this world");
    bad = saved;
    bad["pet"]["ranks"] = json::array({3, 3, 3, 3});
    {
        const bool ok = other.RestoreSave(bad, world2, &error);
        const Pet& pr = other.ActivePet();
        int spent = 0;
        for (int i = 0; i < kSkillSlotCount; ++i) spent += pr.SkillRank(static_cast<SkillSlot>(i));
        Check(ok && spent <= pr.SkillPointsEarned() && pr.SkillRank(SkillSlot::Q) <= 2 &&
                  pr.AvailableSkillPoints() == 0,
              "impossible pet ranks are clamped to what the level allows");
    }

    // Saved mid-shift: resumes calm on the finished layout.
    session.DevForceShift(world);
    Run(session, world, {}, 2.0f);
    const json midShift = session.CaptureSave(world);
    Check(midShift["world"]["phase"] == "shifting", "capture during a shift");
    Check(other.RestoreSave(midShift, world2, &error) && other.RotationIndex() == 2 &&
              other.RotationPhase() == GameSession::ShiftPhase::Calm &&
              world2.GetTerrain().Assignment() == world2.AssignmentFor(2), "a mid-shift save loads on the target layout");

    // Death: saved after the penalty, the lost items never come back.
    session.DevKillPlayer(true);
    const json deadSave = session.CaptureSave(world);
    Check(other.RestoreSave(deadSave, world2, &error) && other.PlayerDead() && other.GetPlayer().Level() == 1 &&
              other.GetPlayer().Items().gold == 0 && !other.GetPlayer().Items().Has(ItemId::Bow) &&
              other.GetPlayer().Items().Has(ItemId::AppleCrossbow), "dead save: penalty kept (Lv 1, Gold 0, starter items)");
    Check(other.LastDeath().level == 8 && other.Deaths() == session.Deaths() && world2.Buildings().size() == 3,
          "dead save: Death Screen report and structures kept");
    other.Respawn(world2);
    Check(!other.PlayerDead() && other.GetPlayer().Hp() > 0.0f && !other.GetPlayer().Items().Has(ItemId::Bow),
          "respawn after loading a dead save");
    fs::remove_all(dir, ec);
}

void TestStamina() {
    std::printf("[stamina]\n");
    const ProgressionConfig prog;
    const PlayerConfig pc;
    Player p;
    p.Reset(pc, prog, {0.0f, 0.0f});
    Check(p.Stamina() == pc.staminaMax && !p.IsSprinting(), "starts full, walking");
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 60; ++i) p.Update(dt, {1.0f, 0.0f}, {500.0f, 0.0f}, true);
    Check(p.IsSprinting() && p.Velocity().x > pc.moveSpeed * 1.3f, "Shift while moving sprints faster than walking");
    Check(std::fabs(p.Stamina() - (pc.staminaMax - pc.staminaDrain)) < 0.6f, "one second of sprint at Lv 1 costs the base drain");
    Player still;
    still.Reset(pc, prog, {0.0f, 0.0f});
    for (int i = 0; i < 60; ++i) still.Update(dt, {0.0f, 0.0f}, {500.0f, 0.0f}, true);
    Check(!still.IsSprinting() && still.Stamina() == pc.staminaMax, "Shift while standing costs nothing");
    // Level lowers the drain, never below the floor.
    Player lv20, lv40, lv50;
    lv20.Reset(pc, prog, {0.0f, 0.0f}); lv20.SetLevel(20);
    lv40.Reset(pc, prog, {0.0f, 0.0f}); lv40.SetLevel(40);
    lv50.Reset(pc, prog, {0.0f, 0.0f}); lv50.SetLevel(50);
    Check(p.StaminaDrain() > lv20.StaminaDrain() && lv20.StaminaDrain() > lv40.StaminaDrain(), "higher level drains stamina more slowly");
    Check(lv50.StaminaDrain() >= pc.staminaDrain * pc.staminaDrainFloor - 0.01f, "drain never falls below its floor");
    // Run dry -> winded, walking speed, refills after the delay, sprint again only past the recover mark.
    for (int i = 0; i < 60 * 8 && !p.IsWinded(); ++i) p.Update(dt, {1.0f, 0.0f}, {500.0f, 0.0f}, true);
    Check(p.Stamina() == 0.0f || p.IsWinded(), "a long sprint runs stamina dry");
    Check(p.IsWinded() && !p.IsSprinting(), "out of stamina: winded, back to walking");
    for (int i = 0; i < 30; ++i) p.Update(dt, {1.0f, 0.0f}, {500.0f, 0.0f}, true);
    Check(p.Velocity().x < pc.moveSpeed * 1.05f, "winded player moves at walking speed");
    for (int i = 0; i < 60 * 3; ++i) p.Update(dt, {1.0f, 0.0f}, {500.0f, 0.0f}, false);
    Check(p.Stamina() > pc.staminaRecover && !p.IsWinded(), "stamina refills while not sprinting and the winded state ends");
    for (int i = 0; i < 60 * 10; ++i) p.Update(dt, {0.0f, 0.0f}, {500.0f, 0.0f}, false);
    Check(p.Stamina() == pc.staminaMax, "refills to full and stops there");
    float tired = 0.0f;
    for (int i = 0; i < 30; ++i) p.Update(dt, {1.0f, 0.0f}, {500.0f, 0.0f}, true);
    tired = p.Stamina();
    p.Revive();
    Check(tired < pc.staminaMax && p.Stamina() == pc.staminaMax && !p.IsWinded(), "respawn refills stamina");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg) && cfg.player.sprintMultiplier > 1.0f && cfg.player.staminaDrain > 0.0f,
          "balance.json sets sprint and stamina");
}

void TestBosses(const PetDatabase& db) {
    std::printf("[bosses]\n");
    BossDatabase bdb;
    Check(bdb.Load(Paths::Data("bosses.json")) && bdb.Errors().empty(), "bosses.json loads cleanly");
    const int boar = bdb.IndexOf("brambleback"), treant = bdb.IndexOf("ancient_treant");
    Check(boar >= 0 && treant >= 0, "Verdant has Brambleback and the Ancient Treant");
    if (boar < 0 || treant < 0) return;
    const BossDef& bd = bdb.Bosses()[static_cast<std::size_t>(boar)];
    const BossDef& td = bdb.Bosses()[static_cast<std::size_t>(treant)];
    Check(bd.tier == BossTier::Sub && bd.level == 30 && td.tier == BossTier::Main && td.level == 45, "tiers and recommended levels");
    Check(bd.moves.size() >= 4 && td.moves.size() >= 6 && td.nodes == 3, "move lists and weak points");
    bool windups = true;
    for (const BossDef* d : {&bd, &td})
        for (const BossMove& m : d->moves) windups = windups && (m.id == "bramble" || m.windup >= 0.55f);
    Check(windups, "every attack is telegraphed for at least 0.55 s");
    bool soundsOk = true;
    for (const SkillSoundRecipe& rec : BossSoundRecipes()) {
        for (int v = 0; v < rec.variations; ++v) {
            sfx::Rng rng(77u + static_cast<unsigned>(v));
            const sfx::Buffer buf = rec.render(rng, v);
            float peak = 0.0f;
            bool finite = true;
            for (float x : buf) {
                finite = finite && std::isfinite(x);
                peak = std::max(peak, std::fabs(x));
            }
            const bool ok = finite && peak > 0.05f && peak <= 1.0f && !buf.empty();
            if (!ok) std::printf("    sound %s peak %.3f\n", rec.name, static_cast<double>(peak));
            soundsOk = soundsOk && ok;
        }
    }
    Check(soundsOk, "boss sounds render clean, audible and unclipped");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    cfg.world.rotation.enabled = true;
    World world;
    world.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();
    for (int r = 0; r < kRegionCount; ++r) {
        Check(t.HasBossSite(r), "region " + std::to_string(r) + " has a boss clearing");
        if (!t.HasBossSite(r)) continue;
        bool clear = true;
        for (const WorldProp& p : world.Props())
            clear = clear && (p.colliderRadius <= 0.0f || Distance(p.position, t.BossSite(r)) >= Terrain::kBossArenaClear);
        Check(clear && Distance(t.BossSite(r), world.SpawnPoint()) > 2000.0f, "clearing " + std::to_string(r) + " is open and far from the camp");
    }

    GameSession session;
    session.SetBosses(&bdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    const BossSystem& bosses = session.Bosses();
    auto find = [&](int def) -> const Boss* {
        for (const Boss& b : bosses.Bosses())
            if (b.def == def) return &b;
        return nullptr;
    };
    auto count = [&](ItemId id) { return session.GetPlayer().Items().Count(id); };

    // --- Sub Boss: lives in its biome, the Main Boss never appears by itself ---
    Run(session, world, {}, 1.0f);
    Check(find(boar) != nullptr && find(treant) == nullptr && !bosses.Engaged(), "Brambleback roams Verdant; the Treant only comes when summoned");
    if (find(boar) == nullptr) return;
    const Unit* u = session.Units().Get(find(boar)->unit);
    Check(t.BiomeWeight(u->position, Biome::VerdantForest) > 0.5f && Distance(u->position, world.SpawnPoint()) > 2500.0f,
          "its lair is in Verdant and far from the camp");
    session.DevTeleport(Add(u->position, {430.0f, 0.0f}), world);
    Run(session, world, {}, 0.5f);
    Check(find(boar)->engaged && bosses.ActiveBoss() != nullptr, "coming close starts the fight");
    const float timer = session.SecondsToShift();
    Run(session, world, {}, 2.0f);
    Check(std::fabs(session.SecondsToShift() - timer) < 0.001f, "the biome rotation holds still during a boss fight");
    bool sawStrike = false;
    for (int i = 0; i < 60 * 12 && !session.PlayerDead(); ++i) {
        session.GetPlayer().Heal(1000.0f);
        session.Update(1.0f / 60.0f, {}, world);
        for (const BossStrike& s : bosses.Strikes()) sawStrike = sawStrike || (s.boss >= 0 && s.delayTotal > 0.4f);
    }
    Check(sawStrike, "it attacks with telegraphs");
    if (session.PlayerDead()) session.Respawn(world);
    // Far away it goes home and heals.
    session.DevDamageBoss("brambleback", 1500.0f, false);
    session.DevTeleport(world.SpawnPoint(), world);
    Run(session, world, {}, 40.0f);
    u = session.Units().Get(find(boar)->unit);
    Check(!find(boar)->engaged && u->hp > u->maxHp - 1.0f, "left alone it returns to its lair and heals");
    // Enrage and defeat.
    session.DevTeleport(Add(u->position, {430.0f, 0.0f}), world);
    session.GetPlayer().SetLevel(50);
    Run(session, world, {}, 0.3f);
    session.DevDamageBoss("brambleback", bd.hp * 0.77f, false);
    Run(session, world, {}, 0.3f);
    Check(find(boar)->enraged, "below 40 % it is enraged");
    const int gold = session.GetPlayer().Items().gold;
    // Owner 2026-12-28: a Sub-Boss pays 70 % of the level, to the player and to the pet, helped or not, even knocked out.
    session.GetPlayer().SetLevel(30);
    session.GetPlayer().AddExperience(500);
    session.DevSetPetLevel(25);
    session.ActivePet().AddExperience(9000);
    session.ActivePet().KnockOut(30.0f);
    const int need30 = session.GetPlayer().ExperienceToNextLevel(), need25 = session.ActivePet().ExperienceToNextLevel();
    session.DevDamageBoss("brambleback", 1.0e5f, false);
    Check(count(ItemId::Heartseed) == 1 && count(ItemId::ElementalShard) == bd.shards && session.GetPlayer().Items().gold == gold + bd.gold,
          "defeat: Heartseed, shards and Gold");
    Check(session.GetPlayer().Level() == 30 && session.GetPlayer().Experience() == 500 + need30 * 70 / 100, "Sub-Boss: +70 % of the player's level");
    Check(session.ActivePet().Level() == 26 && session.ActivePet().Experience() == 9000 + need25 * 70 / 100 - need25 && session.ActivePet().IsKnockedOut(),
          "Sub-Boss: +70 % of the pet's level too, though it is knocked out");
    Check(bosses.Defeats(boar) == 1 && bosses.RespawnTimer(boar) > 500.0f, "defeat counted, respawn timer running");
    session.DevDamageBoss("brambleback", 1.0e5f, false);
    Check(count(ItemId::Heartseed) == 1, "a dying boss pays once");
    Run(session, world, {}, 4.0f);
    Check(find(boar) == nullptr, "the body is gone");

    // --- Main Boss: shrine, offering, weak points ---
    Vector2 shrine{0.0f, 0.0f};
    Check(bosses.Shrine(world, Biome::VerdantForest, shrine), "Verdant has the Heartwood shrine");
    Check(session.NearbyShrine(world) < 0 && !session.OfferSummonItem(world), "no offering away from the shrine");
    session.DevTeleport(Add(shrine, {0.0f, 150.0f}), world);
    Check(session.NearbyShrine(world) == treant, "the shrine is in reach");
    session.GetPlayer().Items().Remove(ItemId::Heartseed, 1);
    Check(!session.OfferSummonItem(world) && find(treant) == nullptr, "without a Heartseed nothing happens");
    session.GetPlayer().Items().Add(ItemId::Heartseed, 2);
    Check(session.OfferSummonItem(world) && find(treant) != nullptr && count(ItemId::Heartseed) == 1, "one Heartseed wakes the Ancient Treant");
    Check(!session.OfferSummonItem(world) && count(ItemId::Heartseed) == 1, "a second offering is refused while it is awake");
    // Saving now gives the offering back on load.
    const nlohmann::json mid = session.CaptureSave(world);
    World world2;
    world2.Generate(cfg.world);
    GameSession other;
    other.SetBosses(&bdb);
    other.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
    std::string error;
    Check(other.RestoreSave(mid, world2, &error) && other.GetPlayer().Items().Count(ItemId::Heartseed) == 2 &&
              other.Bosses().Defeats(boar) == 1 && other.Bosses().RespawnTimer(boar) > 400.0f,
          "save during the fight: Heartseed refunded, boss timers kept " + error);
    nlohmann::json old = mid;
    old.erase("bosses");
    Check(other.RestoreSave(old, world2, &error) && other.Bosses().Defeats(boar) == 0, "a v4 save without boss data still loads");
    nlohmann::json bad = mid;
    bad["bosses"]["brambleback"]["defeats"] = -3;
    Check(!other.RestoreSave(bad, world2, &error), "broken boss data is refused");

    session.DevDamageBoss("ancient_treant", 500.0f, false);
    u = session.Units().Get(find(treant)->unit);
    Check(u->hp > u->maxHp - 0.01f, "it cannot be hurt while it rises");
    Run(session, world, {}, 3.6f);
    session.GetPlayer().Heal(1000.0f);
    session.DevTeleport(Add(shrine, {0.0f, 520.0f}), world);
    u = session.Units().Get(find(treant)->unit);
    auto dealt = [&](float raw) {
        const float before = session.Units().Get(find(treant)->unit)->hp;
        session.DevDamageBoss("ancient_treant", raw, false);
        return before - session.Units().Get(find(treant)->unit)->hp;
    };
    const float armoured = dealt(500.0f);
    Check(std::fabs(armoured - 500.0f * 100.0f / (100.0f + td.defense) * (1.0f - td.armor)) < 1.0f, "bark armour while resin nodes stand");
    session.DevDamageBoss("ancient_treant", 1.0e5f, true);
    Check(find(treant)->nodesBroken == 3 && find(treant)->exposed > 7.0f, "all resin nodes broken: the heart is exposed");
    Run(session, world, {}, 0.1f);
    const float open = dealt(500.0f);
    Check(std::fabs(open - 500.0f * 100.0f / (100.0f + td.defense) * td.exposedBonus) < 1.0f && open > armoured * 3.0f, "exposed: bonus damage");
    for (int i = 0; i < 60 * 9; ++i) {
        session.GetPlayer().Heal(1000.0f);
        session.Update(1.0f / 60.0f, {}, world);
    }
    Check(find(treant)->exposed <= 0.0f && find(treant)->nodesBroken == 0 && find(treant)->nodes.size() == 3, "the bark closes and the nodes regrow");
    session.DevDamageBoss("ancient_treant", td.hp * 0.4f / (1.0f - td.armor) * (1.0f + td.defense / 100.0f), false);
    Run(session, world, {}, 0.2f);
    Check(find(treant)->phase == 2, "phase 2 below 66 %");
    for (int i = 0; i < 60 * 25; ++i) {  // every move of phases 2-3 without a crash
        if (i == 600) session.DevDamageBoss("ancient_treant", td.hp * 0.35f / (1.0f - td.armor) * (1.0f + td.defense / 100.0f), false);
        session.GetPlayer().Heal(1000.0f);
        session.Update(1.0f / 60.0f, {}, world);
        if (session.PlayerDead() || find(treant) == nullptr) break;
    }
    Check(find(treant) != nullptr && find(treant)->phase == 3, "phase 3 below 33 %");
    if (find(treant) != nullptr) {
        // Leaving the arena: it goes back to sleep.
        session.DevTeleport(Add(shrine, {0.0f, 1500.0f}), world);
        Run(session, world, {}, 10.0f);
        Check(find(treant) == nullptr && !bosses.Engaged(), "leaving the arena: the Treant sleeps again");
    }
    // Death of the player ends the fight too.
    session.GetPlayer().Items().Add(ItemId::Heartseed, 1);
    session.DevTeleport(Add(shrine, {0.0f, 200.0f}), world);
    Check(session.OfferSummonItem(world), "summoned again");
    session.DevKillPlayer();
    Check(session.PlayerDead() && find(treant) == nullptr && bosses.Strikes().empty(), "when the player falls the Main Boss sleeps again");
    session.Respawn(world);
    // Defeat.
    session.GetPlayer().Items().Add(ItemId::Heartseed, 1);
    session.DevTeleport(Add(shrine, {0.0f, 200.0f}), world);
    Check(session.OfferSummonItem(world), "summoned a third time");
    for (int i = 0; i < 220; ++i) {
        session.GetPlayer().Heal(1000.0f);
        session.Update(1.0f / 60.0f, {}, world);
    }
    session.GetPlayer().SetLevel(40);
    session.DevSetPetLevel(4);
    const int need40 = session.GetPlayer().ExperienceToNextLevel();
    Pet young = session.ActivePet();
    young.AddExperience(bosses.DefOf(*find(treant))->petExp);
    session.DevDamageBoss("ancient_treant", 1.0e6f, false);
    Check(count(ItemId::BossCore) == 1 && bosses.Defeats(treant) == 1, "defeat: one Boss Core");
    Check(session.GetPlayer().Level() == 41 && session.GetPlayer().Experience() == need40 * 140 / 100 - need40, "Main Boss: +140 % of the player's level");
    Check(session.ActivePet().Level() == young.Level() && session.ActivePet().Experience() == young.Experience() && young.Level() == 6,
          "a very young pet gets the boss's fixed EXP, which is more than 140 % of its level");
    Run(session, world, {}, 5.0f);
    Check(find(treant) == nullptr && session.NearbyShrine(world) == treant, "the shrine can be used again");
    // The next rotation: the shrine follows its biome.
    session.DevJumpRotation(world, 1);
    Check(bosses.Shrine(world, Biome::VerdantForest, shrine) && t.BiomeWeight(shrine, Biome::VerdantForest) > 0.5f,
          "after a biome shift the shrine stands in Verdant's new region");
}

// ---------------------------------------------------------------------------------------------
// Phase 4H: the world twice as wide and twice as tall (40 800^2). Every biome, boss site and lair
// still has a place; saves made on the 20 400^2 map keep everything where it was around the camp.
// ---------------------------------------------------------------------------------------------
void TestWorldExpansion(const PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[Phase 4H world expansion]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    BossDatabase defs;
    defs.Load(Paths::Data("bosses.json"));
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    World world;
    world.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();
    const Rectangle bounds = world.Bounds();
    const Vector2 camp = world.SpawnPoint();
    auto inside = [&](Vector2 p, float pad) {
        return p.x > bounds.x + pad && p.y > bounds.y + pad && p.x < bounds.x + bounds.width - pad && p.y < bounds.y + bounds.height - pad;
    };
    Check(bounds.width == 61200.0f && bounds.height == 61200.0f, "the world is 61 200 x 61 200");
    Check(Distance(camp, {bounds.width * 0.5f, bounds.height * 0.5f}) < 1.0f, "the camp stays at the centre of the map");

    // Six regions, each with its biome, landmark and boss clearing, spread over the whole map.
    float farthest = 0.0f;
    bool landmarks = true, sites = true;
    for (int r = 0; r < kRegionCount; ++r) {
        landmarks = landmarks && inside(t.RegionLandmark(r), 400.0f);
        sites = sites && t.HasBossSite(r) && inside(t.BossSite(r), 800.0f);
        if (r != 0) farthest = std::max(farthest, Distance(camp, t.RegionLandmark(r)));
        const Rectangle rb = t.RegionBounds(r);
        Check(rb.width > 6000.0f && rb.height > 6000.0f, std::string("region ") + std::to_string(r) + " covers a wide part of the map");
    }
    Check(landmarks, "every trail landmark lies inside the world");
    Check(sites, "every region keeps a boss clearing well inside the world");
    Check(farthest > 12000.0f, "the outer biomes reach out into the new space (" + std::to_string(static_cast<int>(farthest)) + " to the farthest landmark)");
    for (int r = 0; r < kRegionCount; ++r) {
        if (r == kCoastRegion) continue;
        Check(t.Free(t.BossSite(r)) > 420.0f, std::string("boss clearing ") + std::to_string(r) + " is dry and open");
    }
    Check(t.LiquidAt(t.BossSite(kCoastRegion)) == Terrain::Liquid::Sea && t.Water(t.BossSite(kCoastRegion)) > 900.0f,
          "the Tidal Altar is out in deep sea");
    Check(t.HasSeaLair() && t.LiquidAt(t.SeaLair()) == Terrain::Liquid::Sea && inside(t.SeaLair(), 800.0f), "the Reefbreaker's lair is in open sea");
    Check(t.Free(camp) > 400.0f && t.Edge(camp) > 8000.0f, "the camp is dry, open and far from the border");

    // All twelve bosses: every Main Boss has its altar, every Sub Boss its lair, inside the world.
    GameSession session;
    session.SetBosses(&defs);
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    int mains = 0, subs = 0;
    for (std::size_t i = 0; i < defs.Bosses().size(); ++i) {
        const BossDef& d = defs.Bosses()[i];
        Vector2 at;
        if (d.tier == BossTier::Main) {
            const bool ok = session.Bosses().Shrine(world, d.biome, at) && inside(at, 600.0f);
            mains += ok ? 1 : 0;
            Check(ok, d.name + ": its altar has a place on the bigger map");
        } else {
            const bool ok = session.Bosses().Lair(world, static_cast<int>(i), at) && inside(at, 400.0f) &&
                            (d.biome == Biome::AzureCoast ? t.LiquidAt(at) == Terrain::Liquid::Sea : t.Free(at) > d.radius);
            subs += ok ? 1 : 0;
            Check(ok, d.name + ": its lair has a place on the bigger map");
        }
    }
    Check(mains == 6 && subs == 6, "all 12 bosses keep their summoning altar / lair");

    // Animals: the same density as before over four times the land.
    int alive = 0;
    float farAnimal = 0.0f;
    for (const Unit& u : session.Units().Units()) {
        if (u.kind != UnitKind::Wild || !u.alive) continue;
        ++alive;
        farAnimal = std::max(farAnimal, Distance(u.position, camp));
    }
    Check(alive >= 1500, "wildlife fills the bigger map (" + std::to_string(alive) + " animals)");
    Check(farAnimal > 14000.0f, "animals live out in the new far lands too");

    // --- A save from the 20 400^2 map: positions come along with the camp ---
    using nlohmann::json;
    Vector2 dry = camp;
    for (float r = 700.0f; r < 3000.0f && dry.x == camp.x; r += 100.0f) {
        for (int k = 0; k < 24; ++k) {
            const Vector2 p = Add(camp, Scale(FromAngle(kTau * static_cast<float>(k) / 24.0f), r));
            if (t.Free(p) > 200.0f && t.Water(p) < -200.0f && Distance(p, world.TrainingCenter()) > 1200.0f) {
                dry = p;
                break;
            }
        }
    }
    Check(dry.x != camp.x, "found a dry building spot near the camp");
    const BuildingSpec& chest = world.BuildingSpecOf(BuildingKind::Chest);
    const BuildingSpec& spike = world.BuildingSpecOf(BuildingKind::Spike);
    Building a;
    a.id = 1;
    a.kind = BuildingKind::Chest;
    a.position = dry;
    a.hp = static_cast<float>(chest.hp);
    Building wet;
    wet.id = 2;
    wet.kind = BuildingKind::Spike;
    wet.position = t.Lakes()[0].center;  // on the old map this spot was dry land; here it is a lake
    wet.hp = static_cast<float>(spike.hp);
    world.Buildings() = {a, wet};
    session.DevTeleport(Add(dry, {150.0f, 0.0f}), world);
    const Vector2 playerAt = session.GetPlayer().Position();
    json data = session.CaptureSave(world);
    Check(data["world"].contains("width") && data["world"]["width"].get<float>() == 61200.0f, "new saves record the map size");

    json legacy = data;
    legacy["world"].erase("width");
    legacy["world"].erase("height");
    const float old = 20400.0f, shift = (61200.0f - old) * 0.5f;
    legacy["player"]["x"] = playerAt.x - shift;
    legacy["player"]["y"] = playerAt.y - shift;
    for (json& b : legacy["buildings"]) {
        b["x"] = b["x"].get<float>() - shift;
        b["y"] = b["y"].get<float>() - shift;
    }
    World world2;
    world2.Generate(cfg.world);
    GameSession restored;
    restored.SetBosses(&defs);
    restored.SetWildlife(&wdb);
    restored.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
    std::string error;
    Check(restored.RestoreSave(legacy, world2, &error), "a save from the 20 400 map loads (" + error + ")");
    Check(Distance(restored.GetPlayer().Position(), playerAt) < 40.0f, "old save: the player is back where they stood, next to the camp");
    const Building* chestBack = nullptr;
    const Building* spikeBack = nullptr;
    for (const Building& b : world2.Buildings()) {
        if (b.id == 1) chestBack = &b;
        if (b.id == 2) spikeBack = &b;
    }
    Check(chestBack != nullptr && Distance(chestBack->position, dry) < 1.0f, "old save: a building on dry land keeps its spot");
    Check(spikeBack != nullptr && world2.GetTerrain().Water(spikeBack->position) < -spike.radius &&
              world2.GetTerrain().Free(spikeBack->position) >= spike.radius && Distance(spikeBack->position, wet.position) < 2400.0f,
          "old save: a building that would stand in the new lake moves to the nearest dry land");

    World world3;
    world3.Generate(cfg.world);
    GameSession again;
    again.SetBosses(&defs);
    again.SetWildlife(&wdb);
    again.Init(cfg, EquipmentConfig::Defaults(), &db, world3, nullptr);
    Check(again.RestoreSave(data, world3, &error) && Distance(again.GetPlayer().Position(), playerAt) < 40.0f,
          "a save from the new map loads with nothing moved");
}

void TestTundraBosses(const PetDatabase& db) {
    std::printf("[tundra bosses]\n");
    BossDatabase bdb;
    Check(bdb.Load(Paths::Data("bosses.json")) && bdb.Errors().empty(), "bosses.json loads cleanly with the Tundra bosses");
    const int wolf = bdb.IndexOf("rimefang"), dragon = bdb.IndexOf("frostwing_dragon"), treant = bdb.IndexOf("ancient_treant");
    Check(wolf >= 0 && dragon >= 0, "Frozen Tundra has Rimefang and the Frostwing Dragon");
    if (wolf < 0 || dragon < 0 || treant < 0) return;
    const BossDef& wd = bdb.Bosses()[static_cast<std::size_t>(wolf)];
    const BossDef& dd = bdb.Bosses()[static_cast<std::size_t>(dragon)];
    const BossDef& td = bdb.Bosses()[static_cast<std::size_t>(treant)];
    Check(wd.biome == Biome::FrozenTundra && dd.biome == Biome::FrozenTundra && wd.tier == BossTier::Sub && wd.level == 30 &&
              dd.tier == BossTier::Main && dd.level == 45,
          "Tundra tiers and recommended levels");
    Check(BossSystem::SummonItem(dd) == ItemId::RimeCrystal && BossSystem::SummonItem(td) == ItemId::Heartseed &&
              BossSystem::SummonItem(wd) == ItemId::None,
          "each Main Boss asks for its own offering");
    Check(GetItemInfo(ItemId::RimeCrystal).name == std::string("Rime Crystal") &&
              std::any_of(wd.drops.begin(), wd.drops.end(), [](const BossDrop& d) { return d.item == ItemId::RimeCrystal; }),
          "Rimefang drops the Rime Crystal");
    bool windups = true;
    for (const BossDef* d : {&wd, &dd})
        for (const BossMove& m : d->moves) windups = windups && (m.id == "frost" || m.windup >= 0.55f);
    Check(windups && wd.moves.size() >= 4 && dd.moves.size() >= 7, "Tundra attacks are telegraphed for at least 0.55 s");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    cfg.world.rotation.enabled = true;
    World world;
    world.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();
    GameSession session;
    session.SetBosses(&bdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "snowy_owl");
    const BossSystem& bosses = session.Bosses();
    auto find = [&](int def) -> const Boss* {
        for (const Boss& b : bosses.Bosses())
            if (b.def == def) return &b;
        return nullptr;
    };
    auto count = [&](ItemId id) { return session.GetPlayer().Items().Count(id); };
    auto fight = [&](float seconds, auto&& each) {
        for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
            session.GetPlayer().Heal(1000.0f);
            session.Update(1.0f / 60.0f, {}, world);
            if (session.PlayerDead()) session.Respawn(world);
            each();
        }
    };

    // --- Rimefang ---
    Run(session, world, {}, 1.0f);
    Check(find(wolf) != nullptr && find(dragon) == nullptr, "Rimefang roams the Tundra; the dragon only comes when called");
    if (find(wolf) == nullptr) return;
    const Unit* u = session.Units().Get(find(wolf)->unit);
    Check(t.BiomeWeight(u->position, Biome::FrozenTundra) > 0.5f, "its lair is in the Frozen Tundra");
    session.GetPlayer().SetLevel(30);
    session.DevTeleport(Add(u->position, {430.0f, 0.0f}), world);
    Run(session, world, {}, 0.5f);
    Check(find(wolf) != nullptr && find(wolf)->engaged, "coming close starts the fight");
    bool sawTelegraph = false, sawMound = false, sawErupt = false, moundMoved = false, sawPlayerChilled = false;
    float hiddenTaken = 1.0f, stuckTaken = 0.0f, stuckFor = 0.0f, longestStuck = 0.0f;
    Vector2 moundFrom{0.0f, 0.0f};
    std::vector<std::string> seen;
    bool caughtLanding = false, stuckAfterHit = false, dodged = false;
    int round = 0;
    for (const char* move : {"burrow", "bite", "snowball", "burrow"}) {
        ++round;
        session.DevForceBossMove(move);
        bool erupted = false;
        fight(7.0f, [&] {
            const Boss* b = find(wolf);
            if (b == nullptr) return;
            const Unit* q = session.Units().Get(b->unit);
            if (!b->move.empty()) seen.push_back(b->move);
            // First burrow: the player stands still and is caught. Last one: the player steps out of the ring.
            for (const BossStrike& s : bosses.Strikes()) {
                if (s.look != StrikeLook::Erupt) continue;
                if (s.fired) erupted = true;
                if (round == 4 && !s.fired && !dodged && q != nullptr) {
                    session.DevTeleport(Add(q->position, {0.0f, 520.0f}), world);
                    dodged = true;
                }
            }
            if (round == 1) {
                caughtLanding = caughtLanding || (b->state == BossState::Recover && b->move == "burrow_land");
                stuckAfterHit = stuckAfterHit || (erupted && b->state == BossState::Stagger);
            }
            if (b->burrowed && q != nullptr) {
                if (!sawMound) moundFrom = q->position;
                sawMound = true;
                hiddenTaken = std::min(hiddenTaken, q->damageTaken);
                moundMoved = moundMoved || Distance(moundFrom, q->position) > 60.0f;
            }
            const bool stuck = b->state == BossState::Stagger && b->move == "burrow";
            stuckFor = stuck ? stuckFor + 1.0f / 60.0f : 0.0f;
            longestStuck = std::max(longestStuck, stuckFor);
            if (stuck && q != nullptr) stuckTaken = std::max(stuckTaken, q->damageTaken);
            for (const BossStrike& s : bosses.Strikes()) {
                sawTelegraph = sawTelegraph || (s.boss >= 0 && s.delayTotal >= 0.5f);
                sawErupt = sawErupt || (s.look == StrikeLook::Erupt && s.delayTotal >= 0.5f);
            }
            sawPlayerChilled = sawPlayerChilled || session.GetPlayer().Status().Has(StatusType::Chill);
        });
    }
    auto saw = [&](const char* m) { return std::find(seen.begin(), seen.end(), m) != seen.end(); };
    Check(saw("burrow") && saw("bite") && saw("snowball") && sawTelegraph, "it burrows, bites and throws snowballs, telegraphed");
    Check(sawMound && moundMoved && hiddenTaken <= 0.25f, "under the snow it hunts as a moving mound and takes little damage");
    Check(sawErupt && sawPlayerChilled, "it bursts out where a ring warns first, and the burst chills");
    Check(caughtLanding && !stuckAfterHit, "a burst that catches the player is not punished: it lands clean");
    Check(dodged && longestStuck >= 1.8f && stuckTaken >= 1.3f, "a burst that misses leaves it stuck in the snow: a counter window, x1.3");
    Check(find(wolf) != nullptr && !find(wolf)->burrowed, "it is back above the snow afterwards");
    // Enraged: the circling run.
    session.DevDamageBoss("rimefang", wd.hp * 0.7f * (1.0f + wd.defense / 100.0f), false);
    u = session.Units().Get(find(wolf)->unit);
    session.DevTeleport(Add(u->position, {380.0f, 0.0f}), world);
    Run(session, world, {}, 0.3f);
    fight(1.5f, [] {});
    Check(find(wolf) != nullptr && find(wolf)->enraged, "below 40 % Rimefang is enraged");
    session.DevForceBossMove("circle");
    bool circled = false, sawFrost = false, burrowAfter = false;
    fight(4.0f, [&] {
        const Boss* b = find(wolf);
        circled = circled || (b != nullptr && b->move == "circle" && b->state == BossState::Act);
        burrowAfter = burrowAfter || (circled && b != nullptr && b->burrowed);
        for (const BossPatch& p : bosses.Patches()) sawFrost = sawFrost || p.look == BossPatch::Look::Frost;
    });
    Check(circled && find(wolf) != nullptr, "enraged it runs a circle round its prey");
    Check(sawFrost && burrowAfter, "the circling run leaves ice in its tracks and ends with a dive into the snow");
    // Standing on the ice slows.
    for (const BossPatch& p : bosses.Patches()) {
        if (p.look != BossPatch::Look::Frost) continue;
        session.DevTeleport(p.position, world);
        Run(session, world, {}, 0.4f);
        Check(session.GetPlayer().Status().Has(StatusType::Chill), "the ice slick slows the player");
        break;
    }
    const int gold = session.GetPlayer().Items().gold;
    session.DevDamageBoss("rimefang", 1.0e6f, false);
    Check(count(ItemId::RimeCrystal) == 1 && session.GetPlayer().Items().gold == gold + wd.gold && bosses.Defeats(wolf) == 1,
          "defeat: Rime Crystal and Gold");
    Run(session, world, {}, 3.0f);

    // --- Frostwing Dragon ---
    Vector2 altar{0.0f, 0.0f};
    Check(bosses.Shrine(world, Biome::FrozenTundra, altar) && t.BiomeWeight(altar, Biome::FrozenTundra) > 0.5f, "the Frost Altar stands in the Tundra");
    session.DevTeleport(Add(altar, {0.0f, 150.0f}), world);
    Check(session.NearbyShrine(world) == dragon, "the altar is in reach");
    session.GetPlayer().Items().Remove(ItemId::RimeCrystal, 1);
    session.GetPlayer().Items().Add(ItemId::Heartseed, 1);
    Check(!session.OfferSummonItem(world) && find(dragon) == nullptr && count(ItemId::Heartseed) == 1, "a Heartseed does not call the dragon");
    session.GetPlayer().Items().Add(ItemId::RimeCrystal, 2);
    Check(session.OfferSummonItem(world) && find(dragon) != nullptr && count(ItemId::RimeCrystal) == 1, "one Rime Crystal calls the Frostwing Dragon");
    Run(session, world, {}, 0.1f);
    Check(find(dragon)->airborne && find(dragon)->state == BossState::Emerge, "it glides down out of the sky");
    {
        const nlohmann::json mid = session.CaptureSave(world);
        World world2;
        world2.Generate(cfg.world);
        GameSession other;
        other.SetBosses(&bdb);
        other.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
        std::string error;
        Check(other.RestoreSave(mid, world2, &error) && other.GetPlayer().Items().Count(ItemId::RimeCrystal) == 2 &&
                  other.Bosses().Defeats(wolf) == 1,
              "save during the fight: the Rime Crystal is given back " + error);
    }
    Run(session, world, {}, 3.6f);
    Check(!find(dragon)->airborne && find(dragon)->state != BossState::Emerge, "it lands and the fight starts");
    session.DevTeleport(Add(altar, {0.0f, 480.0f}), world);
    auto dealt = [&](float raw) {
        const float before = session.Units().Get(find(dragon)->unit)->hp;
        session.DevDamageBoss("frostwing_dragon", raw, false);
        return before - session.Units().Get(find(dragon)->unit)->hp;
    };
    const float plain = 500.0f * 100.0f / (100.0f + dd.defense);
    Check(std::fabs(dealt(500.0f) - plain) < 1.0f, "on the ground it takes full damage");
    // Dive: in the air it is hard to hurt; the crash grounds it and opens its heart.
    session.DevForceBossMove("dive");
    float air = -1.0f;
    bool crashed = false;
    for (int i = 0; i < 60 * 8 && !crashed; ++i) {
        session.GetPlayer().Heal(1000.0f);
        session.Update(1.0f / 60.0f, {}, world);
        if (session.PlayerDead()) session.Respawn(world);
        const Boss* b = find(dragon);
        if (b == nullptr) break;
        if (air < 0.0f && b->airborne && b->move == "dive" && b->step >= 1) air = dealt(500.0f);
        crashed = b->exposed > 0.0f && b->state == BossState::Stagger;
    }
    Check(air > 0.0f && std::fabs(air - plain * dd.airborneTaken) < 1.0f, "airborne it takes only a share of the damage");
    Check(crashed && !find(dragon)->airborne, "the dive ends in a crash: grounded, heart exposed");
    Run(session, world, {}, 0.1f);
    Check(crashed && std::fabs(dealt(500.0f) - plain * dd.exposedBonus) < 1.0f, "exposed heart: bonus damage");
    fight(dd.exposedSeconds + 1.5f, [] {});
    Check(find(dragon) != nullptr && find(dragon)->exposed <= 0.0f && find(dragon)->state != BossState::Stagger, "it gets back up when the window ends");
    // Phases and every move without a crash.
    for (int i = 0; i < 60 * 8 && find(dragon) != nullptr && find(dragon)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
    session.DevDamageBoss("frostwing_dragon", dd.hp * 0.38f * (1.0f + dd.defense / 100.0f), false);
    for (int i = 0; i < 60 * 3 && find(dragon) != nullptr && find(dragon)->phase < 2; ++i) fight(1.0f / 60.0f, [] {});
    Check(find(dragon)->phase == 2, "phase 2 below 66 %");
    seen.clear();
    bool sawHail = false, sawPillar = false, sawCone = false;
    for (const char* move : {"claw", "breath", "pillars", "hail", "tail", "nova", "dive"}) {
        if (move == std::string("nova")) {  // phase 3 first, hit while it stands on the ground (no bonus, no air)
            for (int i = 0; i < 60 * 8 && find(dragon) != nullptr && find(dragon)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
            session.DevDamageBoss("frostwing_dragon", dd.hp * 0.36f * (1.0f + dd.defense / 100.0f), false);
            for (int i = 0; i < 60 * 3 && find(dragon) != nullptr && find(dragon)->phase < 3; ++i) fight(1.0f / 60.0f, [] {});
        }
        session.DevForceBossMove(move);
        fight(move == std::string("hail") || move == std::string("dive") ? 7.0f : 3.5f, [&] {
            const Boss* b = find(dragon);
            if (b != nullptr && !b->move.empty()) seen.push_back(b->move);
            for (const BossStrike& s : bosses.Strikes()) {
                sawHail = sawHail || s.look == StrikeLook::Hail;
                sawPillar = sawPillar || s.look == StrikeLook::IcePillar;
                sawCone = sawCone || s.look == StrikeLook::FrostCone;
            }
        });
        if (find(dragon) == nullptr) break;
    }
    Check(find(dragon) != nullptr && saw("claw") && saw("breath") && saw("pillars") && saw("hail") && saw("nova") && saw("dive"),
          "claw, breath, pillars, hail, nova and dive all run");
    Check(sawHail && sawPillar && sawCone, "hail, ice pillars and the breath fan are telegraphed");
    Check(find(dragon) != nullptr && find(dragon)->phase == 3, "phase 3 below 33 %");
    // Leaving the arena: it flies off.
    session.DevTeleport(Add(altar, {0.0f, 1500.0f}), world);
    Run(session, world, {}, 10.0f);
    Check(find(dragon) == nullptr && !bosses.Engaged(), "leaving the arena: the dragon leaves too");
    // Defeat.
    session.DevTeleport(Add(altar, {0.0f, 200.0f}), world);
    const int cores = count(ItemId::BossCore);
    if (count(ItemId::RimeCrystal) == 0) session.GetPlayer().Items().Add(ItemId::RimeCrystal, 1);  // a fall in the fights above empties the bag
    Check(session.OfferSummonItem(world), "called again");
    fight(4.0f, [] {});
    session.DevDamageBoss("frostwing_dragon", 1.0e6f, false);
    Check(count(ItemId::BossCore) == cores + 1 && bosses.Defeats(dragon) == 1, "defeat: one Boss Core");
    Run(session, world, {}, 5.0f);
    Check(find(dragon) == nullptr && session.NearbyShrine(world) == dragon, "the altar can be used again");
    // The breath comes out of its head (owner 2026-12-24), whatever the phase; prey under its neck makes it back off.
    session.GetPlayer().Items().Add(ItemId::RimeCrystal, 1);
    session.OfferSummonItem(world);
    fight(4.0f, [] {});
    for (int phase : {1, 3}) {
        if (phase == 3) session.DevDamageBoss("frostwing_dragon", dd.hp * 0.7f * (1.0f + dd.defense / 100.0f), false);
        for (int i = 0; i < 60 * 12 && find(dragon) != nullptr && (find(dragon)->state != BossState::Hunt || find(dragon)->phase != phase); ++i) fight(1.0f / 60.0f, [] {});
        const Unit* body = find(dragon) != nullptr ? session.Units().Get(find(dragon)->unit) : nullptr;
        if (body == nullptr) break;
        session.DevTeleport(Add(body->position, Scale(Normalize(Sub(altar, body->position)), 190.0f)), world);
        session.DevForceBossMove("breath");
        int pulses = 0;
        float off = 0.0f, nearest = 1.0e6f;
        for (int i = 0; i < 60 * 4 && find(dragon) != nullptr; ++i) {
            fight(1.0f / 60.0f, [] {});
            if (find(dragon) == nullptr || find(dragon)->move != "breath" || find(dragon)->state != BossState::Act) {
                if (pulses > 0) break;
                continue;
            }
            body = session.Units().Get(find(dragon)->unit);
            for (const BossStrike& k : bosses.Strikes()) {
                if (k.look != StrikeLook::FrostCone || k.fired || k.delay > 1.0f / 30.0f) continue;
                ++pulses;
                off = std::max(off, Distance(k.position, Add(body->position, Scale(FromAngle(body->facing), dd.artRadius * 1.9f))));
                nearest = std::min(nearest, Distance(k.position, body->position));
            }
        }
        Check(pulses >= 5 && nearest > dd.artRadius * 1.6f && off < 60.0f,
              "phase " + std::to_string(phase) + ": every gust of the breath starts at the head (" + std::to_string(nearest) + " from the body, " +
                  std::to_string(off) + " off the head)");
    }
    // Glacial Dominion (owner, 2026-12-24): one sheet of ice round the dragon. It is still in phase 3 here.
    for (int i = 0; i < 60 * 12 && find(dragon) != nullptr && find(dragon)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
    if (const Unit* body = find(dragon) != nullptr ? session.Units().Get(find(dragon)->unit) : nullptr; body != nullptr) {
        session.DevForceBossMove("glacier");
        const BossMove& m = *dd.Move("glacier");
        const Vector2 mid = body->position;
        session.DevTeleport(Add(mid, {0.0f, m.radius - 40.0f}), world);
        int warned = 0, blasts = 0;
        std::size_t sheets = 0;
        float life = 0.0f, grew = 1.0e6f, near = 1.0e6f, open = 0.0f;
        bool frozen = false, slowed = true;
        int bitten = 0, off = 0;
        for (int i = 0; i < 60 * 12 && find(dragon) != nullptr; ++i) {
            fight(1.0f / 60.0f, [] {});
            int w = 0, n = 0;
            for (const BossStrike& k : bosses.Strikes()) {
                if (k.look != StrikeLook::IceField || k.fired) continue;
                (k.quiet ? n : w) += 1;
                near = std::min(near, m.radius - Distance(k.position, mid));
                open = std::max(open, Distance(k.position, find(dragon) != nullptr ? find(dragon)->home : altar) + k.radius);
            }
            warned = std::max(warned, w);
            blasts = std::max(blasts, n);
            const BossPatch* ice = nullptr;
            std::size_t count = 0;
            for (const BossPatch& p : bosses.Patches())
                if (p.look == BossPatch::Look::Ice) { ice = &p; ++count; }
            sheets = std::max(sheets, count);
            if (ice == nullptr) {
                if (life > 0.0f) break;
                continue;
            }
            life = std::max(life, ice->life);
            grew = std::min(grew, ice->Reach());
            frozen = frozen || session.GetPlayer().Status().Find(StatusType::Freeze) != nullptr;
            // The sheet's own bite is far smaller than any blow; the dragon goes on throwing hail and frost meanwhile.
            const float lost = session.GetPlayer().MaxHp() - session.GetPlayer().Hp();
            bool other = false;
            for (const BossPatch& p : bosses.Patches()) other = other || (p.look != BossPatch::Look::Ice && Distance(p.position, session.GetPlayer().Position()) < p.radius);
            const bool bite = lost > 0.0f && lost < 20.0f && !other;
            if (ice->age < 3.0f) {
                bitten += bite ? 1 : 0;
                slowed = slowed && (ice->age < 0.8f || session.GetPlayer().Status().Find(StatusType::Chill) != nullptr);
                session.DevTeleport(Add(ice->position, {0.0f, ice->radius - 60.0f}), world);
            } else {
                off += bite && ice->age > 3.1f ? 1 : 0;
                session.DevTeleport(Add(ice->position, {0.0f, ice->radius + 60.0f}), world);
            }
        }
        Check(warned == 1 && blasts == 3 && near > 300.0f, "glacial dominion: one warning circle round the dragon, then the ice runs out in three waves");
        Check(open < bosses.ArenaRadius() + 80.0f, "the field always leaves open ground in the arena (" + std::to_string(open) + ")");
        Check(sheets == 1 && life >= 6.0f && grew < m.radius * 0.5f, "one single sheet of ice spreads from the dragon and stays (" + std::to_string(life) + " s)");
        Check(frozen && slowed && bitten >= 3 && off == 0, "caught in it: frozen at once; on the ice: slowed and bitten; off it: nothing (" + std::to_string(bitten) + ", " + std::to_string(off) + ")");
    }
    bool own = false;  // nothing forced: it uses it by itself once it is ready again
    for (int i = 0; i < 60 * 40 && !own && find(dragon) != nullptr; ++i) fight(1.0f / 60.0f, [&] { own = find(dragon) != nullptr && find(dragon)->state == BossState::Windup && find(dragon)->move == "glacier"; });
    Check(own, "from phase 2 on the dragon uses Glacial Dominion by itself");
    // Boss Test kit: every weapon, 10 000 Gold, all 30 + 18 pets.
    session.DevBossKit("frostwing_dragon");
    bool weapons = true;
    for (int w = 1; w <= kWeaponCount; ++w) weapons = weapons && count(GetWeaponDef(static_cast<WeaponKind>(w)).item) == 1;
    for (ItemId id : {ItemId::SerpentFang, ItemId::ExecutionCleaver, ItemId::Sword, ItemId::Bow, ItemId::AppleCrossbow}) weapons = weapons && count(id) >= 1;
    int pets = 0;
    for (const PetData& p : db.Pets()) {
        session.DevSwapPet(p.id, world);
        pets += session.ActivePet().Valid() && session.ActivePet().Data()->id == p.id ? 1 : 0;
    }
    Check(weapons && session.GetPlayer().Items().gold == 10000 && session.GetPlayer().Level() == 50, "Boss Test: every weapon, 10 000 Gold, Lv 50");
    Check(pets == 48, "Boss Test: any of the 48 pets at once (" + std::to_string(pets) + ")");
}

void TestDunesBosses(const PetDatabase& db) {
    std::printf("[Golden Dunes bosses]\n");
    BossDatabase defs;
    Check(defs.Load(Paths::Data("bosses.json")), "Dunes definitions load");
    const int sub = defs.IndexOf("sandscar_scorpion"), main = defs.IndexOf("thorn_colossus");
    Check(sub >= 0 && main >= 0, "both Dunes bosses exist");
    if (sub < 0 || main < 0) return;
    const BossDef& sd = defs.Bosses()[sub];
    const BossDef& md = defs.Bosses()[main];
    Check(sd.biome == Biome::GoldenDunes && md.biome == sd.biome && md.artRadius > 1.65f * sd.artRadius,
          "distinct desert guardians, giant main silhouette");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetBosses(&defs);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    auto& player = session.GetPlayer();
    auto& items = player.Items();
    const auto& bosses = session.Bosses();
    auto find = [&](int def) -> const Boss* {
        for (const auto& b : bosses.Bosses()) if (b.def == def) return &b;
        return nullptr;
    };
    Run(session, world, {}, 0.1f);
    const Boss* scorpion = find(sub);
    Check(scorpion && !find(main), "only the scorpion spawns naturally");
    if (!scorpion) return;
    Vector2 lair = scorpion->home;
    Check(world.GetTerrain().BiomeWeight(lair, sd.biome) > 0.6f, "scorpion lair is in the dunes");
    session.DevTeleport(Add(lair, {0, 330}), world);
    session.DevForceBossMove("burrow");
    bool breach = false, emerged = false;
    for (int i = 0; i < 270; ++i) {
        player.Heal(1000);
        session.Update(1.0f/60, {}, world);
        for (const auto& k : bosses.Strikes()) {
            if (k.look == StrikeLook::SandBreak && k.shape == StrikeShape::Circle) {
                breach |= !k.fired && scorpion->burrowed;
                emerged |= k.fired && Distance(session.Units().Get(scorpion->unit)->position, k.position) < 12;
            }
        }
    }
    Check(breach && emerged, "burrow arrives on its marked breach");
    const int gold = items.gold;
    session.DevDamageBoss(sd.id, 1.0e6f, false);
    Check(items.Count(ItemId::SunscarRelic) == 1 && items.Count(ItemId::SubBossCore) == 1 &&
          items.Count(ItemId::ElementalShard) == sd.shards && items.gold == gold + sd.gold && bosses.Defeats(sub) == 1,
          "scorpion pays the guaranteed offering, lesser core, shards and gold once");
    Vector2 altar;
    if (!bosses.Shrine(world, sd.biome, altar)) { Check(false, "Ancient Altar found"); return; }
    session.DevTeleport(Add(altar, {0, 145}), world);
    player.SetLevel(39);
    Check(session.NearbyShrine(world) == main && !session.OfferSummonItem(world) && items.Count(ItemId::SunscarRelic) == 1,
          "altar rejects level 39 without taking the relic");
    player.SetLevel(40);
    items.Remove(ItemId::SunscarRelic, 1);
    Check(!session.OfferSummonItem(world) && !find(main), "level alone cannot awaken the Colossus");
    items.Add(ItemId::SunscarRelic, 2);
    Check(session.OfferSummonItem(world) && items.Count(ItemId::SunscarRelic) == 1 && bosses.Engaged() && bosses.MainActive(),
          "level 40 offering starts the rotation-protected encounter");
    Check(!session.OfferSummonItem(world) && items.Count(ItemId::SunscarRelic) == 1, "duplicate offering is rejected");
    if (!find(main)) return;
    const auto mid = session.CaptureSave(world);
    World otherWorld;
    otherWorld.Generate(cfg.world);
    GameSession other;
    other.SetBosses(&defs);
    other.Init(cfg, EquipmentConfig::Defaults(), &db, otherWorld, nullptr);
    std::string error;
    Check(other.RestoreSave(mid, otherWorld, &error) && other.GetPlayer().Items().Count(ItemId::SunscarRelic) == 2 &&
          other.GetPlayer().Items().Count(ItemId::SubBossCore) == 1 && other.Bosses().Defeats(sub) == 1 &&
          !other.Bosses().MainActive(), "mid-encounter save returns one offering on reload");
    Run(session, world, {}, 3.7f);
    session.DevDamageBoss(md.id, md.hp * 0.38f * (1 + md.defense/100), false);
    bool phase2 = false, phase3 = false, vent = false, storm = false, rings = false;
    bool forcedStorm = false, forcedRings = false;
    for (int i = 0; i < 2100; ++i) {
        player.Heal(1000);
        session.Update(1.0f/60, {}, world);
        const auto* b = find(main);
        if (!b) break;
        phase2 |= b->phase == 2;
        phase3 |= b->phase == 3;
        vent |= b->exposed > 0 && b->state == BossState::Stagger;
        if (phase2 && !forcedStorm) { session.DevForceBossMove("sandstorm"); forcedStorm = true; }
        if (b->move == "sandstorm") storm = true;
        if (storm && b->phase == 2 && session.Units().Get(b->unit)->hp > md.hp * md.enrageAt)
            session.DevDamageBoss(md.id, md.hp * 0.31f * (1 + md.defense/100), false);
        if (phase3 && !forcedRings) { session.DevForceBossMove("awakening"); forcedRings = true; }
        if (b->move == "awakening") rings = true;
        if (phase3 && rings && vent) break;
    }
    Check(phase2 && storm && phase3 && rings && vent, "phase two opens sand lanes, phase three opens expanding rings, overheat exposes the core");
    const int before = items.gold;
    session.DevDamageBoss(md.id, 1.0e6f, false);
    session.DevDamageBoss(md.id, 1.0e6f, false);
    Check(items.Count(ItemId::BossCore) == 1 && items.Count(ItemId::ElementalShard) == sd.shards + md.shards &&
          items.gold == before + md.gold && bosses.Defeats(main) == 1, "Colossus pays the main core, gold and shards exactly once");
}

void TestCoastBosses(const PetDatabase& db) {
    std::printf("[Azure Coast bosses]\n");
    BossDatabase defs;
    Check(defs.Load(Paths::Data("bosses.json")) && defs.Errors().empty(), "bosses.json loads cleanly with the Coast bosses");
    const int sub = defs.IndexOf("reefbreaker"), main = defs.IndexOf("abyssal_kraken");
    Check(sub >= 0 && main >= 0, "Azure Coast has Reefbreaker and the Abyssal Kraken");
    if (sub < 0 || main < 0) return;
    const BossDef& sd = defs.Bosses()[static_cast<std::size_t>(sub)];
    const BossDef& md = defs.Bosses()[static_cast<std::size_t>(main)];
    Check(sd.biome == Biome::AzureCoast && md.biome == sd.biome && sd.tier == BossTier::Sub && sd.level == 30 &&
              md.tier == BossTier::Main && md.level == 45 && md.artRadius > 1.6f * sd.artRadius,
          "Coast tiers, levels, and a giant Kraken");
    Check(BossSystem::SummonItem(md) == ItemId::AbyssalConch && GetItemInfo(ItemId::AbyssalConch).name == std::string("Abyssal Conch") &&
              std::any_of(sd.drops.begin(), sd.drops.end(), [](const BossDrop& d) { return d.item == ItemId::AbyssalConch; }),
          "Reefbreaker drops the Abyssal Conch that calls the Kraken");
    bool windups = true;
    for (const BossDef* d : {&sd, &md})
        for (const BossMove& m : d->moves) windups = windups && m.windup >= 0.6f;
    Check(windups && sd.moves.size() >= 4 && md.moves.size() >= 6 && md.severs == 3 && md.armor > 0.5f,
          "Coast attacks warn for 0.6 s+; three tentacles to sever, armoured under water");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetBosses(&defs);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    auto& player = session.GetPlayer();
    auto& items = player.Items();
    const auto& bosses = session.Bosses();
    auto find = [&](int def) -> const Boss* {
        for (const auto& b : bosses.Bosses()) if (b.def == def) return &b;
        return nullptr;
    };
    auto fight = [&](float seconds, auto&& each) {
        for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
            player.Heal(1000.0f);
            session.Update(1.0f / 60.0f, {}, world);
            if (session.PlayerDead()) session.Respawn(world);
            if (!each()) break;
        }
    };
    Run(session, world, {}, 0.1f);
    const Boss* ray = find(sub);
    Check(ray && !find(main), "only Reefbreaker spawns naturally");
    if (!ray) return;
    const Vector2 lair = ray->home;
    Check(world.GetTerrain().BiomeWeight(lair, sd.biome) > 0.6f, "its lair is on the Azure Coast");
    player.SetLevel(30);
    session.DevWaterGear();  // the Coast bosses live out at sea: DuckFeed Boots + Pet Float
    session.DevTeleport(Add(lair, {0.0f, 380.0f}), world);
    Run(session, world, {}, 1.5f);
    Check(find(sub) && find(sub)->engaged, "coming close wakes it");

    // Breach: it leaps onto its marked spot and lies DAZED there (x1.3 damage).
    for (int i = 0; i < 60 * 6 && find(sub) && find(sub)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] { return true; });
    session.DevForceBossMove("breach");
    bool marked = false, airborne = false, landed = false, beached = false;
    Vector2 mark{};
    fight(5.0f, [&] {
        const Boss* b = find(sub);
        if (!b) return false;
        for (const auto& k : bosses.Strikes())
            if (k.look == StrikeLook::Breach && k.shape == StrikeShape::Circle && !k.fired) { marked = true; mark = k.position; }
        airborne |= b->airborne && session.Units().Get(b->unit)->damageTaken <= sd.airborneTaken + 0.01f;
        if (b->state == BossState::Stagger && b->move == "breach") {
            landed |= marked && Distance(session.Units().Get(b->unit)->position, mark) < 40.0f;
            beached |= session.Units().Get(b->unit)->damageTaken >= 1.29f;
        }
        return !beached;
    });
    Check(marked && airborne && landed && beached, "breach: a marked landing, hard to hit in the air, DAZED where it lands");

    // Wave and undertow: rolling bands, then a current that pulls slower than a walk.
    for (int i = 0; i < 60 * 6 && find(sub) && find(sub)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] { return true; });
    session.DevForceBossMove("wave");
    std::size_t bands = 0;
    fight(2.0f, [&] {
        std::size_t n = 0;
        for (const auto& k : bosses.Strikes()) n += k.look == StrikeLook::TideWave && !k.fired ? 1 : 0;
        bands = std::max(bands, n);
        return true;
    });
    Check(bands >= 4, "wave: four bands roll out one after another");
    for (int i = 0; i < 60 * 6 && find(sub) && find(sub)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] { return true; });
    session.DevForceBossMove("undertow");
    bool zone = false;
    fight(2.5f, [&] {
        for (const auto& k : bosses.Strikes()) zone |= k.look == StrikeLook::Undertow && k.damage <= 0.0f && !k.fired;
        return find(sub) != nullptr;
    });
    Check(zone, "undertow: a current zone warns before the crash");

    const int gold = items.gold;
    session.DevDamageBoss(sd.id, 1.0e6f, false);
    Check(items.Count(ItemId::AbyssalConch) == 1 && items.Count(ItemId::SubBossCore) == 1 &&
              items.Count(ItemId::ElementalShard) == sd.shards && items.gold == gold + sd.gold && bosses.Defeats(sub) == 1,
          "Reefbreaker pays the conch, lesser core, shards and gold once");

    // --- Abyssal Kraken ---
    Vector2 altar;
    if (!bosses.Shrine(world, sd.biome, altar)) { Check(false, "Tidal Altar found"); return; }
    session.DevTeleport(Add(altar, {0.0f, 145.0f}), world);
    player.SetLevel(39);
    Check(session.NearbyShrine(world) == main && !session.OfferSummonItem(world) && items.Count(ItemId::AbyssalConch) == 1,
          "altar rejects level 39 without taking the conch");
    player.SetLevel(40);
    items.Add(ItemId::AbyssalConch, 1);
    Check(session.OfferSummonItem(world) && items.Count(ItemId::AbyssalConch) == 1 && bosses.Engaged() && bosses.MainActive(),
          "blowing the conch at level 40 calls the Kraken");
    Check(!session.OfferSummonItem(world) && items.Count(ItemId::AbyssalConch) == 1, "duplicate offering is rejected");
    if (!find(main)) return;
    const auto mid = session.CaptureSave(world);
    {
        World otherWorld;
        otherWorld.Generate(cfg.world);
        GameSession other;
        other.SetBosses(&defs);
        other.Init(cfg, EquipmentConfig::Defaults(), &db, otherWorld, nullptr);
        std::string error;
        Check(other.RestoreSave(mid, otherWorld, &error) && other.GetPlayer().Items().Count(ItemId::AbyssalConch) == 2 &&
                  other.Bosses().Defeats(sub) == 1 && !other.Bosses().MainActive(),
              "mid-encounter save returns the conch on reload");
    }
    Run(session, world, {}, 3.7f);
    const Boss* k = find(main);
    Check(k && Distance(session.Units().Get(k->unit)->position, k->home) < 2.0f, "the Kraken stays in its pool");
    if (!k) return;
    Check(std::fabs(session.Units().Get(k->unit)->damageTaken - (1.0f - md.armor)) < 0.01f, "under water it takes only 40 %");

    // Tentacle slam: tentacles rise from holes and lie on the sand as targets; three cut = SURFACED.
    session.DevForceBossMove("slam");
    int tentacles = 0, severed = 0;
    bool safeParts = true, surfaced = false;
    float surfacedTaken = 0.0f;
    fight(12.0f, [&] {
        const Boss* b = find(main);
        if (!b) return false;
        int n = 0;
        for (const BossMinion& m : b->minions) {
            if (m.kind != BossMinion::Kind::Tentacle) continue;
            ++n;
            const Unit* q = session.Units().Get(m.unit);
            safeParts = safeParts && q != nullptr && q->kind == UnitKind::BossPart && q->ownerUnit == -1;
        }
        tentacles = std::max(tentacles, n);
        if (n > 0 && b->exposed <= 0.0f && severed < md.severs) {
            const int before = b->nodesBroken;
            session.DevDamageBoss(md.id, 1.0e5f, true);
            const Boss* after = find(main);
            severed += after->exposed > 0.0f ? md.severs - before : after->nodesBroken - before;
        }
        b = find(main);
        if (b->exposed > 0.0f && b->state == BossState::Stagger) {
            surfaced = true;
            surfacedTaken = std::max(surfacedTaken, session.Units().Get(b->unit)->damageTaken);
            if (surfacedTaken > 1.0f) return false;
        }
        if (severed < md.severs && b->state == BossState::Hunt && b->move.empty()) session.DevForceBossMove("slam");
        return true;
    });
    Check(tentacles >= 2 && safeParts, "slam: tentacles rise as their own targets (not a hit on the Kraken)");
    Check(surfaced && surfacedTaken >= md.exposedBonus - 0.01f, "three tentacles severed: SURFACED, x1.6 damage");

    // Phases: whirlpool from phase two, tsunami (always a safe lane) from phase three.
    for (int i = 0; i < 60 * 9 && find(main) && find(main)->exposed > 0.0f; ++i) fight(1.0f / 60.0f, [] { return true; });
    auto hurt = [&](float fraction) {  // take this share of max HP off, whatever its damage multiplier is now
        const Boss* b = find(main);
        const float taken = std::max(0.05f, session.Units().Get(b->unit)->damageTaken);
        session.DevDamageBoss(md.id, md.hp * fraction * (1.0f + md.defense / 100.0f) / taken, false);
    };
    hurt(0.4f);
    bool phase2 = false, phase3 = false, whirl = false, tsunami = false, safeLane = false, forcedW = false, forcedT = false;
    fight(40.0f, [&] {
        const Boss* b = find(main);
        if (!b) return false;
        phase2 |= b->phase == 2;
        phase3 |= b->phase == 3;
        if (phase2 && !forcedW) { session.DevForceBossMove("whirlpool"); forcedW = true; }
        whirl |= b->move == "whirlpool";
        if (whirl && b->phase == 2 && session.Units().Get(b->unit)->hp > md.hp * md.enrageAt)
            hurt(0.32f);
        if (phase3 && !forcedT) { session.DevForceBossMove("tsunami"); forcedT = true; }
        if (b->move == "tsunami") tsunami = true;
        for (const auto& s : bosses.Strikes()) safeLane |= s.look == StrikeLook::Tsunami && s.part == 99;
        return !(phase3 && tsunami && safeLane);
    });
    Check(phase2 && whirl && phase3 && tsunami && safeLane, "phase two adds the whirlpool, phase three the tsunami with a safe lane");

    const int before = items.gold;
    session.DevDamageBoss(md.id, 1.0e7f, false);
    session.DevDamageBoss(md.id, 1.0e7f, false);
    Check(items.Count(ItemId::BossCore) == 1 && items.Count(ItemId::ElementalShard) == sd.shards + md.shards &&
              items.gold == before + md.gold && bosses.Defeats(main) == 1, "the Kraken pays its core, gold and shards exactly once");
}

// Celestial Crystal System (2026-12-13): data, scatter, one roll per crystal and cycle, cleanup on a Biome Shift,
// Save/Load, one reward per kill.
void TestCelestialCrystals(const PetDatabase& db) {
    std::printf("[Celestial Crystal System]\n");
    BossDatabase defs;
    Check(defs.Load(Paths::Data("bosses.json")) && defs.Append(Paths::Data("celestials.json")) && defs.Errors().empty(),
          "celestials.json appends cleanly to the boss table");
    int celestials = 0;
    bool bands = true, elites = true, builds = true;
    for (const BossDef& d : defs.Bosses()) {
        if (d.tier != BossTier::Celestial) continue;
        ++celestials;
        const int lo[3] = {15, 25, 35}, hi[3] = {20, 30, 45};
        const int elo[3] = {300, 800, 2000}, ehi[3] = {500, 1200, 3000};
        const int t = d.crystalTier;
        bands = bands && t >= 0 && t <= 2 && d.levelMin >= lo[t] && d.levelMax <= hi[t] && d.levelMin <= d.levelMax &&
                d.expMin == elo[t] && d.expMax == ehi[t];
        elites = elites && d.Elite() == (t == 2);
        builds = builds && d.build == (t == 0 ? 's' : 'h');
    }
    Check(celestials == 18, "18 Celestials: six biomes x Small / Large / Ancient");
    Check(bands, "levels 15-20 / 25-30 / 35+, EXP 300-500 / 800-1200 / 2000-3000");
    Check(elites && builds, "only Ancient Celestials are Elites; Small ones slender, Large and Ancient massive");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetBosses(&defs);
    session.LoadCelestials(Paths::Data("celestials.json"));
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    const CelestialSystem& cs = session.Celestials();
    const CrystalRules& rules = cs.Rules();
    Check(cs.Enabled() && std::fabs(rules.summonChance - 0.7f) < 0.001f, "crystals on, 70 % summon chance");

    // The scatter: every biome, the biome of its region, away from the camp, clusters of 3-4, mostly Small, Ancient rare.
    const auto& all = cs.Crystals();
    std::array<int, 6> perBiome{};
    std::array<int, 3> perTier{};
    std::map<int, int> clusterSize;
    bool biomeOk = true, campOk = true, landOk = true;
    const BiomeAssignment& layout = world.GetTerrain().Assignment();
    for (const Crystal& c : all) {
        ++perBiome[static_cast<std::size_t>(c.biome)];
        ++perTier[static_cast<std::size_t>(c.tier)];
        if (c.cluster >= 0) ++clusterSize[c.cluster];
        biomeOk = biomeOk && layout[static_cast<std::size_t>(c.region)] == c.biome;
        campOk = campOk && Distance(c.position, world.SpawnPoint()) >= rules.campDistance;
        landOk = landOk && world.GetTerrain().MoveFree(c.position) > 0.0f;
    }
    bool sizes = !clusterSize.empty();
    for (const auto& [id, n] : clusterSize) sizes = sizes && n >= 3 && n <= 4;
    Check(std::all_of(perBiome.begin(), perBiome.end(), [](int n) { return n >= 10; }), "crystals in all six biomes");
    Check(biomeOk && campOk && landOk, "each crystal matches its region's biome, stays clear of the camp, stands on land");
    Check(sizes, "clusters hold 3-4 crystals");
    Check(perTier[0] > 2 * perTier[1] && perTier[2] >= 1 && perTier[2] * 8 < perTier[0], "mostly Small, some Large, Ancient rare");
    std::printf("    crystals: %zu (small %d, large %d, ancient %d, clusters %zu)\n", all.size(), perTier[0], perTier[1], perTier[2],
                clusterSize.size());
    // Spacing between crystals of one region that are not in the same cluster.
    bool spaced = true;
    for (std::size_t i = 0; i < all.size(); ++i) {
        for (std::size_t j = i + 1; j < all.size(); ++j) {
            if (all[i].region != all[j].region || (all[i].cluster >= 0 && all[i].cluster == all[j].cluster)) continue;
            spaced = spaced && Distance(all[i].position, all[j].position) >= rules.spacing * 0.99f;
        }
    }
    Check(spaced, "single crystals and clusters keep their spacing");

    // The roll: walking up makes it glow, then one roll. A failed roll stays failed for the whole cycle.
    auto& player = session.GetPlayer();
    session.DevClearWildlife();
    const Vector2 camp = world.SpawnPoint();
    auto run = [&](float seconds) {
        for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
            player.Heal(1000.0f);
            session.Update(1.0f / 60.0f, {}, world);
            if (session.PlayerDead()) session.Respawn(world);
        }
    };
    session.MutableCelestials().DevForceRoll(0);
    session.DevTeleport({camp.x + 600.0f, camp.y}, world);
    const int lose = session.DevPlaceCrystal({player.Position().x + 110.0f, player.Position().y}, Biome::FrozenTundra, 0);
    run(0.2f);
    const bool glowing = cs.Crystals()[static_cast<std::size_t>(lose)].state == Crystal::State::Charging;
    run(1.0f);
    const bool spent = cs.Crystals()[static_cast<std::size_t>(lose)].state == Crystal::State::Spent;
    session.MutableCelestials().DevForceRoll(1);  // a second chance would now win: there must be none
    session.DevTeleport({camp.x + 1400.0f, camp.y}, world);
    run(0.3f);
    session.DevTeleport({cs.Crystals()[static_cast<std::size_t>(lose)].position.x - 100.0f, camp.y}, world);
    run(1.2f);
    Check(glowing && spent && cs.Crystals()[static_cast<std::size_t>(lose)].state == Crystal::State::Spent &&
              session.Bosses().CelestialCount() == 0,
          "a crystal glows, rolls once; a failed roll is not rolled again this cycle");

    // A winning roll wakes a Celestial of that crystal at a level in its band, out of the player's way.
    session.DevTeleport({camp.x + 600.0f, camp.y + 900.0f}, world);
    const int win = session.DevPlaceCrystal({player.Position().x + 110.0f, player.Position().y}, Biome::InfernoHighlands, 1);
    run(1.0f);
    const Crystal& wc = cs.Crystals()[static_cast<std::size_t>(win)];
    const Boss* cel = wc.boss >= 0 ? &session.Bosses().Bosses()[static_cast<std::size_t>(wc.boss)] : nullptr;
    const BossDef* cd = cel != nullptr ? session.Bosses().DefOf(*cel) : nullptr;
    Check(wc.state == Crystal::State::Awakened && cd != nullptr && cd->id == "celestial_magma_large" && cel->level >= cd->levelMin &&
              cel->level <= cd->levelMax && session.Bosses().CelestialCount() == 1,
          "a winning roll wakes the crystal's own Celestial at a level in its band");
    const Unit* cu = cel != nullptr ? session.Units().Get(cel->unit) : nullptr;
    Check(cu != nullptr && Distance(cu->position, player.Position()) > cu->radius + player.Radius(), "it rises beside its crystal, not on the player");

    // Save / Load: the crystals keep their state and the awake Celestial comes back at its level.
    {
        const nlohmann::json save = session.CaptureSave(world);
        GameSession other;
        other.SetBosses(&defs);
        other.LoadCelestials(Paths::Data("celestials.json"));
        other.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        std::string err;
        const bool restored = other.RestoreSave(save, world, &err);
        const auto a = session.Celestials().Save(), b = other.Celestials().Save();
        bool same = restored && a.size() == b.size();
        for (std::size_t i = 0; same && i < a.size(); ++i) {
            same = a[i].state == b[i].state && a[i].tier == b[i].tier && a[i].biome == b[i].biome &&
                   Distance(a[i].position, b[i].position) < 0.5f && a[i].level == b[i].level;
        }
        Check(same, "Save/Load keeps every crystal and its state: " + err);
        const Crystal& oc = other.Celestials().Crystals()[static_cast<std::size_t>(win)];
        const Boss* ob = oc.boss >= 0 ? &other.Bosses().Bosses()[static_cast<std::size_t>(oc.boss)] : nullptr;
        Check(other.Bosses().CelestialCount() == 1 && ob != nullptr && cel != nullptr && ob->level == cel->level &&
                  other.Celestials().Crystals()[static_cast<std::size_t>(lose)].state == Crystal::State::Spent,
              "after loading, the awake Celestial stands again at its level and the spent crystal stays spent");
    }

    // One reward per kill: EXP and gold once, nothing from hitting the remains.
    run(celestialvfx::kRiseSeconds[1] + 0.2f);  // past its rise (it cannot be hurt while it climbs out)
    const int unit = cel != nullptr ? cel->unit : -1;
    const int gold0 = player.Items().gold, level0 = player.Level(), exp0 = player.Experience();
    session.DevDamageWild(unit, 1.0e7f, true);
    const int gold1 = player.Items().gold, level1 = player.Level(), exp1 = player.Experience();
    session.DevDamageWild(unit, 1.0e7f, true);
    run(2.5f);
    session.DevDamageWild(unit, 1.0e7f, true);
    Check(gold1 > gold0 && (level1 > level0 || exp1 > exp0), "killing a Celestial pays EXP and gold");
    Check(player.Items().gold == gold1 && player.Level() == level1 && player.Experience() == exp1,
          "no second reward from the same Celestial");
    Check(cs.Crystals()[static_cast<std::size_t>(win)].state == Crystal::State::Defeated && session.Bosses().CelestialCount() == 0,
          "its crystal is left broken");

    // The roll is about 70 %: a run of fresh crystals.
    session.MutableCelestials().DevForceRoll(-1);
    int woke = 0, trials = 0;
    for (int i = 0; i < 24; ++i) {
        session.DevTeleport({camp.x - 700.0f, camp.y - 900.0f + 70.0f * static_cast<float>(i % 3)}, world);
        const int k = session.DevPlaceCrystal({player.Position().x + 110.0f, player.Position().y}, static_cast<Biome>(i % 6), 0);
        run(1.0f);
        const Crystal& c = cs.Crystals()[static_cast<std::size_t>(k)];
        ++trials;
        if (c.state != Crystal::State::Awakened) continue;
        ++woke;
        const int id = c.bossUnit;
        run(celestialvfx::kRiseSeconds[0] + 0.2f);
        session.DevDamageWild(id, 1.0e7f, true);
        run(1.8f);
    }
    std::printf("    rolls: %d of %d woke\n", woke, trials);
    Check(woke >= 10 && woke <= 23, "about 70 % of rolls wake a Celestial");

    // Biome Shift: the old cycle's crystals and idle Celestials go, a new scatter follows the new layout.
    session.MutableCelestials().DevForceRoll(1);
    session.DevTeleport({camp.x + 600.0f, camp.y - 900.0f}, world);
    session.DevPlaceCrystal({player.Position().x + 110.0f, player.Position().y}, Biome::GoldenDunes, 0);
    run(1.0f);
    const int awakeBefore = session.Bosses().CelestialCount();
    const auto before = cs.Save();
    session.DevJumpRotation(world, session.RotationIndex() + 1);
    const auto after = cs.Save();
    bool fresh = !after.empty() && cs.Cycle() == session.RotationIndex();
    bool matches = true, moved = after.size() != before.size();
    for (const Crystal& c : cs.Crystals()) {
        fresh = fresh && c.state == Crystal::State::Dormant;
        matches = matches && world.GetTerrain().Assignment()[static_cast<std::size_t>(c.region)] == c.biome;
    }
    for (std::size_t i = 0; !moved && i < after.size(); ++i) moved = Distance(after[i].position, before[i].position) > 1.0f;
    Check(awakeBefore == 1 && session.Bosses().CelestialCount() == 0, "a Biome Shift dissolves the idle Celestials");
    Check(fresh && matches && moved, "a Biome Shift scatters a new set of dormant crystals for the new layout");
    session.DevJumpRotation(world, 0);
}

void TestInfernoBosses(const PetDatabase& db) {
    std::printf("[Inferno Highlands bosses]\n");
    BossDatabase defs;
    Check(defs.Load(Paths::Data("bosses.json")) && defs.Errors().empty(), "bosses.json loads cleanly with the Inferno bosses");
    const int sub = defs.IndexOf("cindermaw"), main = defs.IndexOf("infernal_dragon");
    Check(sub >= 0 && main >= 0, "Inferno Highlands has Cindermaw and the Infernal Dragon");
    if (sub < 0 || main < 0) return;
    const BossDef& sd = defs.Bosses()[static_cast<std::size_t>(sub)];
    const BossDef& md = defs.Bosses()[static_cast<std::size_t>(main)];
    Check(sd.biome == Biome::InfernoHighlands && md.biome == sd.biome && sd.tier == BossTier::Sub && sd.level == 30 &&
              md.tier == BossTier::Main && md.level == 45 && md.artRadius > 1.6f * sd.artRadius && sd.artRadius > 120.0f,
          "Inferno tiers, levels, a huge salamander and a far bigger dragon");
    Check(BossSystem::SummonItem(md) == ItemId::InfernoHeart && GetItemInfo(ItemId::InfernoHeart).name == std::string("Inferno Heart") &&
              md.summonLevel == 40 && std::any_of(sd.drops.begin(), sd.drops.end(), [](const BossDrop& d) { return d.item == ItemId::InfernoHeart; }),
          "Cindermaw drops the Inferno Heart that calls the dragon at level 40");
    bool windups = true, burns = true;
    for (const BossDef* d : {&sd, &md}) {
        for (const BossMove& m : d->moves) {
            windups = windups && m.windup >= 0.6f;
            if (m.damage > 0.0f) burns = burns && m.burn > 0.0f;
        }
    }
    Check(windups && sd.moves.size() >= 6 && md.moves.size() >= 7, "Inferno attacks warn for 0.6 s+");
    Check(burns && std::fabs(md.scaleArmor - 0.35f) < 0.01f && md.exposedBonus >= 1.6f, "every Inferno hit burns; the dragon's scales turn 35 %");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetBosses(&defs);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    auto& player = session.GetPlayer();
    auto& items = player.Items();
    const auto& bosses = session.Bosses();
    auto find = [&](int def) -> const Boss* {
        for (const auto& b : bosses.Bosses()) if (b.def == def) return &b;
        return nullptr;
    };
    bool burned = false;
    auto fight = [&](float seconds, auto&& each) {
        for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
            player.Heal(1000.0f);
            session.Update(1.0f / 60.0f, {}, world);
            burned |= player.Status().Find(StatusType::Burn) != nullptr;
            if (session.PlayerDead()) session.Respawn(world);
            if (!each()) break;
        }
    };
    auto settle = [&](int def) {  // wait until it is hunting again, ready for the next forced move
        for (int i = 0; i < 60 * 10; ++i) {
            const Boss* b = find(def);
            if (!b || b->state == BossState::Hunt) return;
            fight(1.0f / 60.0f, [] { return true; });
        }
    };
    Run(session, world, {}, 0.1f);
    const Boss* sal = find(sub);
    Check(sal && !find(main), "only Cindermaw spawns naturally");
    if (!sal) return;
    const Vector2 lair = sal->home;
    Check(world.GetTerrain().BiomeWeight(lair, sd.biome) > 0.6f, "its lair is in the Inferno Highlands");
    player.SetLevel(30);
    session.DevTeleport(Add(lair, {0.0f, 380.0f}), world);
    Run(session, world, {}, 1.5f);
    Check(find(sub) && find(sub)->engaged, "coming close wakes it out of its magma bed");

    // Magma Charge: a lane warning, a dash that leaves lava, then OVERHEATED (x1.3) at the end.
    settle(sub);
    session.DevForceBossMove("magma_charge");
    bool lane = false, dashed = false, lavaTrail = false, overheated = false;
    fight(6.0f, [&] {
        const Boss* b = find(sub);
        if (!b) return false;
        for (const auto& k : bosses.Strikes()) lane |= k.look == StrikeLook::MagmaLane && k.shape == StrikeShape::Lane && !k.fired;
        dashed |= b->state == BossState::Act && b->move == "magma_charge";
        for (const auto& p : bosses.Patches()) lavaTrail |= dashed && p.look == BossPatch::Look::Lava && p.burn > 0.0f;
        if (b->state == BossState::Stagger && b->move == "magma_charge")
            overheated |= session.Units().Get(b->unit)->damageTaken >= 1.29f;
        return !overheated;
    });
    Check(lane && dashed && lavaTrail && overheated, "magma charge: warned lane, lava left behind, OVERHEATED at the end");

    // Coal Barrage: coals lobbed in arcs, each landing on its own marked circle.
    settle(sub);
    session.DevForceBossMove("coal_barrage");
    std::size_t coals = 0, marks = 0;
    fight(3.0f, [&] {
        std::size_t c = 0, m = 0;
        for (const auto& s : bosses.Shots()) c += s.look == BossShot::Look::Coal ? 1 : 0;
        for (const auto& k : bosses.Strikes()) m += k.look == StrikeLook::CoalImpact && !k.fired && k.burn > 0.0f ? 1 : 0;
        coals = std::max(coals, c);
        marks = std::max(marks, m);
        return true;
    });
    Check(coals >= 9 && marks >= 9, "coal barrage: nine burning coals, every one marked where it lands");

    // Burning Ground: the ground splits under the prey and lava stays.
    settle(sub);
    session.DevForceBossMove("burning_ground");
    std::size_t erupts = 0;
    bool pools = false;
    fight(4.0f, [&] {
        std::size_t n = 0;
        for (const auto& k : bosses.Strikes()) n += k.look == StrikeLook::LavaErupt && !k.fired && k.patch > 0.0f ? 1 : 0;
        erupts = std::max(erupts, n);
        for (const auto& p : bosses.Patches()) pools |= p.look == BossPatch::Look::Lava && p.radius >= 90.0f;
        return true;
    });
    Check(erupts >= 4 && pools, "burning ground: four marked eruptions leave lava pools");

    // Infernal Roar: a blast at its feet, then a ring of heat rolling out.
    settle(sub);
    session.DevForceBossMove("infernal_roar");
    bool blast = false, ring = false;
    fight(3.0f, [&] {
        for (const auto& k : bosses.Strikes()) {
            blast |= k.look == StrikeLook::HeatWave && k.shape == StrikeShape::Circle;
            ring |= k.look == StrikeLook::HeatWave && k.shape == StrikeShape::Ring && k.inner > 0.0f;
        }
        return true;
    });
    Check(blast && ring, "infernal roar: a heat blast and a rolling heat ring");
    Check(burned, "Cindermaw's fire leaves Burn on the player");

    const int gold = items.gold;
    const int embers = items.Count(ItemId::Ember);
    session.DevDamageBoss(sd.id, 1.0e6f, false);
    session.DevDamageBoss(sd.id, 1.0e6f, false);
    Check(items.Count(ItemId::InfernoHeart) == 1 && items.Count(ItemId::SubBossCore) == 1 && items.Count(ItemId::Ember) > embers &&
              items.Count(ItemId::ElementalShard) == sd.shards && items.gold == gold + sd.gold && bosses.Defeats(sub) == 1,
          "Cindermaw pays the Inferno Heart, lesser core, embers, shards and gold once");

    // --- Infernal Dragon ---
    Vector2 altar;
    if (!bosses.Shrine(world, sd.biome, altar)) { Check(false, "Inferno Altar found"); return; }
    session.DevTeleport(Add(altar, {0.0f, 145.0f}), world);
    player.SetLevel(39);
    Check(session.NearbyShrine(world) == main && !session.OfferSummonItem(world) && items.Count(ItemId::InfernoHeart) == 1,
          "altar rejects level 39 without taking the heart");
    player.SetLevel(40);
    items.Add(ItemId::InfernoHeart, 1);
    Check(session.OfferSummonItem(world) && items.Count(ItemId::InfernoHeart) == 1 && bosses.Engaged() && bosses.MainActive(),
          "offering the Inferno Heart at level 40 calls the Infernal Dragon (one heart consumed)");
    Check(!session.OfferSummonItem(world) && items.Count(ItemId::InfernoHeart) == 1, "a second dragon cannot be called");
    if (!find(main)) return;
    const auto mid = session.CaptureSave(world);
    {
        World otherWorld;
        otherWorld.Generate(cfg.world);
        GameSession other;
        other.SetBosses(&defs);
        other.Init(cfg, EquipmentConfig::Defaults(), &db, otherWorld, nullptr);
        std::string error;
        Check(other.RestoreSave(mid, otherWorld, &error) && other.GetPlayer().Items().Count(ItemId::InfernoHeart) == 2 &&
                  other.Bosses().Defeats(sub) == 1 && !other.Bosses().MainActive(),
              "mid-encounter save returns the heart on reload");
    }
    Run(session, world, {}, 3.7f);
    const Boss* dr = find(main);
    if (!dr) return;
    Check(std::fabs(session.Units().Get(dr->unit)->damageTaken - (1.0f - md.scaleArmor)) < 0.01f, "obsidian scales: only 65 % gets through");

    // Infernal Breath: a warned cone, the fire in pulses, then the spent dragon bares its core (x1.6).
    settle(main);
    session.DevForceBossMove("breath");
    bool warnCone = false, exposed = false;
    std::size_t pulses = 0;
    fight(7.0f, [&] {
        const Boss* b = find(main);
        if (!b) return false;
        std::size_t n = 0;
        for (const auto& k : bosses.Strikes()) {
            warnCone |= k.look == StrikeLook::FireBreath && k.damage <= 0.0f && k.part == 1 && !k.fired;
            n += k.look == StrikeLook::FireBreath && k.quiet && k.damage > 0.0f ? 1 : 0;
        }
        pulses = std::max(pulses, n);
        if (b->state == BossState::Stagger && b->exposed > 0.0f)
            exposed |= session.Units().Get(b->unit)->damageTaken >= md.exposedBonus - 0.01f;
        return !exposed;
    });
    Check(warnCone && pulses >= 6, "breath: one warning cone, then the fire in pulses");
    Check(exposed, "after the breath the core is exposed: x1.6 damage");

    // Lava Dominion: two opposite quarters flood with lava that stays for a while.
    settle(main);
    session.DevForceBossMove("dominion");
    std::size_t quarters = 0, floods = 0;
    float longest = 0.0f;
    fight(4.5f, [&] {
        std::size_t q = 0, f = 0;
        for (const auto& k : bosses.Strikes()) {
            q += k.look == StrikeLook::LavaFlood && k.shape == StrikeShape::Cone && !k.fired ? 1 : 0;
            f += k.look == StrikeLook::LavaFlood && k.shape == StrikeShape::Circle && k.patch > 0.0f && !k.fired ? 1 : 0;
        }
        quarters = std::max(quarters, q);
        floods = std::max(floods, f);
        for (const auto& p : bosses.Patches()) if (p.look == BossPatch::Look::Lava) longest = std::max(longest, p.life);
        return true;
    });
    Check(quarters == 2 && floods >= 10 && longest >= 6.0f, "lava dominion: two opposite quarters warned, flooded with lasting lava");

    // Phases: meteors and wrath work from the start; phase three brings the Cataclysm flight.
    settle(main);
    session.DevForceBossMove("meteors");
    std::size_t meteors = 0;
    fight(3.0f, [&] {
        std::size_t n = 0;
        for (const auto& s : bosses.Shots()) n += s.look == BossShot::Look::Meteor ? 1 : 0;
        meteors = std::max(meteors, n);
        return true;
    });
    Check(meteors >= 7, "meteor fall: meteors out of the sky on marked spots");
    settle(main);
    session.DevForceBossMove("wrath");
    bool tail = false, gust = false;
    fight(3.0f, [&] {
        for (const auto& k : bosses.Strikes()) {
            tail |= k.look == StrikeLook::TailSweep;
            gust |= k.look == StrikeLook::WingGust;
        }
        return true;
    });
    Check(tail && gust, "dragon's wrath: tail sweep behind, wing gust in front");

    auto hurt = [&](float fraction) {  // take this share of max HP off, whatever its damage multiplier is now
        const Boss* b = find(main);
        const float taken = std::max(0.05f, session.Units().Get(b->unit)->damageTaken);
        session.DevDamageBoss(md.id, md.hp * fraction * (1.0f + md.defense / 100.0f) / taken, false);
    };
    settle(main);
    hurt(0.4f);
    bool phase2 = false, phase3 = false, forced = false, flew = false, crash = false, landedOpen = false;
    fight(40.0f, [&] {
        const Boss* b = find(main);
        if (!b) return false;
        phase2 |= b->phase == 2;
        phase3 |= b->phase == 3;
        if (phase2 && !phase3 && b->state == BossState::Hunt && session.Units().Get(b->unit)->hp > md.hp * md.enrageAt) hurt(0.3f);
        if (phase3 && !forced && b->state == BossState::Hunt) {
            session.DevForceBossMove("cataclysm");
            forced = true;
        }
        if (b->move == "cataclysm") {
            flew |= b->airborne && std::fabs(session.Units().Get(b->unit)->damageTaken - md.airborneTaken) < 0.01f;
            for (const auto& k : bosses.Strikes()) crash |= k.look == StrikeLook::SkyCrash;
            landedOpen |= flew && crash && b->state == BossState::Stagger && b->exposed > 0.0f && !b->airborne;
        }
        return !landedOpen;
    });
    Check(phase2 && phase3, "the dragon passes into phase two and three");
    Check(flew && crash && landedOpen, "cataclysm: flies high (hard to hit), dives with a marked crash, lands with its core open");

    const int before = items.gold;
    session.DevDamageBoss(md.id, 1.0e7f, false);
    session.DevDamageBoss(md.id, 1.0e7f, false);
    Check(items.Count(ItemId::BossCore) == 1 && items.Count(ItemId::ElementalShard) == sd.shards + md.shards &&
              items.gold == before + md.gold && bosses.Defeats(main) == 1, "the dragon pays its core, gold and shards exactly once");
}

void TestShadowBosses(const PetDatabase& db) {
    std::printf("[shadow bosses]\n");
    BossDatabase bdb;
    Check(bdb.Load(Paths::Data("bosses.json")) && bdb.Errors().empty(), "bosses.json loads cleanly with the Shadow Woods bosses");
    const int dusk = bdb.IndexOf("duskweaver"), king = bdb.IndexOf("mycelium_king");
    Check(dusk >= 0 && king >= 0, "Shadow Woods has Duskweaver and the Mycelium King");
    if (dusk < 0 || king < 0) return;
    const BossDef& wd = bdb.Bosses()[static_cast<std::size_t>(dusk)];
    const BossDef& kd = bdb.Bosses()[static_cast<std::size_t>(king)];
    Check(wd.biome == Biome::ShadowWoods && kd.biome == Biome::ShadowWoods && wd.tier == BossTier::Sub && wd.level == 30 &&
              kd.tier == BossTier::Main && kd.level == 45 && kd.artRadius > wd.artRadius * 1.4f,
          "Shadow tiers, levels, and the King is far bigger");
    Check(BossSystem::SummonItem(kd) == ItemId::DuskSpore && GetItemInfo(ItemId::DuskSpore).name == std::string("Dusk Spore") &&
              std::any_of(wd.drops.begin(), wd.drops.end(), [](const BossDrop& d) { return d.item == ItemId::DuskSpore; }),
          "Duskweaver drops the Dusk Spore that wakes the King");
    bool windups = true;
    for (const BossDef* d : {&wd, &kd})
        for (const BossMove& m : d->moves) windups = windups && (m.id == "gloom" || m.id == "cloud" || m.windup >= 0.55f);
    Check(windups && wd.moves.size() >= 4 && kd.moves.size() >= 6 && kd.nodes == 3 && kd.nodeRing > 0.0f,
          "Shadow attacks are telegraphed for at least 0.55 s; the King has three spore nests");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    cfg.world.rotation.enabled = true;
    World world;
    world.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();
    GameSession session;
    session.SetBosses(&bdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "snowy_owl");
    const BossSystem& bosses = session.Bosses();
    auto find = [&](int def) -> const Boss* {
        for (const Boss& b : bosses.Bosses())
            if (b.def == def) return &b;
        return nullptr;
    };
    auto count = [&](ItemId id) { return session.GetPlayer().Items().Count(id); };
    auto fight = [&](float seconds, auto&& each) {
        for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
            session.GetPlayer().Heal(1000.0f);
            session.Update(1.0f / 60.0f, {}, world);
            if (session.PlayerDead()) session.Respawn(world);
            each();
        }
    };
    std::vector<std::string> seen;
    auto saw = [&](const char* m) { return std::find(seen.begin(), seen.end(), m) != seen.end(); };

    // --- Duskweaver ---
    Run(session, world, {}, 1.0f);
    Check(find(dusk) != nullptr && find(king) == nullptr, "Duskweaver prowls the Shadow Woods; the King sleeps until called");
    if (find(dusk) == nullptr) return;
    const Unit* u = session.Units().Get(find(dusk)->unit);
    Check(t.BiomeWeight(u->position, Biome::ShadowWoods) > 0.5f, "its lair is in the Shadow Woods");
    session.GetPlayer().SetLevel(30);
    session.DevTeleport(Add(u->position, {430.0f, 0.0f}), world);
    Run(session, world, {}, 0.5f);
    Check(find(dusk) != nullptr && find(dusk)->engaged, "coming close starts the fight");

    // Shadow step: it sinks into a dark spot, moves unseen and bursts out next to its prey.
    for (int i = 0; i < 60 * 6 && find(dusk) != nullptr && find(dusk)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
    session.DevForceBossMove("step");
    bool sank = false, sawRise = false;
    float hiddenTaken = 1.0f;
    std::size_t glooms = 0;
    fight(5.0f, [&] {
        const Boss* b = find(dusk);
        if (b == nullptr) return;
        if (!b->move.empty()) seen.push_back(b->move);
        if (b->burrowed) {
            sank = true;
            hiddenTaken = std::min(hiddenTaken, session.Units().Get(b->unit)->damageTaken);
        }
        std::size_t g = 0;
        for (const BossPatch& p : bosses.Patches()) g += p.look == BossPatch::Look::Gloom ? 1 : 0;
        glooms = std::max(glooms, g);
        for (const BossStrike& s : bosses.Strikes()) sawRise = sawRise || (s.look == StrikeLook::ShadowRise && s.delayTotal >= 0.5f);
    });
    Check(sank && hiddenTaken <= wd.airborneTaken + 0.01f, "in the shadows it is out of reach (a fifth of the damage)");
    Check(glooms >= 2 && sawRise, "it leaves a dark spot behind, opens one by its prey and a ring warns where it rises");
    Check(find(dusk) != nullptr && !find(dusk)->burrowed, "it is back out of the shadows afterwards");

    auto waitHunt = [&](int def) {
        for (int i = 0; i < 60 * 6 && find(def) != nullptr && find(def)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
    };
    // Web: a fan of lanes, silk globs that root what they hit.
    waitHunt(dusk);
    session.DevForceBossMove("web");
    std::size_t lanes = 0;
    bool webShot = false, rooted = false;
    fight(3.0f, [&] {
        const Boss* b = find(dusk);
        if (b != nullptr && !b->move.empty()) seen.push_back(b->move);
        std::size_t l = 0;
        for (const BossStrike& s : bosses.Strikes()) l += s.look == StrikeLook::WebLine && !s.fired ? 1 : 0;
        lanes = std::max(lanes, l);
        for (const BossShot& s : bosses.Shots()) webShot = webShot || s.look == BossShot::Look::Web;
        rooted = rooted || session.GetPlayer().Status().Has(StatusType::Root);
    });
    Check(lanes >= 5 && webShot && rooted, "web: five lanes warn first, the silk roots the player");

    waitHunt(dusk);
    session.DevForceBossMove("rend");
    int rends = 0;
    fight(2.5f, [&] {
        const Boss* b = find(dusk);
        if (b != nullptr && !b->move.empty()) seen.push_back(b->move);
        int r = 0;
        for (const BossStrike& s : bosses.Strikes()) r += s.look == StrikeLook::Rend ? 1 : 0;
        rends = std::max(rends, r);
    });
    Check(rends >= 2, "rend: two claw swipes, left then right");

    // Shadow split: shades circle the prey with it; a hit on the real one reveals it.
    for (int i = 0; i < 60 * 12 && find(dusk) != nullptr && find(dusk)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
    // Fire and poison eating it never give the real one away (owner 2026-12-25): the split washes them off, and
    // nothing but a direct hit finds it.
    auto burnIt = [&](const Boss& b) {
        UnitSystem& units = const_cast<UnitSystem&>(session.Units());
        units.ApplyStatus(b.unit, StatusType::Burn, 8.0f, 20.0f);
        units.ApplyStatus(b.unit, StatusType::Poison, 8.0f, 20.0f, 0.0f, 5);
        units.ApplyStatus(b.unit, StatusType::Inferno, 8.0f, 60.0f);
    };
    auto dirty = [&](const Boss& b) {
        const StatusEffects& st = session.Units().Get(b.unit)->status;
        return st.Has(StatusType::Burn) || st.Has(StatusType::Poison) || st.Has(StatusType::Inferno);
    };
    if (find(dusk) != nullptr) burnIt(*find(dusk));
    const bool wasBurning = find(dusk) != nullptr && dirty(*find(dusk));
    session.DevForceBossMove("split");
    int hiddenFrames = 0;
    bool clean = true;
    float hiddenHp = 0.0f, lostHidden = 0.0f;
    int shades = 0;
    bool shadesSafe = true, hit = false, revealed = false, shadesGone = false;
    float revealFor = 0.0f, revealTaken = 0.0f;
    fight(6.0f, [&] {
        const Boss* b = find(dusk);
        if (b == nullptr) return;
        if (!b->move.empty()) seen.push_back(b->move);
        int n = 0;
        for (const BossMinion& m : b->minions) {
            if (m.kind != BossMinion::Kind::Shade) continue;
            ++n;
            const Unit* q = session.Units().Get(m.unit);
            shadesSafe = shadesSafe && q != nullptr && q->kind == UnitKind::BossPart && q->ownerUnit == -1;
        }
        shades = std::max(shades, n);
        if (n >= 2 && !hit && b->state == BossState::Act && b->move == "split") {
            const Unit* body = session.Units().Get(b->unit);
            if (hiddenFrames == 0) hiddenHp = body->hp;
            clean = clean && !dirty(*b);
            lostHidden = std::max(lostHidden, hiddenHp - body->hp);
            if (hiddenFrames % 10 == 0) {
                burnIt(*b);
                GroundZone lava;
                lava.element = Element::Fire;
                lava.position = body->position;
                lava.radius = 200.0f;
                lava.duration = lava.remaining = 0.5f;
                lava.tickInterval = 0.05f;
                lava.tick.damage = 40.0f;
                const_cast<CombatSystem&>(session.Combat()).AddZone(lava);
            }
            if (++hiddenFrames < 45) return;
            session.DevDamageBoss("duskweaver", 100.0f, false);
            hit = true;
        }
        if (b->state == BossState::Stagger && b->move == "split") {
            if (!revealed) shadesGone = b->minions.empty();
            revealed = true;
            revealFor += 1.0f / 60.0f;
            revealTaken = std::max(revealTaken, session.Units().Get(b->unit)->damageTaken);
        }
    });
    Check(shades >= wd.moves[3].count && shadesSafe, "split: shades appear, and a hit on a shade is not a hit on Duskweaver");
    Check(wasBurning && clean && lostHidden <= 0.0f && hiddenFrames >= 45,
          "split: burning and poison are washed off and neither they nor fire on the ground find the real one (" + std::to_string(hiddenFrames) + " frames, " +
              std::to_string(wasBurning) + std::to_string(clean) + ", " + std::to_string(lostHidden) + ")");
    Check(revealed && shadesGone && revealFor >= 2.0f && revealTaken >= 1.3f, "hitting the real one: shades vanish, REVEALED for 2 s+ at x1.3");
    Check(saw("step") && saw("web") && saw("rend") && saw("split"), "step, web, rend and split all run");

    // Enraged: one more shade.
    for (int i = 0; i < 60 * 4 && find(dusk) != nullptr && find(dusk)->state == BossState::Stagger; ++i) fight(1.0f / 60.0f, [] {});
    session.DevDamageBoss("duskweaver", wd.hp * 0.7f * (1.0f + wd.defense / 100.0f), false);
    u = session.Units().Get(find(dusk)->unit);
    session.DevTeleport(Add(u->position, {380.0f, 0.0f}), world);
    fight(1.5f, [] {});
    Check(find(dusk) != nullptr && find(dusk)->enraged, "below 40 % Duskweaver is enraged");
    for (int i = 0; i < 60 * 4 && find(dusk) != nullptr && find(dusk)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
    session.DevForceBossMove("split");
    int rageShades = 0;
    fight(3.0f, [&] {
        const Boss* b = find(dusk);
        if (b != nullptr) rageShades = std::max(rageShades, static_cast<int>(b->minions.size()));
    });
    Check(rageShades == wd.moves[3].count + 1, "enraged it splits into one more shade");
    const int gold = session.GetPlayer().Items().gold;
    session.DevDamageBoss("duskweaver", 1.0e6f, false);
    Check(count(ItemId::DuskSpore) == 1 && session.GetPlayer().Items().gold == gold + wd.gold && bosses.Defeats(dusk) == 1,
          "defeat: Dusk Spore and Gold");
    Run(session, world, {}, 3.0f);

    // --- Mycelium King ---
    Vector2 ring{0.0f, 0.0f};
    Check(bosses.Shrine(world, Biome::ShadowWoods, ring) && t.BiomeWeight(ring, Biome::ShadowWoods) > 0.5f, "the Fungal Ring grows in the Shadow Woods");
    session.DevTeleport(Add(ring, {0.0f, 150.0f}), world);
    Check(session.NearbyShrine(world) == king, "the Fungal Ring is in reach");
    session.GetPlayer().Items().Remove(ItemId::DuskSpore, 1);
    session.GetPlayer().Items().Add(ItemId::RimeCrystal, 1);
    Check(!session.OfferSummonItem(world) && find(king) == nullptr && count(ItemId::RimeCrystal) == 1, "a Rime Crystal does not wake the King");
    session.GetPlayer().Items().Add(ItemId::DuskSpore, 2);
    Check(session.OfferSummonItem(world) && find(king) != nullptr && count(ItemId::DuskSpore) == 1, "one Dusk Spore wakes the Mycelium King");
    Run(session, world, {}, 0.1f);
    const Boss* kb = find(king);
    Check(kb->state == BossState::Emerge && kb->nodes.size() == 3, "it rises out of the ring, three spore nests round the arena");
    {
        bool placed = true, sealed = true;
        for (int id : kb->nodes) {
            const Unit* n = session.Units().Get(id);
            placed = placed && n != nullptr && std::fabs(Distance(n->position, kb->home) - bosses.ArenaRadius() * kd.nodeRing) < 140.0f;
            sealed = sealed && n != nullptr && n->damageTaken == 0.0f;
        }
        Check(placed && sealed, "the nests stand on a ring inside the arena and cannot be hurt while it rises");
    }
    {
        const nlohmann::json mid = session.CaptureSave(world);
        World world2;
        world2.Generate(cfg.world);
        GameSession other;
        other.SetBosses(&bdb);
        other.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
        std::string error;
        Check(other.RestoreSave(mid, world2, &error) && other.GetPlayer().Items().Count(ItemId::DuskSpore) == 2 &&
                  other.Bosses().Defeats(dusk) == 1,
              "save during the fight: the Dusk Spore is given back " + error);
    }
    Run(session, world, {}, 3.6f);
    Check(find(king)->state != BossState::Emerge, "it roars and the fight starts");
    session.DevTeleport(Add(ring, {0.0f, 480.0f}), world);
    auto dealt = [&](float raw) {
        const float before = session.Units().Get(find(king)->unit)->hp;
        session.DevDamageBoss("mycelium_king", raw, false);
        return before - session.Units().Get(find(king)->unit)->hp;
    };
    {
        // A Shop weapon reaches the nests, the sporelings and the shades like any other enemy.
        const int nest = find(king)->nodes[0];
        const Vector2 at = session.Units().Get(nest)->position;
        session.DevGiveWeapon(WeaponKind::Greatsword, true);
        const float full = session.Units().Get(nest)->hp;
        GameSession::FrameInput swing;
        swing.aimWorld = at;
        for (int i = 0; i < 60 * 3 && session.Units().Get(nest) != nullptr && session.Units().Get(nest)->hp >= full; ++i) {
            session.GetPlayer().Heal(1000.0f);
            session.DevTeleport(Add(at, Scale(Normalize(Sub(at, ring)), 95.0f)), world);
            swing.useHeld = swing.usePressed = i % 40 == 0;
            session.Update(1.0f / 60.0f, swing, world);
        }
        Check(session.Units().Get(nest) == nullptr || session.Units().Get(nest)->hp < full, "a Shop weapon cuts a spore nest");
        session.DevTeleport(Add(ring, {0.0f, 480.0f}), world);
    }
    const float plain = 500.0f * 100.0f / (100.0f + kd.defense);
    Check(std::fabs(dealt(500.0f) - plain * (1.0f - kd.armor)) < 1.0f, "while the nests stand the King shrugs most damage off");
    session.DevDamageBoss("mycelium_king", 1.0e6f, true);
    Run(session, world, {}, 0.1f);
    Check(find(king)->exposed > 0.0f && find(king)->state == BossState::Stagger, "every nest broken: the King wilts, gills exposed");
    Check(std::fabs(dealt(500.0f) - plain * kd.exposedBonus) < 1.0f, "exposed gills: bonus damage");
    fight(kd.exposedSeconds + 1.5f, [] {});
    {
        const Boss* b = find(king);
        int alive = 0;
        for (int id : b->nodes) {
            const Unit* n = session.Units().Get(id);
            alive += n != nullptr && n->alive ? 1 : 0;
        }
        Check(b->exposed <= 0.0f && b->state != BossState::Stagger && alive == 3, "it recovers and three new nests sprout");
    }
    // Owner's bug (2026-12-05): breaking the last nest while the King slid underground (Shift) left it stuck below,
    // stunned, and no hit reached its HP. It must surface, wilt and take the bonus damage.
    for (int i = 0; i < 60 * 8 && find(king) != nullptr && find(king)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
    session.DevForceBossMove("shift");
    {
        bool under = false;
        for (int i = 0; i < 60 * 4 && !under; ++i) {
            fight(1.0f / 60.0f, [] {});
            under = find(king) != nullptr && find(king)->burrowed;
        }
        Check(under, "shift: the King slides underground");
        session.DevDamageBoss("mycelium_king", 1.0e6f, true);
        Run(session, world, {}, 0.1f);
        const Boss* b = find(king);
        Check(b != nullptr && !b->burrowed && !b->airborne && b->state == BossState::Stagger && b->exposed > 0.0f,
              "last nest broken mid-Shift: the King surfaces and wilts");
        Check(std::fabs(dealt(500.0f) - plain * kd.exposedBonus) < 1.0f, "... and hits reach its HP with the bonus");
        fight(kd.exposedSeconds + 1.5f, [] {});
    }
    // Every move, phases.
    for (int i = 0; i < 60 * 8 && find(king) != nullptr && find(king)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
    session.DevDamageBoss("mycelium_king", kd.hp * 0.38f * (1.0f + kd.defense / 100.0f) / (1.0f - kd.armor), false);
    for (int i = 0; i < 60 * 3 && find(king) != nullptr && find(king)->phase < 2; ++i) fight(1.0f / 60.0f, [] {});
    Check(find(king)->phase == 2, "phase 2 below 66 %");
    seen.clear();
    bool sawPods = false, sawCloud = false, sawRing = false, sawVein = false, sawSprout = false, kingSank = false;
    bool sporelings = false, sporelingBurst = false;
    std::size_t spores = 0;
    for (const char* move : {"lash", "spores", "ring", "shift", "swarm", "spiral"}) {
        if (move == std::string("spiral")) {  // phase 3 first
            for (int i = 0; i < 60 * 8 && find(king) != nullptr && find(king)->state != BossState::Hunt; ++i) fight(1.0f / 60.0f, [] {});
            session.DevDamageBoss("mycelium_king", kd.hp * 0.36f * (1.0f + kd.defense / 100.0f) / (1.0f - kd.armor), false);
            for (int i = 0; i < 60 * 3 && find(king) != nullptr && find(king)->phase < 3; ++i) fight(1.0f / 60.0f, [] {});
        }
        session.DevTeleport(Add(ring, {0.0f, 480.0f}), world);  // knock-backs must not carry the player out of the arena
        session.DevForceBossMove(move);
        fight(move == std::string("swarm") ? 9.0f : 4.5f, [&] {
            const Boss* b = find(king);
            if (b == nullptr) return;
            if (!b->move.empty()) seen.push_back(b->move);
            kingSank = kingSank || b->burrowed;
            for (const BossMinion& m : b->minions) sporelings = sporelings || m.kind == BossMinion::Kind::Sporeling;
            for (const BossStrike& s : bosses.Strikes()) {
                sawRing = sawRing || (s.look == StrikeLook::FungalRing && s.delayTotal >= 0.5f);
                sawVein = sawVein || s.look == StrikeLook::Vein;
                sawSprout = sawSprout || (s.look == StrikeLook::Sprout && s.delayTotal >= 0.5f);
                sporelingBurst = sporelingBurst || (s.look == StrikeLook::SporePop && s.minion >= 0);
            }
            std::size_t n = 0;
            for (const BossShot& s : bosses.Shots()) {
                sawPods = sawPods || s.look == BossShot::Look::SporePod;
                n += s.look == BossShot::Look::Spore ? 1 : 0;
            }
            spores = std::max(spores, n);
            for (const BossPatch& p : bosses.Patches()) sawCloud = sawCloud || p.look == BossPatch::Look::Spores;
        });
        if (find(king) == nullptr) break;
    }
    Check(find(king) != nullptr && saw("lash") && saw("spores") && saw("ring") && saw("shift") && saw("swarm") && saw("spiral"),
          "lash, spores, ring, shift, swarm and spiral all run");
    Check(sawPods && sawCloud && sawRing, "spore pods and the fungal ring are telegraphed and leave toxic clouds");
    Check(kingSank && sawVein && sawSprout, "shift: it sinks, a vein of light runs to a nest and it bursts out there");
    Check(sporelings && sporelingBurst, "swarm: sporelings waddle out of the nests and burst");
    Check(spores >= 20, "spiral: arms of spores whirl out");
    Check(find(king) != nullptr && find(king)->phase == 3, "phase 3 below 33 %");
    // Toxic spores hurt the player standing in them.
    for (const BossPatch& p : bosses.Patches()) {
        if (p.look != BossPatch::Look::Spores) continue;
        session.GetPlayer().Heal(1000.0f);
        session.DevTeleport(p.position, world);
        const float hp = session.GetPlayer().Hp();
        Run(session, world, {}, 1.0f);
        Check(session.GetPlayer().Hp() < hp, "standing in the spore cloud hurts");
        break;
    }
    // Leaving the arena: it sinks back into the ring.
    session.DevTeleport(Add(ring, {0.0f, 1500.0f}), world);
    Run(session, world, {}, 10.0f);
    Check(find(king) == nullptr && !bosses.Engaged(), "leaving the arena: the King leaves too");
    session.DevTeleport(Add(ring, {0.0f, 200.0f}), world);
    const int cores = count(ItemId::BossCore);
    if (count(ItemId::DuskSpore) == 0) session.GetPlayer().Items().Add(ItemId::DuskSpore, 1);
    Check(session.OfferSummonItem(world), "called again");
    fight(4.0f, [] {});
    session.DevDamageBoss("mycelium_king", 1.0e6f, false);
    Check(count(ItemId::BossCore) == cores + 1 && bosses.Defeats(king) == 1, "defeat: one Boss Core");
    Run(session, world, {}, 5.0f);
    Check(find(king) == nullptr && session.NearbyShrine(world) == king, "the Fungal Ring can be used again");
}

// Boss buff round (2026-12-05): afflictions per biome, sea bosses with regeneration, water gear, Serpent Fang,
// the Colossus' Amber Armor and the new moves.
void TestBossBuffs(const PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[boss buffs: afflictions, sea bosses, water gear]\n");
    BossDatabase defs;
    Check(defs.Load(Paths::Data("bosses.json")) && defs.Errors().empty(), "bosses.json loads with the buff fields");
    auto def = [&](const char* id) -> const BossDef* {
        const int i = defs.IndexOf(id);
        return i >= 0 ? &defs.Bosses()[static_cast<std::size_t>(i)] : nullptr;
    };
    auto movesWith = [&](const char* id, auto field) {
        int n = 0;
        if (const BossDef* d = def(id))
            for (const BossMove& m : d->moves) n += field(m) > 0.0f ? 1 : 0;
        return n;
    };
    auto hasMove = [&](const char* id, const char* move) { return def(id) != nullptr && def(id)->Move(move) != nullptr; };
    auto bind = [](const BossMove& m) { return m.bind; };
    auto poison = [](const BossMove& m) { return m.poison; };
    auto stun = [](const BossMove& m) { return m.stun; };
    auto frost = [](const BossMove& m) { return static_cast<float>(m.frost); };
    Check(movesWith("ancient_treant", bind) >= 5 && movesWith("brambleback", bind) == 0, "Ancient Treant: its blows bind with vines (Brambleback unchanged)");
    Check(movesWith("duskweaver", poison) >= 4 && movesWith("mycelium_king", poison) >= 6 && hasMove("duskweaver", "venom") &&
              hasMove("mycelium_king", "rot"),
          "Shadow Woods: venomous moves, new Venom Spit and Rot Bloom");
    Check(movesWith("sandscar_scorpion", stun) >= 4 && movesWith("thorn_colossus", stun) >= 5 && hasMove("sandscar_scorpion", "sting") &&
              hasMove("thorn_colossus", "rush") && hasMove("thorn_colossus", "leap") && def("thorn_colossus")->enrageShield > 0.05f,
          "Golden Dunes: stunning moves, Sting, Rush, Leap and the Amber Armor");
    Check(movesWith("rimefang", frost) >= 4 && movesWith("frostwing_dragon", frost) >= 6, "Frozen Tundra: frost stacks on most moves");
    Check(def("reefbreaker")->aquatic && def("abyssal_kraken")->aquatic && def("reefbreaker")->regen > 0.0f && def("abyssal_kraken")->regen > 0.0f &&
              hasMove("reefbreaker", "spouts"),
          "Azure Coast: both live at sea and heal over time; Reefbreaker has Spouts");
    bool warned = true;
    for (const char* id : {"duskweaver", "mycelium_king", "sandscar_scorpion", "thorn_colossus", "reefbreaker"})
        for (const char* mv : {"venom", "rot", "sting", "rush", "leap", "spouts"})
            if (const BossDef* d = def(id); d != nullptr && d->Move(mv) != nullptr) warned = warned && d->Move(mv)->windup >= 0.6f;
    Check(warned, "every new move warns for 0.6 s or more");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();
    // --- Sea sites ---
    const Vector2 site = t.BossSite(kCoastRegion), lair = t.SeaLair();
    Check(t.HasBossSite(kCoastRegion) && t.HasSeaLair() && t.LiquidAt(site) == Terrain::Liquid::Sea && t.LiquidAt(lair) == Terrain::Liquid::Sea &&
              t.SeaFree(site) > 600.0f && t.SeaFree(lair) > 600.0f && Distance(site, lair) >= 2600.0f,
          "the Kraken's altar and Reefbreaker's lair are out in open sea, far apart");
    Check(t.Free(site) < 0.0f && t.WalkerFree(site) > 0.0f, "open sea blocks walking, but not DuckFeed Boots");

    auto fresh = [&](GameSession& s) {
        s.SetBosses(&defs);
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        s.StartNewRun(world, "otter");
    };
    // --- Swimming, ice and drowning (owner, 2026-12-05) ---
    {
        Vector2 river{}, ice{}, shallowSea{};
        bool hasRiver = false, hasIce = false, hasShallow = false;
        for (int y = 2; y < t.Rows() - 2; y += 2) {
            for (int x = 2; x < t.Columns() - 2; x += 2) {
                const Vector2 q{static_cast<float>(x) * t.CellSize(), static_cast<float>(y) * t.CellSize()};
                const float depth = t.Water(q);
                if (depth < 90.0f || t.Edge(q) < 400.0f) continue;
                const Terrain::Liquid l = t.LiquidAt(q);
                if (!hasRiver && l == Terrain::Liquid::Water && t.Free(q) < -20.0f) { river = q; hasRiver = true; }
                if (!hasIce && l == Terrain::Liquid::Ice && depth > 150.0f) { ice = q; hasIce = true; }
                if (!hasShallow && l == Terrain::Liquid::Sea && depth < 250.0f && t.Free(q) < -20.0f) { shallowSea = q; hasShallow = true; }
            }
        }
        Check(hasRiver && hasIce && hasShallow, "test spots: inland deep water, a frozen lake, mid-depth sea");
        const GameSession::Footing fr = GameSession::FootingAt(world, river, false, false);
        Check(fr.swimming && std::fabs(fr.speed - 0.2f) < 0.001f && !fr.deep, "rivers / lakes: swimming at 20 % speed (-80 %)");
        Check(GameSession::FootingAt(world, river, true, false).speed == 1.0f && GameSession::FootingAt(world, river, false, true).speed == 1.0f,
              "DuckFeed Boots / Pet Float walk at full speed; the Otter swims at full speed");
        Check(GameSession::FootingAt(world, world.SpawnPoint(), false, false).speed == 1.0f, "dry ground: full speed");
        const GameSession::Footing fi = GameSession::FootingAt(world, ice, false, false);
        Check(fi.ice && !fi.swimming && fi.speed == 1.0f && fi.traction < 0.2f && t.WalkerFree(ice) > 0.0f,
              "frozen water: walkable ice, full speed but slippery (traction 0.1)");
        {
            Vector2 onIce = ice;
            CollisionSystem cs;
            cs.ResolveCircle(world, onIce, 30.0f, 4, CollisionSystem::Mode::Ground);
            Check(t.Free(ice) < 0.0f && t.MoveFree(ice) > 30.0f && Distance(onIce, ice) < 1.0f && t.MoveFree(river) < 0.0f,
                  "animals and bosses walk on frozen water (not on open water)");
        }
        const GameSession::Footing fs = GameSession::FootingAt(world, shallowSea, false, false);
        Check(fs.swimming && !fs.deep, "the near sea can be swum without running out of air");
        Check(t.DeepSea(site) && GameSession::FootingAt(world, site, false, false).deep && !GameSession::FootingAt(world, site, true, false).deep &&
                  !GameSession::FootingAt(world, site, false, true).deep,
              "the opaque deep sea takes the air (not with DuckFeed Boots / Pet Float, not for the Otter)");

        GameSession s;
        s.SetBosses(&defs);
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        s.StartNewRun(world, "red_fox");
        Player& p = s.GetPlayer();
        GameSession::FrameInput go, idle;
        go.move = {1.0f, 0.0f};
        auto travel = [&](Vector2 from) {
            s.DevTeleport(from, world);
            Run(s, world, idle, 0.3f);
            const Vector2 a = p.Position();
            Run(s, world, go, 0.5f);
            return Distance(a, p.Position());
        };
        const float dry = travel(world.SpawnPoint());
        const float wet = travel(river);
        Check(p.Swimming() && wet < dry * 0.3f && wet > dry * 0.1f,
              "the player swims across a river at about 20 % speed (" + std::to_string(static_cast<int>(wet)) + " vs " +
                  std::to_string(static_cast<int>(dry)) + ")");
        // Ice: let go after a run and the explorer keeps sliding.
        s.DevTeleport(world.SpawnPoint(), world);
        Run(s, world, go, 0.5f);
        const float vDry = Length(p.Velocity());
        Run(s, world, idle, 0.3f);
        const float stopDry = Length(p.Velocity());
        s.DevTeleport(ice, world);
        Run(s, world, go, 0.5f);
        const float vIce = Length(p.Velocity());
        Run(s, world, idle, 0.3f);
        const float stopIce = Length(p.Velocity());
        Check(stopDry < vDry * 0.05f && stopIce > vIce * 0.4f, "on ice the player slides on after letting go");
        // Drowning: 10 s of air, then HP drains; the bubbles come back on shore.
        s.DevTeleport(site, world);
        const float hp0 = p.Hp();
        Run(s, world, idle, 9.0f);
        Check(s.InDeepWater() && p.Hp() == hp0 && s.Breath() > 0.5f && s.Breath() < 1.5f, "deep sea: one bubble lost per second, no damage yet");
        Run(s, world, idle, 2.0f);
        Check(s.Breath() == 0.0f && p.Hp() < hp0 - p.MaxHp() * 0.05f, "out of air: HP drains (8 % max HP per second)");
        Check(s.ActivePet().Hp() < s.ActivePet().MaxHp() || s.ActivePet().IsKnockedOut(), "a pet that is not an Otter drowns too");
        s.DevTeleport(world.SpawnPoint(), world);
        Run(s, world, idle, 3.0f);
        Check(s.Breath() == GameSession::kBreathMax && !s.InDeepWater(), "back on land the air refills");
        s.DevTeleport(site, world);
        p.Suffocate(p.Hp() - 5.0f);
        Run(s, world, idle, 11.0f);
        Check(p.IsDead() && s.LastDeath().killer == "the deep", "drowning can kill: Death Screen says the deep sea");

        GameSession o;
        o.SetBosses(&defs);
        o.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        o.StartNewRun(world, "otter");
        o.DevTeleport(site, world);
        Run(o, world, idle, 12.0f);
        Check(o.NaturalSwimmer() && o.PetBreath() == GameSession::kBreathMax && o.ActivePet().Hp() == o.ActivePet().MaxHp(),
              "the Otter never runs out of air");
    }

    // --- Water gear ---
    {
        GameSession s;
        fresh(s);
        Player& p = s.GetPlayer();
        Inventory& inv = p.Items();
        s.DevTeleport(site, world);
        Check(Distance(p.Position(), site) < 1.0f, "without boots the player can swim out to sea (2026-12-05: no push back)");
        inv.Add(ItemId::DuckFeedBoots, 1);
        inv.Add(ItemId::PetFloat, 1);
        inv.Add(ItemId::Wood, 5);
        auto slotOf = [&](ItemId id) {
            for (int i = 0; i < Inventory::kSlots; ++i)
                if (inv.Slot(i).id == id) return i;
            return -1;
        };
        Check(!s.EquipFromSlot(slotOf(ItemId::Wood)), "only equipment can be worn");
        Check(s.EquipFromSlot(slotOf(ItemId::DuckFeedBoots)) && inv.Worn(GearSlot::Boots) == ItemId::DuckFeedBoots &&
                  inv.Count(ItemId::DuckFeedBoots) == 0 && p.WaterWalker(),
              "DuckFeed Boots go on the Boots slot: the player walks on water");
        Check(s.EquipFromSlot(slotOf(ItemId::PetFloat)) && s.PetWorn(PetGearSlot::Accessory) == ItemId::PetFloat && s.ActivePet().waterWalk,
              "the Pet Float goes on the pet's Accessory slot: the pet swims");
        // Speed on land and on water.
        GameSession::FrameInput walk;
        walk.move = {1.0f, 0.0f};
        const Vector2 a0 = p.Position();
        Run(s, world, walk, 1.0f);
        const float onLand = Distance(a0, p.Position());
        s.DevTeleport(site, world);
        Check(Distance(p.Position(), site) < 5.0f, "with boots the player stands on the open sea");
        const Vector2 b0 = p.Position();
        Run(s, world, walk, 1.0f);
        const float onWater = Distance(b0, p.Position());
        Check(onWater > 0.9f * onLand && onWater > 50.0f, "walking on water is as fast as on land");
        Run(s, world, {}, 3.0f);
        Check(Distance(s.ActivePet().position, p.Position()) < 400.0f && t.LiquidAt(s.ActivePet().position) == Terrain::Liquid::Sea,
              "the floating pet follows out onto the sea");
        // Save and load keep both.
        const auto saved = s.CaptureSave(world);
        {
            GameSession other;
            other.SetBosses(&defs);
            other.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
            std::string error;
            Check(other.RestoreSave(saved, world, &error) && other.GetPlayer().Items().Worn(GearSlot::Boots) == ItemId::DuckFeedBoots &&
                      other.PetWorn(PetGearSlot::Accessory) == ItemId::PetFloat && other.GetPlayer().WaterWalker() &&
                      other.ActivePet().waterWalk,
                  "worn gear survives save and load " + error);
        }
        s.DevTeleport(Add(s.GetPlayer().Position(), {0.0f, 0.0f}), world);
        Check(s.UnequipGear(false, static_cast<int>(GearSlot::Boots)) && inv.Count(ItemId::DuckFeedBoots) == 1 && !p.WaterWalker(),
              "taking the boots off puts them back in the bag");
        s.EquipFromSlot(slotOf(ItemId::DuckFeedBoots));
        s.DevKillPlayer(false);
        Check(s.GetPlayer().Items().Worn(GearSlot::Boots) == ItemId::None && s.PetWorn(PetGearSlot::Accessory) == ItemId::PetFloat,
              "death: Player Equipments are lost with the bag, Pet Equipments are kept");
    }
    // --- Shop ---
    {
        const auto offers = LoadShopOffers(Paths::Data("economy.json"));
        auto offer = [&](ItemId id) -> const ShopOffer* {
            for (const ShopOffer& o : offers)
                if (o.item == id) return &o;
            return nullptr;
        };
        const ShopOffer* boots = offer(ItemId::DuckFeedBoots);
        const ShopOffer* fl = offer(ItemId::PetFloat);
        const ShopOffer* fang = offer(ItemId::SerpentFang);
        Check(boots && boots->buyGold == 150 && fl && fl->buyGold == 200 && fang && fang->buyGold == 1000 && fang->costItem == ItemId::Fang &&
                  fang->costCount == 50,
              "shop: DuckFeed Boots 150, Pet Float 200, Serpent Fang 1000 Gold + 50 Fang");
        if (fang != nullptr) {
            Inventory inv;
            inv.gold = 1000;
            inv.Add(ItemId::Fang, 49);
            Check(Trade(inv, *fang, TradeSide::Buy) == TradeResult::InsufficientItems && inv.gold == 1000 && inv.Count(ItemId::Fang) == 49,
                  "49 Fang is not enough: nothing is taken");
            inv.Add(ItemId::Fang, 1);
            Check(Trade(inv, *fang, TradeSide::Buy) == TradeResult::Success && inv.gold == 0 && inv.Count(ItemId::Fang) == 0 &&
                      inv.Count(ItemId::SerpentFang) == 1,
                  "1000 Gold + 50 Fang buys the Serpent Fang");
        }
        Check(HeldOf(ItemId::SerpentFang) == HeldItem::Sword && GetItemInfo(ItemId::DuckFeedBoots).category == ItemCategory::Equipment &&
                  GetItemInfo(ItemId::PetFloat).petGear,
              "the Fang swings like a sword; boots and float are equipment");
    }
    // --- Afflictions in a fight: the player stands still and is healed every frame ---
    struct Seen {
        int poison = 0;
        bool petPoison = false, stun = false, freeze = false, chill = false, root = false;
    };
    auto watch = [&](const char* boss, const char* move, float seconds) {
        Seen seen;
        GameSession s;
        fresh(s);
        if (!s.DevSpawnBoss(boss, world)) return seen;
        Run(s, world, {}, 4.0f);  // past the entrance
        s.DevForceBossMove(move);
        for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i) {
            s.GetPlayer().Heal(10000.0f);
            if (s.ActivePet().Valid() && s.ActivePet().IsKnockedOut()) s.ActivePet().Revive();
            Tap(s, world, {});
            if (s.PlayerDead()) s.Respawn(world);
            const StatusEffects& st = s.GetPlayer().Status();
            if (const StatusEffect* e = st.Find(StatusType::Poison)) seen.poison = std::max(seen.poison, e->stacks);
            seen.petPoison |= s.ActivePet().status.Has(StatusType::Poison);
            seen.stun |= st.Has(StatusType::Shock);
            seen.freeze |= st.Has(StatusType::Freeze);
            seen.chill |= st.Has(StatusType::Chill);
            seen.root |= st.Has(StatusType::Root);
        }
        return seen;
    };
    const Seen treant = watch("ancient_treant", "roots", 6.0f);
    Check(treant.root, "Ancient Treant: a root strike binds the player in vines");
    const Seen dusk = watch("duskweaver", "venom", 6.0f);
    Check(dusk.poison >= 1 && dusk.poison <= BossSystem::kPoisonMaxStacks, "Duskweaver: venom poisons the player (stacks capped)");
    const Seen scorp = watch("sandscar_scorpion", "sting", 5.0f);
    Check(scorp.stun, "Sandscar Scorpion: Sting stuns");
    const Seen rush = watch("thorn_colossus", "rush", 6.0f);
    Check(rush.stun, "Thorn Colossus: Rush tramples and stuns");
    const Seen rime = watch("rimefang", "snowball", 14.0f);
    Check(rime.chill && rime.freeze, "Rimefang: frost stacks slow, four of them freeze");
    // Frostwing Dragon (owner 2026-12-25): any blow of it freezes at once, then it cannot freeze again at once.
    const Seen claw = watch("frostwing_dragon", "claw", 5.0f);
    Check(claw.freeze, "Frostwing Dragon: a single blow freezes the player");
    {
        bool once = true;
        for (const char* mv : {"claw", "tail", "breath", "pillars", "dive", "hail", "nova", "glacier"}) {
            const BossMove* m = def("frostwing_dragon")->Move(mv);
            once = once && m != nullptr && m->frost >= BossSystem::kFrostToFreeze;
        }
        Check(once, "every attack of the Frostwing Dragon freezes at once");
        GameSession s;
        fresh(s);
        s.DevSpawnBoss("frostwing_dragon", world);
        Run(s, world, {}, 4.0f);
        int freezes = 0;
        float thawed = 100.0f, tightest = 100.0f;
        bool was = false;
        for (int i = 0; i < 60 * 20; ++i) {
            s.GetPlayer().Heal(10000.0f);
            Tap(s, world, {});
            const bool now = s.GetPlayer().Status().Has(StatusType::Freeze);
            if (now && !was) {
                if (freezes++ > 0) tightest = std::min(tightest, thawed);
            }
            thawed = now ? 0.0f : thawed + 1.0f / 60.0f;
            was = now;
        }
        Check(freezes >= 2 && tightest >= BossSystem::kFreezeGuard - 0.2f,
              "freezes never chain: " + std::to_string(freezes) + " in 20 s, at least " + std::to_string(tightest) + " s between them");
    }
    // Stun cannot chain: a guard window follows every stun.
    {
        GameSession s;
        fresh(s);
        s.DevSpawnBoss("sandscar_scorpion", world);
        Run(s, world, {}, 4.0f);
        int stuns = 0;
        bool was = false;
        for (int i = 0; i < 60 * 12; ++i) {
            s.GetPlayer().Heal(10000.0f);
            Tap(s, world, {});
            const bool now = s.GetPlayer().Status().Has(StatusType::Shock);
            stuns += now && !was ? 1 : 0;
            was = now;
        }
        Check(stuns <= 12 / 2, "stuns never chain back to back (a guard window follows)");
    }
    // Poison ticks on its own and can kill; it ignores shields.
    {
        GameSession s;
        fresh(s);
        Player& p = s.GetPlayer();
        p.Status().Apply(StatusType::Poison, 5.0f, BossSystem::kPoisonDps, 0.0f, BossSystem::kPoisonMaxStacks);
        p.Status().Apply(StatusType::Shield, 5.0f, 1000.0f);
        const float hp = p.Hp();
        Run(s, world, {}, 2.0f);
        Check(p.Hp() < hp - BossSystem::kPoisonDps * 1.4f, "poison eats HP over time through a shield");
    }
    // --- Sea bosses ---
    {
        GameSession s;
        fresh(s);
        Check(s.DevSpawnBoss("reefbreaker", world), "Reefbreaker spawns for the test");
        const Boss* ray = nullptr;
        for (const Boss& b : s.Bosses().Bosses()) ray = b.def == defs.IndexOf("reefbreaker") ? &b : ray;
        Check(ray != nullptr && Distance(ray->home, lair) < 1.0f && s.GetPlayer().WaterWalker(),
              "Reefbreaker's lair is the open-sea lair; the test player wears the boots");
        if (ray != nullptr) {
            const int uid = ray->unit;
            auto unit = [&] { return const_cast<Unit*>(s.Units().Get(uid)); };
            Run(s, world, {}, 3.0f);
            s.ActivePet().TakeDamage(1.0e6f);  // keep the pet out of it
            unit()->hp = unit()->maxHp * 0.5f;
            const float h0 = unit()->hp;
            for (int i = 0; i < 120; ++i) {
                s.GetPlayer().Heal(10000.0f);
                Tap(s, world, {});
            }
            const float healed = unit()->hp - h0;
            Check(healed > unit()->maxHp * def("reefbreaker")->regen * 1.6f, "Reefbreaker heals over time");
            unit()->status.Apply(StatusType::Decay, 5.0f, 0.7f);
            const float h1 = unit()->hp;
            for (int i = 0; i < 120; ++i) {
                s.GetPlayer().Heal(10000.0f);
                Tap(s, world, {});
            }
            Check(unit()->hp - h1 < healed * 0.45f, "healing reduction (the Serpent Fang's wound) cuts its regeneration");
            // The Fang itself: swing at it and the wound sticks.
            unit()->status.Remove(StatusType::Decay);
            int fangSlot = -1;
            for (int i = 0; i < Inventory::kHotbar; ++i)
                if (s.GetPlayer().Items().Slot(i).id == ItemId::SerpentFang) fangSlot = i;
            if (fangSlot < 0) {
                s.GetPlayer().Items().Remove(ItemId::SerpentFang, 1);
                s.GetPlayer().Items().Slot(8) = {ItemId::SerpentFang, 1};
                fangSlot = 8;
            }
            GameSession::FrameInput pick;
            pick.selectItem = fangSlot;
            Tap(s, world, pick);
            Check(s.HoldingSerpentFang(), "the Serpent Fang can be held from the hotbar");
            GameSession::FrameInput swing;
            bool cut = false;
            for (int i = 0; i < 60 * 4 && !cut; ++i) {
                s.GetPlayer().Heal(10000.0f);
                s.DevTeleport(Add(unit()->position, {unit()->radius + 30.0f, 0.0f}), world);
                swing.aimWorld = unit()->position;
                swing.useHeld = true;
                Tap(s, world, swing);
                cut = unit()->status.HealingMultiplier() < 0.5f;
            }
            Check(cut, "a Serpent Fang hit cuts the boss' healing");
        }
    }
    {
        GameSession s;
        fresh(s);
        Check(s.DevSpawnBoss("abyssal_kraken", world), "the Kraken is called at the Tidal Altar");
        const Boss* k = nullptr;
        for (const Boss& b : s.Bosses().Bosses()) k = b.def == defs.IndexOf("abyssal_kraken") ? &b : k;
        Check(k != nullptr && Distance(k->home, site) < 1.0f && t.LiquidAt(k->home) == Terrain::Liquid::Sea,
              "the Kraken rises out of the open sea");
    }
    // --- Thorn Colossus: Amber Armor when it grows furious, Leap through the air ---
    {
        GameSession s;
        fresh(s);
        s.DevSpawnBoss("thorn_colossus", world);
        Run(s, world, {}, 5.0f);
        const BossDef& cd = *def("thorn_colossus");
        const Boss* c = nullptr;
        for (const Boss& b : s.Bosses().Bosses()) c = b.def == defs.IndexOf("thorn_colossus") ? &b : c;
        if (c != nullptr) {
            const int uid = c->unit;
            auto unit = [&] { return const_cast<Unit*>(s.Units().Get(uid)); };
            unit()->hp = cd.hp * 0.6f;
            bool shield = false, broke = false;
            float amount = 0.0f;
            for (int i = 0; i < 60 && !shield; ++i) {
                s.GetPlayer().Heal(10000.0f);
                Tap(s, world, {});
                amount = unit()->status.ShieldAmount();
                shield = amount > 0.0f;
            }
            Check(shield && std::fabs(amount - cd.hp * cd.enrageShield) < cd.hp * 0.02f, "phase two: Amber Armor soaks 12 % of its HP");
            const float hp = unit()->hp;
            for (int i = 0; i < 60 * 3; ++i) {
                s.GetPlayer().Heal(10000.0f);
                Tap(s, world, {});
            }
            Check(unit()->status.ShieldAmount() > amount * 0.9f || unit()->hp < hp, "the armour holds until it is broken (not on a timer)");
            const float before = unit()->hp;
            s.DevDamageBoss("thorn_colossus", 100.0f, false);
            Check(std::fabs(unit()->hp - before) < 0.5f, "small hits land on the armour, not on its HP");
            s.DevDamageBoss("thorn_colossus", amount * 2.5f, false);
            for (int i = 0; i < 6; ++i) Tap(s, world, {});
            c = nullptr;
            for (const Boss& b : s.Bosses().Bosses()) c = b.def == defs.IndexOf("thorn_colossus") ? &b : c;
            broke = c != nullptr && !c->shielded && c->state == BossState::Stagger && unit()->hp > 0.0f;
            Check(broke, "breaking the armour staggers it");
        }
        GameSession s2;
        fresh(s2);
        s2.DevSpawnBoss("thorn_colossus", world);
        Run(s2, world, {}, 4.0f);
        s2.DevForceBossMove("leap");
        bool air = false, hammer = false;
        for (int i = 0; i < 60 * 5; ++i) {
            s2.GetPlayer().Heal(10000.0f);
            Tap(s2, world, {});
            for (const Boss& b : s2.Bosses().Bosses()) air |= b.airborne && b.altitude > 0.5f && b.move == "leap";
            for (const BossStrike& k : s2.Bosses().Strikes()) hammer |= k.look == StrikeLook::SolarHammer;
        }
        Check(air && hammer, "Leap: the Colossus flies through the air and slams down where it lands");

        // Owner's nerf (2026-12-05): the Leap is its finisher, at most once per phase (1-3 a fight).
        GameSession s3;
        fresh(s3);
        s3.DevSpawnBoss("thorn_colossus", world);
        Run(s3, world, {}, 4.0f);
        auto colossus = [&]() -> const Boss* {
            for (const Boss& b : s3.Bosses().Bosses())
                if (b.def == defs.IndexOf("thorn_colossus")) return &b;
            return nullptr;
        };
        bool capped = colossus() != nullptr;
        int most = 0;
        auto fightFor = [&](float seconds, float hpShare) {
            for (int i = 0; i < static_cast<int>(seconds * 60.0f) && colossus() != nullptr; ++i) {
                s3.GetPlayer().Heal(10000.0f);
                if (s3.ActivePet().Valid() && s3.ActivePet().IsKnockedOut()) s3.ActivePet().Revive();
                if (Unit* u = const_cast<Unit*>(s3.Units().Get(colossus()->unit))) u->hp = std::min(u->hp, cd.hp * hpShare);
                Tap(s3, world, {});
                if (s3.PlayerDead()) s3.Respawn(world);
                if (const Boss* b = colossus()) {
                    capped = capped && b->leaps <= b->phase;
                    most = std::max(most, b->leaps);
                }
            }
        };
        fightFor(45.0f, 1.0f);
        const int phaseOne = most;
        fightFor(50.0f, 0.2f);  // phase three
        Check(capped && phaseOne <= 1 && most <= 3 && def("thorn_colossus")->Move("leap")->cooldown >= 20.0f,
              "Leap comes at most once per phase (never more than 3 a fight), 20 s cooldown");

        // --- Execution Cleaver: heavy, slow, crushes armour (owner, 2026-12-05) ---
        GameSession s4;
        fresh(s4);
        s4.DevSpawnBoss("thorn_colossus", world);
        Run(s4, world, {}, 5.0f);
        const Boss* col = nullptr;
        for (const Boss& b : s4.Bosses().Bosses()) col = b.def == defs.IndexOf("thorn_colossus") ? &b : col;
        int cleaverSlot = -1;
        for (int i = 0; i < Inventory::kHotbar; ++i)
            if (s4.GetPlayer().Items().Slot(i).id == ItemId::ExecutionCleaver) cleaverSlot = i;
        if (cleaverSlot < 0 && s4.GetPlayer().Items().Has(ItemId::ExecutionCleaver)) {
            s4.GetPlayer().Items().Remove(ItemId::ExecutionCleaver, 1);
            s4.GetPlayer().Items().Slot(8) = {ItemId::ExecutionCleaver, 1};
            cleaverSlot = 8;
        }
        Check(col != nullptr && cleaverSlot >= 0, "the Colossus test brings an Execution Cleaver");
        if (col != nullptr && cleaverSlot >= 0) {
            const int uid = col->unit;
            auto unit = [&] { return const_cast<Unit*>(s4.Units().Get(uid)); };
            GameSession::FrameInput pick;
            pick.selectItem = cleaverSlot;
            Tap(s4, world, pick);
            const ToolStats cs = s4.SelectedToolStats();
            Check(s4.HoldingCleaver() && cs.damage >= GameSession::kCleaverDamage && cs.swingsPerSecond < 1.5f,
                  "the Cleaver hits harder than a sword but swings slower");
            const float def0 = unit()->EffectiveDefense();
            GameSession::FrameInput swing;
            int stacksSeen = 0, crushHits = 0;
            bool grew = true;
            for (int i = 0; i < 60 * 10 && crushHits < 9; ++i) {
                s4.GetPlayer().Heal(10000.0f);
                s4.DevTeleport(Add(unit()->position, {unit()->radius + 30.0f, 0.0f}), world);
                swing.aimWorld = unit()->position;
                swing.useHeld = true;
                const int before = unit()->crush;
                Tap(s4, world, swing);
                if (unit()->crush != before) {
                    grew = grew && unit()->crush == before + 1;
                    ++crushHits;
                }
                if (unit()->crush == before && before == Unit::kCrushMax && unit()->crushTimer > Unit::kCrushSeconds - 0.05f) ++crushHits;
                stacksSeen = std::max(stacksSeen, unit()->crush);
            }
            Check(grew && stacksSeen == Unit::kCrushMax && unit()->crush == Unit::kCrushMax,
                  "each Cleaver hit adds one Armor Crush stack, capped at 6");
            Check(std::fabs(unit()->EffectiveDefense() - def0 * 0.4f) < 0.5f, "6 stacks crush 60 % of the armour");
            unit()->status.Apply(StatusType::Shield, 10.0f, 30.0f);
            bool shattered = false;
            for (int i = 0; i < 60 * 3 && !shattered; ++i) {
                s4.GetPlayer().Heal(10000.0f);
                s4.DevTeleport(Add(unit()->position, {unit()->radius + 30.0f, 0.0f}), world);
                swing.aimWorld = unit()->position;
                Tap(s4, world, swing);
                shattered = unit()->status.ShieldAmount() <= 0.5f;
            }
            Check(shattered, "the Cleaver breaks a shield");
            const float t0 = unit()->crushTimer;
            for (int i = 0; i < static_cast<int>((t0 + 0.5f) * 60.0f); ++i) {
                s4.GetPlayer().Heal(10000.0f);
                Tap(s4, world, {});
            }
            Check(unit()->crush == 0 && std::fabs(unit()->EffectiveDefense() - def0) < 0.5f, "Armor Crush wears off 6 s after the last hit");
        }
        const auto shop = LoadShopOffers(Paths::Data("economy.json"));
        const ShopOffer* cleaverOffer = nullptr;
        for (const ShopOffer& o : shop) cleaverOffer = o.item == ItemId::ExecutionCleaver ? &o : cleaverOffer;
        Check(cleaverOffer && cleaverOffer->buyGold == 1200 && cleaverOffer->costItem == ItemId::Chitin && cleaverOffer->costCount == 40 &&
                  HeldOf(ItemId::ExecutionCleaver) == HeldItem::Sword && GetItemInfo(ItemId::ExecutionCleaver).category == ItemCategory::Weapon,
              "shop: Execution Cleaver 1200 Gold + 40 Chitin, swung like a sword");
    }
    // --- New moves run and telegraph ---
    auto runs = [&](const char* boss, const char* move, auto&& sawIt) {
        GameSession s;
        fresh(s);
        if (!s.DevSpawnBoss(boss, world)) return false;
        Run(s, world, {}, 4.0f);
        s.DevForceBossMove(move);
        bool ran = false, saw = false;
        for (int i = 0; i < 60 * 5; ++i) {
            s.GetPlayer().Heal(10000.0f);
            Tap(s, world, {});
            for (const Boss& b : s.Bosses().Bosses()) ran |= b.move == move;
            saw |= sawIt(s.Bosses());
        }
        return ran && saw;
    };
    Check(runs("duskweaver", "venom", [](const BossSystem& b) {
              for (const BossShot& s : b.Shots()) if (s.look == BossShot::Look::Venom) return true;
              return false;
          }),
          "Duskweaver Venom Spit: lobbed globs of venom");
    Check(runs("mycelium_king", "rot", [](const BossSystem& b) {
              int n = 0;
              for (const BossStrike& s : b.Strikes()) n += s.look == StrikeLook::SporePop && s.part >= 200 ? 1 : 0;
              return n >= 6;
          }),
          "Mycelium King Rot Bloom: rot bursts along every lane");
    Check(runs("sandscar_scorpion", "sting", [](const BossSystem& b) {
              int n = 0;
              for (const BossStrike& s : b.Strikes()) n += s.part >= 50 && s.part < 60 ? 1 : 0;
              return n >= 3;
          }),
          "Sandscar Sting: three jabs, each telegraphed");
    Check(runs("thorn_colossus", "rush", [](const BossSystem& b) {
              for (const BossStrike& s : b.Strikes()) if (s.part == 60) return true;
              return false;
          }),
          "Thorn Colossus Rush: it charges along a marked lane");
    Check(runs("reefbreaker", "spouts", [](const BossSystem& b) {
              int n = 0;
              for (const BossStrike& s : b.Strikes()) n += s.part >= 100 && s.part < 120 ? 1 : 0;
              return n >= 5;
          }),
          "Reefbreaker Spouts: a line of water spouts bursts through the player");
}

// Player Equipment (2026-12-14): armour stats, set bonuses, save/load, the Player Equipments shop, Guardian Emblem, minimap view.
// Owner 2026-12-26: what stops a shot (trees, rocks, crystals) breaks, bushes are blown away; the next shot gets through.
void TestBreakableProps(const PetDatabase& db) {
    std::printf("[breakable props: obstacles that stop a shot shatter]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    EffectsSystem fx;
    std::vector<int> near;
    // A prop standing alone: nothing else to break within `room`.
    auto find = [&](auto&& wanted, float room) {
        for (std::size_t i = 0; i < world.Props().size(); ++i) {
            const WorldProp& p = world.Props()[i];
            if (!p.active || !wanted(p) || world.GetTerrain().Free(p.position) < room) continue;
            bool alone = true;
            world.QueryVisible({p.position.x - room, p.position.y - room, room * 2.0f, room * 2.0f}, near);
            for (int id : near) alone = alone && (id == static_cast<int>(i) || !IsSolidProp(world.Props()[static_cast<std::size_t>(id)]) || Distance(world.Props()[static_cast<std::size_t>(id)].position, p.position) > room);
            if (alone) return static_cast<int>(i);
        }
        return -1;
    };
    auto prop = [&](int id) -> const WorldProp& { return world.Props()[static_cast<std::size_t>(id)]; };
    auto crystalOf = [](const char* name) {
        return [name](const WorldProp& p) { return p.kind == PropKind::Scenery && std::string(Scenery(p.style).name) == name; };
    };
    const int crystal = find(crystalOf("Shadow Crystal"), 150.0f);
    const int rock = find([](const WorldProp& p) { return p.kind == PropKind::Rock; }, 150.0f);
    const int tree = find([](const WorldProp& p) { return p.kind == PropKind::Tree; }, 150.0f);
    const int bush = find([](const WorldProp& p) { return p.kind == PropKind::Bush; }, 150.0f);
    Check(crystal >= 0 && rock >= 0 && tree >= 0 && bush >= 0, "found a lone crystal, rock, tree and bush");
    if (crystal < 0 || rock < 0 || tree < 0 || bush < 0) return;

    {   // Pet skill shots, plain and the Red Fox's Inferno.
        UnitSystem units;
        units.SpawnTrainingGround(world, cfg.world.training);
        for (const auto& v : units.Units()) units.Get(v.id)->position = {100.0f, 100.0f};
        Unit* target = units.Get(units.Units().front().id);
        target->hp = target->maxHp = 100000.0f;
        CombatSystem combat;
        for (const bool inferno : {false, true}) {
            for (int id : {crystal, rock, tree, bush}) {
                world.SetPropActive(id, true);
                target->position = Add(prop(id).position, {prop(id).colliderRadius + target->radius + 60.0f, 0.0f});
                Projectile shot;
                shot.look = inferno ? ProjectileLook::InfernoOrb : ProjectileLook::Shard;
                shot.element = inferno ? Element::Fire : Element::Ice;
                shot.position = Add(prop(id).position, {-prop(id).colliderRadius - 60.0f, 0.0f});
                shot.velocity = {600.0f, 0.0f};
                shot.speed = 600.0f;
                shot.radius = 14.0f;
                shot.range = 900.0f;
                shot.payload.damage = 50.0f;
                if (inferno) shot.explodeRadius = 40.0f;  // too small to reach round the obstacle
                auto fire = [&] {
                    const float before = target->hp;
                    combat.Clear();
                    combat.Fire(shot);
                    for (int i = 0; i < 90; ++i) {
                        for (int broken : combat.Update(1.0f / 60.0f, world, units, nullptr, fx).brokenProps) world.BreakProp(broken);
                        if (combat.Projectiles().empty()) break;
                    }
                    return target->hp < before;
                };
                const bool solid = prop(id).colliderRadius > 0.0f;
                const bool first = fire();
                const bool gone = !prop(id).active;
                const bool second = fire();
                Check(first == !solid && gone && second, std::string(inferno ? "Inferno orb: " : "skill shot: ") +
                          (solid ? "the obstacle stops it and breaks, the next one hits what stood behind" : "it flies through the bush, which is gone"));
            }
        }
        // A homing basic attack flies over everything and breaks nothing.
        world.SetPropActive(rock, true);
        target->position = Add(prop(rock).position, {prop(rock).colliderRadius + target->radius + 60.0f, 0.0f});
        Projectile basic;
        basic.position = Add(prop(rock).position, {-prop(rock).colliderRadius - 60.0f, 0.0f});
        basic.velocity = {600.0f, 0.0f};
        basic.speed = 600.0f;
        basic.radius = 8.0f;
        basic.range = 900.0f;
        basic.homingUnit = target->id;
        combat.Clear();
        combat.Fire(basic);
        std::size_t broken = 0;
        for (int i = 0; i < 90; ++i) broken += combat.Update(1.0f / 60.0f, world, units, nullptr, fx).brokenProps.size();
        Check(broken == 0, "a homing basic attack leaves the rock alone");

        // A pet's dash that runs into the rock breaks it.
        Pet pet;
        pet.Init(db.Pet("rhinoceros"), cfg.pets, 40);
        pet.position = Add(prop(rock).position, {-prop(rock).colliderRadius - pet.Radius() - 60.0f, 0.0f});
        pet.dashing = true;
        pet.dashDirection = {1.0f, 0.0f};
        pet.dashRemaining = 400.0f;
        Player player;
        player.Reset(cfg.player, cfg.progression, Add(pet.position, {-60.0f, 0.0f}));
        PetController controller;
        controller.Init(cfg.pets);
        CollisionSystem collision;
        SkillSystem skills;
        skills.Init(&db, &cfg.pets);
        combat.Clear();
        for (int i = 0; i < 60 && pet.dashing; ++i) {
            controller.Update(pet, 1.0f / 60.0f, world, collision, player, units, combat, skills, fx);
            for (int id : combat.Update(1.0f / 60.0f, world, units, &pet, fx).brokenProps) world.BreakProp(id);
        }
        Check(!pet.dashing && !prop(rock).active, "a dash stopped by a rock breaks it");
        for (int id : {crystal, rock, tree, bush}) world.SetPropActive(id, true);
    }
    {   // The player's bolt: the rock is used up without paying Stone, comes back in its usual time; the crystal does not.
        GameSession s;
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        s.StartNewRun(world, "red_fox");
        for (const auto& [id, back] : {std::pair<int, bool>{rock, true}, std::pair<int, bool>{crystal, false}}) {
            s.DevTeleport(Add(prop(id).position, {-prop(id).colliderRadius - 110.0f, 0.0f}), world);
            s.DevGiveWeapon(WeaponKind::HeavyCrossbow, true);
            const int stone = s.GetPlayer().Items().Count(ItemId::Stone);
            GameSession::FrameInput in;
            in.aimWorld = prop(id).position;
            for (int i = 0; i < 120; ++i) s.Update(1.0f / 60.0f, in, world);  // the crossbow is cranked again
            in.usePressed = in.useHeld = true;
            s.Update(1.0f / 60.0f, in, world);
            in.usePressed = in.useHeld = false;
            for (int i = 0; i < 60 && prop(id).active; ++i) s.Update(1.0f / 60.0f, in, world);
            const ResourceNode* node = s.Resources().NodeForProp(id);
            Check(!prop(id).active && s.GetPlayer().Items().Count(ItemId::Stone) == stone && (node != nullptr) == back && (!back || node->depleted),
                  back ? "a crossbow bolt breaks the rock, no free Stone" : "a crossbow bolt breaks the crystal");
            ResourceSystem copy = s.Resources();
            for (int i = 0; i < 70; ++i) copy.Update(1.0f, world, {100.0f, 100.0f}, 20.0f);
            Check(prop(id).active == back, back ? "the rock is back after its usual respawn time" : "the crystal stays gone");
        }
    }
    {   // Broken in the middle of a biome shift: it does not pop up again.
        const BiomeAssignment next = world.AssignmentFor(1);
        world.BeginShift(World::BuildEcology(world.Config(), world.GetTerrain(), world.SpawnPoint(), world.StaticProps(), world.ProtectedAreas(), next, 1), next);
        world.UpdateShift(0.5f, {}, world.SpawnPoint(), nullptr);
        int grown = -1, old = -1;
        for (std::size_t i = 0; i < world.Props().size() && (grown < 0 || old < 0); ++i) {
            const WorldProp& p = world.Props()[i];
            if (!p.active || p.colliderRadius <= 0.0f) continue;
            if (p.shift == PropShift::Growing) grown = static_cast<int>(i);
            if (p.shift == PropShift::Withering) old = static_cast<int>(i);
        }
        Check(grown >= 0 && old >= 0, "half-way through a shift old and new obstacles stand");
        if (grown < 0 || old < 0) return;
        world.BreakProp(grown);
        world.BreakProp(old);
        world.UpdateShift(0.55f, {}, world.SpawnPoint(), nullptr);
        Check(!prop(grown).active && prop(grown).shift == PropShift::None && !prop(old).active && world.FadeOf(prop(old)) < 0.5f,
              "obstacles broken during a shift stay broken");
    }
}

void TestPlayerArmor(const PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[player armour, equipment shop, minimap]\n");
    BossDatabase defs;
    defs.Load(Paths::Data("bosses.json"));
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    auto fresh = [&](GameSession& s) {
        s.SetBosses(&defs);
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        s.StartNewRun(world, "red_fox");
    };
    // --- Table ---
    const int wantArmor[5][4] = {{3, 3, 2, 2}, {5, 6, 4, 4}, {7, 8, 6, 6}, {8, 10, 7, 7}, {10, 12, 9, 9}};  // helmet, chest, pants, boots
    const int wantHp[5][4] = {{10, 25, 15, 10}, {25, 40, 25, 20}, {30, 55, 35, 30}, {35, 65, 40, 35}, {45, 80, 50, 45}};
    const GearSlot order[4] = {GearSlot::Helmet, GearSlot::Chestplate, GearSlot::Pants, GearSlot::Boots};
    bool table = true;
    for (int set = 0; set < 5; ++set)
        for (int k = 0; k < 4; ++k) {
            const ItemId id = ArmorItem(static_cast<ArmorSet>(set + 1), order[k]);
            const ArmorPiece a = ArmorPieceOf(id);
            table = table && a.armor == wantArmor[set][k] && a.hp == wantHp[set][k] && GetItemInfo(id).gearSlot == static_cast<int>(order[k]) &&
                    GetItemInfo(id).category == ItemCategory::Equipment && GetItemInfo(id).stack == 1;
        }
    Check(table, "20 armour pieces: Armor / Max HP of the brief, each on its own slot, stack 1");
    Check(ArmorSetLevel(ArmorSet::Leather) == 1 && ArmorSetLevel(ArmorSet::Knight) == 17 && ArmorSetLevel(ArmorSet::Guardian) == 25 &&
              ArmorSetLevel(ArmorSet::Elemental) == 32 && ArmorSetLevel(ArmorSet::Celestial) == 40,
          "set levels 1 / 17 / 25 / 32 / 40");

    // --- Stats: worn pieces add up once, mixed sets work, HP never heals on equip ---
    {
        GameSession s;
        fresh(s);
        Player& p = s.GetPlayer();
        Inventory& inv = p.Items();
        s.Update(0.016f, {}, world);
        const float baseHp = p.MaxHp(), baseDef = p.Defense();
        inv.Add(ItemId::KnightChestplate, 1);
        inv.Add(ItemId::LeatherBoots, 1);
        auto slotOf = [&](ItemId id) {
            for (int i = 0; i < Inventory::kSlots; ++i)
                if (inv.Slot(i).id == id) return i;
            return -1;
        };
        const float hpBefore = p.Hp();
        Check(s.EquipFromSlot(slotOf(ItemId::KnightChestplate)) && s.EquipFromSlot(slotOf(ItemId::LeatherBoots)), "armour equips from the bag");
        for (int i = 0; i < 10; ++i) s.Update(0.016f, {}, world);
        Check(std::fabs(p.MaxHp() - (baseHp + 40.0f + 10.0f)) < 0.01f && std::fabs(p.Defense() - (baseDef + 6.0f + 2.0f)) < 0.01f,
              "Knight Chestplate + Leather Boots: +50 Max HP, +8 Armor, counted once over many frames");
        Check(p.Hp() <= hpBefore + 0.5f, "equipping armour does not heal");
        Check(s.Gear().fullSet == ArmorSet::None, "a mixed outfit is no full set");
        Check(s.UnequipGear(false, static_cast<int>(GearSlot::Chestplate)), "the chestplate comes off");
        s.Update(0.016f, {}, world);
        Check(std::fabs(p.MaxHp() - (baseHp + 10.0f)) < 0.01f && p.Hp() <= p.MaxHp(), "taking it off removes its HP and clamps HP");
    }
    // --- Damage: armour reduces damage with diminishing returns and a 60 % cap ---
    {
        GameSession s;
        fresh(s);
        Player& p = s.GetPlayer();
        p.SetLevel(40);
        s.Update(0.016f, {}, world);
        p.Heal(p.MaxHp());
        float hp0 = p.Hp();
        p.TakeDamage(100.0f, true);
        const float bare = hp0 - p.Hp();
        s.DevWearArmor(ArmorSet::Knight);
        s.Update(0.016f, {}, world);
        p.Heal(p.MaxHp());
        hp0 = p.Hp();
        p.TakeDamage(100.0f, true);
        const float knight = hp0 - p.Hp();
        Check(knight < bare - 0.5f && knight >= 40.0f - 0.01f, "Knight armour takes less damage than none, never below 40 %");
        s.DevWearArmor(ArmorSet::Elemental);
        s.Update(0.016f, {}, world);
        p.Heal(p.MaxHp());
        hp0 = p.Hp();
        p.TakeDamage(100.0f, true, false);
        const float plain = hp0 - p.Hp();
        p.Heal(p.MaxHp());
        hp0 = p.Hp();
        p.TakeDamage(100.0f, true, true);
        const float elemental = hp0 - p.Hp();
        Check(s.Gear().fullSet == ArmorSet::Elemental && std::fabs(elemental - plain * 0.92f) < 0.05f,
              "full Elemental set: elemental hits do 8 % less");
    }
    // --- Celestial Ward: below 30 % HP, one shield, 60 s cooldown ---
    {
        GameSession s;
        fresh(s);
        Player& p = s.GetPlayer();
        p.SetLevel(40);
        s.DevWearArmor(ArmorSet::Celestial);
        s.Update(0.016f, {}, world);
        s.Update(0.016f, {}, world);
        Check(p.Status().ShieldAmount() <= 0.0f, "Celestial Ward: no shield at full HP");
        while (p.Hp() >= p.MaxHp() * 0.3f) p.TakeDamage(p.MaxHp() * 0.2f, false);
        std::vector<std::string> sounds;
        s.DevTapSfx(&sounds);
        s.Update(0.016f, {}, world);
        s.DevTapSfx(nullptr);
        Check(std::count(sounds.begin(), sounds.end(), celestialvfx::Sfx(Biome::FrozenTundra).ward) == 1, "Celestial Ward: it closes with the sound of ice, once");
        const float shield = p.Status().ShieldAmount();
        Check(shield > p.MaxHp() * 0.2f && s.CelestialWardCooldown() > 59.0f, "below 30 % HP a crystal ward appears, then 60 s cooldown");
        p.Status().Clear();
        s.Update(0.016f, {}, world);
        Check(p.Status().ShieldAmount() <= 0.0f, "Celestial Ward: not again while cooling down");
    }
    // --- Save / load keep worn armour and its HP ---
    {
        GameSession s;
        fresh(s);
        s.GetPlayer().SetLevel(30);
        s.DevWearArmor(ArmorSet::Guardian);
        s.Update(0.016f, {}, world);
        const float maxHp = s.GetPlayer().MaxHp(), hp = s.GetPlayer().Hp();
        const auto saved = s.CaptureSave(world);
        GameSession o;
        o.SetBosses(&defs);
        o.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        std::string error;
        const bool ok = o.RestoreSave(saved, world, &error);
        Check(ok && o.GetPlayer().Items().Worn(GearSlot::Pants) == ItemId::GuardianPants && o.Gear().fullSet == ArmorSet::Guardian &&
                  std::fabs(o.GetPlayer().MaxHp() - maxHp) < 0.01f && std::fabs(o.GetPlayer().Hp() - hp) < 0.5f,
              "save / load: the Royal Guardian set stays worn with its Max HP and HP " + error);
    }
    // --- Shop: Player Equipments offers ---
    {
        const auto offers = LoadShopOffers(Paths::Data("economy.json"));
        auto offer = [&](ItemId id) -> const ShopOffer* {
            for (const ShopOffer& o : offers)
                if (o.item == id) return &o;
            return nullptr;
        };
        int armour = 0, dupes = 0;
        for (const ShopOffer& o : offers) {
            armour += o.group == "armor" ? 1 : 0;
            int same = 0;
            for (const ShopOffer& q : offers) same += q.item == o.item ? 1 : 0;
            dupes += same > 1 ? 1 : 0;
        }
        Check(armour == 20 && dupes == 0, "20 armour offers, no item listed twice");
        const ShopOffer* lb = offer(ItemId::LeatherBoots);
        const ShopOffer* gc = offer(ItemId::GuardianChestplate);
        const ShopOffer* cc = offer(ItemId::CelestialChestplate);
        const ShopOffer* ec = offer(ItemId::ElementalChestplate);
        Check(lb && lb->buyGold == 0 && lb->costItem == ItemId::Feather && lb->costCount == 15 && gc && gc->buyGold == 600 &&
                  gc->costItem == ItemId::GuardianEmblem && gc->costCount == 1 && ec && ec->buyGold == 1100 && ec->costItem == ItemId::ElementalShard &&
                  ec->costCount == 5 && cc && cc->buyGold == 5000 && cc->level == 40,
              "prices: Leather Boots 15 Feathers, Guardian Chest 600 + Emblem, Elemental Chest 1100 + 5 shards, Celestial Chest 5000 Lv 40");
        auto setGold = [&](std::initializer_list<ItemId> pieces) {
            int sum = 0;
            for (ItemId id : pieces) sum += offer(id) != nullptr ? offer(id)->buyGold : 0;
            return sum;
        };
        const int knight = setGold({ItemId::KnightHelmet, ItemId::KnightChestplate, ItemId::KnightPants, ItemId::KnightBoots});
        const int guardian = setGold({ItemId::GuardianHelmet, ItemId::GuardianChestplate, ItemId::GuardianPants, ItemId::GuardianBoots});
        const int elemental = setGold({ItemId::ElementalHelmet, ItemId::ElementalChestplate, ItemId::ElementalPants, ItemId::ElementalBoots});
        const int celestial = setGold({ItemId::CelestialHelmet, ItemId::CelestialChestplate, ItemId::CelestialPants, ItemId::CelestialBoots});
        Check(knight < guardian && guardian < elemental && elemental < celestial && celestial == 15000,
              "armour sets cost more tier by tier, a Celestial set 15 000 Gold (" + std::to_string(guardian) + ", " +
                  std::to_string(elemental) + ", " + std::to_string(celestial) + ")");
        Check(offer(ItemId::SerpentFang)->group == "weapon" && offer(ItemId::ExecutionCleaver)->group == "weapon" &&
                  offer(ItemId::DuckFeedBoots)->group == "petgear" && offer(ItemId::PetFloat)->group == "petgear",
              "existing gear sits in the Weapons / Pet Equipment groups (same offers, not copies)");
        if (gc != nullptr) {
            Inventory inv;
            inv.gold = 1000;
            inv.Add(ItemId::GuardianEmblem, 1);
            Check(Trade(inv, *gc, TradeSide::Buy, 20) == TradeResult::LevelTooLow && inv.gold == 1000, "Lv 20 cannot buy Royal Guardian");
            Check(Trade(inv, *gc, TradeSide::Buy, 25) == TradeResult::Success && inv.gold == 400 && inv.Count(ItemId::GuardianEmblem) == 0 &&
                      inv.Count(ItemId::GuardianChestplate) == 1 && inv.Worn(GearSlot::Chestplate) == ItemId::None,
                  "Lv 25 buys it once: 600 Gold + the Emblem, it goes to the bag, not worn");
            inv.Add(ItemId::GuardianEmblem, 1);
            Check(Trade(inv, *gc, TradeSide::Buy, 25) == TradeResult::AlreadyOwned && inv.gold == 400, "owned gear is not sold twice");
        }
    }
    // --- Guardian Emblem: every Sub-Boss drops one ---
    {
        GameSession s;
        fresh(s);
        const int before = s.GetPlayer().Items().Count(ItemId::GuardianEmblem);
        Check(s.DevSpawnBoss("brambleback", world), "a Sub-Boss spawns");
        for (const Boss& b : s.Bosses().Bosses()) s.DevDamageBoss("brambleback", 1e7f, false), (void)b;
        for (int i = 0; i < 30; ++i) s.Update(0.016f, {}, world);
        Check(s.GetPlayer().Items().Count(ItemId::GuardianEmblem) == before + 1, "the Sub-Boss always drops a Guardian Emblem");
    }
    // --- Minimap view: clicks map to the same world point at any zoom; the wheel zooms about the cursor ---
    {
        Minimap mm;
        const Rectangle area{1000.0f, 200.0f, 200.0f, 200.0f};
        const Vector2 player{30000.0f, 30000.0f};
        bool exact = true;
        for (float z : {0.5f, 1.0f, 2.5f, 4.0f}) {
            mm.SetZoom(z);
            const Vector2 w = mm.ScreenToWorld(area, player, 3200.0f, {1050.0f, 380.0f});
            const Vector2 back = mm.WorldToScreen(area, player, 3200.0f, w);
            exact = exact && std::fabs(back.x - 1050.0f) < 0.01f && std::fabs(back.y - 380.0f) < 0.01f;
        }
        mm.SetZoom(1.0f);
        Check(exact && Distance(mm.ScreenToWorld(area, player, 3200.0f, {1100.0f, 300.0f}), player) < 0.01f,
              "minimap: screen <-> world round trip at every zoom; the centre is the player");
        const Vector2 cursor{1160.0f, 240.0f};
        const Vector2 under = mm.ScreenToWorld(area, player, 3200.0f, cursor);
        mm.UpdateView(area, player, 3200.0f, cursor, 3.0f, 0.016f);
        for (int i = 0; i < 120; ++i) mm.UpdateView(area, player, 3200.0f, cursor, 0.0f, 0.016f);
        Check(mm.Zoom() > 1.9f && mm.Zoom() <= Minimap::kMaxZoom && Distance(mm.ScreenToWorld(area, player, 3200.0f, cursor), under) < 1.0f,
              "minimap: the wheel zooms in about the cursor (the point under it stays put)");
        for (int i = 0; i < 20; ++i) mm.UpdateView(area, player, 3200.0f, cursor, 5.0f, 0.016f);
        Check(mm.Zoom() <= Minimap::kMaxZoom + 1e-4f, "minimap zoom is capped");
    }
}

// Weapon Expansion (2026-12-15): the seven Shop weapons - data, shop, melee shapes, projectiles, charged attacks;
// plus the minimap waypoint in the save.
void TestWeapons(const PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[weapons: Shop weapons, charged attacks, ElemenStaff, key bindings, waypoint save]\n");
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    const Vector2 spot = WildTestSpot(world);

    {   // VFX Lab arsenal (Test Pets.cmd): nine weapons on the hotbar, K swaps in the other arms and back.
        GameSession lab;
        lab.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        lab.StartNewRun(world, "red_fox");
        lab.DevArsenal();
        const Inventory& inv = lab.GetPlayer().Items();
        bool all = lab.HeldWeapon() == WeaponKind::Greatsword;
        for (int w = 1; w <= kWeaponCount; ++w) {
            bool onBar = false;
            for (int i = 0; i < Inventory::kHotbar; ++i) onBar = onBar || inv.Slot(i).id == GetWeaponDef(static_cast<WeaponKind>(w)).item;
            all = all && onBar;
        }
        lab.DevSwapHotbar();
        const bool other = inv.Slot(0).id == ItemId::SerpentFang && inv.Slot(3).id == ItemId::Bow && lab.HeldWeapon() == WeaponKind::None;
        lab.DevSwapHotbar();
        Check(all && other && lab.HeldWeapon() == WeaponKind::Greatsword, "VFX Lab: all nine weapons on keys 1-9, K = the other arms and back");
    }

    // --- Data and shop ---
    bool data = true;
    for (int w = 1; w <= kWeaponCount; ++w) {
        const WeaponDef& d = GetWeaponDef(static_cast<WeaponKind>(w));
        data = data && d.item != ItemId::None && WeaponKindOf(d.item) == d.kind && HeldOf(d.item) == HeldItem::Weapon &&
               GetItemInfo(d.item).category == ItemCategory::Weapon && GetItemInfo(d.item).stack == 1 && d.damage > 0.0f &&
               d.interval > 0.0f && d.chargeTime > 0.0f && *d.charged != '\0';
    }
    Check(data, "7 weapons: own item, held as a weapon, stack 1, damage / pace / charged attack set");
    const auto offers = LoadShopOffers(Paths::Data("economy.json"));
    int weapons = 0;
    const ShopOffer* gs = nullptr;
    for (const ShopOffer& o : offers) {
        if (IsNewWeapon(o.item)) {
            const int price = o.item == ItemId::CrystalLauncher ? 2700 : kWeaponPrice;  // owner 2026-12-19
            weapons += o.buyGold == price && o.group == "weapon" && o.costItem == ItemId::None ? 1 : 0;
            if (o.item == ItemId::Greatsword) gs = &o;
        }
    }
    Check(weapons == 7, "Shop: all 7 in the Weapons group at 900 Gold (Crystal Launcher 2700), no materials");
    if (gs != nullptr) {
        Inventory inv;
        inv.gold = 899;
        Check(Trade(inv, *gs, TradeSide::Buy) == TradeResult::InsufficientGold && !inv.Has(ItemId::Greatsword), "899 Gold is not enough");
        inv.gold = 1000;
        Check(Trade(inv, *gs, TradeSide::Buy) == TradeResult::Success && inv.gold == 100 && inv.Count(ItemId::Greatsword) == 1,
              "900 Gold buys the Greatsword into the bag");
        Check(Trade(inv, *gs, TradeSide::Buy) == TradeResult::AlreadyOwned && inv.gold == 100, "a weapon is not sold twice");
    }

    auto fresh = [&](GameSession& s, WeaponKind w) {
        s.SetWildlife(&wdb);
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        s.StartNewRun(world, "red_fox");
        s.DevClearWildlife();
        s.DevTeleport(spot, world);
        s.DevGiveWeapon(w, true);
    };
    auto hurt = [&](const GameSession& s, int id) {
        const Unit* u = s.Units().Get(id);
        return u == nullptr || !u->alive || u->hp < u->maxHp - 0.5f;
    };
    // One attack aimed at `at`: press, release, then let strikes / shots play out.
    auto attack = [&](GameSession& s, Vector2 at, float after) {
        GameSession::FrameInput in;
        in.aimWorld = at;
        in.usePressed = in.useHeld = true;
        s.Update(kStep, in, world);
        in.usePressed = in.useHeld = false;
        s.Update(kStep, in, world);
        GameSession::FrameInput idle;
        idle.aimWorld = at;
        Run(s, world, idle, after);
    };
    auto charged = [&](GameSession& s, Vector2 at, float after) {
        GameSession::FrameInput in;
        in.aimWorld = at;
        in.usePressed = in.useHeld = true;
        s.Update(kStep, in, world);
        in.usePressed = false;
        Run(s, world, in, 2.6f);  // keep LMB held: the charge fills, the weapon recovers
        Check(s.Weapon().charge >= 1.0f, std::string(GetWeaponDef(s.Weapon().weapon).name) + ": holding LMB fills the charge");
        in.useHeld = false;
        s.Update(kStep, in, world);
        GameSession::FrameInput idle;
        idle.aimWorld = at;
        Run(s, world, idle, after);
    };

    {  // Greatsword: a wide arc in front, nothing behind.
        GameSession s;
        fresh(s, WeaponKind::Greatsword);
        Check(s.HeldWeapon() == WeaponKind::Greatsword && s.Equipment().SelectedItem() == HeldItem::Weapon, "the weapon is in hand");
        const Vector2 P = s.GetPlayer().Position();
        const int front = s.DevSpawnWild("deer", {P.x + 100.0f, P.y});
        const int side = s.DevSpawnWild("deer", {P.x + 70.0f, P.y + 75.0f});
        const int back = s.DevSpawnWild("deer", {P.x - 130.0f, P.y});
        attack(s, {P.x + 400.0f, P.y}, 0.4f);
        Check(hurt(s, front) && hurt(s, side) && !hurt(s, back), "Greatsword: one sweep hits everything in the arc in front, not behind");
        charged(s, {P.x + 400.0f, P.y}, 0.8f);
        Check(s.Weapon().charged, "Greatsword: release at full charge = Sword Wave");
    }
    {  // Attack indicator: empty right after the blow, full exactly when the next one is possible.
        auto recovers = [&](GameSession& s, const char* what, float expected) {
            const float start = s.AttackReady();
            GameSession::FrameInput idle;
            idle.aimWorld = {s.GetPlayer().Position().x + 300.0f, s.GetPlayer().Position().y};
            float last = start, t = 0.0f;
            bool rising = true;
            while (s.AttackReady() < 1.0f && t < 5.0f) {
                s.Update(kStep, idle, world);
                t += kStep;
                rising = rising && s.AttackReady() >= last;
                last = s.AttackReady();
            }
            Check(start < 0.15f && rising && std::fabs(t - expected) < 0.06f,
                  std::string("attack indicator: ") + what + " fills in " + std::to_string(t) + " s (expected " + std::to_string(expected) + ")");
        };
        auto tap = [&](GameSession& s, bool held) {
            GameSession::FrameInput in;
            in.aimWorld = {s.GetPlayer().Position().x + 300.0f, s.GetPlayer().Position().y};
            in.usePressed = in.useHeld = true;
            s.Update(kStep, in, world);
            in.usePressed = false;
            if (held) Run(s, world, in, 0.7f);  // the bow: draw, then let go
            in.useHeld = false;
            if (held) s.Update(kStep, in, world);
        };
        for (WeaponKind w : {WeaponKind::Greatsword, WeaponKind::DualDaggers, WeaponKind::HeavyCrossbow, WeaponKind::ArcaneStaff}) {
            GameSession s;
            fresh(s, w);
            Check(s.AttackReady() >= 1.0f, "attack indicator: a rested weapon is ready");
            const float wait = GetWeaponDef(w).interval / s.GetPlayer().AttackSpeed();
            tap(s, false);
            recovers(s, GetWeaponDef(w).name, wait);
            const int combo = s.Weapon().combo;
            tap(s, false);
            Check(s.Weapon().combo == combo + 1, "...and full means the next attack goes off");
        }
        GameSession s;
        fresh(s, WeaponKind::DualDaggers);
        charged(s, {s.GetPlayer().Position().x + 400.0f, s.GetPlayer().Position().y}, 0.0f);
        recovers(s, "a charged Shadow Dash", 1.25f / s.GetPlayer().AttackSpeed());
        s.DevArsenal();
        s.DevSwapHotbar();  // Serpent Fang, Cleaver, Sword, Bow, Apple Crossbow ...
        s.SelectSlot(0);
        const float swing = 1.0f / (s.SelectedToolStats().swingsPerSecond * s.GetPlayer().AttackSpeed());
        tap(s, false);
        recovers(s, "Serpent Fang", swing);
        s.SelectSlot(3);
        tap(s, true);
        recovers(s, "Bow", cfg.items.bowCooldown);
    }
    {  // Spear: a long line, pierces.
        GameSession s;
        fresh(s, WeaponKind::Spear);
        const Vector2 P = s.GetPlayer().Position();
        const int near = s.DevSpawnWild("deer", {P.x + 110.0f, P.y});
        const int far = s.DevSpawnWild("deer", {P.x + 205.0f, P.y});
        const int off = s.DevSpawnWild("deer", {P.x + 150.0f, P.y + 120.0f});
        attack(s, {P.x + 400.0f, P.y}, 0.3f);
        Check(hurt(s, near) && hurt(s, far) && !hurt(s, off), "Spear: the thrust reaches far and pierces the line, nothing beside it");
    }
    {  // Heavy Crossbow: a bolt pierces three.
        GameSession s;
        fresh(s, WeaponKind::HeavyCrossbow);
        const Vector2 P = s.GetPlayer().Position();
        std::vector<int> line;
        for (int i = 0; i < 4; ++i) line.push_back(s.DevSpawnWild("deer", {P.x + 180.0f + 90.0f * static_cast<float>(i), P.y}));
        attack(s, {P.x + 600.0f, P.y}, 0.6f);
        Check(hurt(s, line[0]) && hurt(s, line[1]) && hurt(s, line[2]) && !hurt(s, line[3]), "Heavy Crossbow: a bolt pierces 3 enemies, not a 4th");
        Check(s.Weapon().cooldown > 0.0f || s.Weapon().interval >= 1.3f, "Heavy Crossbow: a long crank between shots");
    }
    {  // Arcane Staff: the orb bursts at the cursor and hurts the group.
        GameSession s;
        fresh(s, WeaponKind::ArcaneStaff);
        const Vector2 P = s.GetPlayer().Position();
        const int a = s.DevSpawnWild("deer", {P.x + 420.0f, P.y});
        const int b = s.DevSpawnWild("deer", {P.x + 470.0f, P.y + 70.0f});
        attack(s, {P.x + 440.0f, P.y + 20.0f}, 0.9f);
        Check(hurt(s, a) && hurt(s, b), "Arcane Staff: the orb explodes and hurts everything around it");
    }
    {  // Crystal Launcher: shell + shards.
        GameSession s;
        fresh(s, WeaponKind::CrystalLauncher);
        const Vector2 P = s.GetPlayer().Position();
        const int a = s.DevSpawnWild("deer", {P.x + 400.0f, P.y});
        attack(s, {P.x + 400.0f, P.y}, 0.2f);
        bool shardsOut = false;
        for (int i = 0; i < 90 && !shardsOut; ++i) {
            GameSession::FrameInput idle;
            s.Update(kStep, idle, world);
            for (const auto& sh : s.WeaponShots()) shardsOut = shardsOut || sh.kind == GameSession::ShotKind::Shard;
        }
        Check(hurt(s, a) && shardsOut, "Crystal Launcher: the shell explodes and crystal shards fly out");
    }
    {  // Warhammer: Earthshatter all round, staggers an animal once.
        GameSession s;
        fresh(s, WeaponKind::Warhammer);
        const Vector2 P = s.GetPlayer().Position();
        const int behind = s.DevSpawnWild("wild_boar", {P.x - 190.0f, P.y});
        charged(s, {P.x + 300.0f, P.y}, 0.7f);
        const Unit* u = s.Units().Get(behind);
        Check(hurt(s, behind) && u != nullptr && (!u->alive || u->status.Has(StatusType::Shock)),
              "Warhammer: Earthshatter hits all round (even behind) and staggers the animal");
    }
    {  // Dual Daggers: the Shadow Dash carries the player forward.
        GameSession s;
        fresh(s, WeaponKind::DualDaggers);
        const Vector2 P = s.GetPlayer().Position();
        charged(s, {P.x + 500.0f, P.y}, 0.5f);
        Check(Distance(s.GetPlayer().Position(), P) > 150.0f, "Dual Daggers: Shadow Dash dashes forward");
    }
    {  // Crystal Launcher (2026-12-21): the sparks burst on their own fuse, none is left after a moment.
        GameSession s;
        fresh(s, WeaponKind::CrystalLauncher);
        const Vector2 P = s.GetPlayer().Position();
        attack(s, {P.x + 400.0f, P.y}, 0.0f);
        int sparks = 0;
        GameSession::FrameInput idle;
        for (int i = 0; i < 120 && sparks == 0; ++i) {
            s.Update(kStep, idle, world);
            for (const auto& sh : s.WeaponShots()) sparks += sh.kind == GameSession::ShotKind::Shard ? 1 : 0;
        }
        Run(s, world, idle, 1.2f);
        int left = 0;
        for (const auto& sh : s.WeaponShots()) left += sh.kind == GameSession::ShotKind::Shard && !sh.done ? 1 : 0;
        Check(sparks >= 6 && left == 0, "Crystal Launcher: the shell scatters crystal sparks and each one bursts (" + std::to_string(sparks) + ")");
    }

    // --- Starfall Glaive (2026-12-22) ---
    {
        const ShopOffer* o = nullptr;
        for (const ShopOffer& offer : offers) {
            if (offer.item == ItemId::StarfallGlaive) o = &offer;
        }
        Check(o != nullptr && o->group == "weapon" && o->level == 40 && o->buyGold == 5500 && o->costItem == ItemId::CelestialShard && o->costCount == 20 &&
                  o->costItem2 == ItemId::ElementalCore && o->costCount2 == 2 && o->costItem3 == ItemId::CrystalEssence && o->costCount3 == 1,
              "Starfall Glaive: in the Weapons group, Lv 40, 5500 gold + 20 Celestial Shard + 2 Elemental Core + 1 Crystal Essence (owner's price)");
        if (o != nullptr) {
            Inventory inv;
            inv.gold = o->buyGold;
            inv.Add(ItemId::CelestialShard, o->costCount);
            inv.Add(ItemId::ElementalCore, o->costCount2);
            Check(Trade(inv, *o, TradeSide::Buy) == TradeResult::InsufficientItems && inv.gold == o->buyGold, "without the Crystal Essence it is not forged, nothing is spent");
            inv.Add(ItemId::CrystalEssence, o->costCount3);
            Check(Trade(inv, *o, TradeSide::Buy) == TradeResult::Success && inv.gold == 0 && inv.Count(ItemId::StarfallGlaive) == 1 &&
                      inv.Count(ItemId::CelestialShard) == 0 && inv.Count(ItemId::CrystalEssence) == 0, "with everything it is forged once and the materials are used");
            Check(Trade(inv, *o, TradeSide::Buy) == TradeResult::AlreadyOwned, "it is not sold twice");
        }
    }
    {  // Combo: two sweeps in front, then a spin that reaches behind. One energy per swing that hits, however many it hit.
        GameSession s;
        fresh(s, WeaponKind::StarfallGlaive);
        const Vector2 P = s.GetPlayer().Position();
        const Vector2 aim{P.x + 400.0f, P.y};
        attack(s, aim, 1.0f);
        Check(s.GlaiveEnergy() == 0, "Starfall Glaive: a swing that hits nothing stores no energy");
        Run(s, world, GameSession::FrameInput{}, 2.0f);  // the combo starts over after a pause
        const int front = s.DevSpawnWild("bear", {P.x + 120.0f, P.y - 30.0f});
        const int front2 = s.DevSpawnWild("bear", {P.x + 80.0f, P.y + 90.0f});
        const int back = s.DevSpawnWild("deer", {P.x - 125.0f, P.y});
        attack(s, aim, 0.3f);
        Check(hurt(s, front) && hurt(s, front2) && !hurt(s, back) && s.GlaiveEnergy() == 1 && s.Weapon().step == 0,
              "Starfall Glaive: the first sweep hits everything in front, not behind, and stores one energy");
    }
    {
        GameSession s;
        fresh(s, WeaponKind::StarfallGlaive);
        const Vector2 P = s.GetPlayer().Position();
        const Vector2 aim{P.x + 400.0f, P.y};
        for (int i = 0; i < 2; ++i) attack(s, aim, 1.0f);
        const int back = s.DevSpawnWild("deer", {P.x - 125.0f, P.y});
        attack(s, aim, 0.3f);
        Check(s.Weapon().step == 2 && hurt(s, back), "Starfall Glaive: the third swing spins and hits behind too");
    }
    {  // Astral Resonance: full energy = the next swing releases one wave that reaches far, energy back to 0.
        GameSession s;
        fresh(s, WeaponKind::StarfallGlaive);
        const Vector2 P = s.GetPlayer().Position();
        const Vector2 aim{P.x + 400.0f, P.y};
        const int far = s.DevSpawnWild("bear", {P.x + 380.0f, P.y});
        s.DevGlaiveEnergy(kGlaiveEnergyMax);
        const int near = s.DevSpawnWild("bear", {P.x + 110.0f, P.y});
        const float farHp = s.Units().Get(far)->hp;
        GameSession::FrameInput in;
        in.aimWorld = aim;
        in.usePressed = in.useHeld = true;
        s.Update(kStep, in, world);
        in.usePressed = in.useHeld = false;
        int waves = 0;
        for (int i = 0; i < 48; ++i) {
            s.Update(kStep, in, world);
            int now = 0;
            for (const auto& sh : s.WeaponShots()) now += sh.kind == GameSession::ShotKind::Wave && !sh.done ? 1 : 0;
            waves = std::max(waves, now);
        }
        const Unit* f = s.Units().Get(far);
        const float dealt = f == nullptr ? 0.0f : farHp - f->hp;
        Check(waves == 1 && hurt(s, near) && dealt > 1.0f && dealt < kAstralWaveDamage * 1.7f, "Astral Resonance: one wave, passing through, hits the far enemy once (" +
                                                                                                 std::to_string(static_cast<int>(dealt)) + ")");
        Check(s.GlaiveEnergy() == 0, "Astral Resonance: the release empties the core and stores nothing itself");
    }
    {  // Starfall Nova: everything round the player once, then 12 s of cooldown; energy and cooldown go through the save.
        GameSession s;
        fresh(s, WeaponKind::StarfallGlaive);
        const Vector2 P = s.GetPlayer().Position();
        const Vector2 aim{P.x + 400.0f, P.y};
        const int behind = s.DevSpawnWild("bear", {P.x - 230.0f, P.y});
        const int away = s.DevSpawnWild("deer", {P.x, P.y + 460.0f});
        const float maxHp = s.Units().Get(behind)->maxHp;
        s.DevGlaiveEnergy(3);
        charged(s, aim, 0.65f);
        const Unit* early = s.Units().Get(behind);
        const bool notYet = early != nullptr && early->hp >= maxHp - 0.5f && s.LastNova().age > 100.0f;
        Run(s, world, GameSession::FrameInput{}, 1.0f);
        const Unit* u = s.Units().Get(behind);
        const float dealt = u == nullptr ? 0.0f : maxHp - u->hp;
        const WeaponDef& w = GetWeaponDef(WeaponKind::StarfallGlaive);
        Check(notYet && dealt > 100.0f && dealt < w.chargedDamage * w.critMultiplier + 1.0f && !hurt(s, away),
              "Starfall Nova: hits all round once, at the burst and not before, nothing outside the circle (" + std::to_string(static_cast<int>(dealt)) + ")");
        Check(s.NovaCooldown() > 9.0f && s.NovaCooldown() <= kNovaCooldown, "Starfall Nova: a 12 s cooldown runs");
        const GameSession::NovaBlast& blast = s.LastNova();
        Check(blast.age > 0.4f && blast.age < 1.1f && math::Distance(blast.at, P) < 1.0f && blast.seed > 0.0f, "Starfall Nova: the burst leaves its mark where the player stood");
        {  // The broken ground (drawing only): same seed = same plates, none on water, whole again at the end.
            NovaScar a, b, wet, shore;
            const auto land = [](Vector2) { return true; };
            a.Build(P, 7.0f, w.chargedAoe, land);
            b.Build(P, 7.0f, w.chargedAoe, land);
            wet.Build(P, 7.0f, w.chargedAoe, [](Vector2) { return false; });
            shore.Build(P, 7.0f, w.chargedAoe, [&](Vector2 p) { return p.x < P.x; });
            bool same = a.plates.size() == b.plates.size(), inside = true, thrown = false, closed = true;
            for (std::size_t i = 0; i < a.plates.size(); ++i) {
                const NovaScar::Plate& p = a.plates[i];
                same = same && p.poly.size() == b.plates[i].poly.size() && p.centre.x == b.plates[i].centre.x;
                inside = inside && p.poly.size() >= 3 && p.chip.size() == p.poly.size();
                for (const Vector2& v : p.poly) inside = inside && math::Distance(v, P) < w.chargedAoe;
                thrown = thrown || PoseNovaPlate(p, 0.3f).height > 40.0f;
                const NovaPlatePose end = PoseNovaPlate(p, kNovaScarLife);
                closed = closed && std::fabs(end.height) < 0.01f && math::Length(end.shift) < 0.01f && std::fabs(end.turn) < 0.001f && end.size > 0.999f && end.broken < 0.001f;
            }
            Check(same && inside && a.plates.size() > 40 && a.cracks.size() > 6, "Starfall Nova: the ground breaks into plates inside the circle, the same for one seed");
            Check(thrown && closed, "Starfall Nova: plates fly up and are all back in place when the scar ends");
            Check(wet.plates.empty() && wet.cracks.empty() && !shore.plates.empty() && shore.plates.size() < a.plates.size(), "Starfall Nova: water does not break");
        }
        GameSession::FrameInput hold;
        hold.aimWorld = aim;
        hold.usePressed = hold.useHeld = true;
        s.Update(kStep, hold, world);
        hold.usePressed = false;
        Run(s, world, hold, 2.5f);
        Check(!s.Weapon().charging && s.Weapon().charge <= 0.0f, "Starfall Nova: holding LMB does not charge during the cooldown");

        const nlohmann::json save = s.CaptureSave(world);
        World world2;
        world2.Generate(cfg.world);
        GameSession o;
        o.SetWildlife(&wdb);
        o.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
        std::string err;
        Check(o.RestoreSave(save, world2, &err) && o.HeldWeapon() == WeaponKind::StarfallGlaive && o.GetPlayer().Items().Count(ItemId::StarfallGlaive) == 1 &&
                  o.GlaiveEnergy() == s.GlaiveEnergy() && o.GlaiveEnergy() >= 3 && std::fabs(o.NovaCooldown() - s.NovaCooldown()) < 0.2f,
              "save: one glaive, still in hand, its energy and Nova cooldown are kept " + err);
        nlohmann::json old = save;
        old.erase("glaive");
        GameSession p;
        p.SetWildlife(&wdb);
        p.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
        Check(p.RestoreSave(old, world2, &err) && p.GlaiveEnergy() == 0 && p.NovaCooldown() <= 0.0f, "an older save without it still opens " + err);
    }

    // --- Arcane Staff evolution and the ElemenStaff (2026-12-21) ---
    {
        const WildSpecies* deer = wdb.Find("deer");
        const WildSpecies* tiger = wdb.Find("tiger");
        UnitSystem::Death d{};
        BossDef sub, main, small, large, ancient;
        main.tier = BossTier::Main;
        small.tier = large.tier = ancient.tier = BossTier::Celestial;
        large.crystalTier = 1;
        ancient.crystalTier = 2;
        Check(deer != nullptr && tiger != nullptr && GameSession::StaffStacksFor(d, deer, nullptr) == 1 &&
                  GameSession::StaffStacksFor(d, tiger, nullptr) == 3 && GameSession::StaffStacksFor(d, nullptr, &small) == 3 &&
                  GameSession::StaffStacksFor(d, nullptr, &large) == 5 && GameSession::StaffStacksFor(d, nullptr, &sub) == 10 &&
                  GameSession::StaffStacksFor(d, nullptr, &ancient) == 15 && GameSession::StaffStacksFor(d, nullptr, &main) == 20,
              "evolution stacks: animal 1, Elite 3, Celestial 3/5/15, Sub-Boss 10, Main Boss 20");
    }
    {  // A kill made with the Arcane Staff counts; one made with another weapon does not.
        GameSession s;
        fresh(s, WeaponKind::ArcaneStaff);
        const Vector2 P = s.GetPlayer().Position();
        const int rabbit = s.DevSpawnWild("rabbit", {P.x + 420.0f, P.y});
        attack(s, {P.x + 420.0f, P.y}, 0.9f);
        const Unit* u = s.Units().Get(rabbit);
        Check((u == nullptr || !u->alive) && s.StaffStacks() == 1, "Arcane Staff: a rabbit killed with it adds 1 stack (" +
                                                                         std::to_string(s.StaffStacks()) + ")");
        GameSession o;
        fresh(o, WeaponKind::Greatsword);
        const Vector2 Q = o.GetPlayer().Position();
        o.DevSpawnWild("rabbit", {Q.x + 90.0f, Q.y});
        attack(o, {Q.x + 300.0f, Q.y}, 0.4f);
        Check(o.StaffStacks() == 0, "a kill with another weapon adds no stack");
    }
    const ShopOffer* elemen = nullptr;
    for (const ShopOffer& o : offers) elemen = o.item == ItemId::ElemenStaff ? &o : elemen;
    Check(elemen != nullptr && elemen->buyGold == 2000 && elemen->costItem == ItemId::ArcaneStaff &&
              elemen->costItem2 == ItemId::ElementalShard && elemen->costCount2 == 20,
          "Shop: ElemenStaff = Arcane Staff + 20 Elemental Shards + 2000 Gold");
    if (elemen != nullptr) {
        GameSession s;
        fresh(s, WeaponKind::ArcaneStaff);
        Inventory& inv = s.GetPlayer().Items();
        int staffSlot = -1;
        for (int i = 0; i < Inventory::kSlots; ++i) staffSlot = inv.Slot(i).id == ItemId::ArcaneStaff ? i : staffSlot;
        inv.gold = 5000;
        s.GiveItem(ItemId::ElementalShard, 20, s.GetPlayer().Position(), false);
        s.DevStaffStacks(199);
        Check(s.CheckShopBuy(*elemen) == TradeResult::LevelTooLow && s.TradeAtShop(*elemen, TradeSide::Buy) == TradeResult::LevelTooLow,
              "ElemenStaff: locked below 200 stacks");
        s.DevStaffStacks(200);
        Check(s.TradeAtShop(*elemen, TradeSide::Buy) == TradeResult::Success && inv.Slot(staffSlot).id == ItemId::ElemenStaff &&
                  !inv.Has(ItemId::ArcaneStaff) && inv.Count(ItemId::ElementalShard) == 0 && inv.gold == 3000,
              "at 200 stacks: the ElemenStaff replaces the Arcane Staff in its slot");
        const ShopOffer* arcane = nullptr;
        for (const ShopOffer& o : offers) arcane = o.item == ItemId::ArcaneStaff ? &o : arcane;
        Check(arcane != nullptr && s.TradeAtShop(*arcane, TradeSide::Buy) == TradeResult::AlreadyOwned && !inv.Has(ItemId::ArcaneStaff),
              "with the ElemenStaff the Shop does not sell the Arcane Staff again (never both)");
        s.SelectSlot(staffSlot);
        GameSession::FrameInput press;
        press.selectItem = staffSlot;
        s.Update(kStep, press, world);
        const int after1 = s.StaffElement();
        s.Update(kStep, press, world);
        Check(s.HeldWeapon() == WeaponKind::ElemenStaff && after1 == 1 && s.StaffElement() == 2,
              "ElemenStaff: its slot pressed again cycles Nature -> Fire -> Ice");
        for (int i = 0; i < 5; ++i) s.CycleStaffElement();
        Check(s.StaffElement() == 0, "7 elements, then back to Nature");
        s.CycleStaffElement();
        const auto saved = s.CaptureSave(world);
        GameSession o;
        o.SetWildlife(&wdb);
        o.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        Check(o.RestoreSave(saved, world, nullptr) && o.StaffStacks() == 200 && o.StaffElement() == 1 &&
                  o.GetPlayer().Items().Has(ItemId::ElemenStaff),
              "save / load: the stacks, the element and the ElemenStaff come back");
    }
    auto elemenAt = [&](GameSession& s, int element) {
        fresh(s, WeaponKind::ElemenStaff);
        for (int i = 0; i < element; ++i) s.CycleStaffElement();
    };
    {  // Nature roots an animal.
        GameSession s;
        elemenAt(s, 0);
        const Vector2 P = s.GetPlayer().Position();
        const int e = s.DevSpawnWild("elephant", {P.x + 420.0f, P.y});
        attack(s, {P.x + 420.0f, P.y}, 0.5f);
        const Unit* u = s.Units().Get(e);
        Check(u != nullptr && u->status.Has(StatusType::Root), "ElemenStaff Nature: the hit roots the animal");
    }
    {  // Ice: slows, the third hit freezes.
        GameSession s;
        elemenAt(s, 2);
        const Vector2 P = s.GetPlayer().Position();
        const int e = s.DevSpawnWild("elephant", {P.x + 420.0f, P.y});
        bool slowed = false, frozenEarly = false;
        for (int hit = 0; hit < 3; ++hit) {
            const Unit* u = s.Units().Get(e);
            attack(s, u != nullptr ? u->position : Vector2{P.x + 420.0f, P.y}, hit < 2 ? 1.0f : 0.5f);
            u = s.Units().Get(e);
            if (hit == 0) slowed = u != nullptr && u->status.Has(StatusType::Chill);
            if (hit < 2) frozenEarly = frozenEarly || (u != nullptr && u->status.Has(StatusType::Freeze));
        }
        const Unit* u = s.Units().Get(e);
        Check(slowed && !frozenEarly && u != nullptr && u->status.Has(StatusType::Freeze),
              "ElemenStaff Ice: hits slow, the 3rd hit freezes");
    }
    {  // Lightning: jumps to an enemy outside the burst.
        GameSession s;
        elemenAt(s, 5);
        const Vector2 P = s.GetPlayer().Position();
        const int a = s.DevSpawnWild("elephant", {P.x + 420.0f, P.y});
        const int b = s.DevSpawnWild("elephant", {P.x + 420.0f, P.y + 210.0f});
        attack(s, {P.x + 420.0f, P.y - 30.0f}, 0.5f);
        Check(hurt(s, a) && hurt(s, b), "ElemenStaff Lightning: the hit chains to a nearby enemy");
    }
    {  // Charged Water: the whirlpool pulls an animal in.
        GameSession s;
        elemenAt(s, 3);
        const Vector2 P = s.GetPlayer().Position();
        const Vector2 at{P.x + 420.0f, P.y};
        const int e = s.DevSpawnWild("elephant", {at.x + 150.0f, at.y});
        if (Unit* w = const_cast<Unit*>(s.Units().Get(e))) w->status.Apply(StatusType::Freeze, 6.0f, 0.0f);  // no wandering into the orb's path
        charged(s, at, 0.8f);  // the orb lands and the whirlpool opens
        Unit* u0 = const_cast<Unit*>(s.Units().Get(e));
        if (u0 != nullptr) {  // put it back inside the whirlpool and hold its own AI still: only the pull moves it
            u0->position = {at.x + 150.0f, at.y};
            u0->knockVelocity = {0.0f, 0.0f};
            u0->status.Apply(StatusType::Freeze, 2.0f, 0.0f);
        }
        const float d0 = u0 != nullptr ? Distance(u0->position, at) : 0.0f;
        GameSession::FrameInput idle;
        Run(s, world, idle, 0.6f);
        const Unit* u = s.Units().Get(e);
        Check(u != nullptr && Distance(u->position, at) < d0 - 20.0f, "ElemenStaff Water charged: the whirlpool pulls enemies in");
    }

    // --- Key bindings (Settings > Advanced) ---
    {
        InputManager in;
        Check(!in.Rebind(Action::PetSkill1, {InputBinding::Device::Keyboard, KEY_ESCAPE}) && !in.Rebind(Action::Pause, {InputBinding::Device::Keyboard, KEY_P}),
              "keys: Esc cannot be bound and Pause cannot be rebound");
        Check(in.Rebind(Action::PetSkill1, {InputBinding::Device::Keyboard, KEY_E}) && in.Bindings(Action::PetSkill1).front().code == KEY_E &&
                  in.Bindings(Action::PetSkill2).size() == 1 && in.Bindings(Action::PetSkill2).front().code == KEY_Q,
              "keys: a key already in use swaps places (Q <-> E)");
        in.Rebind(Action::Mount, {InputBinding::Device::Mouse, MOUSE_BUTTON_MIDDLE});
        const auto overrides = in.ExportOverrides();
        const std::string path = Paths::Saves("keybinds_settings_test.json");
        GameSettings g;
        g.keyBinds = overrides;
        SaveSettings(path, g);
        GameSettings h;
        LoadSettings(path, h);
        InputManager back;
        back.ApplyOverrides(h.keyBinds);
        Check(overrides.size() == 3 && back.Bindings(Action::PetSkill1).front().code == KEY_E &&
                  back.Bindings(Action::Mount).front().device == InputBinding::Device::Mouse &&
                  back.Bindings(Action::Sprint).size() == 2,
              "keys: only the changed ones are saved, and they load back (mouse too)");
        std::remove(path.c_str());
        back.ResetDefaults();
        Check(back.ExportOverrides().empty() && back.Bindings(Action::Mount).front().code == KEY_LEFT_CONTROL, "keys: Reset Defaults");
        // Bestiary (L) came after players had already chosen their keys.
        Check(back.Bindings(Action::Bestiary).size() == 1 && back.Bindings(Action::Bestiary).front().code == KEY_L, "keys: L opens the Bestiary");
        back.ApplyOverrides({{"crafting", {KEY_L}}, {"journal", {KEY_C}}});
        Check(back.Bindings(Action::Crafting).front().code == KEY_L && back.Bindings(Action::Bestiary).empty() && back.Bindings(Action::Journal).size() == 1,
              "keys: a key the player gave to something else stays there, a newer action does not share it");
        Check(back.Rebind(Action::Bestiary, {InputBinding::Device::Keyboard, KEY_O}) && back.Bindings(Action::Bestiary).front().code == KEY_O &&
                  back.Bindings(Action::Crafting).front().code == KEY_L,
              "keys: and it can be given another key");
    }
    {  // Waypoint: kept in the save.
        GameSession s;
        fresh(s, WeaponKind::Spear);
        const Vector2 wp = Add(s.GetPlayer().Position(), {2400.0f, -900.0f});
        s.SetWaypoint(wp);
        const auto saved = s.CaptureSave(world);
        GameSession o;
        o.SetWildlife(&wdb);
        o.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        std::string error;
        Check(o.RestoreSave(saved, world, &error) && o.HasWaypoint() && Distance(o.Waypoint(), wp) < 0.5f &&
                  o.GetPlayer().Items().Has(ItemId::Spear),
              "save / load: the waypoint and the bought weapon come back " + error);
    }
}

void TestTaming(const PetDatabase& db) {
    std::printf("\n== Taming & Elemental Bond (Phase 4E) ==\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    EquipmentConfig eq;
    LoadEquipmentConfig(Paths::Data("equipment.json"), eq);
    WildlifeDatabase wdb;
    Check(wdb.Load(Paths::Data("wildlife.json")), "wildlife.json loads with taming rules");

    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, eq, &db, world, nullptr);
    session.StartNewRun(world, "red_fox", "Tamer");  // owns red_fox as active starter
    session.DevClearWildlife();

    // 1. New food items load and exist.
    Check(ItemFromKey("berries") == ItemId::Berries && ItemFromKey("fish") == ItemId::Fish &&
              ItemFromKey("frost_berry") == ItemId::FrostBerry && ItemFromKey("glow_grub") == ItemId::GlowGrub &&
              ItemFromKey("desert_egg") == ItemId::DesertEgg && ItemFromKey("cactus_fruit") == ItemId::CactusFruit,
          "all 6 new taming food items are registered");

    // Helper: select a food item in inventory and press Interact once.
    auto selectAndFeed = [&](ItemId food) {
        Inventory& inv = session.GetPlayer().Items();
        int slot = -1;
        for (int i = 0; i < Inventory::kHotbar; ++i) {
            if (!inv.Slot(i).Empty() && inv.Slot(i).id == food) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            for (int i = Inventory::kHotbar; i < Inventory::kSlots; ++i) {
                if (!inv.Slot(i).Empty() && inv.Slot(i).id == food) {
                    inv.Move(i, 7);
                    slot = 7;
                    break;
                }
            }
        }
        if (slot >= 0) session.SelectSlot(slot);
        GameSession::FrameInput in;
        in.usePressed = true;
        if (const Unit* target = session.NearbyTameable()) in.aimWorld = target->position;
        session.Update(0.016f, in, world);
    };

    // 2. Wrong food & distance checks on Wild Otter (accepts Fish, 6 feeds).
    const Vector2 ppos = session.GetPlayer().Position();
    const int otterId = session.DevSpawnWild("wild_otter", {ppos.x + 150.0f, ppos.y});
    const Unit* otter = session.Units().Get(otterId);
    const_cast<Unit*>(otter)->bondGoal = 4;
    Check(otter != nullptr && otter->alive, "spawned wild_otter");

    Inventory& inv = session.GetPlayer().Items();
    inv.Add(ItemId::Berries, 10);
    inv.Add(ItemId::Fish, 10);
    // Too far (> 120u) even with right food: fails and consumes 0.
    selectAndFeed(ItemId::Fish);
    Check(inv.Count(ItemId::Fish) == 10 && session.Units().Get(otterId)->tameTrust == 0.0f,
          "too far (> 120u): feed fails, 0 fish consumed");

    // Move within 120u.
    const_cast<Unit*>(session.Units().Get(otterId))->position = {ppos.x + 80.0f, ppos.y};
    // Wrong food: fails, consumes 0 Berries.
    selectAndFeed(ItemId::Berries);
    Check(inv.Count(ItemId::Berries) == 10 && session.Units().Get(otterId)->tameTrust == 0.0f,
          "wrong food: feed fails, 0 berries consumed");

    // Correct food: consumes exactly 1 Fish, increases Trust, starts 2s chew cooldown.
    selectAndFeed(ItemId::Fish);
    Check(inv.Count(ItemId::Fish) == 9 && session.Units().Get(otterId)->tameTrust > 0.1f &&
              session.Units().Get(otterId)->tameChewTimer > 1.9f,
          "correct food: consumes 1 fish, increases Trust, starts 2s chew cooldown");

    // Feeding during chew cooldown fails and consumes 0.
    selectAndFeed(ItemId::Fish);
    Check(inv.Count(ItemId::Fish) == 9, "chew cooldown (2s) blocks immediate second feed");

    // 3. Trust decay when moving away (> 120u) and faster after 60s.
    const float trustBeforeMove = session.Units().Get(otterId)->tameTrust;
    Check(session.FoodTosses().size() == 1 && session.FoodTosses().front().food == ItemId::Fish,
          "only the accepted fish generates a throw");
    const_cast<Unit*>(session.Units().Get(otterId))->position = {ppos.x + 220.0f, ppos.y};
    Run(session, world, {}, 5.0f);
    const float trustAfter5s = session.Units().Get(otterId)->tameTrust;
    Check(trustAfter5s < trustBeforeMove && trustAfter5s > 0.0f, "Trust decays slowly when outside 120u");

    // Leaving for 60s drains Trust to 0.
    Run(session, world, {}, 65.0f);
    Check(session.Units().Get(otterId)->tameTrust == 0.0f, "leaving area for 60s drains Trust to 0");

    // 4. Attacking the animal resets Trust to 0.
    const_cast<Unit*>(session.Units().Get(otterId))->position = {ppos.x + 80.0f, ppos.y};
    selectAndFeed(ItemId::Fish);
    Check(session.Units().Get(otterId)->tameTrust > 0.0f, "Trust > 0 before attack");
    session.DevDamageWild(otterId, 5.0f, true);
    Run(session, world, {}, 0.05f);
    Check(session.Units().Get(otterId)->tameTrust == 0.0f, "attacking animal resets Trust to 0");

    session.DevClearWildlife();
    const int shy = session.DevSpawnWild("wild_otter", {ppos.x + 70.f, ppos.y});
    Unit* shyOtter = const_cast<Unit*>(session.Units().Get(shy));
    shyOtter->bondGoal = 1;
    shyOtter->bondSuccess = false;
    const int foodBefore = inv.Count(ItemId::Fish);
    selectAndFeed(ItemId::Fish);
    Run(session, world, {}, 0.6f);
    Check(shyOtter->alive && shyOtter->wildState == WildState::Flee && shyOtter->brokenHeart > 0.f &&
          shyOtter->bondGoal == 0 && !session.OwnsPetSpecies("otter") && inv.Count(ItemId::Fish) == foodBefore - 1,
          "a failed one-meal bond spends one fish, breaks the heart and sends the living otter fleeing");

    // 5. Complete taming of Wild Otter (5 feeds) -> Elemental Bond, no kill EXP/Gold, added to collection!
    session.DevClearWildlife();
    const int expBeforeTame = session.GetPlayer().Experience();
    const int lvBeforeTame = session.GetPlayer().Level();
    const int goldBeforeTame = session.GetPlayer().Items().gold;
    const int otter2 = session.DevSpawnWild("wild_otter", {ppos.x + 70.0f, ppos.y});
    const_cast<Unit*>(session.Units().Get(otter2))->bondGoal = 5;
    const_cast<Unit*>(session.Units().Get(otter2))->bondSuccess = true;
    for (int f = 0; f < 5; ++f) {
        if (f > 0) Run(session, world, {}, 2.05f);
        const_cast<Unit*>(session.Units().Get(otter2))->position = {ppos.x + 70.0f, ppos.y};
        selectAndFeed(ItemId::Fish);
    }
    Run(session, world, {}, 0.6f);
    Check(!session.Units().IsAlive(otter2) && session.OwnsPetSpecies("otter") &&
              session.PetCollection().size() == 2,
          "Wild Otter tamed after 5 feeds and added to collection");
    Check(session.GetPlayer().Experience() == expBeforeTame && session.GetPlayer().Level() == lvBeforeTame &&
              session.GetPlayer().Items().gold == goldBeforeTame,
          "taming gives NO kill EXP or Gold");
    Check(session.ActivePet().Data()->id == "red_fox", "active pet stays Red Fox when already having one");

    // Check new pet defaults in collection (Lv 1, EXP 0, default HP, default ranks).
    bool otterDefaultsOk = false;
    for (const auto& rec : session.PetCollection()) {
        if (rec.id == "otter") {
            otterDefaultsOk = (rec.level == 1 && rec.experience == 0 && rec.hp > 0.0f &&
                               rec.ranks == std::array<int, kSkillSlotCount>{});
        }
    }
    Check(otterDefaultsOk, "newly tamed pet starts at Level 1, EXP 0, default HP, default ranks");

    // 6. Already-owned species cannot be tamed again (Wild Fox -> red_fox is already owned).
    const int foxId = session.DevSpawnWild("wild_fox", {ppos.x + 70.0f, ppos.y});
    const int berriesBefore = inv.Count(ItemId::Berries);
    selectAndFeed(ItemId::Berries);
    Check(inv.Count(ItemId::Berries) == berriesBefore && session.Units().Get(foxId)->tameTrust == 0.0f,
          "already-owned species (Wild Fox / Red Fox) cannot be tamed again");

    // 7. Verify remaining 4 species complete in exact feed counts (Snow Owl 7, Pangolin 7, Cobra 8 mixed, Cheetah 8).
    session.DevClearWildlife();
    struct SpecCase {
        const char* wildId;
        const char* petId;
        ItemId foodA;
        ItemId foodB;
        int feeds;
    };
    const SpecCase cases[] = {
        {"snow_owl", "snowy_owl", ItemId::FrostBerry, ItemId::FrostBerry, 4},
        {"wild_pangolin", "pangolin", ItemId::GlowGrub, ItemId::GlowGrub, 4},
        {"wild_cobra", "cobra", ItemId::DesertEgg, ItemId::CactusFruit, 4},
        {"wild_cheetah", "cheetah", ItemId::Meat, ItemId::Meat, 4},
    };
    for (const SpecCase& sc : cases) {
        inv.Add(sc.foodA, 10);
        if (sc.foodB != sc.foodA) inv.Add(sc.foodB, 10);
        const int wid = session.DevSpawnWild(sc.wildId, {ppos.x + 70.0f, ppos.y});
        const_cast<Unit*>(session.Units().Get(wid))->bondGoal = sc.feeds;
        const_cast<Unit*>(session.Units().Get(wid))->bondSuccess = true;
        for (int f = 0; f < sc.feeds; ++f) {
            if (f > 0) Run(session, world, {}, 2.05f);
            const_cast<Unit*>(session.Units().Get(wid))->position = {ppos.x + 70.0f, ppos.y};
            selectAndFeed((f % 2 == 0) ? sc.foodA : sc.foodB);
        }
        Run(session, world, {}, 0.6f);
        Check(!session.Units().IsAlive(wid) && session.OwnsPetSpecies(sc.petId),
              std::string("species ") + sc.wildId + " tames in " + std::to_string(sc.feeds) + " feeds");
    }
    Check(session.PetCollection().size() == 6, "all 6 pet species in collection");

    // 8. Taming when player has NO active pet -> becomes active pet!
    {
        GameSession solo;
        solo.SetWildlife(&wdb);
        solo.Init(cfg, eq, &db, world, nullptr);
        solo.StartNewRun(world, "", "Solo");
        solo.DevClearWildlife();
        solo.GetPlayer().Items().Add(ItemId::Berries, 10);
        const Vector2 sp = solo.GetPlayer().Position();
        const int wf = solo.DevSpawnWild("wild_fox", {sp.x + 70.0f, sp.y});
        const_cast<Unit*>(solo.Units().Get(wf))->bondGoal = 1;
        const_cast<Unit*>(solo.Units().Get(wf))->bondSuccess = true;
        for (int f = 0; f < 1; ++f) {
            if (f > 0) Run(solo, world, {}, 2.05f);
            const_cast<Unit*>(solo.Units().Get(wf))->position = {sp.x + 70.0f, sp.y};
            int slot = -1;
            for (int i = 0; i < Inventory::kHotbar; ++i) {
                if (solo.GetPlayer().Items().Slot(i).id == ItemId::Berries) { slot = i; break; }
            }
            if (slot >= 0) solo.SelectSlot(slot);
            GameSession::FrameInput in;
            in.usePressed = true;
            in.aimWorld = solo.Units().Get(wf)->position;
            solo.Update(0.016f, in, world);
        }
        Run(solo, world, {}, 0.6f);
        Check(solo.HasPet() && solo.ActivePet().Data()->id == "red_fox",
              "taming with no active pet sets the new Spirit pet as active");
    }

    // Save/load: the same pet is registered once across repeated loads.
    {
        inv.Add(ItemId::FrostBerry, 4);
        inv.Add(ItemId::GlowGrub, 3);
        const nlohmann::json saveV3 = session.CaptureSave(world);
        GameSession loaded;
        loaded.SetWildlife(&wdb);
        loaded.Init(cfg, eq, &db, world, nullptr);
        std::string err;
        Check(loaded.RestoreSave(saveV3, world, &err), "v3 save restores cleanly: " + err);
        Check(loaded.GetPlayer().Items().Count(ItemId::FrostBerry) >= 4 &&
                  loaded.GetPlayer().Items().Count(ItemId::GlowGrub) >= 3,
              "new taming foods persist across Save/Load");
        Check(loaded.PetCollection().size() == 6, "all 6 tamed pets persist across Save/Load");

        // Load again -> no duplicates!
        const nlohmann::json saveAgain = loaded.CaptureSave(world);
        Check(loaded.RestoreSave(saveAgain, world, &err) && loaded.PetCollection().size() == 6,
              "multiple Save/Load cycles do not create duplicate pets");

        nlohmann::json legacy = saveV3;
        legacy.erase("collection");
        legacy["inventory"] = nlohmann::json::array();
        for (int version : {1, 2}) {
            const std::string envelope = nlohmann::json{
                {"format", "elymon-save"}, {"version", version}, {"savedAt", "2026-12-01 00:00:00"},
                {"checksum", SaveManager::Checksum(legacy)}, {"data", legacy}}.dump();
            nlohmann::json data;
            Check(SaveManager::Validate(envelope, &data, &err) == SaveManager::LoadStatus::Ok &&
                      loaded.RestoreSave(data, world, &err) && loaded.PetCollection().size() == 1 &&
                      loaded.OwnsPetSpecies("red_fox"),
                  "save v" + std::to_string(version) + " migrates the active pet into its collection");
        }
    }
}

void TestPetSwap(const PetDatabase& db) {
    std::printf("\n== Pet Collection & Swap (Phase 4F) ==\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    EquipmentConfig eq;
    LoadEquipmentConfig(Paths::Data("equipment.json"), eq);
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, eq, &db, world, nullptr);
    const auto activeId = [&]() { return session.HasPet() ? session.ActivePet().Data()->id : std::string(); };
    const auto start = [&]() {
        session.StartNewRun(world, "red_fox", "Swapper");
        session.DevClearWildlife();
        session.OwnPet("cheetah", 1);
        session.OwnPet("otter", 6);
        session.DevAddPetLevels(15);  // the fox: Lv 16
        for (const SkillSlot s : {SkillSlot::Q, SkillSlot::Q, SkillSlot::E, SkillSlot::F, SkillSlot::R}) session.UpgradeSkill(s);
    };
    start();

    // --- Refusals change nothing ---
    Check(session.EquipPet("pangolin", world) == PetSwapBlock::NotOwned && session.EquipPet("red_fox", world) == PetSwapBlock::AlreadyActive &&
              session.EquipPet("nothing", world) == PetSwapBlock::NotOwned && activeId() == "red_fox" && session.PetSwitchCooldown() == 0.0f,
          "unowned / already active / unknown pets are refused without starting the timer");

    // --- Swap keeps HP, ranks, EXP, points and cooldowns; spamming is refused ---
    session.ActivePet().AddExperience(77);
    session.ActivePet().TakeDamage(60.0f);
    session.ActivePet().StartCooldown(SkillSlot::R, 70.0f);
    const float hp = session.ActivePet().Hp();
    const int exp = session.ActivePet().Experience(), points = session.ActivePet().AvailableSkillPoints();
    Check(session.EquipPet("cheetah", world) == PetSwapBlock::None && activeId() == "cheetah" &&
              session.PetSwitchCooldown() == GameSession::kPetSwitchCooldown,
          "Equip Pet swaps at once and starts the 15 s cooldown");
    Check(session.PetCollection().size() == 3, "a swap never adds or loses a pet");
    CollisionSystem collision;
    const float gap = Distance(session.ActivePet().position, session.GetPlayer().Position());
    Check(gap < 200.0f && gap >= session.ActivePet().Radius() + session.GetPlayer().Radius() &&
              !collision.Overlaps(world, session.ActivePet().position, session.ActivePet().Radius(), 1.0f),
          "the new pet appears on free ground beside the player");
    bool refused = true;
    for (int i = 0; i < 120; ++i) {
        const float before = session.PetSwitchCooldown();
        refused = refused && session.EquipPet(i % 2 == 0 ? "red_fox" : "otter", world) == PetSwapBlock::Cooldown &&
                  session.PetSwitchCooldown() == before && activeId() == "cheetah";
        session.Update(kStep, {}, world);
    }
    Check(refused, "spamming swap during the cooldown changes nothing");
    Run(session, world, {}, 14.1f);
    Check(session.PetSwitchCooldown() == 0.0f && session.CanEquipPet("red_fox") == PetSwapBlock::None, "after 15 s of play the swap is ready again");
    const GameSession::OwnedPetRecord* fox = session.PetRecord("red_fox");
    Check(fox != nullptr && std::fabs(fox->hp - hp) < 0.01f, "a pet in reserve does not regenerate HP");
    Check(fox != nullptr && std::fabs(fox->cooldowns[3] - (70.0f - 16.1f)) < 0.2f, "its skill cooldowns keep running with game time");
    Check(session.EquipPet("red_fox", world) == PetSwapBlock::None, "swap back");
    const Pet& back = session.ActivePet();
    Check(back.Level() == 16 && back.Experience() == exp && back.AvailableSkillPoints() == points && back.SkillRank(SkillSlot::Q) == 2 &&
              back.SkillRank(SkillSlot::E) == 1 && back.SkillRank(SkillSlot::F) == 1 && back.SkillRank(SkillSlot::R) == 1 &&
              std::fabs(back.Hp() - hp) < 0.01f && std::fabs(back.CooldownRemaining(SkillSlot::R) - 53.9f) < 0.2f &&
              std::fabs(back.CooldownTotal(SkillSlot::R) - 70.0f) < 0.01f,
          "level, EXP, ranks, points, HP and the remaining cooldown come back with it");

    // --- Emerging: short, harmless, then fully usable ---
    Check(session.Skills().CanCast(session.ActivePet(), SkillSlot::Q) == CastResult::CannotAct, "a pet still forming cannot cast");
    Run(session, world, {}, Pet::kEmergeSeconds + 0.1f);
    Check(session.Skills().CanCast(session.ActivePet(), SkillSlot::Q) == CastResult::Cast, "...and is usable right after");

    // --- Busy: casting, charging the Ultimate, dashing ---
    start();
    session.DevCast(SkillSlot::Q, Add(session.ActivePet().position, {200.0f, 0.0f}));
    Check(session.EquipPet("cheetah", world) == PetSwapBlock::Busy && activeId() == "red_fox", "no swap while a skill is being cast");
    Run(session, world, {}, 1.0f);
    session.DevCast(SkillSlot::R, Add(session.ActivePet().position, {200.0f, 0.0f}));
    Check(session.ActivePet().Charging() && session.EquipPet("cheetah", world) == PetSwapBlock::Busy &&
              session.PetSwitchCooldown() == 0.0f && session.ActivePet().Charging(),
          "no swap while the Ultimate charges; the charge goes on");
    Run(session, world, {}, 1.5f);
    session.DevCast(SkillSlot::F, Add(session.ActivePet().position, {200.0f, 0.0f}));
    Check(session.ActivePet().dashing && session.EquipPet("cheetah", world) == PetSwapBlock::Busy && session.ActivePet().dashing,
          "no swap during a dash");
    Run(session, world, {}, 1.5f);
    Check(session.CanEquipPet("cheetah") == PetSwapBlock::None, "free again when the dash is over");

    // --- Knock-outs, both directions ---
    start();
    session.ActivePet().TakeDamage(1.0e6f);
    Check(session.ActivePet().IsKnockedOut() && session.EquipPet("cheetah", world) == PetSwapBlock::None && activeId() == "cheetah" &&
              !session.ActivePet().IsKnockedOut(),
          "a healthy pet can replace a knocked-out one");
    Check(session.PetRecord("red_fox")->knockedOutFor > 0.0f && session.EquipPet("red_fox", world) == PetSwapBlock::KnockedOut,
          "the knocked-out pet cannot be equipped");
    session.ActivePet().TakeDamage(1.0e6f);
    Check(session.EquipPet("otter", world) == PetSwapBlock::Cooldown, "a second knock-out still waits for the 15 s");
    Run(session, world, {}, 15.1f);
    Check(session.EquipPet("otter", world) == PetSwapBlock::None && activeId() == "otter", "...then the next healthy pet is available");
    Run(session, world, {}, cfg.pets.respawnSeconds);
    fox = session.PetRecord("red_fox");
    const float foxMax = session.BuildPet(*fox).MaxHp();
    Check(fox->knockedOutFor == 0.0f && std::fabs(fox->hp - foxMax) < 0.01f && activeId() == "otter",
          "the knock-out timer runs in reserve; the pet recovers without taking over");

    // --- Passives follow the active pet only ---
    start();
    session.EquipPet("cheetah", world);
    Run(session, world, {}, Pet::kEmergeSeconds + 0.3f);
    Check(session.GetPlayer().Status().Has(StatusType::Haste), "Cheetah's passive speeds the player up");
    Run(session, world, {}, 15.0f);
    session.EquipPet("red_fox", world);
    Check(!session.GetPlayer().Status().Has(StatusType::Haste), "its passive ends with the swap");
    Run(session, world, {}, 2.0f);
    Check(!session.GetPlayer().Status().Has(StatusType::Haste) && !session.GetPlayer().Status().Has(StatusType::Regeneration),
          "pets in reserve give no passive");

    // --- Leftover attacks: damage yes, EXP for the wrong pet no ---
    start();
    session.DevClearWildlife();
    UnitSystem& units = const_cast<UnitSystem&>(session.Units());
    const Vector2 far = Add(session.GetPlayer().Position(), {420.0f, 0.0f});
    int boar = session.DevSpawnWild("wild_boar", far);
    const int foxTag = session.ActivePet().Tag();
    units.ApplyStatus(boar, StatusType::Burn, 6.0f, 4000.0f, 0.0f, 1, foxTag);
    session.EquipPet("cheetah", world);
    const int foxExp = session.PetRecord("red_fox")->experience;
    const int playerExp = session.GetPlayer().Experience(), playerLevel = session.GetPlayer().Level();
    Run(session, world, {}, 1.5f);
    Check(!session.Units().IsAlive(boar), "a burn left by the recalled pet still finishes the animal");
    Check(session.ActivePet().Experience() == 0 && session.ActivePet().Level() == 1, "the new pet gets no EXP for it");
    Check(session.PetRecord("red_fox")->experience == foxExp, "a pet in reserve gets no combat EXP");
    Check(session.GetPlayer().Level() > playerLevel || session.GetPlayer().Experience() > playerExp, "the player is rewarded as usual");
    boar = session.DevSpawnWild("wild_boar", far);
    session.DevDamageWild(boar, 1.0e6f, false);
    Check(session.ActivePet().Experience() > 0 || session.ActivePet().Level() > 1, "the active pet earns its own kills");

    start();
    session.DevClearWildlife();
    boar = session.DevSpawnWild("wild_boar", far);
    session.DevDamageWild(boar, 5.0f, false);  // touched by the fox
    session.EquipPet("otter", world);
    const int otterLevel = session.ActivePet().Level(), otterExp = session.ActivePet().Experience();
    session.DevDamageWild(boar, 1.0e6f, true);
    Check(session.ActivePet().Level() == otterLevel && session.ActivePet().Experience() == otterExp,
          "the old pet's hits are not an assist for the new one");

    start();
    session.DevClearWildlife();
    session.GetPlayer().Status().Apply(StatusType::Shield, 8.0f, 50.0f, 0.0f, 1, false, foxTag);
    session.EquipPet("cheetah", world);
    Run(session, world, {}, 0.2f);
    boar = session.DevSpawnWild("wild_boar", far);
    session.DevDamageWild(boar, 1.0e6f, true);
    Check(session.ActivePet().Experience() == 0 && session.GetPlayer().Status().Has(StatusType::Shield),
          "a shield left by the old pet stays, but is not the new pet's support");

    // --- Apples in flight come back ---
    start();
    session.GetPlayer().Items().Add(ItemId::Apple, 5);
    const int apples = session.GetPlayer().Items().Count(ItemId::Apple);
    for (int i = 0; i < Inventory::kHotbar; ++i) {
        if (session.GetPlayer().Items().Slot(i).id == ItemId::AppleCrossbow) session.SelectSlot(i);
    }
    GameSession::FrameInput shoot;
    shoot.usePressed = true;
    shoot.aimWorld = session.ActivePet().position;
    session.Update(0.001f, shoot, world);
    Check(session.GetPlayer().Items().Count(ItemId::Apple) == apples - 1, "an apple flies to the pet");
    session.EquipPet("cheetah", world);
    Run(session, world, {}, 1.5f);
    Check(session.GetPlayer().Items().Count(ItemId::Apple) == apples && session.ActivePet().Experience() == 0,
          "an apple meant for the recalled pet returns instead of feeding the new one");

    // --- Player death and biome rotation ---
    start();
    session.EquipPet("cheetah", world);
    Run(session, world, {}, 5.0f);
    const float left = session.PetSwitchCooldown();
    session.DevKillPlayer();
    Run(session, world, {}, 3.0f);
    Check(session.PlayerDead() && session.CanEquipPet("red_fox") == PetSwapBlock::PlayerDead && session.PetSwitchCooldown() == left,
          "no swap and no timer on the Death Screen");
    session.Respawn(world);
    Check(activeId() == "cheetah" && session.PetCollection().size() == 3, "pets survive the player's death");
    Run(session, world, {}, 15.0f);
    Check(session.EquipPet("red_fox", world) == PetSwapBlock::None, "swap works again after the respawn");
    session.DevForceShift(world);
    Run(session, world, {}, 1.0f);
    Run(session, world, {}, 14.2f);
    Check(session.EquipPet("otter", world) == PetSwapBlock::None && activeId() == "otter", "swap works around a biome shift");
    Run(session, world, {}, 1.0f);
    Check(!collision.Overlaps(world, session.ActivePet().position, session.ActivePet().Radius(), 4.0f), "...on free ground of the new layout");

    // --- Save v4 and migration of older saves ---
    start();
    session.ActivePet().TakeDamage(30.0f);
    session.ActivePet().StartCooldown(SkillSlot::E, 40.0f);
    session.EquipPet("cheetah", world);
    Run(session, world, {}, 4.0f);
    const nlohmann::json v4 = session.CaptureSave(world);
    GameSession other;
    other.SetWildlife(&wdb);
    other.Init(cfg, eq, &db, world, nullptr);
    std::string err;
    Check(other.RestoreSave(v4, world, &err), "v4 save restores: " + err);
    const GameSession::OwnedPetRecord* r = other.PetRecord("red_fox");
    Check(other.HasPet() && other.ActivePet().Data()->id == "cheetah" && other.PetCollection().size() == 3 &&
              std::fabs(other.PetSwitchCooldown() - session.PetSwitchCooldown()) < 0.01f,
          "Continue keeps the active pet, the collection and the remaining swap cooldown");
    Check(r != nullptr && r->level == 16 && std::fabs(r->cooldowns[1] - 36.0f) < 0.3f && r->ranks[0] == 2 && r->origin == PetOrigin::Starter &&
              r->evolution == session.PetRecord("red_fox")->evolution && other.PetRecord("cheetah")->origin == PetOrigin::Tamed,
          "...and each pet's progress, cooldowns, origin and evolution");
    nlohmann::json v3 = v4;
    v3.erase("petSwitchCooldown");
    for (nlohmann::json* e : {&v3["pet"], &v3["collection"][0], &v3["collection"][1], &v3["collection"][2]}) {
        for (const char* key : {"cooldowns", "cooldownTotals", "origin", "evolution"}) e->erase(key);
    }
    Check(other.RestoreSave(v3, world, &err), "v3 save with several tamed pets restores: " + err);
    Check(other.PetCollection().size() == 3 && other.PetRecord("red_fox")->level == 16 && other.PetRecord("red_fox")->origin == PetOrigin::Starter &&
              other.PetRecord("otter")->level == 6 && other.PetSwitchCooldown() == 0.0f &&
              other.EquipPet("red_fox", world) == PetSwapBlock::None,
          "...every pet is there and can be equipped at once");
    const auto rejects = [&](const std::function<void(nlohmann::json&)>& damage) {
        nlohmann::json bad = v4;
        damage(bad);
        const std::string before = other.ActivePet().Data()->id;
        return !other.RestoreSave(bad, world, &err) && other.ActivePet().Data()->id == before;
    };
    Check(rejects([](nlohmann::json& j) { j["collection"][0]["cooldowns"] = {1, 2}; }) &&
              rejects([](nlohmann::json& j) { j["collection"][1]["origin"] = "bought"; }) &&
              rejects([](nlohmann::json& j) { j["pet"]["evolution"] = "godlike"; }) &&
              rejects([](nlohmann::json& j) { j["petSwitchCooldown"] = "soon"; }),
          "damaged 4F fields are rejected without touching the run");
    nlohmann::json charge = v4;
    charge["petSwitchCooldown"] = 9999.0;
    Check(other.RestoreSave(charge, world, &err) && other.PetSwitchCooldown() == GameSession::kPetSwitchCooldown, "the saved swap cooldown is clamped to 15 s");
}

void TestBasePets(const PetDatabase& db) {
    std::printf("\n== Base Pet Expansion (30 pets, 20%% taming, Advanced Pet Shop) ==\n");
    auto Lower = [](const char* text) {
        std::string s = text;
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };
    // 1. Roster: 30 pets, 5 per element, every pet has a full and unique kit.
    const Element elements[] = {Element::Fire, Element::Ice, Element::Water, Element::Earth, Element::Lightning, Element::Poison};
    Check(std::count_if(db.Pets().begin(), db.Pets().end(), [](const PetData& p) { return !p.IsMythicalForm(); }) == 30,
          "pets.json holds 30 Base Pets");
    for (Element e : elements) {
        Check(db.OfElement(e).size() == 5, std::string("5 pets of element ") + ElementName(e));
    }
    std::set<std::string> skillIds;
    int kitSkills = 0, beastSkills = 0, shopPets = 0, badShop = 0, badKit = 0;
    for (const PetData& p : db.Pets()) {
        if (p.IsMythicalForm()) continue;  // the Mythical forms (2026-12-09) are tested on their own
        std::vector<std::string> kit{p.basicAttack, p.passive};
        for (const std::string& s : p.skills) kit.push_back(s);
        for (const std::string& id : kit) {
            const SkillData* s = id.empty() ? nullptr : db.Skill(id);
            if (s == nullptr) { ++badKit; continue; }
            ++kitSkills;
            skillIds.insert(id);
            if (!p.starter && !s->fx.empty()) ++beastSkills;
        }
        if (p.starter) continue;
        ++shopPets;
        const std::string want = Lower(ElementName(p.element)) + "_shard";
        if (p.shopPrice != 850 || p.shopItem != want || ItemFromKey(p.shopItem) == ItemId::None) ++badShop;
    }
    Check(badKit == 0 && kitSkills == 30 * 6, "every pet has Basic, Passive, Q, E, F and R");
    Check(skillIds.size() == static_cast<size_t>(kitSkills), "no two pets share a skill (unique kits)");
    Check(shopPets == 24 && beastSkills == 24 * 6, "24 new pets, all 144 of their skills use the beast VFX/SFX");
    Check(badShop == 0, "every new pet costs 850 Gold + 1 matching element shard");

    // 2. Taming: each new pet has a wild species with a 20% bond; the starters' species keep their chance.
    WildlifeDatabase wdb;
    Check(wdb.Load(Paths::Data("wildlife.json")), "wildlife.json loads");
    int linked = 0, badChance = 0;
    for (const PetData& p : db.Pets()) {
        for (const WildSpecies& s : wdb.Species()) {
            if (s.tame != p.id || !s.IsTameable()) continue;
            ++linked;
            if (!p.starter && std::abs(s.tameChance - 0.2f) > 1e-4f) ++badChance;
            if (p.starter && std::abs(s.tameChance - 0.2f) < 1e-4f) ++badChance;
            break;
        }
    }
    Check(linked == 30, "all 30 pets can be tamed from a wild species");
    Check(badChance == 0, "new pets bond at 20% per tame, starter species unchanged");

    // 3. Attuned shards in the Shop: Gold + Elemental Shard + a material.
    const std::vector<ShopOffer> offers = LoadShopOffers(Paths::Data("economy.json"));
    int shardOffers = 0;
    for (Element e : elements) {
        const ItemId shard = ItemFromKey(Lower(ElementName(e)) + "_shard");
        for (const ShopOffer& o : offers) {
            if (o.item == shard && o.buyGold > 0 && o.costItem == ItemId::ElementalShard && o.costCount == 1 &&
                o.costItem2 != ItemId::None && o.costCount2 > 0) {
                ++shardOffers;
            }
        }
    }
    Check(shardOffers == 6, "the Shop sells all 6 attuned shards");
    {
        Inventory inv;
        ShopOffer fire{};
        for (const ShopOffer& o : offers) if (o.item == ItemId::FireShard) fire = o;
        inv.gold = fire.buyGold;
        inv.Add(ItemId::ElementalShard, 1);
        Check(Trade(inv, fire, TradeSide::Buy) == TradeResult::InsufficientItems && inv.gold == fire.buyGold,
              "attuned shard needs its material too; nothing is taken");
        inv.Add(fire.costItem2, fire.costCount2);
        Check(Trade(inv, fire, TradeSide::Buy) == TradeResult::Success && inv.gold == 0 &&
                  inv.Count(ItemId::FireShard) == 1 && inv.Count(ItemId::ElementalShard) == 0 &&
                  inv.Count(fire.costItem2) == 0,
              "buying a Fire Shard takes Gold, the Elemental Shard and the material once");
    }

    // 4. Advanced Pet Shop: lock, unlock at Lv 25, buy once.
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    EquipmentConfig eq;
    LoadEquipmentConfig(Paths::Data("equipment.json"), eq);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, eq, &db, world, nullptr);
    session.StartNewRun(world, "red_fox", "Buyer");
    Check(session.PetShopMask() == 0, "a new run starts with every pet page locked");
    Check(session.CheckBuyPet("red_fox") == PetBuyResult::NotForSale, "starters are not sold");
    Check(session.CheckBuyPet("polar_bear") == PetBuyResult::Locked, "Ice page locked without a Lv 25 Ice pet");
    session.OwnPet("arctic_fox", 24);
    session.CheckPetShopUnlocks(false);
    Check(!session.PetShopUnlocked(Element::Ice), "a Lv 24 Ice pet does not open the Ice page");
    session.OwnPet("snowy_owl", 25);
    session.CheckPetShopUnlocks(false);
    Check(session.PetShopUnlocked(Element::Ice) && !session.PetShopUnlocked(Element::Fire),
          "a Lv 25 Ice pet opens only the Ice page");
    Inventory& inv = session.GetPlayer().Items();
    inv.gold = 900;
    Check(session.CheckBuyPet("polar_bear") == PetBuyResult::NoItem && inv.gold == 900,
          "no Ice Shard: Buy refused, nothing paid");
    inv.Add(ItemId::IceShard, 1);
    inv.gold = 849;
    Check(session.CheckBuyPet("polar_bear") == PetBuyResult::NoGold, "849 Gold is not enough");
    inv.gold = 900;
    Check(session.BuyPet("polar_bear", world) == PetBuyResult::Success && inv.gold == 50 &&
              inv.Count(ItemId::IceShard) == 0 && session.OwnsPetSpecies("polar_bear"),
          "buying Polar Bear takes 850 Gold + 1 Ice Shard once");
    inv.gold = 900;
    inv.Add(ItemId::IceShard, 1);
    Check(session.BuyPet("polar_bear", world) == PetBuyResult::Owned && inv.gold == 900 &&
              inv.Count(ItemId::IceShard) == 1,
          "a second purchase of the same pet is blocked and costs nothing");
    Check(session.CheckBuyPet("arctic_fox") == PetBuyResult::Owned, "a tamed pet cannot be bought again");
    const GameSession::OwnedPetRecord* bear = nullptr;
    for (const auto& r : session.PetCollection()) if (r.id == "polar_bear") bear = &r;
    Check(bear != nullptr && bear->level == GameSession::kShopPetLevel && bear->origin == PetOrigin::Purchased &&
              std::abs(session.BuildPet(*bear).MaxHp() - bear->hp) < 0.01f && session.BuildPet(*bear).AvailableSkillPoints() > 0,
          "the bought pet joins the collection at Lv 25 as Purchased, full HP, Skill Points to spend");

    // 5. Save/load keeps the open pages and the Purchased origin; old saves rebuild the pages.
    const nlohmann::json saved = session.CaptureSave(world);
    GameSession loaded;
    loaded.SetWildlife(&wdb);
    loaded.Init(cfg, eq, &db, world, nullptr);
    std::string err;
    Check(loaded.RestoreSave(saved, world, &err) && loaded.PetShopUnlocked(Element::Ice) &&
              !loaded.PetShopUnlocked(Element::Fire),
          "save/load keeps the opened Ice page: " + err);
    bool purchased = false;
    for (const auto& r : loaded.PetCollection()) purchased |= r.id == "polar_bear" && r.origin == PetOrigin::Purchased;
    Check(purchased, "save/load keeps the Purchased origin");
    // Shop pets bought when they still joined at Lv 1 catch up on load; tamed pets keep their level.
    nlohmann::json early = saved;
    for (auto& e : early["collection"]) {
        if (e["id"] == "polar_bear") { e["level"] = 9; e["experience"] = 675; e["hp"] = 5.0f; e["ranks"] = {1, 1, 0, 0}; e["knockedOutFor"] = 8.0f; }
    }
    GameSession caught;
    caught.SetWildlife(&wdb);
    caught.Init(cfg, eq, &db, world, nullptr);
    Check(caught.RestoreSave(early, world, &err), "a save with a low-level shop pet loads: " + err);
    const GameSession::OwnedPetRecord* grown = caught.PetRecord("polar_bear");
    const GameSession::OwnedPetRecord* tamed = caught.PetRecord("arctic_fox");
    Check(grown != nullptr && grown->level == GameSession::kShopPetLevel && grown->experience == 0 && grown->knockedOutFor == 0.0f &&
              std::abs(caught.BuildPet(*grown).MaxHp() - grown->hp) < 0.01f && caught.BuildPet(*grown).SkillRank(SkillSlot::E) == 1,
          "a shop pet saved below Lv 25 is raised to Lv 25, healed, with its spent ranks kept");
    Check(tamed != nullptr && tamed->level == 24, "a tamed pet keeps its own level");
    nlohmann::json legacy = saved;
    legacy.erase("petShop");
    GameSession old;
    old.SetWildlife(&wdb);
    old.Init(cfg, eq, &db, world, nullptr);
    Check(old.RestoreSave(legacy, world, &err) && old.PetShopUnlocked(Element::Ice) && old.PetShopMask() == 1u << 1,
          "a save from before the shop opens the pages its Lv 25 pets earned");

    // 6. Owner review 2026-12-07: Jaguar replaces the Gray Wolf, lightning shots look electric, signature
    //    web / toxin rain zones, critical hits, and Base Pets are bigger and stronger than the starters.
    std::printf("\n== Base Pet review (Jaguar, lightning shots, web, toxin rain, size) ==\n");
    Check(db.Pet("gray_wolf") == nullptr && db.Pet("jaguar") != nullptr && db.Pet("jaguar")->element == Element::Lightning,
          "the Jaguar replaces the Gray Wolf in the Lightning line-up");
    const SkillData* skull = db.Skill("skull_crusher");
    Check(skull != nullptr && db.Pet("jaguar")->skills[0] == "skull_crusher" && skull->fx == "skull" && skull->Get("blink", 0) > 0.0f &&
              skull->Get("stunDuration", 0) >= 0.9f && skull->Get("critPct", 0) >= 35.0f && skull->Get("critMultiplier", 0) >= 2.0f,
          "Jaguar Q Skull Crusher: springs onto the prey, stuns and crits often for double damage");
    const SkillData* ambush = db.Skill("thunder_ambush");
    const SkillData* cheetahR = db.Skill(db.Pet("cheetah")->skills[3]);
    Check(ambush != nullptr && cheetahR != nullptr && ambush->behavior != cheetahR->behavior,
          "Jaguar R is a different kind of skill from the Cheetah's storm");
    bool wolfTame = false, jaguarWild = false;
    for (const WildSpecies& s : wdb.Species()) {
        wolfTame |= s.id == "wolf" && s.IsTameable();
        jaguarWild |= s.id == "jaguar" && s.tame == "jaguar" && s.enabled && s.art == "wild_jaguar";
    }
    Check(!wolfTame && jaguarWild, "wild jaguars roam (and bond at 20%); wolves are no longer tameable");
    Check(db.Skill("talon_feather")->look == "stormFeather" && db.Skill("feather_volley")->look == "stormFeather" &&
              db.Skill("gale_feathers")->look == "stormFeather" && db.Skill("shock_pulse")->look == "plasma" &&
              db.Skill("web_shot")->look == "webBall",
          "eagle / falcon feathers and the eel's pulse use lightning shots, the tarantula throws silk");
    float maxStarter = 0.0f, minNew = 1e9f, minNewHp = 1e9f;
    for (const PetData& p : db.Pets()) {
        if (p.IsMythicalForm()) continue;
        if (p.starter) maxStarter = std::max(maxStarter, p.radius);
        else { minNew = std::min(minNew, p.radius); minNewHp = std::min(minNewHp, p.mythical.hp); }
    }
    Check(minNew > maxStarter, "every Base Pet is bigger than every starter");
    Check(minNewHp >= 950.0f, "every Base Pet reaches at least the starters' Lv 40 HP");
    {
        // Critical hits: same payload, many hits, roughly the chance asked for, double damage.
        UnitSystem units;
        EffectsSystem fx;
        CombatSystem combat;
        int crits = 0, hits = 0;
        HitPayload h;
        h.damage = 10.0f;
        h.critChance = 0.5f;
        h.critMultiplier = 2.0f;
        for (int i = 0; i < 200; ++i) {
            Unit target;
            target.kind = UnitKind::Wild;
            target.hp = target.maxHp = 10000.0f;
            const int id = units.AddUnit(target);
            const float before = units.Get(id)->hp;
            combat.ApplyHit(id, h, {-10.0f, 0.0f}, units, fx);
            const float lost = before - units.Get(id)->hp;
            ++hits;
            crits += lost > 15.0f ? 1 : 0;
            units.Clear();
        }
        Check(crits > 70 && crits < 130, "a 50% critical chance crits about half the time (" + std::to_string(crits) + "/200)");
    }
    {
        // Owner 2026-12-09: an R dash stops on the enemy right in front (cursor beyond it) instead of running
        // its full distance past it; with no enemy it runs to the cursor, clamped to its distance.
        SkillSystem skills;
        skills.Init(&db, &cfg.pets);
        int stopped = 0, toCursor = 0, ignoresSide = 0;
        for (const char* id : {"arctic_fox", "reindeer", "rhinoceros", "armadillo", "jaguar", "peregrine_falcon"}) {
            Pet pet;
            pet.Init(db.Pet(id), cfg.pets, 40);
            pet.position = {1000.0f, 1000.0f};
            const SkillData* r = skills.Skill(pet, SkillSlot::R);
            if (r == nullptr || r->behavior != SkillBehavior::Dash) continue;
            const float maxDist = r->Get("dashDistance", 2);
            UnitSystem units;
            const SkillSystem::DashPlan empty = skills.PlanDash(pet, *r, 2, {1150.0f, 1000.0f}, units);
            toCursor += std::fabs(empty.distance - 150.0f) < 1.0f && empty.target < 0 ? 1 : 0;
            Unit side;
            side.kind = UnitKind::Wild;
            side.radius = 30.0f;
            side.position = {1000.0f, 1300.0f};  // off to the side: not in the way
            units.AddUnit(side);
            ignoresSide += skills.PlanDash(pet, *r, 2, {1600.0f, 1000.0f}, units).target < 0 ? 1 : 0;
            Unit front = side;
            front.position = {1160.0f, 1000.0f};
            const int frontId = units.AddUnit(front);
            const SkillSystem::DashPlan plan = skills.PlanDash(pet, *r, 2, {1600.0f, 1000.0f}, units);
            stopped += plan.target == frontId && plan.distance < 160.0f && plan.distance < maxDist * 0.5f &&
                               plan.direction.x > 0.99f
                           ? 1
                           : 0;
        }
        Check(stopped == 6, "every R dash stops on the enemy right in front, not past it (" + std::to_string(stopped) + "/6)");
        Check(toCursor == 6, "with no enemy an R dash runs to a near cursor, not its full distance (" + std::to_string(toCursor) + "/6)");
        Check(ignoresSide == 6, "an R dash ignores an enemy off to the side (" + std::to_string(ignoresSide) + "/6)");
        // The rebalanced R cooldowns (owner 2026-12-09): rank 3 (Lv 40) as asked, rank 1 (Lv 10) longer.
        const std::pair<const char*, float> lv40[] = {{"glacial_bloom", 15}, {"frostfall_pounce", 20}, {"northern_stampede", 20},
                                                      {"river_ambush", 37}, {"kraken_embrace", 36}, {"tidal_pincers", 36},
                                                      {"stampede_quake", 40}, {"titan_quake", 43}, {"burrow_eruption", 36},
                                                      {"silk_cocoon", 32}, {"primal_frenzy", 36}};
        int cdOk = 0;
        for (const auto& [sid, cd] : lv40) {
            const SkillData* s = db.Skill(sid);
            cdOk += s != nullptr && std::fabs(s->Get("cooldown", 2) - cd) < 0.01f && s->Get("cooldown", 0) >= cd * 1.35f &&
                            s->Get("cooldown", 1) > cd && s->Get("cooldown", 1) < s->Get("cooldown", 0)
                        ? 1
                        : 0;
        }
        Check(cdOk == 11, "11 rebalanced R cooldowns: Lv 40 as asked, Lv 10 about 1.4x longer (" + std::to_string(cdOk) + "/11)");
    }
    // Old saves: a Gray Wolf in the collection comes back as a Jaguar.
    nlohmann::json wolfSave = saved;
    for (auto& e : wolfSave["collection"]) {
        if (e["id"] == "polar_bear") e["id"] = "gray_wolf";
    }
    GameSession migrated;
    migrated.SetWildlife(&wdb);
    migrated.Init(cfg, eq, &db, world, nullptr);
    bool jaguarOwned = false;
    const bool restored = migrated.RestoreSave(wolfSave, world, &err);
    for (const auto& r : migrated.PetCollection()) jaguarOwned |= r.id == "jaguar";
    Check(restored && jaguarOwned, "a saved Gray Wolf loads as a Jaguar: " + err);
    {
        // Review 2 (2026-12-07): every Base Pet has its own hit mark; starters and wild animals have none,
        // the scope restores the previous pet, and a hit never uses the Execution Cleaver's spark burst.
        EffectsSystem fx;
        int marked = 0, newPets = 0;
        for (const PetData& p : db.Pets()) {
            if (p.starter || p.IsMythicalForm()) continue;
            const vfx::BeastSignature sig(p.id);
            ++newPets;
            marked += vfx::BeastSignatureHit(fx, p.element, {0.0f, 0.0f}, 0.0f, 30.0f, 1.0f) ? 1 : 0;
        }
        Check(newPets == 24 && marked == 24, "all 24 Base Pets have a personal hit mark (" + std::to_string(marked) + ")");
        bool starterNone = true;
        for (const char* id : {"red_fox", "snowy_owl", "otter", "pangolin", "cheetah", "cobra", ""}) {
            const vfx::BeastSignature sig(id);
            starterNone = starterNone && !vfx::BeastSignatureHit(fx, Element::Fire, {0.0f, 0.0f}, 0.0f, 30.0f, 1.0f);
        }
        Check(starterNone, "starters (and no pet) get no Base Pet hit mark");
        {
            const vfx::BeastSignature outer("lion");
            { const vfx::BeastSignature inner("jaguar"); }
            Check(vfx::CurrentBeastSignature() == "lion", "a nested signature scope restores the outer pet");
        }
        Check(vfx::CurrentBeastSignature().empty(), "no signature is left set after the scope");
    }
}

// How long (ms) a sound rings on one high note: the "ting" of a bell or chime. Short frames are compared: the note is
// there while a single narrow peak above 700 Hz carries most of that band, stays within 3 % of its pitch and is not far
// below the loudest moment. Noise, cracks and bubbles (whose pitch keeps moving) score almost nothing.
float RingingMs(const sfx::Buffer& b) {
    constexpr int N = 2048, kHop = 512;
    const auto spectrum = [](std::vector<std::complex<float>>& a) {  // radix-2 FFT
        for (std::size_t i = 1, j = 0; i < a.size(); ++i) {
            std::size_t bit = a.size() >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap(a[i], a[j]);
        }
        for (std::size_t len = 2; len <= a.size(); len <<= 1) {
            const std::complex<float> w = std::polar(1.0f, -6.2831853f / static_cast<float>(len));
            for (std::size_t i = 0; i < a.size(); i += len) {
                std::complex<float> k(1.0f, 0.0f);
                for (std::size_t j = 0; j < len / 2; ++j, k *= w) {
                    const std::complex<float> u = a[i + j], v = a[i + j + len / 2] * k;
                    a[i + j] = u + v;
                    a[i + j + len / 2] = u - v;
                }
            }
        }
    };
    struct Frame { int bin = 0; float peak = 0.0f, band = 0.0f, all = 0.0f; };
    std::vector<Frame> frames;
    const float hz = static_cast<float>(sfx::kRate) / N;
    float loudest = 0.0f;
    for (std::size_t at = 0; at == 0 || at + N <= b.size(); at += kHop) {
        std::vector<std::complex<float>> a(N);
        for (int i = 0; i < N; ++i) {
            const float s = at + i < b.size() ? b[at + static_cast<std::size_t>(i)] : 0.0f;
            a[static_cast<std::size_t>(i)] = s * (0.5f - 0.5f * std::cos(6.2831853f * static_cast<float>(i) / N));
        }
        spectrum(a);
        Frame f;
        const auto power = [&](int k) { return std::norm(a[static_cast<std::size_t>(k)]); };
        for (int k = 2; k < N / 2 - 2; ++k) {
            f.all += power(k);
            if (static_cast<float>(k) * hz < 700.0f) continue;
            f.band += power(k);
            const float p = power(k - 1) + power(k) + power(k + 1);
            const bool top = power(k) >= power(k - 1) && power(k) >= power(k + 1);  // not the slope of a lower sound
            if (top && p > f.peak) { f.peak = p; f.bin = k; }
        }
        loudest = std::max(loudest, f.all);
        frames.push_back(f);
    }
    int run = 0, best = 0;
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const Frame& f = frames[i];
        const bool note = f.peak > 0.4f * f.band && f.peak > 0.003f * loudest;
        const bool same = i > 0 && std::abs(f.bin - frames[i - 1].bin) <= std::max(1, static_cast<int>(0.03f * static_cast<float>(f.bin)));
        run = !note ? 0 : (run > 0 && same ? run + 1 : 1);
        best = std::max(best, run);
    }
    return static_cast<float>(best * kHop) * 1000.0f / static_cast<float>(sfx::kRate);
}

// Dev: ELYMON_DUMP_SOUNDS=<dir> writes every Mythical, boss and weapon synth recipe (variation 0) as a 16-bit mono WAV,
// so the sounds can be measured and played outside the game (`<dir>/thunder__clap.wav`), then quits.
int DumpMythicSounds(const std::string& dir) {
    std::vector<SkillSoundRecipe> recipes = MythicSoundRecipes();
    for (auto& r : GlacialSoundRecipes()) recipes.push_back(r);
    for (auto& r : TidalSoundRecipes()) recipes.push_back(r);
    for (auto& r : ThunderSoundRecipes()) recipes.push_back(r);
    for (auto& r : QuakeSoundRecipes()) recipes.push_back(r);
    for (auto& r : VenomSoundRecipes()) recipes.push_back(r);
    for (auto& r : BossSoundRecipes()) recipes.push_back(r);
    for (auto& r : IceSoundRecipes()) recipes.push_back(r);
    int written = 0;
    for (const auto& r : recipes) {
        std::string name = r.name;
        for (char& c : name) if (c == '/') c = '_';
        const std::string path = dir + "/" + name.substr(0, name.find('_')) + "__" + name.substr(name.find('_') + 1) + ".wav";
        sfx::Rng rng(1234u);
        const sfx::Buffer b = r.render(rng, 0);
        std::FILE* f = std::fopen(path.c_str(), "wb");
        if (f == nullptr) continue;
        float loud = 0.0f;  // the loudest tenth of a second: how two sounds compare at the same volume
        for (std::size_t at = 0; at < b.size(); at += 4410) {
            float sum = 0.0f;
            for (std::size_t i = at; i < std::min(b.size(), at + 4410); ++i) sum += b[i] * b[i];
            loud = std::max(loud, std::sqrt(sum / 4410.0f));
        }
        std::printf("%-26s rings %4.0f ms, %4.2f s, loud %.3f\n", r.name, RingingMs(b), sfx::Duration(b), loud);
        const std::uint32_t rate = static_cast<std::uint32_t>(sfx::kRate), bytes = static_cast<std::uint32_t>(b.size() * 2);
        auto u32 = [&](std::uint32_t v) { std::fwrite(&v, 4, 1, f); };
        auto u16 = [&](std::uint16_t v) { std::fwrite(&v, 2, 1, f); };
        std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f);
        u32(16); u16(1); u16(1); u32(rate); u32(rate * 2); u16(2); u16(16);
        std::fwrite("data", 1, 4, f); u32(bytes);
        for (float s : b) {
            const std::int16_t v = static_cast<std::int16_t>(std::lround(std::clamp(s, -1.0f, 1.0f) * 32767.0f));
            std::fwrite(&v, 2, 1, f);
        }
        std::fclose(f);
        ++written;
    }
    std::printf("%d sounds written to %s\n", written, dir.c_str());
    return 0;
}

// The ElemenStaff speaks only its element's language (owner 2026-12-26: no more Arcane Staff "ting ting").
void TestElemenStaffSounds(const PetDatabase& db) {
    std::printf("[ElemenStaff: its own sounds per element, no chimes]\n");
    std::unordered_map<std::string, SkillSoundRecipe> bank;
    for (auto list : {BossSoundRecipes(), GlacialSoundRecipes(), TidalSoundRecipes(), ThunderSoundRecipes(), QuakeSoundRecipes(),
                      VenomSoundRecipes(), IceSoundRecipes(), RemainingSoundRecipes()}) {
        for (auto& r : list) bank.emplace(r.name, r);
    }
    const auto longestRing = [&](const std::string& name) {
        const SkillSoundRecipe& r = bank.at(name);
        float ms = 0.0f;
        for (int v = 0; v < std::max(1, r.variations); ++v) {
            sfx::Rng rng(1234u + 77u * static_cast<std::uint32_t>(v));
            ms = std::max(ms, RingingMs(r.render(rng, v)));
        }
        return ms;
    };
    constexpr float kTing = 60.0f;  // ms on one high note
    bool heard = true;
    for (const char* name : {"weapon/staff_shot", "weapon/staff_hit", "weapon/staff_boom", "weapon/staff_boom_big", "weapon/charge_ready"}) {
        heard = heard && longestRing(name) > kTing;
    }
    Check(heard, "the measure hears the Arcane Staff's chimes (shot, hit, booms, charge ready)");

    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    const Vector2 spot = WildTestSpot(world);
    const auto play = [&](WeaponKind kind, int element) {  // three shots, a full charge, its blast and the ground it leaves
        GameSession s;
        s.SetWildlife(&wdb);
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        s.StartNewRun(world, "red_fox");
        s.DevClearWildlife();
        s.DevTeleport(spot, world);
        s.DevGiveWeapon(kind, true);
        std::vector<std::string> names;
        s.DevTapSfx(&names);
        for (int i = 0; i < element; ++i) s.CycleStaffElement();
        if (element > 0) names.erase(names.begin(), names.end() - 1);  // only the switch to this element
        const Vector2 P = s.GetPlayer().Position(), at{P.x + 420.0f, P.y};
        s.DevSpawnWild("elephant", at);
        s.DevSpawnWild("elephant", {at.x + 60.0f, at.y + 60.0f});
        GameSession::FrameInput in;
        in.aimWorld = at;
        for (int shot = 0; shot < 3; ++shot) {
            in.usePressed = in.useHeld = true;
            s.Update(kStep, in, world);
            in.usePressed = false;
            if (shot == 2) Run(s, world, in, 2.0f);  // held until charged
            in.useHeld = false;
            Run(s, world, in, 1.4f);
        }
        Run(s, world, in, 2.0f);
        return names;
    };
    const auto count = [](const std::vector<std::string>& names, const std::string& start) {
        return std::count_if(names.begin(), names.end(), [&](const std::string& n) { return n.rfind(start, 0) == 0; });
    };
    static const char* kOwn[kStaffElements] = {"boss/", "elemen/fire_", "elemen/ice_", "elemen/water_", "quake/", "thunder/", "venom/"};
    for (int e = 0; e < kStaffElements; ++e) {
        const std::vector<std::string> names = play(WeaponKind::ElemenStaff, e);
        std::string bad, missing;
        for (const std::string& n : names) {
            if (n.rfind("weapon/", 0) == 0) bad += " " + n;
            const bool staff = count({n}, kOwn[e]) > 0;
            if (staff && bank.count(n) == 0) missing += " " + n;
            else if (staff && longestRing(n) > kTing) bad += " " + n + "(rings)";
        }
        Check(bad.empty() && missing.empty(), std::string("ElemenStaff ") + StaffElementName(e) + ": no Arcane Staff sound, nothing that chimes" +
                                                  bad + missing);
        // 3 shots + 3 bursts + charge + ready + release + blast, + the switch (not for Nature, the first one) and the field.
        const int expected = 10 + (e > 0 ? 1 : 0) + (e == 4 || e == 5 ? 0 : 1);
        Check(count(names, kOwn[e]) == expected, std::string("ElemenStaff ") + StaffElementName(e) + ": its own sound at every step (" +
                                                     std::to_string(count(names, kOwn[e])) + "/" + std::to_string(expected) + ")");
    }
    const std::vector<std::string> arcane = play(WeaponKind::ArcaneStaff, 0);
    Check(count(arcane, "weapon/staff_shot") == 3 && count(arcane, "weapon/staff_boom") >= 3 && count(arcane, "weapon/charge_ready") == 1 &&
              count(arcane, "elemen/") == 0, "the Arcane Staff keeps its own sounds");
    int broken = 0;
    for (const auto& r : ElemenStaffRecipes()) {
        for (int v = 0; v < r.variations; ++v) {
            sfx::Rng rng(1234u + static_cast<std::uint32_t>(v));
            float peak = 0.0f;
            bool finite = true;
            for (float x : r.render(rng, v)) {
                finite = finite && std::isfinite(x);
                peak = std::max(peak, std::fabs(x));
            }
            broken += finite && peak > 0.3f && peak <= 1.0f ? 0 : 1;
        }
    }
    Check(ElemenStaffRecipes().size() == 21 && broken == 0, "Fire, Ice, Water: 7 sounds each, all finite and unclipped");
}

// NPCs & Quests (2026-12-16): Biome Shift freeze / resume, several quests, no double reward, valid NPC spots
// (their biome, standable, far from Sub-Bosses and arenas), save / load.
void TestNpcQuests(const PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[NPCs & Quests]\n");
    BossDatabase defs;
    defs.Load(Paths::Data("bosses.json"));
    defs.Append(Paths::Data("celestials.json"));
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    auto make = [&](GameSession& s) {
        s.SetWildlife(&wdb);
        s.SetBosses(&defs);
        s.LoadCelestials(Paths::Data("celestials.json"));
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    };
    auto run = [&](GameSession& s, float seconds) {
        GameSession::FrameInput in;
        for (float t = 0.0f; t < seconds; t += kStep) s.Update(kStep, in, world);
    };
    const int ranger = NpcIndex("forest_ranger"), herbalist = NpcIndex("herbalist");
    Check(NpcTable().size() == static_cast<std::size_t>(kNpcCount) && ranger >= 0 && herbalist >= 0, "12 NPCs in the table");
    bool pairs = true, distinct = true;
    for (int b = 0; b < 6; ++b) {
        std::vector<int> mine;
        for (int i = 0; i < kNpcCount; ++i)
            if (static_cast<int>(NpcTable()[static_cast<std::size_t>(i)].biome) == b) mine.push_back(i);
        pairs = pairs && mine.size() == 2;
        if (mine.size() == 2) {
            for (const QuestDef& a : NpcTable()[static_cast<std::size_t>(mine[0])].quests)
                for (const QuestDef& c : NpcTable()[static_cast<std::size_t>(mine[1])].quests) distinct = distinct && a.type != c.type;
        }
    }
    Check(pairs, "two NPCs in every biome");
    Check(distinct, "the two NPCs of a biome never give the same kind of quest");

    {   // Owner 2026-12-26: no quest sends the player after an animal that is hard to find.
        GameSession s;
        make(s);
        s.StartNewRun(world, "red_fox");
        const BiomeAssignment& shown = world.GetTerrain().Assignment();
        for (const NpcDef& npc : NpcTable()) {
            for (const QuestDef& q : npc.quests) {
                int nests = 0;
                bool wild = false, quick = true;
                for (const std::string& id : q.targets) {
                    const WildSpecies* w = wdb.Find(id);
                    if (w == nullptr) continue;  // a boss
                    wild = true;
                    quick = quick && w->respawn <= (w->elite ? 180.0f : 90.0f);
                    for (const WildlifeSystem::Nest& n : s.Wildlife().Nests())
                        nests += !n.sea && s.Wildlife().Species(n.species) == w && shown[static_cast<std::size_t>(n.region)] == npc.biome ? 1 : 0;
                }
                if (wild) Check(nests >= 60 && quick, "quest " + q.id + ": plenty of its animals in the biome (" + std::to_string(nests) + " nests), back soon");
            }
        }
    }

    // Every NPC on a valid spot: its biome, dry walkable land, far from Sub-Boss lairs / arenas, apart from the others.
    auto spotsValid = [&](const GameSession& s, std::string& why) {
        const Terrain& t = world.GetTerrain();
        for (int i = 0; i < kNpcCount; ++i) {
            const NpcRecord& n = s.Quests().Npc(i);
            const NpcDef& def = NpcTable()[static_cast<std::size_t>(i)];
            if (!n.placed) { why = def.id + " not placed"; return false; }
            if (world.BiomeAt(n.position) != def.biome) { why = def.id + " outside its biome"; return false; }
            if (t.Water(n.position) > -40.0f || t.MoveFree(n.position) < 40.0f) { why = def.id + " not standable"; return false; }
            for (int r = 0; r < kRegionCount; ++r)
                if (t.HasBossSite(r) && Distance(n.position, t.BossSite(r)) < GameSession::kNpcArenaClear) { why = def.id + " in an arena"; return false; }
            if (t.HasSeaLair() && Distance(n.position, t.SeaLair()) < GameSession::kNpcArenaClear) { why = def.id + " at the sea lair"; return false; }
            for (int d = 0; d < static_cast<int>(defs.Bosses().size()); ++d) {
                Vector2 lair;
                if (defs.Bosses()[static_cast<std::size_t>(d)].tier == BossTier::Sub && s.Bosses().Lair(world, d, lair) &&
                    Distance(lair, n.position) < GameSession::kNpcSubBossClear) { why = def.id + " near a Sub-Boss lair"; return false; }
            }
            for (int j = i + 1; j < kNpcCount; ++j)
                if (s.Quests().Npc(j).placed && Distance(n.position, s.Quests().Npc(j).position) < 200.0f) { why = def.id + " overlaps"; return false; }
            if (!s.NpcSpotOk(world, def.biome, n.position, true)) { why = def.id + " fails NpcSpotOk"; return false; }
        }
        return true;
    };
    GameSession s;
    make(s);
    s.StartNewRun(world, "red_fox");
    std::string why;
    Check(spotsValid(s, why), "new run: 12 NPCs on valid spots " + why);
    for (int k = 1; k <= 3; ++k) {
        s.DevJumpRotation(world, k);
        why.clear();
        Check(spotsValid(s, why), "layout " + std::to_string(k) + ": NPCs follow their biome, valid spots " + why);
    }
    s.DevJumpRotation(world, 0);

    // Freeze / resume.
    const float t0 = s.SecondsToShift();
    run(s, 1.0f);
    const float t1 = s.SecondsToShift();
    Check(t1 < t0 - 0.9f, "no quest: the shift timer runs");
    const int gold0 = s.GetPlayer().Items().gold;
    Check(s.AcceptQuest(ranger, world) && s.RotationHeld() && s.Quests().ActiveCount() == 1, "accepting a quest holds the shift");
    run(s, 3.0f);
    Check(std::fabs(s.SecondsToShift() - t1) < 0.001f, "held: the timer keeps its remaining time (no countdown, no reset)");
    const Vector2 rangerAt = s.Quests().Npc(ranger).position;
    s.PlaceNpcs(world);
    Check(Distance(s.Quests().Npc(ranger).position, rangerAt) < 0.01f, "an NPC with an accepted quest keeps its spot");
    Check(!s.TurnInQuest(ranger) && s.GetPlayer().Items().gold == gold0, "not done yet: no turn-in, no reward");
    const QuestDef* wolves = s.Quests().Current(ranger);
    for (int i = 0; wolves != nullptr && i < wolves->count; ++i) s.MutableQuests().OnKill(wolves->targets.front());
    Check(s.NpcState(ranger) == QuestState::Ready && s.RotationHeld(), "objective done, not turned in: still held, NPC shows ?");
    run(s, 2.0f);
    Check(std::fabs(s.SecondsToShift() - t1) < 0.001f, "done but not reported: the timer still waits");

    // A second quest at the same time.
    Check(s.AcceptQuest(herbalist, world) && s.Quests().ActiveCount() == 2, "two quests at once");
    Check(s.TurnInQuest(ranger) && s.GetPlayer().Items().gold > gold0, "turn-in pays");
    const int gold1 = s.GetPlayer().Items().gold;
    Check(!s.TurnInQuest(ranger) && s.GetPlayer().Items().gold == gold1 && s.Quests().Npc(ranger).step == 1, "a quest never pays twice");
    Check(s.RotationHeld(), "one quest still active: still held");
    run(s, 1.0f);
    Check(std::fabs(s.SecondsToShift() - t1) < 0.001f, "still held with one quest left");

    // Gathering: the items are handed over.
    const QuestDef* herbs = s.Quests().Current(herbalist);
    s.GetPlayer().Items().Add(herbs->item, herbs->count + 2);
    Check(s.NpcState(herbalist) == QuestState::Ready, "Gathering: ready once the bag holds them");

    // Save / load while held.
    const auto saved = s.CaptureSave(world);
    GameSession o;
    make(o);
    std::string error;
    const bool loaded = o.RestoreSave(saved, world, &error);
    bool same = loaded;
    for (int i = 0; loaded && i < kNpcCount; ++i) {
        const NpcRecord& a = s.Quests().Npc(i), &b = o.Quests().Npc(i);
        same = same && a.step == b.step && a.active == b.active && a.progress == b.progress && Distance(a.position, b.position) < 0.5f;
    }
    Check(same, "save / load: NPC spots, steps and progress come back " + error);
    Check(loaded && o.NpcState(herbalist) == QuestState::Ready && o.RotationHeld() && std::fabs(o.SecondsToShift() - t1) < 0.01f,
          "save / load: the ready quest, the hold and the remaining time come back");
    run(o, 1.0f);
    Check(std::fabs(o.SecondsToShift() - t1) < 0.01f, "after load: still held");
    const int bagBefore = o.GetPlayer().Items().Count(herbs->item);
    Check(o.TurnInQuest(herbalist) && o.GetPlayer().Items().Count(herbs->item) == bagBefore - herbs->count, "Gathering turn-in takes the items");
    Check(!o.TurnInQuest(herbalist) && !o.RotationHeld(), "nothing left: no second reward, the hold is released");
    run(o, 1.0f);
    Check(o.SecondsToShift() < t1 - 0.9f && o.SecondsToShift() > t1 - 1.1f, "released: the timer resumes from where it stopped");
    // A save after the turn-in does not pay again.
    const auto after = o.CaptureSave(world);
    GameSession p;
    make(p);
    Check(p.RestoreSave(after, world, &error) && p.Quests().Npc(herbalist).step == 1 && !p.TurnInQuest(herbalist), "a loaded save never pays a quest again");

    // Abandon releases the hold; no reward.
    o.GetPlayer().SetLevel(20);  // the Ranger's second quest needs Lv 18
    const int gold2 = o.GetPlayer().Items().gold;
    Check(o.AcceptQuest(ranger, world) && o.AbandonQuest(ranger) && !o.RotationHeld() && o.GetPlayer().Items().gold == gold2 &&
              o.Quests().Npc(ranger).step == 1,
          "abandon: no reward, the hold is released, the quest can be taken again");
    // No new quest while the land is shifting; NPCs follow their biome once the shift ends.
    o.DevForceShift(world);
    Check(!o.AcceptQuest(ranger, world), "no quest is accepted while the world shifts");
    for (int i = 0; i < 2000 && o.RotationPhase() == GameSession::ShiftPhase::Shifting; ++i) run(o, kStep);
    why.clear();
    Check(o.RotationPhase() != GameSession::ShiftPhase::Shifting && spotsValid(o, why), "after a real shift: every NPC re-placed in its biome " + why);
}

// Bestiary (2026-12-27): what counts as meeting an animal, a boss or a Celestial, and what is saved.
void TestWorldEvents(const PetDatabase& db) {
    std::printf("[Dynamic World Events]\n");
    using K = WorldEventKind;
    using P = EventPhase;
    using Step = WorldEventSystem::Step;
    const std::string file = Paths::Data("world_events.json");
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));

    // --- The data and the clock alone ---
    WorldEventSystem clock;
    Check(!clock.Enabled(), "without its data file nothing ever happens");
    Check(clock.Load(file) && clock.Enabled(), "world_events.json loads");
    const WorldEventRules& r = clock.Rules();
    bool words = true, herds = true;
    for (int i = 0; i < kWorldEventCount; ++i) {
        const WorldEventDef& d = clock.Def(static_cast<K>(i));
        words = words && !d.name.empty() && d.description.size() > 40 && d.description.size() < 230 && d.seconds >= 60.0f && d.goal >= 1.0f;
    }
    for (std::size_t b = 0; b < r.herds.size(); ++b) {
        herds = herds && !r.herds[b].empty();
        for (const auto& h : r.herds[b]) {
            const auto s = std::find_if(wdb.Species().begin(), wdb.Species().end(), [&](const WildSpecies& w) { return w.id == h.species; });
            herds = herds && s != wdb.Species().end() && s->behavior != WildBehavior::Aggressive && s->LivesIn(static_cast<Biome>(b)) && h.min >= 3 && h.max <= 8;
        }
    }
    Check(words, "all four events have a name, a description, a length and a goal");
    Check(herds, "every herd is a peaceful or neutral animal of that biome");
    {
        clock.Reset(7);
        WorldEventSystem::Gate open;
        open.level = 20;
        std::array<int, kWorldEventCount> times{};
        std::array<double, kWorldEventCount> ended;
        ended.fill(-1.0e9);
        double t = 0.0, over = -1.0e9, first = -1.0;
        int last = -1;
        bool rest = true, repeat = true, kind = true;
        for (; t < 12.0 * 3600.0; t += 0.25) {  // 12 hours of play
            const Step s = clock.Update(0.25f, open);
            if (s == Step::Choose) {
                const int k = static_cast<int>(clock.Due());
                if (first < 0.0) first = t;
                rest = rest && t - over >= r.restMin - 1.0;
                repeat = repeat && k != last;
                kind = kind && t - ended[static_cast<std::size_t>(k)] >= r.kindRest - 1.0;
                ++times[static_cast<std::size_t>(k)];
                last = k;
                WorldEvent e;
                e.kind = clock.Due();
                clock.Announce(e);
            }
            if (s == Step::Over) {
                over = t;
                ended[static_cast<std::size_t>(last)] = t;
            }
        }
        std::printf("    12 h of play: %d meteor showers, %d surges, %d migrations, %d storms\n", times[0], times[1], times[2], times[3]);
        Check(std::fabs(first - r.first) < 1.0 && rest && repeat && kind, "first event at 6 minutes, 8 minutes of rest at least, never the same twice, 25 minutes per kind");
        Check(*std::min_element(times.begin(), times.end()) >= 4, "all four kinds come round");

        // When it may not start, and what makes it wait.
        auto asks = [&](auto change) {
            clock.Reset(3);
            WorldEventSystem::Gate g = open;
            change(g);
            for (int i = 0; i < 4000; ++i) {
                if (clock.Update(0.25f, g) == Step::Choose) return true;
            }
            return false;
        };
        Check(asks([](auto&) {}) && !asks([](auto& g) { g.free = false; }) && !asks([](auto& g) { g.level = 4; }) && !asks([](auto& g) { g.calm = 120.0f; }),
              "not in a boss fight, not below level 5, not when the land is about to shift");
        clock.Reset(3);
        WorldEvent e;
        clock.Announce(e);
        WorldEventSystem::Gate held = open;
        held.hold = true;
        const float before = clock.Now().left;
        for (int i = 0; i < 400; ++i) clock.Update(0.25f, held);
        Check(clock.Now().phase == P::Warning && clock.Now().left == before, "a boss fight stops its time");
    }

    // --- In a session ---
    BossDatabase defs;
    defs.Load(Paths::Data("bosses.json"));
    defs.Append(Paths::Data("celestials.json"));
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    const Terrain& land = world.GetTerrain();
    auto make = [&](GameSession& s, bool events) {
        s.SetWildlife(&wdb);
        s.SetBosses(&defs);
        s.LoadCelestials(Paths::Data("celestials.json"));
        if (events) s.LoadEvents(file);
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        s.StartNewRun(world, "red_fox");
        s.DevClearWildlife();
        s.GetPlayer().RestoreProgress(20, 0, 500.0f, false);
        s.MutableEvents().Reset(11);
    };
    GameSession s;
    make(s, true);
    Player& player = s.GetPlayer();
    const WorldEvent& now = s.Events().Now();
    auto run = [&](float seconds) {
        for (float t = 0.0f; t < seconds; t += kStep) s.Update(kStep, {}, world);
    };

    // Places: from anywhere in all six biomes there is usually room, and the room keeps every rule.
    std::mt19937 rng(5);
    std::array<std::array<int, 3>, 6> found{};
    std::array<Vector2, 6> base{};  // a spot in each biome with room for everything
    int tried = 0, placed = 0;
    bool rules = true;
    for (int b = 0; b < 6; ++b) {
        const int region = static_cast<int>(std::find(land.Assignment().begin(), land.Assignment().end(), static_cast<Biome>(b)) - land.Assignment().begin());
        const Rectangle box = land.RegionBounds(region);
        for (int n = 0; n < 12;) {
            const Vector2 p{std::uniform_real_distribution<float>(box.x, box.x + box.width)(rng), std::uniform_real_distribution<float>(box.y, box.y + box.height)(rng)};
            if (land.RegionWeight(p, region) < 0.95f || land.MoveFree(p) < 60.0f || land.Water(p) > -40.0f || Distance(p, world.SpawnPoint()) < 3000.0f) continue;
            ++n;
            s.DevTeleport(p, world);
            bool all = true;
            for (int k = 0; k < 3; ++k) {
                WorldEvent e;
                ++tried;
                if (!s.FindEventSpot(world, static_cast<K>(k), 240, e)) {
                    all = false;
                    continue;
                }
                ++placed;
                ++found[static_cast<std::size_t>(b)][static_cast<std::size_t>(k)];
                const float away = Distance(e.at, p);
                rules = rules && e.biome == static_cast<Biome>(b) && away >= r.nearest - 1.0f && away <= r.farthest + 1.0f && land.BiomeWeight(e.at, e.biome) > 0.8f &&
                        land.Water(e.at) < 0.0f && land.MoveFree(e.at) > 0.0f && Distance(e.at, world.SpawnPoint()) > 900.0f;
                for (const EventPiece& q : e.pieces) rules = rules && land.Water(q.at) < 0.0f && land.MoveFree(q.at) > 0.0f && Distance(q.at, e.at) <= s.Events().Def(e.kind).radius + 1.0f;
                if (e.kind == K::MeteorShower) rules = rules && static_cast<int>(e.pieces.size()) == r.meteors;
                if (e.kind == K::CrystalSurge) rules = rules && e.pieces.size() >= 3;
            }
            if (all || base[static_cast<std::size_t>(b)].x == 0.0f) base[static_cast<std::size_t>(b)] = p;
        }
        const auto& f = found[static_cast<std::size_t>(b)];
        std::printf("    %-18s room for meteors %d, crystals %d, a herd %d of 12 (e.g. --view %.0f,%.0f)\n", BiomeDisplayName(static_cast<Biome>(b)), f[0], f[1], f[2],
                    base[static_cast<std::size_t>(b)].x, base[static_cast<std::size_t>(b)].y);
    }
    Check(rules, "every place found is dry open land of the player's biome, 900 to 1800 away, clear of the camp");
    Check(placed * 10 >= tried * 7, "there is room most of the time (" + std::to_string(placed) + " of " + std::to_string(tried) + ")");

    auto gold = [&] { return player.Items().gold; };
    auto count = [&](ItemId id) { return player.Items().Count(id); };
    auto begin = [&](K kind, Biome biome) {
        s.MutableEvents().Reset(11);
        s.DevTeleport(base[static_cast<std::size_t>(biome)], world);
        s.DevStartEvent(kind, false, 0.0f, world);
        run(0.1f);
        return now.Is(kind, P::Active);
    };

    // Meteor Shower: nobody is hurt, the land stays as it was, every core pays once.
    if (begin(K::MeteorShower, Biome::VerdantForest)) {
        const Vector2 middle = now.at;
        s.DevTeleport(middle, world);
        std::vector<float> free;
        for (const EventPiece& p : now.pieces) free.push_back(land.MoveFree(p.at));
        const float hp = player.Hp();
        bool clear = true;
        int landed = 0;
        for (float t = 0.0f; t < 70.0f && landed < 8; t += kStep) {
            // The player keeps standing on the next one: it waits until they walk away.
            for (const EventPiece& p : now.pieces) clear = clear && (p.state != EventPiece::State::Coming || p.timer > 1.2f || Distance(p.at, player.Position()) > 0.0f);
            run(kStep * 0.5f);
            landed = static_cast<int>(std::count_if(now.pieces.begin(), now.pieces.end(), [](const EventPiece& p) { return p.state >= EventPiece::State::Here; }));
            if (std::fmod(t, 5.0f) < kStep) s.DevTeleport(Add(middle, {std::fmod(t, 10.0f) < 5.0f ? 900.0f : -900.0f, 0.0f}), world);
        }
        bool same = true;
        for (std::size_t i = 0; i < free.size(); ++i) same = same && land.MoveFree(now.pieces[i].at) == free[i];
        Check(landed == 8 && player.Hp() >= hp - 0.5f && same, "eight stones land one after another, hurt nobody and leave the ground walkable");
        const int stone = count(ItemId::Stone), shards = count(ItemId::ElementalShard), g0 = gold();
        const std::vector<EventPiece> cores = now.pieces;
        for (std::size_t i = 0; i < 5; ++i) {
            s.DevTeleport(cores[i].at, world);
            run(0.7f);
        }
        Check(now.done && s.Events().Done(K::MeteorShower) == 1 && now.On() && now.phase == P::Active, "five cores complete it; the others still lie there");
        {
            const nlohmann::json save = s.CaptureSave(world);
            GameSession other;
            make(other, true);
            std::string err;
            const bool ok = other.RestoreSave(save, world, &err);
            const WorldEvent& o = other.Events().Now();
            Check(ok && o.Is(K::MeteorShower, P::Active) && o.done && o.progress == now.progress && o.pieces.size() == 8 && o.pieces[0].state == EventPiece::State::Taken &&
                      std::fabs(o.left - now.left) < 0.1f && other.Events().Done(K::MeteorShower) == 1,
                  "Save/Load: the same cores are taken, the reward is not paid twice " + err);
        }
        for (std::size_t i = 5; i < 8; ++i) {
            s.DevTeleport(cores[i].at, world);
            run(0.7f);
        }
        Check(count(ItemId::Stone) == stone + 7 * r.stone && gold() == g0 + r.starGold && count(ItemId::ElementalShard) >= shards + 1 && s.Events().Done(K::MeteorShower) == 1,
              "seven cores of 4 Stone, a Star Core of 25 Gold and a Shard, counted once");
        Check(now.phase == P::Ending, "with every core taken it is over early");
        run(r.ending + 0.2f);
        Check(!now.On() && s.Events().Rest() >= r.restMin - 1.0f, "then the clock rests");
    } else {
        Check(false, "a meteor shower starts in the Verdant Forest");
    }

    // Standing right where a stone wants to land: it waits.
    if (begin(K::MeteorShower, Biome::VerdantForest)) {
        s.DevTeleport(now.pieces[0].at, world);
        run(8.0f);
        Check(now.pieces[0].state == EventPiece::State::Waiting, "a stone never falls on the player: it waits until they step away");
    }

    // Ancient Crystal Surge.
    s.MutableCelestials().DevForceRoll(1);
    if (begin(K::CrystalSurge, Biome::VerdantForest)) {
        auto cluster = [&](Crystal::State state) {
            return static_cast<int>(std::count_if(s.Celestials().Crystals().begin(), s.Celestials().Crystals().end(),
                                                  [&](const Crystal& c) { return c.cluster == now.cluster && c.state == state; }));
        };
        const int id = now.cluster, grown = cluster(Crystal::State::Dormant);
        const auto one = std::find_if(s.Celestials().Crystals().begin(), s.Celestials().Crystals().end(), [&](const Crystal& c) { return c.cluster == id; });
        Check(id >= 0 && grown >= 3 && grown <= r.crystals && one != s.Celestials().Crystals().end() && one->tier == 0, "a cluster of 3 or 4 small crystals grows (below level 25)");
        const Vector2 at = one->position;
        s.DevTeleport({at.x + 90.0f, at.y}, world);
        run(6.0f);
        Check(s.Bosses().CelestialCount() >= 1 && s.Bosses().CelestialCount() <= s.Celestials().Rules().clusterCap, "they wake like any crystal, two per cluster at most");
        const nlohmann::json save = s.CaptureSave(world);
        int unit = -1;
        for (const Crystal& c : s.Celestials().Crystals()) {
            if (c.cluster == id && c.state == Crystal::State::Awakened) unit = c.bossUnit;
        }
        s.DevDamageWild(unit, 1.0e7f, true);
        run(0.1f);
        Check(now.done && s.Events().Done(K::CrystalSurge) == 1 && now.phase == P::Ending, "defeating one of its Celestials completes it");
        Check(cluster(Crystal::State::Dormant) == 0, "the crystals nobody touched go dark");
        GameSession other;
        make(other, true);
        std::string err;
        const bool ok = other.RestoreSave(save, world, &err);
        const WorldEvent& o = other.Events().Now();
        Check(ok && o.Is(K::CrystalSurge, P::Active) && o.cluster == id && !o.done && other.Bosses().CelestialCount() >= 1, "Save/Load: the Surge and its cluster come back " + err);
        for (const Boss& b : s.Bosses().Bosses()) {
            if (b.def >= 0) s.DevDamageWild(b.unit, 1.0e7f, true);
        }
        run(6.0f);
    } else {
        Check(false, "a Crystal Surge starts in the Verdant Forest");
    }
    s.MutableCelestials().DevForceRoll(-1);

    // Wild Beast Migration, in every biome.
    bool walked = true, stayed = true, left = true;
    std::string where;
    for (int b = 0; b < 6; ++b) {
        if (!begin(K::BeastMigration, static_cast<Biome>(b))) {
            where += std::string(" no herd in ") + BiomeDisplayName(static_cast<Biome>(b));
            walked = false;
            continue;
        }
        const Vector2 from = now.at;
        const int size = now.herd;
        float path = 0.0f, worst = 0.0f;
        Vector2 was = from;
        for (int k = 0; k < 40; ++k) {
            s.DevTeleport(Add(now.at, {0.0f, 260.0f}), world);
            run(0.5f);
            path += Distance(now.at, was);
            was = now.at;
        }
        for (const Unit& u : s.Units().Units()) {
            if (u.alive && u.kind == UnitKind::Wild && u.wildState != WildState::Leaving) worst = std::max(worst, Distance(u.position, now.at));
            if (u.alive && u.kind == UnitKind::Wild) stayed = stayed && (land.LiquidAt(u.position) != Terrain::Liquid::Lava || land.MoveFree(u.position) > -20.0f);
        }
        std::printf("    %-18s %d %s walked %.0f, farthest from the middle %.0f\n", BiomeDisplayName(static_cast<Biome>(b)), size, now.species.c_str(), path, worst);
        walked = walked && size >= 3 && path > 250.0f && land.BiomeWeight(now.at, now.biome) > 0.4f;
        stayed = stayed && worst < 520.0f;
        left = left && now.done;
        s.DevClearWildlife();
        run(5.0f);
    }
    Check(walked, "a herd walks through its own biome in all six of them" + where);
    Check(stayed, "its animals keep together");
    Check(left && s.Events().Done(K::BeastMigration) >= 1, "fifteen seconds beside it complete it");
    if (begin(K::BeastMigration, Biome::VerdantForest)) {
        const int g0 = gold(), xp0 = player.Experience(), lv0 = player.Level(), size = now.herd;
        s.DevTeleport(Add(now.at, {0.0f, 300.0f}), world);
        run(10.0f);
        const bool early = now.done;
        int victim = -1;
        for (const Unit& u : s.Units().Units()) {
            if (u.alive && u.kind == UnitKind::Wild) victim = u.id;
        }
        const nlohmann::json save = s.CaptureSave(world);
        run(9.0f);
        Check(!early && now.done && gold() == g0 + r.herdGold && (player.Experience() > xp0 || player.Level() > lv0), "it pays 40 Gold and some EXP once");
        s.DevDamageWild(victim, 1.0e7f, true);
        run(1.0f);
        Check(now.herd == size - 1, "an animal that was killed is gone from the herd");
        s.MutableEvents().Finish();
        run(0.2f);
        Check(std::none_of(s.Wildlife().Nests().begin(), s.Wildlife().Nests().end(), [](const WildlifeSystem::Nest& n) { return n.herd && !n.retired; }) &&
                  std::none_of(s.Wildlife().Nests().begin(), s.Wildlife().Nests().end(), [](const WildlifeSystem::Nest& n) { return n.herd && !n.respawns.empty(); }),
              "when it is over the animals leave and nobody comes back");
        GameSession other;
        make(other, true);
        std::string err;
        const bool ok = other.RestoreSave(save, world, &err);
        for (int i = 0; i < 30; ++i) other.Update(kStep, {}, world);
        const WorldEvent& o = other.Events().Now();
        Check(ok && o.Is(K::BeastMigration, P::Active) && o.herd == size && !o.done && o.progress > 8.0f, "Save/Load: the herd walks on where it was " + err);
    }
    s.DevClearWildlife();

    // Elemental Storm: one biome, no harm, eight motes.
    EnvironmentConfig skyConfig;
    LoadEnvironmentConfig(Paths::Data("environment.json"), skyConfig);
    EnvironmentSystem sky;
    sky.SetConfig(skyConfig);
    sky.Reset(4);
    bool skies = true, freed = true;
    for (int b = 0; b < 6; ++b) {
        if (!begin(K::ElementalStorm, static_cast<Biome>(b))) {
            skies = false;
            continue;
        }
        std::array<float, 6> weights{};
        weights[static_cast<std::size_t>(b)] = 1.0f;
        const Weather storm = s.EventSky();
        for (int i = 0; i < 400; ++i) {
            sky.Hold(now.biome, storm);
            sky.Update(1.0f, weights, true, true);
            skies = skies && storm != Weather::Count && sky.WeatherOf(now.biome) == storm;
        }
        s.MutableEvents().Finish();
        run(0.1f);
        freed = freed && s.EventSky() == Weather::Count;
        bool clears = false;
        for (int i = 0; i < 1800 && !clears; ++i) {
            sky.Update(1.0f, weights, true, true);
            clears = sky.WeatherOf(static_cast<Biome>(b)) != storm;
        }
        freed = freed && clears;
        run(5.0f);
    }
    Check(skies, "each biome gets its own storm sky");
    Check(freed, "afterwards the sky goes its own way again");
    if (begin(K::ElementalStorm, Biome::GoldenDunes)) {
        const float hp = player.Hp();
        const int g0 = gold(), sh0 = count(ItemId::ElementalShard);
        int most = 0;
        for (float t = 0.0f; t < 90.0f && !now.done; t += 0.25f) {
            run(0.25f);
            int here = 0;
            Vector2 go{0.0f, 0.0f};
            for (const EventPiece& p : now.pieces) {
                if (p.state != EventPiece::State::Here) continue;
                ++here;
                go = p.Drift();
            }
            most = std::max(most, here);
            if (here > 0 && std::fmod(t, 1.0f) < 0.1f) s.DevTeleport(go, world);
        }
        Check(now.done && most >= 1 && most <= 3 && gold() == g0 + r.stormGold && count(ItemId::ElementalShard) == sh0 + r.stormShards && player.Hp() >= hp - 0.5f,
              "eight motes, three at a time at most, pay 2 Shards and 25 Gold; the storm hurts nobody");
        run(5.0f);
    } else {
        Check(false, "an Elemental Storm starts in the Golden Dunes");
    }

    // The land never shifts under an event.
    if (begin(K::ElementalStorm, Biome::VerdantForest)) {
        const float interval = cfg.world.rotation.intervalSeconds;
        s.DevSetRotationInterval(cfg.world.rotation.warningSeconds + 2.0f);
        run(8.0f);
        const bool waits = s.RotationPhase() == GameSession::ShiftPhase::Calm && now.On();
        s.MutableEvents().Finish();
        run(r.ending + 4.0f);
        Check(waits && s.RotationPhase() == GameSession::ShiftPhase::Warning, "a Biome Shift waits for the event to end");
        s.DevSetRotationInterval(interval);
    }

    // Damaged data costs the player nothing but the event.
    {
        nlohmann::json save = s.CaptureSave(world);
        Check(save.contains("events"), "the save has the events entry");
        const std::vector<nlohmann::json> bad = {"x", nlohmann::json::array(), {{"next", "soon"}}, {{"next", 10}, {"cool", 3}, {"done", {}}},
                                                 {{"next", 10}, {"cool", nlohmann::json::object()}, {"done", nlohmann::json::object()}, {"active", {{"kind", "party"}}}}};
        bool kept = true;
        for (const nlohmann::json& b : bad) {
            save["events"] = b;
            GameSession other;
            make(other, true);
            std::string err;
            kept = kept && other.RestoreSave(save, world, &err) && !other.Events().Now().On() && std::fabs(other.Events().Rest() - r.first) < 0.1f;
        }
        Check(kept, "a damaged entry starts the clock over, the rest of the save is kept");
        save.erase("events");
        GameSession other;
        make(other, true);
        std::string err;
        Check(other.RestoreSave(save, world, &err) && !other.Events().Now().On(), "older saves without events load");
        GameSession off;
        make(off, false);
        for (int i = 0; i < 60; ++i) off.Update(kStep, {}, world);
        Check(!off.Events().Now().On() && off.BestiaryEntries().size() > 100, "switched off, the game and its Bestiary go on without it");
        Check(begin(K::MeteorShower, Biome::VerdantForest), "a Meteor Shower to save");
        save = s.CaptureSave(world);
        const nlohmann::json done = save["events"]["done"];
        const bool back = off.RestoreSave(save, world, &err);
        const std::string was = done.dump(), stays = off.CaptureSave(world)["events"]["done"].dump();
        Check(back && !off.Events().Now().On() && !done.empty() && was == stays,
              "switched off (or its data file broken), the record of past events survives load and save (" + was + " / " + stays + ")" + err);
    }
}

void TestBestiary(const PetDatabase& db) {
    std::printf("[Bestiary]\n");
    BossDatabase defs;
    defs.Load(Paths::Data("bosses.json"));
    defs.Append(Paths::Data("celestials.json"));
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    auto make = [&](GameSession& s) {
        s.SetWildlife(&wdb);
        s.SetBosses(&defs);
        s.LoadCelestials(Paths::Data("celestials.json"));
        s.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    };
    auto run = [&](GameSession& s, float seconds) {
        for (float t = 0.0f; t < seconds; t += kStep) s.Update(kStep, {}, world);
    };
    auto entry = [](const GameSession& s, BestiaryGroup group, const std::string& id) {
        for (const BestiaryEntry& e : s.BestiaryEntries()) {
            if (e.group == group && e.Id() == id) return e;
        }
        Check(false, "no Bestiary entry " + id);
        return BestiaryEntry{};
    };
    auto found = [](const GameSession& s, BestiaryGroup group) {
        int n = 0;
        for (const BestiaryEntry& e : s.BestiaryEntries()) n += e.group == group && e.Found() ? 1 : 0;
        return n;
    };
    // Bestiary messages on screen that name `name` ("" = all of them).
    auto toasts = [](GameSession& s, const std::string& name) {
        int n = 0;
        for (const Notification& i : s.Notifications().Items())
            n += i.text.find("Bestiary") != std::string::npos && i.text.find(name) != std::string::npos ? 1 : 0;
        return n;
    };
    using G = BestiaryGroup;
    using S = BestiaryState;
    // One line of the detail pane; "" when it is not shown.
    auto fact = [&](const GameSession& from, G group, const std::string& id, const std::string& label) {
        for (const auto& [name, text] : from.BestiaryFacts(entry(from, group, id))) {
            if (name == label) return text;
        }
        return std::string();
    };
    auto has = [](const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; };

    GameSession s;
    make(s);
    s.StartNewRun(world, "red_fox");
    s.DevClearWildlife();  // only the animals a check puts down

    // The list: every creature of the data files in exactly one group, each with a description the font can draw.
    std::map<G, int> size;
    std::set<std::pair<G, std::string>> ids;
    std::string bad;
    for (const BestiaryEntry& e : s.BestiaryEntries()) {
        ++size[e.group];
        ids.insert({e.group, e.Id()});
        const std::string& text = e.Description();
        const bool ascii = std::all_of(text.begin(), text.end(), [](char c) { return c >= 32 && c < 127; });
        if (text.size() < 30 || text.size() > 200 || !ascii) bad += " " + e.Id();
    }
    int forms = 0, celestials = 0;
    for (const PetData& p : db.Pets()) forms += p.IsMythicalForm() ? 1 : 0;
    for (const BossDef& d : defs.Bosses()) celestials += d.tier == BossTier::Celestial ? 1 : 0;
    Check(size[G::BasePets] == static_cast<int>(db.Pets().size()) - forms && size[G::MythicalPets] == forms &&
              size[G::Wild] == static_cast<int>(wdb.Species().size()) && size[G::Celestials] == celestials &&
              size[G::Bosses] == static_cast<int>(defs.Bosses().size()) - celestials,
          "the entries are exactly the creatures of the data files");
    Check(size[G::BasePets] == 30 && size[G::MythicalPets] == 18 && size[G::Wild] == 42 && size[G::Bosses] == 12 && size[G::Celestials] == 18,
          "30 Base Pets, 18 Mythical, 42 wild, 12 bosses, 18 Celestials");
    Check(ids.size() == s.BestiaryEntries().size(), "no creature is listed twice in a group");
    Check(bad.empty(), "every entry has a short plain description:" + bad);
    std::string bare;  // bosses and Celestials are drawn by WorldRenderer::PreviewBoss
    for (const BestiaryEntry& e : s.BestiaryEntries()) {
        if (e.boss == nullptr && files::List(Paths::Assets("svg/pets/" + (e.pet != nullptr ? e.pet->id : e.wild->art))).empty()) bare += " " + e.Id();
    }
    Check(bare.empty(), "every pet and animal has a picture:" + bare);

    // A new run knows its starter and nothing else; looking at the list or waiting changes nothing.
    run(s, 0.6f);
    const auto blank = s.CaptureSave(world)["bestiary"];
    for (int i = 0; i < 5; ++i) s.BestiaryEntries();
    Check(found(s, G::BasePets) == 1 && entry(s, G::BasePets, "red_fox").state == S::Mastered && found(s, G::MythicalPets) == 0 &&
              found(s, G::Wild) == 0 && found(s, G::Bosses) == 0 && found(s, G::Celestials) == 0,
          "new run: only the starter is known");
    Check(s.CaptureSave(world)["bestiary"] == blank && blank["wild"].empty() && blank["met"].empty(), "opening the list unlocks nothing");
    Check(entry(s, G::Wild, "wild_fox").state == S::Unknown, "owning a starter is not meeting its wild form");
    Check(entry(s, G::MythicalPets, "phoenix").state == S::Hinted && entry(s, G::MythicalPets, "yeti").state == S::Unknown,
          "a Mythical is hinted at once a pet of its element is owned");
    Check(entry(s, G::MythicalPets, "phoenix").Name() == "???" && entry(s, G::Wild, "wolf").Name() == "???" &&
              entry(s, G::BasePets, "red_fox").Name() == "Red Fox",
          "an unknown entry never gives its name away");
    std::string leaks;
    for (const BestiaryEntry& e : s.BestiaryEntries()) {
        if (e.Found()) continue;
        const std::string& real = e.pet != nullptr ? e.pet->name : e.wild != nullptr ? e.wild->name : e.boss->name;
        bool leak = e.Matches(real) || e.Matches("?") || e.Matches("");
        for (const auto& [label, text] : s.BestiaryFacts(e)) leak = leak || has(text, real);
        if (leak) leaks += " " + e.Id();
    }
    Check(leaks.empty(), "neither the search nor the facts give an unknown creature away:" + leaks);
    Check(entry(s, G::BasePets, "red_fox").Matches("RED f") && !entry(s, G::BasePets, "red_fox").Matches("owl"), "the search ignores capitals");
    Check(fact(s, G::MythicalPets, "phoenix", "Unlocked by") == "Any Fire pet at Lv 40" && s.BestiaryFacts(entry(s, G::MythicalPets, "yeti")).size() == 1 &&
              fact(s, G::BasePets, "red_fox", "Status") == "Starter, Lv 1",
          "a hinted Mythical tells how it is unlocked, an unknown one nothing");
    BestiaryScreen screen;
    screen.StartRun(s);
    auto fresh = [&] {
        int n = 0;
        for (const BestiaryEntry& e : s.BestiaryEntries()) n += screen.IsNew(e) ? 1 : 0;
        return n;
    };
    Check(fresh() == 0, "what was known when the run began is not marked new");

    // Sight: on screen counts; off screen or on its way out does not. One message for all, once.
    std::vector<std::string> sounds;
    s.DevTapSfx(&sounds);
    const Vector2 at = s.GetPlayer().Position();
    s.DevSpawnWild("wolf", {at.x + 1100.0f, at.y});
    s.DevSpawnWild("deer", {at.x, at.y + 600.0f});
    const int leaving = s.DevSpawnWild("bat", {at.x + 300.0f, at.y});
    const_cast<Unit*>(s.Units().Get(leaving))->wildState = WildState::Leaving;
    run(s, 0.3f);
    Check(found(s, G::Wild) == 0, "animals off screen or leaving are not discovered");
    s.DevClearWildlife();
    s.DevSpawnWild("rabbit", {at.x + 500.0f, at.y});
    s.DevSpawnWild("wild_otter", {at.x - 500.0f, at.y + 200.0f});
    run(s, 0.3f);
    Check(entry(s, G::Wild, "rabbit").state == S::Discovered && entry(s, G::Wild, "wild_otter").state == S::Discovered && found(s, G::Wild) == 2,
          "animals on screen are discovered");
    Check(entry(s, G::BasePets, "otter").state == S::Discovered && found(s, G::BasePets) == 2, "a wild form opens its Base Pet too");
    Check(toasts(s, "Rabbit") == 1 && toasts(s, "Wild Otter") == 1 && toasts(s, "") == 1, "two animals at once share one message");
    Check(fresh() == 3 && screen.IsNew(entry(s, G::BasePets, "otter")), "new finds are marked, the Base Pet too");
    Check(fact(s, G::Wild, "rabbit", "Status") == "Discovered" && fact(s, G::Wild, "rabbit", "Biome") == "Verdant Forest" &&
              fact(s, G::Wild, "rabbit", "Drops").empty() && fact(s, G::Wild, "wild_otter", "Tamed with").empty(),
          "an animal only seen keeps its drops and its favourite food to itself");
    s.Notifications().Clear();
    run(s, 1.0f);
    Check(toasts(s, "") == 0 && std::count(sounds.begin(), sounds.end(), "ui/discover") == 1, "no second message or sound for the same animals");

    // Kills count (also out of sight); the first completes the entry.
    s.DevClearWildlife();
    sounds.clear();  // the feed merges equal messages, the sound does not
    for (int i = 0; i < 2; ++i) {
        s.DevDamageWild(s.DevSpawnWild("wolf", {at.x + 1100.0f, at.y}), 1.0e6f, true);
        run(s, 0.05f);
    }
    Check(entry(s, G::Wild, "wolf").state == S::Mastered && entry(s, G::Wild, "wolf").defeats == 2, "defeated animals are counted");
    Check(fact(s, G::Wild, "wolf", "Status") == "Defeated 2 times" && has(fact(s, G::Wild, "wolf", "Drops"), GetItemInfo(ItemId::Hide).name),
          "a defeated animal shows the count and its drops");
    Check(toasts(s, "Wolf") == 1 && std::count(sounds.begin(), sounds.end(), "ui/discover") == 1, "a kill announces the animal once");

    // Taming completes both the animal and the pet.
    s.DevClearWildlife();
    const int tame = s.DevSpawnWild("wild_otter", {at.x + 70.0f, at.y});
    const_cast<Unit*>(s.Units().Get(tame))->bondGoal = 1;
    const_cast<Unit*>(s.Units().Get(tame))->bondSuccess = true;
    s.GetPlayer().Items().Add(ItemId::Fish, 3);
    for (int i = 0; i < Inventory::kSlots; ++i) {
        if (s.GetPlayer().Items().Slot(i).id != ItemId::Fish) continue;
        if (i >= Inventory::kHotbar) s.GetPlayer().Items().Move(i, 7);
        s.SelectSlot(i < Inventory::kHotbar ? i : 7);
        break;
    }
    GameSession::FrameInput feed;
    feed.usePressed = true;
    feed.aimWorld = s.Units().Get(tame)->position;
    s.Update(0.016f, feed, world);
    run(s, 0.6f);
    Check(s.OwnsPetSpecies("otter") && entry(s, G::BasePets, "otter").state == S::Mastered && entry(s, G::Wild, "wild_otter").state == S::Mastered &&
              entry(s, G::MythicalPets, "hippocampus").state == S::Hinted,
          "taming completes the wild animal and its Base Pet, and hints at the Mythical");
    Check(has(fact(s, G::BasePets, "otter", "Status"), "Tamed, Lv ") && fact(s, G::Wild, "wild_otter", "Status") == "Tamed" &&
              has(fact(s, G::Wild, "wild_otter", "Tamed with"), GetItemInfo(ItemId::Fish).name),
          "a tamed animal shows what won it over");

    // Mythical unlock.
    s.Notifications().Clear();
    s.DevSetPetLevel(40);
    s.UnlockMythical("phoenix", world);
    run(s, 0.1f);
    Check(entry(s, G::MythicalPets, "phoenix").state == S::Mastered && entry(s, G::MythicalPets, "phoenix").Name() == "Phoenix" &&
              found(s, G::MythicalPets) == 1 && toasts(s, "New Bestiary entry: Phoenix") == 1 &&
              entry(s, G::BasePets, "red_fox").state == S::Mastered,
          "unlocking opens the Mythical entry, the Red Fox keeps its own");
    Check(fact(s, G::MythicalPets, "phoenix", "Status") == "Awakened, Lv 40", "an unlocked Mythical shows its level");

    // Crystals: a failed roll shows nobody; an awakened Celestial is met, a shattered one is complete.
    s.DevClearWildlife();
    const Vector2 camp = world.SpawnPoint();
    s.MutableCelestials().DevForceRoll(0);
    s.DevTeleport({camp.x + 600.0f, camp.y}, world);
    s.DevPlaceCrystal({s.GetPlayer().Position().x + 110.0f, s.GetPlayer().Position().y}, Biome::FrozenTundra, 0);
    run(s, 1.2f);
    Check(found(s, G::Celestials) == 0, "a crystal that stays asleep reveals nothing");
    s.MutableCelestials().DevForceRoll(1);
    s.DevTeleport({camp.x + 600.0f, camp.y + 900.0f}, world);
    const int crystal = s.DevPlaceCrystal({s.GetPlayer().Position().x + 110.0f, s.GetPlayer().Position().y}, Biome::InfernoHighlands, 0);
    run(s, 1.0f);
    Check(entry(s, G::Celestials, "celestial_magma_small").state == S::Discovered && found(s, G::Celestials) == 1, "an awakened Celestial is discovered");
    run(s, celestialvfx::kRiseSeconds[0] + 0.2f);
    s.GetPlayer().Heal(1.0e6f);
    s.DevDamageWild(s.Celestials().Crystals()[static_cast<std::size_t>(crystal)].bossUnit, 1.0e7f, true);
    Check(entry(s, G::Celestials, "celestial_magma_small").state == S::Mastered && entry(s, G::Celestials, "celestial_magma_small").defeats == 1,
          "a shattered Celestial is complete");
    Check(fact(s, G::Celestials, "celestial_magma_small", "Status") == "Defeated once" && fact(s, G::Celestials, "celestial_magma_small", "Level") == "15 - 20" &&
              has(fact(s, G::Celestials, "celestial_magma_small", "Drops"), GetItemInfo(ItemId::CelestialShard).name),
          "a shattered Celestial shows its levels and drops");

    // Bosses: noticed = met, beaten = complete. A Sub Boss asleep in its lair, then a Main Boss called at its shrine.
    GameSession b;
    make(b);
    b.StartNewRun(world, "red_fox");
    b.DevClearWildlife();
    b.DevSpawnBoss("sandscar_scorpion", world);
    const Vector2 lair = b.GetPlayer().Position();
    b.DevTeleport({lair.x - 900.0f, lair.y}, world);
    run(b, 0.3f);
    Check(found(b, G::Bosses) == 0, "a boss that has not noticed the player is unknown");
    b.DevTeleport(lair, world);
    run(b, 0.1f);
    Check(entry(b, G::Bosses, "sandscar_scorpion").state == S::Discovered && found(b, G::Bosses) == 1 && toasts(b, "Sandscar Scorpion") == 1,
          "a boss fight opens its entry");
    Check(fact(b, G::Bosses, "sandscar_scorpion", "Rank") == "Sub-Boss" && fact(b, G::Bosses, "sandscar_scorpion", "Drops").empty(),
          "a boss only met keeps its drops to itself");
    run(b, 2.0f);
    b.GetPlayer().Heal(1.0e6f);
    b.DevDamageBoss("sandscar_scorpion", 1.0e7f, false);
    Check(entry(b, G::Bosses, "sandscar_scorpion").state == S::Mastered && entry(b, G::Bosses, "sandscar_scorpion").defeats == 1,
          "a defeated boss is complete");
    Check(has(fact(b, G::Bosses, "sandscar_scorpion", "Drops"), GetItemInfo(ItemId::SunscarRelic).name) &&
              has(fact(b, G::Bosses, "sandscar_scorpion", "Drops"), GetItemInfo(ItemId::GuardianEmblem).name),
          "a defeated boss shows its drops, the Guardian Emblem of every Sub-Boss too");
    b.DevSpawnBoss("ancient_treant", world);
    run(b, 0.1f);
    Check(entry(b, G::Bosses, "ancient_treant").state == S::Discovered && found(b, G::Bosses) == 2, "calling a Main Boss opens its entry");

    // Save / load.
    auto states = [](const GameSession& g) {
        std::vector<std::pair<int, int>> v;
        for (const BestiaryEntry& e : g.BestiaryEntries()) v.push_back({static_cast<int>(e.state), e.defeats});
        return v;
    };
    const nlohmann::json save = s.CaptureSave(world);
    std::string error;
    GameSession o;
    make(o);
    Check(o.RestoreSave(save, world, &error) && states(o) == states(s) && toasts(o, "") == 0, "save / load keeps every entry, silently: " + error);
    Check(o.CaptureSave(world)["bestiary"] == save["bestiary"], "saving again writes the same Bestiary");

    // A creature of a later version is kept but not counted.
    nlohmann::json later = save;
    later["bestiary"]["wild"]["moon_moth"] = 3;
    later["bestiary"]["met"].push_back("moon_king");
    Check(o.RestoreSave(later, world, &error) && states(o) == states(s) && o.CaptureSave(world)["bestiary"] == later["bestiary"],
          "unknown ids survive a round trip without counting: " + error);

    // A save from before the Bestiary: owned pets, Mythicals and beaten bosses are real deeds; wild animals start
    // empty except the tamed ones.
    nlohmann::json old = save;
    old.erase("bestiary");
    nlohmann::json lion;
    for (const nlohmann::json& pet : save["collection"]) {
        if (pet["id"] == "otter") lion = pet;
    }
    lion["id"] = "lion";
    lion["origin"] = "purchased";
    old["collection"].push_back(lion);
    old["bosses"]["duskweaver"]["defeats"] = 2;
    Check(o.RestoreSave(old, world, &error) && entry(o, G::BasePets, "otter").state == S::Mastered && entry(o, G::BasePets, "lion").state == S::Mastered &&
              entry(o, G::MythicalPets, "phoenix").state == S::Mastered && entry(o, G::Bosses, "duskweaver").defeats == 2 &&
              entry(o, G::Celestials, "celestial_magma_small").state == S::Mastered,
          "an old save keeps its pets, Mythicals and victories: " + error);
    Check(found(o, G::Wild) == 1 && entry(o, G::Wild, "wild_otter").state == S::Mastered && entry(o, G::Wild, "lion").state == S::Unknown,
          "an old save starts with the animals it tamed, not those it bought");
    o.DevClearWildlife();
    o.Notifications().Clear();
    o.DevSpawnWild("wild_otter", {o.GetPlayer().Position().x + 200.0f, o.GetPlayer().Position().y});
    run(o, 0.3f);
    Check(toasts(o, "") == 0, "an animal already known through taming is not announced again");

    // Damaged data is refused as a whole.
    const auto before = states(o);
    int refused = 0;
    const std::vector<std::string> broken{"[]", R"({"wild": {}})", R"({"wild": {"wolf": -1}, "met": []})", R"({"wild": {"wolf": "two"}, "met": []})",
                                          R"({"wild": {}, "met": [1, 2]})"};
    for (const std::string& text : broken) {
        nlohmann::json d = save;
        d["bestiary"] = nlohmann::json::parse(text);
        refused += !o.RestoreSave(d, world, &error) && states(o) == before ? 1 : 0;
    }
    Check(refused == static_cast<int>(broken.size()), "a damaged Bestiary refuses the save and changes nothing");

    // Death keeps the Bestiary, a new game starts a blank one.
    const auto alive = states(s);
    s.DevKillPlayer();
    Check(s.PlayerDead() && states(s) == alive, "death keeps the Bestiary");
    s.StartNewRun(world, "cobra");
    Check(found(s, G::Wild) == 0 && found(s, G::Celestials) == 0 && found(s, G::BasePets) == 1 && entry(s, G::BasePets, "cobra").state == S::Mastered,
          "a new game starts a blank Bestiary");
}

// Music & death sounds (2026-12-17): the track follows the fight, fades out then in; the two death stings.
// Owner round 2026-12-19: hotbar stacks used first, water for wild swimmers / fliers and Mythical auras, Saddle.
void TestRound1219(const PetDatabase& db) {
    std::printf("[2026-12-19: hotbar food, swimmers, Mythical water, Saddle]\n");
    {
        Inventory inv;
        inv.Slot(4) = ItemStack{ItemId::Meat, 5};
        inv.Slot(20) = ItemStack{ItemId::Meat, 5};
        Check(inv.Remove(ItemId::Meat, 1, 4) == 1 && inv.Slot(4).count == 4 && inv.Slot(20).count == 5,
              "eating from the hotbar uses the stack in hand (it used to drain the backpack: 'infinite' Meat)");
        inv.Remove(ItemId::Meat, 6, 4);
        Check(inv.Slot(4).Empty() && inv.Slot(20).count == 3, "...then the rest comes from the backpack");
    }
    {
        WildlifeDatabase wdb;
        wdb.Load(Paths::Data("wildlife.json"));
        bool swim = true;
        for (const char* id : {"wild_otter", "crab", "sea_turtle", "crocodile", "electric_eel", "octopus", "blue_crab"})
            swim = swim && wdb.Find(id) != nullptr && wdb.Find(id)->swims;
        Check(swim, "otter, crabs, turtle, crocodile, eel, octopus swim at land speed");
        bool fly = true;
        for (const char* id : {"snow_owl", "golden_eagle", "peregrine"}) fly = fly && wdb.Find(id) != nullptr && wdb.Find(id)->flies;
        Check(fly, "owl, eagle and falcon fly over water");
    }
    {
        auto mode = [&](const char* id, float* speed = nullptr) { return GameSession::PetWaterOf(*db.Pet(id), speed); };
        float tidal = 0.0f, venom = 0.0f, otter = 0.0f;
        Check(mode("phoenix") == GameSession::PetWater::Obsidian && mode("yeti") == GameSession::PetWater::Ice &&
                  mode("behemoth") == GameSession::PetWater::Earth,
              "Magma raises obsidian, Glacial ice, Quake earth over water");
        Check(mode("leviathan", &tidal) == GameSession::PetWater::Swim && mode("hydra", &venom) == GameSession::PetWater::Swim &&
                  mode("otter", &otter) == GameSession::PetWater::Swim && tidal > otter && otter > venom && venom > Terrain::kSwimSpeed,
              "Tidal swims fastest, Water pets at land speed, Venom at a middling speed");
        Check(mode("thunderbird") == GameSession::PetWater::Fly && mode("storm_pegasus") == GameSession::PetWater::Fly &&
                  mode("raiju") == GameSession::PetWater::None && mode("snowy_owl") == GameSession::PetWater::Fly,
              "Thunderbird, Storm Pegasus and the birds fly; Raiju does not");
    }
    {
        GameConfig cfg;
        LoadGameConfig(Paths::Data("balance.json"), cfg);
        World world;
        world.Generate(cfg.world);
        GameSession session;
        session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        session.StartNewRun(world, "lion");
        Player& player = session.GetPlayer();
        GameSession::FrameInput idle;
        {  // Dragging a stack out of the inventory panel drops it on the ground (owner 2026-12-19).
            const int had = player.Items().Count(ItemId::Meat);
            player.Items().Slot(15) = ItemStack{ItemId::Meat, 7};
            const std::size_t bags = session.Bags().size();
            session.InventoryDrop(15);
            Run(session, world, idle, 2.5f);
            Check(player.Items().Slot(15).Empty() && session.Bags().size() == bags + 1 && player.Items().Count(ItemId::Meat) == had,
                  "a dropped stack lies on the ground in front of the player (not picked up again on the spot)");
            player.SetPosition(session.Bags().back().position);
            Run(session, world, idle, 0.3f);
            Check(session.Bags().size() == bags && player.Items().Count(ItemId::Meat) == had + 7, "...and walking over it picks it back up");
        }
        player.Items().Slot(12) = ItemStack{ItemId::Saddle, 1};
        Check(!session.EquipFromSlot(12) && session.PetWorn(PetGearSlot::Saddle) == ItemId::None,
              "a Base pet cannot wear the Saddle");
        session.DevSwapPet("magma_chimera", world);
        Run(session, world, idle, 1.0f);
        Pet& pet = session.ActivePet();
        Check(pet.Data()->IsMythicalForm() && session.EquipFromSlot(12) && session.PetWorn(PetGearSlot::Saddle) == ItemId::Saddle,
              "the Magma Chimera wears it");
        pet.position = Add(player.Position(), {80.0f, 0.0f});
        GameSession::FrameInput ctrl;
        ctrl.mountToggle = true;
        Tap(session, world, ctrl);
        Check(session.Mounted(), "Left Ctrl near the pet: riding");
        GameSession::FrameInput gallop;
        gallop.move = {1.0f, 0.0f};
        gallop.sprint = true;
        const Vector2 from = player.Position();
        Run(session, world, gallop, 1.0f);
        Check(session.MountStamina() < GameSession::kMountStaminaMax && Length(Sub(pet.position, player.Position())) < 1.0f &&
                  Length(Sub(player.Position(), from)) > pet.MoveSpeed() * 1.2f,
              "Shift gallops faster than the mount walks; the mount carries the rider");
        Run(session, world, idle, 2.5f);
        Check(session.MountStamina() >= GameSession::kMountStaminaMax - 0.01f, "the mount's stamina refills in seconds");
        const float playerHp = player.Hp(), petHp = pet.Hp();
        player.TakeDamage(40.0f, true);
        const float taken = playerHp - player.Hp();
        Tap(session, world, idle);
        Check(taken > 0.0f && std::abs((petHp - pet.Hp()) - taken) < 1.0f, "a hit on the rider hurts the mount as much");
        // Owner bug 2026-12-19: swapping pets mid-ride took half the rider's HP (the new pet's HP read as a hit).
        session.DevOwnAllPets();
        player.Heal(player.MaxHp());
        Tap(session, world, idle);
        const float riderHp = player.Hp();
        session.DevSwapPet("hydra", world);
        Run(session, world, idle, 0.3f);
        session.DevSwapPet("phoenix", world);
        Run(session, world, idle, 0.3f);
        Check(session.Mounted() && session.ActivePet().Data()->id == "phoenix" && std::abs(player.Hp() - riderHp) < 1.0f,
              "swapping to another Mythical mid-ride: still riding, no HP lost");
        Pet& mount = session.ActivePet();
        // Riding is steered by right click (owner 2026-12-19), like a MOBA hero.
        {
            GameSession::FrameInput rmb;
            rmb.commandPressed = rmb.commandHeld = true;
            const Vector2 start = player.Position();
            rmb.aimWorld = Add(start, {0.0f, 200.0f});
            Tap(session, world, rmb);
            Run(session, world, idle, 1.2f);
            Check(session.Mounted() && Distance(player.Position(), rmb.aimWorld) < 30.0f && Distance(mount.position, player.Position()) < 1.0f,
                  "riding: a right click sends the mount there, and it stops");
        }
        // A dash skill carries the rider (it used to be pinned under the rider and never moved).
        {
            const Vector2 start = player.Position();
            mount.dashing = true;
            mount.dashDirection = {0.0f, -1.0f};
            mount.dashRemaining = mount.dashTotal = 300.0f;
            Run(session, world, idle, 0.6f);
            Check(session.Mounted() && Distance(player.Position(), start) > 150.0f && Distance(mount.position, player.Position()) < 1.0f,
                  "a dash skill moves the mount and the rider stays in the saddle");
        }
        // Over a lake: Storm Pegasus flies (legs still, drawn in the air); the Raiju at a gallop is a lightning beast.
        {
            const Terrain& t = world.GetTerrain();
            Vector2 lake{};
            bool found = false;
            for (const Terrain::Lake& l : t.Lakes())
                if (!found && l.radius > 260.0f && t.LiquidAt(l.center) == Terrain::Liquid::Water && t.SwimDepth(l.center) >= 1.0f &&
                    !t.DeepSea(l.center)) {
                    lake = l.center;
                    found = true;
                }
            session.DevSwapPet("storm_pegasus", world);
            Pet& peg = session.ActivePet();
            player.SetPosition(lake);
            peg.position = lake;
            Run(session, world, idle, 0.2f);
            Check(found && session.Mounted() && peg.flying && !peg.swimming, "Storm Pegasus over the lake: flying, not swimming");
            session.DevSwapPet("raiju", world);
            Pet& raiju = session.ActivePet();
            player.SetPosition(lake);
            raiju.position = lake;
            GameSession::FrameInput gallopOn;
            gallopOn.move = {1.0f, 0.0f};
            gallopOn.sprint = true;
            Run(session, world, gallopOn, 0.2f);
            const bool bolt = raiju.boltForm && !raiju.swimming;
            const Vector2 a = player.Position();
            Run(session, world, gallopOn, 0.5f);
            Check(session.Mounted() && bolt && Distance(player.Position(), a) > raiju.MoveSpeed() * 0.5f * 1.5f,
                  "the ridden Raiju galloping on water: a lightning beast, faster than its gallop on land");
            player.SetPosition(lake);  // it ran clean across the lake
            raiju.position = lake;
            Run(session, world, idle, 0.2f);
            Check(!raiju.boltForm && raiju.swimming, "...and back to a swimming Raiju when Shift is let go");
        }
        Pet& rider = session.ActivePet();
        Tap(session, world, ctrl);
        Check(!session.Mounted() && Length(Sub(rider.position, player.Position())) > rider.Radius(), "Left Ctrl again: off, beside the pet");
    }
}

void TestLavaCrossing(const PetDatabase& db) {
    std::printf("[2026-12-20: pets and riders over lava]\n");
    using PW = GameSession::PetWater;
    auto lava = [&](const char* id) { return GameSession::PetLavaOf(*db.Pet(id)); };
    bool fly = true;
    for (const char* id : {"snowy_owl", "peregrine_falcon", "golden_eagle", "thunderbird", "storm_pegasus"}) fly = fly && lava(id) == PW::Fly;
    Check(fly, "the owl, falcon, eagle, Thunderbird and Storm Pegasus fly over lava");
    Check(lava("phoenix") == PW::Swim && lava("magma_chimera") == PW::Swim && lava("cerberus") == PW::Swim,
          "Magma Mythicals swim in lava");
    Check(lava("yeti") == PW::Ice && lava("glacial_qilin") == PW::Ice && lava("frost_wyrm") == PW::Ice, "Glacial freeze it");
    Check(lava("behemoth") == PW::Earth && lava("world_turtle") == PW::Earth && lava("gargoyle") == PW::Earth, "Quake raise rock");
    Check(lava("leviathan") == PW::Cobble && lava("kraken") == PW::Cobble && lava("hippocampus") == PW::Cobble, "Tidal raise cobbles");
    Check(lava("hydra") == PW::None && lava("raiju") == PW::None && lava("red_fox") == PW::None, "everyone else is still stopped by lava");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "lion");
    session.DevOwnAllPets();
    Player& player = session.GetPlayer();
    GameSession::FrameInput idle;
    const Terrain& t = world.GetTerrain();
    Vector2 pool{};
    float poolR = 0.0f;
    for (const Terrain::Lake& l : t.Lakes())
        if (poolR == 0.0f && l.radius > 180.0f && t.LiquidAt(l.center) == Terrain::Liquid::Lava && t.Free(l.center) < -40.0f) {
            pool = l.center;
            poolR = l.radius;
        }
    Check(poolR > 0.0f, "a lava pool to test on");
    if (poolR == 0.0f) return;
    const Vector2 shore = Add(pool, {poolR + 220.0f, 0.0f});
    auto place = [&](const char* id, Vector2 offset = {0.0f, 0.0f}) -> Pet& {
        session.DevSwapPet(id, world);
        session.DevTeleport(shore, world);
        Pet& p = session.ActivePet();
        p.position = Add(pool, offset);
        p.velocity = {0.0f, 0.0f};
        Run(session, world, idle, 0.8f);  // past the swap-in (the pet stands still while it forms)
        return p;
    };
    auto lavaSlabs = [&](PW kind) {
        int n = 0;
        for (const GameSession::WaterPlatform& w : session.WaterPlatforms()) n += w.lava && w.kind == kind ? 1 : 0;
        return n;
    };

    Pet& yeti = place("yeti");
    Check(GameSession::OnLava(world, yeti.position) && lavaSlabs(PW::Ice) > 0, "the Yeti stays out on the lava and freezes it under its feet");
    bool shortIce = true;
    for (const GameSession::WaterPlatform& w : session.WaterPlatforms())
        if (w.lava && w.kind == PW::Ice) shortIce = shortIce && w.life <= 3.6f && w.life - w.melt >= 2.99f;
    Check(shortIce, "ice on lava holds 3 s, then melts fast");
    // The player steps onto that ice: not thrown back to the shore, not swimming.
    const Vector2 slab = session.WaterPlatforms().back().position;
    player.SetPosition(slab);
    Run(session, world, idle, 0.1f);
    Check(Distance(player.Position(), slab) < 20.0f && !player.Swimming(), "the player stands on the ice over lava");
    GameSession::FrameInput walkOff;
    walkOff.move = {0.0f, 1.0f};
    Run(session, world, walkOff, 1.0f);
    Check(t.WalkerFree(player.Position()) < 0.0f ? session.OnPlatform(player.Position(), player.Radius(), true) : true,
          "walking to the edge of the ice keeps the player on it (never standing in open lava)");
    bool neverInLava = true;
    for (int i = 0; i < 40; ++i) {  // 4 s: slabs melt under and round the player
        Run(session, world, idle, 0.1f);
        neverInLava = neverInLava && (t.WalkerFree(player.Position()) >= 0.0f || session.OnPlatform(player.Position(), player.Radius(), true));
    }
    Check(neverInLava, "as the ice melts the player is never left standing in open lava");

    const float side = poolR * 0.4f;
    Pet& phoenix = place("phoenix");
    Check(phoenix.swimming && phoenix.lavaWalk && GameSession::OnLava(world, phoenix.position), "the Phoenix swims in the lava");
    Pet& pegasus = place("storm_pegasus");
    Check(pegasus.flying && !pegasus.swimming && GameSession::OnLava(world, pegasus.position), "Storm Pegasus flies over the lava");
    Pet& behemoth = place("behemoth", {0.0f, -side});
    Check(lavaSlabs(PW::Earth) > 0 && GameSession::OnLava(world, behemoth.position), "Behemoth raises rock on the lava");
    Pet& leviathan = place("leviathan", {0.0f, side});
    Check(lavaSlabs(PW::Cobble) > 0 && GameSession::OnLava(world, leviathan.position), "Leviathan raises cobbles on the lava");
    Pet& hydra = place("hydra");
    Check(!hydra.lavaWalk && t.WalkerFree(hydra.position) >= hydra.Radius() - 1.0f, "the Hydra is pushed out of the lava as before");
}

// UI sounds (2026-12-22): short, soft at both ends, never harsh; Confirm longest and strongest, Back softest and falling.
// VFX Overhaul (2026-12-22): fields of energy, ground that breaks, thrown matter. Drawing only, but it must end.
void TestVfxFoundation() {
    using namespace vfx;
    const auto run = [](EffectsSystem& fx, float seconds) { for (float t = 0.0f; t < seconds; t += 1.0f / 60.0f) fx.Update(1.0f / 60.0f); };
    {
        EffectsSystem fx;
        std::size_t most[4]{}, holes[4]{};
        for (int q = 0; q < 4; ++q) {
            fx.Clear();
            fx.SetQuality(q);
            for (int i = 0; i < 400; ++i) { kit::Blast(fx, {0.0f, 0.0f}, 50.0f, VfxRamp::FoxFire); kit::Shatter(fx, {0.0f, 0.0f}, 60.0f); }
            most[q] = fx.Fields().size();
            holes[q] = fx.Breaks().size();
        }
        Check(most[0] >= 40 && most[0] < most[1] && most[1] < most[2] && most[2] < most[3] && most[3] <= 220 && holes[0] >= 1 && holes[0] < holes[3] && holes[3] <= 9,
              "VFX: fields and broken ground are capped, lower with the quality");
        fx.Clear();
        Check(fx.Fields().empty() && fx.Breaks().empty() && fx.AliveParticles() == 0, "VFX: Clear leaves nothing behind");
        {
            const kit::Beat later(fx, 0.5f);
            kit::Blast(fx, {0.0f, 0.0f}, 50.0f, VfxRamp::FoxFire, {0.4f});
            kit::Shatter(fx, {0.0f, 0.0f}, 50.0f, {1.0f, 1.0f});
        }
        run(fx, 0.4f);
        const bool waiting = fx.Fields().size() == 1 && fx.Fields()[0].age == 0.0f && fx.Breaks()[0].age == 0.0f;
        run(fx, 0.3f);
        const bool started = fx.Fields().size() == 1 && fx.Fields()[0].age > 0.05f && fx.Breaks()[0].age > 0.05f;
        run(fx, 1.2f);
        Check(waiting && started && fx.Fields().empty() && fx.Breaks().empty() && fx.EmitDelay() == 0.0f, "VFX: a later beat waits, plays and is gone");
    }
    {
        EffectsSystem fx;
        kit::Throw(fx, {0.0f, 0.0f}, 40, kit::Matter::Stone, VfxRamp::RhinoStone, {5.0f, 150.0f, 230.0f, 0.0f, 6.28f, 0.0f, 3.0f});
        float highest = 0.0f;
        for (int i = 0; i < 30; ++i) {
            fx.Update(1.0f / 60.0f);
            for (const Particle& p : fx.Particles()) if (p.alive) highest = std::max(highest, p.z);
        }
        run(fx, 1.1f);
        int lying = 0, alive = 0;
        for (const Particle& p : fx.Particles()) {
            if (!p.alive) continue;
            ++alive;
            lying += p.landed && p.z <= 0.01f && Length(p.velocity) < 1.0f ? 1 : 0;
        }
        Check(highest > 25.0f && alive > 20 && lying == alive, "VFX: thrown stones fly, fall and lie still (" + std::to_string(lying) + "/" + std::to_string(alive) + ")");
    }
    {
        const auto land = [](Vector2) { return true; };
        ScarShape fan, line;
        fan.broken = 200.0f; fan.reach = 300.0f; fan.plates = 90; fan.cracks = 8; fan.arcCenter = 0.6f; fan.arcSpread = 1.4f;
        line.broken = 30.0f; line.reach = 45.0f; line.plates = 16; line.cracks = 5; line.line = true; line.to = {300.0f, 80.0f};
        NovaScar f, g, l;
        f.Build({0.0f, 0.0f}, 5.0f, fan, land);
        g.Build({0.0f, 0.0f}, 5.0f, fan, land);
        l.Build({0.0f, 0.0f}, 5.0f, line, land);
        bool same = f.plates.size() == g.plates.size(), inFan = true, onLine = true, flat = true;
        for (std::size_t i = 0; i < f.plates.size() && same; ++i) same = f.plates[i].centre.x == g.plates[i].centre.x;
        for (const auto& p : f.plates) inFan = inFan && std::fabs(std::atan2(p.centre.y, p.centre.x) - 0.6f) < 0.95f && Length(p.centre) < 240.0f;
        for (const auto& p : l.plates) onLine = onLine && std::fabs(p.centre.x * 80.0f - p.centre.y * 300.0f) / 310.5f < 40.0f && p.centre.x > -40.0f && p.centre.x < 340.0f;
        for (const NovaScar* s : {&f, &l}) {
            for (const auto& p : s->plates) {
                const NovaPlatePose end = PoseNovaPlate(p, 3.0f, {1.0f, 1.0f, 3.0f});
                flat = flat && std::fabs(end.height) < 0.5f;
            }
        }
        Check(same && inFan && onLine && flat && f.plates.size() >= 8 && l.plates.size() >= 8, "VFX: a fan breaks only its fan, a furrow only its line, and both close (" + std::to_string(f.plates.size()) + ", " + std::to_string(l.plates.size()) + ")");
    }
}

// Owner, 2026-12-27: no crystal sound anywhere in the Celestials (moves, death, a crystal going out), only their element; and the ground it climbs out of
// really breaks: it heaves, its middle goes up and lands on the rim, a pit stays open.
void TestCelestialSounds() {
    std::printf("[Celestials: the sound of their element, the ground they break]\n");
    std::unordered_map<std::string, SkillSoundRecipe> bank;
    for (auto list : {BossSoundRecipes(), GlacialSoundRecipes(), TidalSoundRecipes(), QuakeSoundRecipes(), MythicSoundRecipes(), BeastSoundRecipes()}) {
        for (auto& r : list) bank.emplace(r.name, r);
    }
    BossDatabase defs;
    defs.Append(Paths::Data("celestials.json"));
    std::string missing, rings;
    std::set<std::string> known, blasts, fades;
    const auto hear = [&](const std::string& name) {
        if (!known.insert(name).second) return;
        const auto it = bank.find(name);
        if (it == bank.end()) {
            missing += " " + name;
            return;
        }
        for (int v = 0; v < std::max(1, it->second.variations); ++v) {
            sfx::Rng rng(1234u + 77u * static_cast<std::uint32_t>(v));
            const float ms = RingingMs(it->second.render(rng, v));
            if (ms > 60.0f) rings += " " + name + "(" + std::to_string(static_cast<int>(ms)) + ")";
        }
    };
    for (const BossDef& d : defs.Bosses()) if (d.tier == BossTier::Celestial) for (const std::string& n : {d.roarSound, d.dieSound, d.hurtSound}) hear(n);
    const std::size_t voices = known.size();
    for (int b = 0; b < 6; ++b) {
        const Biome biome = static_cast<Biome>(b);
        EffectsSystem fx;
        const Vector2 at{300.0f, 300.0f};
        const auto drain = [&] { for (const SoundCue& c : fx.TakeSounds()) hear(c.name); };
        for (StrikeLook look : {StrikeLook::CrystalSlash, StrikeLook::CrystalBurst, StrikeLook::CrystalSpire, StrikeLook::CrystalLane, StrikeLook::CrystalRing, StrikeLook::CrystalStar}) {
            for (bool heavy : {false, true}) {
                BossStrike s;
                s.look = look;
                s.position = at;
                s.radius = 150.0f;
                celestialvfx::Impact(fx, s, biome, heavy, "");
                drain();
            }
        }
        celestialvfx::Awaken(fx, at, 60.0f, biome);
        celestialvfx::Ward(fx, at, 60.0f, biome);
        celestialvfx::Blink(fx, at, 60.0f, biome);
        celestialvfx::ShardBreak(fx, at, biome);
        celestialvfx::Shatter(fx, at, 60.0f, biome, false);
        celestialvfx::Shatter(fx, at, 60.0f, biome, true);
        drain();
        celestialvfx::Fizzle(fx, at, 60.0f, biome);
        celestialvfx::Dissolve(fx, at, 60.0f, biome);
        for (const SoundCue& c : fx.TakeSounds()) fades.insert(c.name), hear(c.name);
        std::set<std::string> rise;
        for (int i = 0; i < 180; ++i) {
            celestialvfx::Rising(fx, at, 60.0f, biome, i / 60.0f, (i + 1) / 60.0f, 2.8f);
            for (const SoundCue& c : fx.TakeSounds()) rise.insert(c.name), hear(c.name);
        }
        const celestialvfx::Sounds& own = celestialvfx::Sfx(biome);
        if (rise.count(own.stir) == 0 || rise.count(own.breach) == 0) missing += " rise" + std::to_string(b);
        blasts.insert(own.breach);
        for (const char* n : {own.bolt, own.charge, own.heal, own.elite}) hear(n);
    }
    Check(missing.empty() && voices == 12 && blasts.size() == 6 && fades.size() == 6, "every sound of the Celestials exists, each element has its own voice, dying voice, breaking out and fading away (" + std::to_string(known.size()) + " sounds" + missing + ")");
    Check(rings.empty(), "no sound of a Celestial or its crystal rings like crystal" + rings);

    NovaScar scar;
    ScarShape shape;
    shape.broken = celestialvfx::kRiseRadius[2];
    shape.reach = shape.broken * 1.5f;
    scar.Build({0.0f, 0.0f}, 5.0f, shape, [](Vector2) { return true; });
    const float swell = celestialvfx::kRiseSeconds[2] * celestialvfx::kBreachAt;
    const ScarForce how{shape.broken / 211.2f, 1.0f, 1.0e6f, swell};
    bool whole = true, heaved = false, thrown = false, smooth = true, sane = true;
    int inPit = 0, left = 0;
    for (const NovaScar::Plate& p : scar.plates) {
        whole = whole && std::fabs(PoseNovaPlate(p, 0.0f, how).height) < 0.01f && PoseNovaPlate(p, 0.0f, how).size > 0.999f;
        heaved = heaved || (p.u < 0.4f && PoseNovaPlate(p, swell * 0.98f, how).height > 15.0f);
        NovaPlatePose before = PoseNovaPlate(p, 0.0f, how);
        for (int i = 1; i <= 240; ++i) {
            const NovaPlatePose q = PoseNovaPlate(p, i / 60.0f, how);
            thrown = thrown || q.height > 60.0f;
            smooth = smooth && std::fabs(q.height - before.height) < 26.0f;
            sane = sane && std::isfinite(q.height + q.shift.x + q.shift.y + q.turn + q.tilt.x + q.tilt.y) && q.size > 0.5f;
            before = q;
        }
        const float hole = shape.broken * 0.45f;
        const Vector2 lies = math::Add(p.centre, PoseNovaPlate(p, 60.0f, how).shift);
        if (math::Length(p.centre) < hole) ++inPit;
        if (math::Length(lies) < hole) ++left;
    }
    Check(whole && heaved && thrown && smooth && sane, "a Celestial's ground heaves first, then goes up in pieces, without a jump");
    Check(inPit >= 6 && left == 0, "the pieces land on the rim: a pit stays open (" + std::to_string(inPit) + " plates left it, " + std::to_string(left) + " fell back)");
}

// Every skill of the 30 Base Pets and the 18 Mythical Pets draws something, nothing it draws is broken, and all of it ends.
// The 12 biome bosses (VFX overhaul, phase 5): every blow has a picture, it is sane, it ends, and it keeps the owner's rules.
void TestBossEffects() {
    using L = StrikeLook;
    static const struct { const char* boss; std::vector<L> looks; } kArt[] = {
        {"ancient_treant", {L::Gore, L::Slam, L::Log, L::RootSpike, L::Grasp, L::RootRing}},
        {"frostwing_dragon", {L::Bite, L::Erupt, L::Snowball, L::Claw, L::Tail, L::FrostCone, L::IcePillar, L::Hail, L::Crash, L::FrostRing, L::IceField}},
        {"mycelium_king", {L::Rend, L::ShadowRise, L::Pounce, L::Lash, L::SporePop, L::FungalRing, L::Sprout}},
        {"thorn_colossus", {L::SandBreak, L::SandLane, L::Sandstorm, L::AmberRing, L::Awakening, L::ThornBloom, L::SolarHammer}},
        {"abyssal_kraken", {L::TideWing, L::TideWave, L::Undertow, L::Whirlpool, L::Breach, L::Ripple, L::TentacleSlam, L::TentacleSweep, L::InkSplash, L::Geyser, L::Tsunami}},
        {"infernal_dragon", {L::MoltenBite, L::CoalImpact, L::LavaErupt, L::HeatWave, L::DragonClaw, L::TailSweep, L::WingGust, L::FireBreath, L::Meteor, L::LavaFlood, L::SkyCrash}},
    };
    int blows = 0, seen = 0, sane = 0, ended = 0, broken = 0;
    std::string silent, spoilt, liquid, unsafe, warned;
    const auto over = [](const EffectsSystem& fx) { return fx.AliveParticles() == 0 && fx.Fields().empty() && fx.Breaks().empty() && fx.Bolts().empty(); };
    const auto good = [](const EffectsSystem& fx) {
        bool ok = true;
        for (const VfxField& f : fx.Fields()) ok = ok && std::isfinite(f.position.x + f.position.y + f.rotation + f.a + f.b) && f.size > 0.0f && f.size < 1500.0f && f.life > 0.0f && f.life < 6.0f && f.alpha > 0.0f;
        for (const Particle& p : fx.Particles()) ok = ok && (!p.alive || (std::isfinite(p.position.x + p.position.y + p.velocity.x) && p.maxLife > 0.0f));
        return ok;
    };
    for (const auto& art : kArt) for (L look : art.looks) for (StrikeShape shape : {StrikeShape::Circle, StrikeShape::Cone, StrikeShape::Lane, StrikeShape::Ring}) for (int q : {0, 3}) {
        if (look == L::LavaFlood && shape == StrikeShape::Cone) continue;  // the quarter's warning
        BossStrike s;
        s.look = look;
        s.shape = shape;
        s.position = {500.0f, 400.0f};
        s.angle = 0.4f;
        s.radius = 260.0f;
        s.inner = shape == StrikeShape::Ring || look == L::TideWave ? 170.0f : 0.0f;
        s.length = look == L::FireBreath || look == L::FrostCone ? 90.0f : 420.0f;  // the breaths: where the jaws are, inside their reach
        s.half = 90.0f;
        s.spread = 1.6f;
        s.damage = 50.0f;
        const std::string name = std::string(art.boss) + " " + std::to_string(static_cast<int>(look));
        EffectsSystem fx;
        fx.SetQuality(q);
        bossvfx::StrikeArt(fx, s, art.boss);
        ++blows;
        if (shape == StrikeShape::Ring) for (const VfxField& f : fx.Fields()) {  // the crest of a ring starts inside its band: the safe middle stays clear
            const bool ring = look == L::RootRing || look == L::FrostRing || look == L::IceField || look == L::AmberRing || look == L::Awakening || look == L::Ripple || look == L::HeatWave;
            if (ring && f.shape == FieldShape::Front && f.size > s.radius * 0.8f && f.b * 0.9f * f.size < s.inner) unsafe = name;
        }
        fx.Update(1.0f / 60.0f);
        if (!fx.Fields().empty() && fx.AliveParticles() > 0) ++seen; else if (silent.empty()) silent = name;
        if (good(fx)) ++sane; else spoilt = name;
        if (!fx.Breaks().empty()) {
            if (look == L::SolarHammer && shape == StrikeShape::Cone) ++broken; else broken += 1000;
        }
        for (const VfxField& f : fx.Fields()) if (f.layer == static_cast<std::uint8_t>(VfxLayer::Ground) && f.shape != FieldShape::Stain) liquid = name;
        for (int i = 0; i < 300 && !over(fx); ++i) fx.Update(1.0f / 30.0f);
        ended += over(fx) ? 1 : 0;
        s.damage = 0.0f;  // a warning only: nothing goes off
        fx.Clear();
        bossvfx::StrikeArt(fx, s, art.boss);
        if (look != L::LavaFlood && !(over(fx) && fx.Fields().empty())) warned = name;
        s.damage = 50.0f;  // Celestials have art of their own (CelestialVfx)
        bossvfx::StrikeArt(fx, s, "verdant_small");
        if (look != L::LavaFlood && !over(fx)) warned = name + " celestial";
    }
    Check(blows > 400 && seen == blows, "VFX: every blow of every biome boss shows something, on Low and on Ultra (" + silent + ")");
    Check(sane == blows && ended == blows, "VFX: the bosses' effects hold no bad numbers and all end (" + std::to_string(sane) + "/" + std::to_string(ended) + "/" + std::to_string(blows) + " " + spoilt + ")");
    Check(broken == 2, "VFX: of the bosses only the Colossus' Sun Hammer breaks the ground (" + std::to_string(broken) + ")");
    Check(liquid.empty(), "VFX: nothing a boss' blow leaves on the ground is liquid, only soft stains (" + liquid + ")");
    Check(unsafe.empty(), "VFX: the crest of a ring attack never runs over its safe middle (" + unsafe + ")");
    Check(warned.empty(), "VFX: a mere warning does not go off, a Celestial keeps its own art (" + warned + ")");

    BossDatabase defs;
    defs.Load(Paths::Data("bosses.json"));
    std::set<int> ramps;
    for (const BossDef& d : defs.Bosses()) if (d.tier != BossTier::Celestial) ramps.insert(static_cast<int>(bossvfx::BossRamp(d.id)));
    Check(ramps.size() == 12 && ramps.count(static_cast<int>(VfxRamp::White)) == 0, "VFX: every biome boss has colours of its own");

    EffectsSystem fx;  // what flies and what is left behind, for four seconds
    fx.SetQuality(3);
    bool ok = true;
    for (int i = 0; i < 240; ++i) {
        for (int k = 0; k <= static_cast<int>(BossShot::Look::Crystal); ++k) {
            BossShot shot;
            shot.look = static_cast<BossShot::Look>(k);
            shot.to = {600.0f, 200.0f};
            shot.velocity = {300.0f, 80.0f};
            shot.position = Scale(shot.velocity, i / 60.0f);
            shot.age = i / 60.0f;
            shot.life = 4.0f;
            bossvfx::ShotTick(fx, shot, "cindermaw", 1.0f / 60.0f);
        }
        for (int k = 0; k <= static_cast<int>(BossPatch::Look::Ice); ++k) {
            BossPatch patch;
            patch.look = static_cast<BossPatch::Look>(k);
            patch.radius = 90.0f;
            patch.life = 8.0f;
            patch.age = i / 60.0f;
            bossvfx::PatchTick(fx, patch, 1.0f / 60.0f);
        }
        fx.Update(1.0f / 60.0f);
        ok = ok && good(fx);
    }
    const bool alive = fx.AliveParticles() > 0;
    for (int i = 0; i < 240 && !over(fx); ++i) fx.Update(1.0f / 30.0f);
    Check(ok && alive && over(fx), "VFX: the bosses' shots and patches trail effects that end");
}

// The Celestials (VFX overhaul, phase 6): six kinds, six looks, light and heavy. The owner's rules: only the element, nothing
// liquid or broken on the ground, and what a blow, a rise or a shield draws ends.
void TestCelestialEffects() {
    using L = StrikeLook;
    static const struct { L look; StrikeShape shape; std::vector<int> parts; } kBlows[] = {
        {L::CrystalSlash, StrikeShape::Cone, {0, 1, 2, 10, 11}}, {L::CrystalBurst, StrikeShape::Circle, {0, 20, 30}}, {L::CrystalSpire, StrikeShape::Circle, {0, 20, 40, 60}},
        {L::CrystalLane, StrikeShape::Lane, {0}}, {L::CrystalRing, StrikeShape::Ring, {0, 1}}, {L::CrystalStar, StrikeShape::Circle, {0}},
    };
    int blows = 0, seen = 0, sane = 0, ended = 0;
    std::string silent, ground, unsafe, warned, spikes;
    std::set<int> ramps;
    const auto over = [](const EffectsSystem& fx) { return fx.AliveParticles() == 0 && fx.Fields().empty() && fx.Breaks().empty() && fx.Bolts().empty(); };
    const auto good = [](const EffectsSystem& fx) {
        bool ok = true;
        for (const VfxField& f : fx.Fields()) ok = ok && std::isfinite(f.position.x + f.position.y + f.rotation + f.a + f.b) && f.size > 0.0f && f.size < 1500.0f && f.life > 0.0f && f.life < 6.0f && f.alpha > 0.0f;
        for (const Particle& p : fx.Particles()) ok = ok && (!p.alive || (std::isfinite(p.position.x + p.position.y + p.velocity.x) && p.maxLife > 0.0f));
        return ok;
    };
    for (int b = 0; b < 6; ++b) {
        const Biome biome = static_cast<Biome>(b);
        const VfxRamp ramp = celestialvfx::Ramp(biome);
        ramps.insert(static_cast<int>(ramp));
        for (const auto& k : kBlows) for (int part : k.parts) for (bool heavy : {false, true}) for (int q : {0, 3}) {
            BossStrike s;
            s.look = k.look;
            s.shape = k.shape;
            s.part = part;
            s.position = {500.0f, 400.0f};
            s.angle = 0.4f;
            s.radius = 220.0f;
            s.inner = k.shape == StrikeShape::Ring ? 140.0f : 0.0f;
            s.length = 420.0f;
            s.half = 60.0f;
            s.spread = 1.8f;
            s.damage = 50.0f;
            const std::string name = std::to_string(b) + " look " + std::to_string(static_cast<int>(k.look)) + " part " + std::to_string(part);
            EffectsSystem fx;
            fx.SetQuality(q);
            bossvfx::art::Celestial(fx, s, ramp, heavy, part == 20 ? "meteor_fall" : "");
            ++blows;
            if (k.shape == StrikeShape::Ring) for (const VfxField& f : fx.Fields()) if (f.shape == FieldShape::Front && f.size > s.radius * 0.8f && f.b * 0.9f * f.size < s.inner) unsafe = name;
            fx.Update(1.0f / 60.0f);
            if (!fx.Fields().empty() && fx.AliveParticles() > 0) ++seen; else if (silent.empty()) silent = name;
            bool ok = good(fx);
            for (int i = 0; i < 300 && !over(fx); ++i) {
                if (!fx.Breaks().empty()) ground = name;
                for (const VfxField& f : fx.Fields()) if (f.layer == static_cast<std::uint8_t>(VfxLayer::Ground) && f.shape != FieldShape::Stain) ground = name;
                for (const Particle& p : fx.Particles()) if (p.alive && ((p.sprite >= VfxSprite::CelestialShardVerdant && p.sprite <= VfxSprite::CelestialSpireMagma) || p.sprite == VfxSprite::IceShard || p.sprite == VfxSprite::Crystal)) spikes = name;
                fx.Update(1.0f / 30.0f);
                ok = ok && good(fx);
            }
            sane += ok ? 1 : 0;
            ended += over(fx) ? 1 : 0;
            s.damage = 0.0f;  // the line a dash is about to take
            bossvfx::art::Celestial(fx, s, ramp, heavy, "");
            if (!over(fx)) warned = name;
        }
    }
    Check(blows == 384 && seen == blows, "VFX: every blow of every Celestial shows something, on Low and on Ultra (" + std::to_string(seen) + "/" + std::to_string(blows) + " " + silent + ")");
    Check(sane == blows && ended == blows, "VFX: the Celestials' effects hold no bad numbers and all end (" + std::to_string(sane) + "/" + std::to_string(ended) + "/" + std::to_string(blows) + ")");
    Check(ground.empty() && spikes.empty(), "VFX: a Celestial's blow breaks no ground, leaves no liquid and throws no crystal (" + ground + "; " + spikes + ")");
    Check(unsafe.empty() && warned.empty(), "VFX: a Celestial's ring keeps its safe middle clear, a mere warning does not go off (" + unsafe + "; " + warned + ")");
    Check(ramps.size() == 6 && ramps.count(static_cast<int>(VfxRamp::White)) == 0, "VFX: every kind of Celestial has colours of its own");

    bool ok = true, alive = true, done = true;  // everything around the fight: waking, rising, bolts, whirlpool, shield, blessing, death
    for (int b = 0; b < 6; ++b) for (int q : {0, 3}) {
        const Biome biome = static_cast<Biome>(b);
        const Vector2 at{300.0f, 300.0f};
        EffectsSystem fx;
        fx.SetQuality(q);
        celestialvfx::Awaken(fx, at, 60.0f, biome);
        for (int i = 0; i < 180; ++i) {
            const float t = i / 60.0f;
            celestialvfx::Rising(fx, at, 40.0f, biome, t, t + 1.0f / 60.0f, 2.8f);
            BossShot shot;
            shot.look = BossShot::Look::Crystal;
            shot.velocity = {300.0f, 80.0f};
            shot.position = Scale(shot.velocity, t);
            shot.age = t;
            shot.life = 4.0f;
            celestialvfx::Trail(fx, shot, biome, 1.0f / 60.0f);
            if (i % 6 == 0) {
                celestialvfx::Charge(fx, at, 40.0f, biome);
                celestialvfx::Undertow(fx, at, 260.0f, 0.3f * i, (i % 30) / 30.0f, biome);
            }
            if (i == 60) celestialvfx::Ward(fx, at, 90.0f, biome, 80.0f);
            if (i == 70) celestialvfx::Heal(fx, at, 90.0f, biome);
            if (i == 80) celestialvfx::Blink(fx, at, 40.0f, biome);
            if (i == 90) celestialvfx::ShardBreak(fx, at, biome);
            if (i == 100) celestialvfx::Fizzle(fx, at, 60.0f, biome);
            if (i == 110) celestialvfx::Dissolve(fx, at, 60.0f, biome);
            if (i == 120) celestialvfx::Shatter(fx, at, 60.0f, biome, true);
            fx.Update(1.0f / 60.0f);
            ok = ok && good(fx);
            alive = alive && fx.AliveParticles() > 0;
        }
        for (int i = 0; i < 300 && !over(fx); ++i) fx.Update(1.0f / 30.0f);
        done = done && over(fx);
    }
    Check(ok && alive && done, "VFX: a Celestial's waking, rise, bolts, shield, blessing and death show and end");
}

void TestPetEffects(const PetDatabase& db) {
    using namespace vfx;
    const Vector2 P{100.0f, 100.0f}, T{300.0f, 140.0f};
    int skills = 0, seen = 0, ended = 0, sane = 0, pets = 0, mythics = 0;
    std::string silent, endless, spoilt, liquid;
    std::set<int> ramps;
    std::set<std::string> breakers;  // pets whose effects break the ground
    for (const PetData& pet : db.Pets()) {
        const bool mythic = pet.IsMythicalForm();
        ++(mythic ? mythics : pets);
        if (!pet.starter || mythic) ramps.insert(static_cast<int>(PetRamp(pet.id, VfxRamp::White)));
        std::vector<std::string> ids{pet.basicAttack};
        ids.insert(ids.end(), pet.skills.begin(), pet.skills.end());
        for (const std::string& id : ids) {
            const SkillData* s = db.Skill(id);
            if (s == nullptr || (mythic && s->fx.empty())) continue;
            for (int q : {0, 3}) {
                ++skills;
                EffectsSystem fx;
                fx.SetQuality(q);
                const BeastSignature scope(pet.id, s->slot == "R");
                const Element e = s->element;
                const std::string& fxId = s->fx;
                float acc = 0.0f;
                if (!fxId.empty()) {
                    switch (s->behavior) {
                        case SkillBehavior::BasicMelee: BeastStrike(fx, fxId, e, P, T, 36.0f, false); break;
                        case SkillBehavior::BasicRanged:
                        case SkillBehavior::Projectile: BeastCast(fx, fxId, e, P, 0.3f, 36.0f); BeastSignatureHit(fx, e, T, 0.3f, 30.0f, 1.0f); break;
                        case SkillBehavior::Cone: BeastCone(fx, fxId, e, P, 0.3f, 1.4f, 220.0f); break;
                        case SkillBehavior::Dash:
                            BeastDashStart(fx, fxId, e, P, 0.3f, true);
                            for (int i = 0; i < 20; ++i) BeastDashStep(fx, fxId, e, {P.x + 12.0f * i, P.y}, 0.3f, true, 1.0f / 60.0f);
                            BeastDashHit(fx, fxId, e, T);
                            BeastImpact(fx, fxId, e, T, 120.0f);
                            break;
                        case SkillBehavior::GroundZone:
                            BeastZoneStart(fx, fxId, e, T, 170.0f, 4.0f);
                            for (int style = 3; style <= 6; ++style) for (int i = 0; i < 30; ++i) BeastStyleZoneTick(fx, style, T, 170.0f, 1.0f, 1.0f / 60.0f);
                            break;
                        case SkillBehavior::SelfPulse: BeastPulse(fx, fxId, e, P, 170.0f); break;
                        case SkillBehavior::ChainLightning: BeastChain(fx, fxId, e, P, T, true); break;
                        case SkillBehavior::TargetDebuff: BeastBite(fx, fxId, e, P, T, 28.0f); break;
                        case SkillBehavior::Nova: BeastNova(fx, fxId, e, P, 230.0f); break;
                        default: BeastBuff(fx, fxId, e, P, 90.0f); break;
                    }
                    if (s->slot == "R") BeastChargeStart(fx, fxId, e, P);
                    if (mythic) {  // what only they have: later blows, storms over an area and their last blow, living ground, an aura
                        float acc2 = 0.0f, step = 0.0f;
                        BeastShot(fx, fxId, e, P, 0.3f);
                        for (int k = 1; k <= 3; ++k) MythicFollowUpBite(fx, fxId, k, P, T, 28.0f);
                        for (int style = 0; style <= 9; ++style) {
                            for (int i = 0; i < 12; ++i) MythicFieldTick(fx, T, 200.0f, 1.0f, style, i % 2 == 0, 1.0f / 60.0f);
                            if (s->slot == "R") { MythicStrikeFall(fx, T, 1.0f, style); MythicZoneBurst(fx, T, 200.0f, style); }
                        }
                        for (int i = 0; i < 40; ++i) MythicAuraTick(fx, pet.id, P, 44.0f, 0.4f, 1.0f, 1.0f, 1.0f / 60.0f, step);
                        if (s->slot == "R") for (int i = 0; i < 30; ++i) BeastCharge(fx, fxId, e, P, 300.0f, static_cast<float>(i) / 30.0f, 1.0f / 60.0f, acc2);
                    }
                } else {  // the six starters go through their own names
                    const bool basic = s->slot == "Basic";
                    if (e == Element::Fire) { FlameShotCast(fx, P, 0.0f); FlameShotHit(fx, T); FireballExplode(fx, T, 90.0f); FlameWave(fx, P, 0.0f, 1.0f, 220.0f); BlazingDashStart(fx, P, 0.0f); BlazingDashEnd(fx, T); InfernoBurst(fx, T, 190.0f, 7.0f); }
                    else if (e == Element::Poison) { VenomShotHit(fx, T); PoisonOrbBurst(fx, T, 90.0f); ToxicPoolStart(fx, T, 120.0f, 4.0f); VenomCurse(fx, P, T, 28.0f); PetrifyingVenom(fx, P, 0.0f, 1.3f, 340.0f); PetrifyOn(fx, T, 28.0f); PetrifyBreak(fx, T, 28.0f); }
                    else if (e == Element::Ice) { IceCast(fx, P, 0.0f, true); IceHit(fx, T, true); FrostWind(fx, P, 0.0f, 1.2f, 240.0f); FrozenFieldStart(fx, T, 130.0f, 4.0f); FrozenFieldEnd(fx, T, 130.0f); GlacialBloom(fx, P, 200.0f, 3.0f); FreezeOn(fx, T, 28.0f); FreezeBreak(fx, T, 28.0f); }
                    else { ElementCast(fx, e, P, 0.0f, basic); ElementHit(fx, e, T, basic); ElementBuff(fx, e, P, 28.0f); ElementBuff(fx, e, P, 28.0f, true); ElementChargeStart(fx, e, P); if (e == Element::Earth) { EarthSlam(fx, P, 170.0f); EarthSlam(fx, P, 370.0f, 0.4f, 1.9f); } if (e == Element::Lightning) { ElectricStrike(fx, P, T); ElectricStrike(fx, P, T, true); DashArrive(fx, T); } if (e == Element::Water) { WaterHeal(fx, P, 28.0f); WaterHealWave(fx, P, 400.0f); TidalLaunch(fx, P, 0.0f); } }
                }
                fx.Update(1.0f / 60.0f);  // particles are counted as they move
                const std::size_t bodies = fx.Fields().size() + fx.Bolts().size() + fx.Breaks().size();
                if (!fx.Breaks().empty()) {
                    breakers.insert(pet.id);
                    if (pet.element != Element::Earth && pet.element != Element::Quake && pet.id != "polar_bear" && pet.id != "yeti") spoilt = id;
                }
                for (const VfxField& f : fx.Fields()) if (f.layer == static_cast<std::uint8_t>(VfxLayer::Ground) && f.shape != FieldShape::Stain) {
                    liquid = id;  // the Magma Mythicals' lava comes from the gameplay (TestLavaBurns)
                }
                for (const Particle& p : fx.Particles()) {
                    using S = VfxSprite;
                    if (p.alive && p.layer == VfxLayer::Ground && (p.sprite == S::Splash || p.sprite == S::CorrodeMark || p.sprite == S::WetGround || p.sprite == S::FrozenGround || p.sprite == S::LightningScorch)) liquid = id;
                }
                if (fx.AliveParticles() > 0 && bodies > 0) ++seen; else if (silent.empty()) silent = id;
                bool ok = true;
                for (const VfxField& f : fx.Fields()) ok = ok && std::isfinite(f.position.x + f.position.y + f.rotation) && f.size > 0.0f && f.size < 900.0f && f.life > 0.0f && f.life < 6.0f && f.alpha > 0.0f;
                for (const Particle& p : fx.Particles()) ok = ok && (!p.alive || (std::isfinite(p.position.x + p.position.y + p.velocity.x) && p.maxLife > 0.0f));
                for (const VfxBreak& b : fx.Breaks()) ok = ok && b.radius > 5.0f && b.life < (mythic ? 12.0f : 8.0f);
                sane += ok ? 1 : 0;
                const auto over = [&] { return fx.AliveParticles() == 0 && fx.Fields().empty() && fx.Breaks().empty() && fx.Bolts().empty(); };
                for (int i = 0; i < (mythic ? 420 : 270) && !over(); ++i) fx.Update(1.0f / 30.0f);
                if (over()) ++ended; else if (endless.empty()) endless = id;
            }
        }
    }
    Check(pets == 30 && mythics == 18 && ramps.size() == 42 && ramps.count(static_cast<int>(VfxRamp::White)) == 0, "VFX: every Base Pet and every Mythical Pet has colours of its own");
    Check(spoilt.empty() && breakers.size() == 10 && breakers.count("polar_bear") == 1 && breakers.count("yeti") == 1,
          "VFX: only the Earth pets, the Quake Mythicals, the Polar Bear and the Yeti break the ground (" + std::to_string(breakers.size()) + " " + spoilt + ")");
    Check(liquid.empty(), "VFX: nothing a pet's art leaves on the ground is liquid, only soft stains (" + liquid + ")");
    {  // Low draws one broken patch: the small ones of the follow-up blows must not close the Ultimate's crater
        EffectsSystem fx;
        fx.SetQuality(0);
        VfxBreak crater, chip;
        crater.radius = 200.0f;
        crater.life = 8.0f;
        chip.radius = 40.0f;
        chip.life = 2.0f;
        fx.Break(crater);
        fx.Break(chip);
        const bool kept = fx.Breaks().size() == 1 && fx.Breaks()[0].radius == 200.0f;
        crater.radius = 320.0f;  // the last, larger collapse does replace the first one, even if it closes a little sooner
        crater.life = 7.0f;
        fx.Break(crater);
        Check(kept && fx.Breaks().size() == 1 && fx.Breaks()[0].radius == 320.0f, "VFX: a small broken patch never closes a great crater that outlives it, a larger one does");
    }
    {  // a stain has a few live bits of its element on it, and both are gone after its time
        int good = 0;
        const VfxRamp kinds[] = {VfxRamp::FoxFire, VfxRamp::OwlFrost, VfxRamp::OtterBubble, VfxRamp::OctoInk, VfxRamp::BoarMud, VfxRamp::JaguarStorm, VfxRamp::CobraViolet, VfxRamp::StaffNature};
        for (VfxRamp ramp : kinds) {
            EffectsSystem fx;
            fx.SetQuality(3);
            kit::Trace(fx, T, 120.0f, ramp, 2.0f);
            const bool one = std::count_if(fx.Fields().begin(), fx.Fields().end(), [](const VfxField& f) { return f.shape == FieldShape::Stain; }) == 1;
            int busy = 0;  // frames with something alive on it: the bits come one after another
            for (int i = 0; i < 150; ++i) {
                fx.Update(1.0f / 30.0f);
                busy += fx.Fields().size() > 1 || !fx.Bolts().empty() || fx.AliveParticles() > 0 ? 1 : 0;
            }
            good += one && busy > 15 && fx.Fields().empty() && fx.Bolts().empty() && fx.AliveParticles() == 0 ? 1 : 0;
        }
        Check(good == 8, "VFX: every element's ground mark is one stain with live bits, and it ends (" + std::to_string(good) + "/8)");
    }
    {  // the ElemenStaff: seven elements in seven colours, only its Earth breaks the ground, only when charged; all of it ends
        int fine = 0, broken = 0;
        std::set<int> used;
        for (int element = 0; element < kStaffElements; ++element) {
            for (bool charged : {false, true}) {
                EffectsSystem staff;
                staff.SetQuality(2);
                weaponvfx::ElemenBurst(staff, element, T, charged ? 230.0f : 140.0f, charged);
                staff.Update(1.0f / 60.0f);
                bool own = false;
                for (const VfxField& f : staff.Fields()) own = own || f.ramp == weaponvfx::ElemenRamp(element);
                if (!staff.Breaks().empty()) broken += element == static_cast<int>(StaffElement::Earth) && charged ? 1 : 100;
                const bool body = own && staff.AliveParticles() > 0;
                for (int i = 0; i < 240; ++i) staff.Update(1.0f / 30.0f);
                fine += body && staff.AliveParticles() == 0 && staff.Fields().empty() && staff.Bolts().empty() && staff.Breaks().empty() ? 1 : 0;
            }
            used.insert(static_cast<int>(weaponvfx::ElemenRamp(element)));
        }
        Check(fine == 2 * kStaffElements && used.size() == kStaffElements && broken == 1,
              "VFX: the ElemenStaff's seven elements each burst in their own colours (" + std::to_string(fine) + "/" + std::to_string(broken) + ")");
        EffectsSystem hammer;
        weaponvfx::Slam(hammer, T, 95.0f, false);
        const bool plain = hammer.Breaks().empty() && !hammer.Fields().empty();
        weaponvfx::Slam(hammer, T, 280.0f, true);
        Check(plain && hammer.Breaks().size() == 1, "VFX: the Warhammer breaks the ground with Earthshatter only");
    }
    Check(seen == skills && skills > 200, "VFX: every pet skill has a body and particles, at Low and at Ultra (" + std::to_string(seen) + "/" + std::to_string(skills) + " " + silent + ")");
    Check(sane == skills, "VFX: no broken number in any of them (" + std::to_string(sane) + ")");
    Check(ended == skills, "VFX: all of it is gone within 9 s (" + std::to_string(ended) + " " + endless + ")");
}

// Inventory grid and Shop window at every Interface Scale (2026-12-26): on screen, clear of each other.
// The QA report on version 1.0.0 (2026-12-28).
// 2026-12-28: the Training Ground left the game. Its meadow is ordinary ground now: no targets, free to build on.
void TestNoTrainingGround(const PetDatabase& db) {
    std::printf("[No Training Ground]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox", "Tester");
    Check(session.Units().Units().empty(), "a new game has no practice targets");
    const Vector2 meadow = world.TrainingCenter();
    session.GetPlayer().SetPosition(Add(meadow, {-120.0f, 0.0f}));
    session.ActivePet().position = Add(meadow, {-160.0f, 0.0f});
    session.GetPlayer().Items().Add(ItemId::Wood, 99);
    session.GetPlayer().Items().Add(ItemId::Stone, 99);
    Check(session.PlaceBuilding(world, BuildingKind::Wall, meadow), "the meadow by the camp can be built on");
}

void TestQaFixes(const PetDatabase& db) {
    std::printf("[QA fixes 1.0.1]\n");
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameConfig cfg;
    cfg.world.training.enabled = true;
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox", "Tester");

    // M1: hands and tools hurt all three kinds of training targets.
    session.GetPlayer().Items().Set(ItemId::Sword, 1);
    bool hurt = true;
    for (const UnitKind kind : {UnitKind::TrainingDummy, UnitKind::MovingTarget, UnitKind::SparringDummy}) {
        for (const ItemId held : {ItemId::None, ItemId::Sword}) {
            const int id = FindUnit(session, kind)->id;
            GameSession::FrameInput in;
            for (int i = 0; i < kHotbarSlotCount && in.selectItem < 0; ++i) {
                if (session.GetPlayer().Items().Slot(i).id == held) in.selectItem = i;
            }
            Tap(session, world, in);
            const float before = session.Units().Get(id)->hp;
            float lowest = before;
            for (int k = 0; k < 90; ++k) {
                const Unit& u = *session.Units().Get(id);
                session.GetPlayer().SetPosition(Add(u.position, {-(u.radius + session.GetPlayer().Radius() + 8.0f), 0.0f}));
                in = {};
                in.aimWorld = u.position;
                in.usePressed = in.useHeld = k % 40 == 0;
                Tap(session, world, in);
                lowest = std::min(lowest, session.Units().Get(id)->hp);
            }
            hurt = hurt && lowest < before;
        }
    }
    Check(hurt, "bare hands and the Sword damage the dummy, the moving target and the sparring dummy");

    // M2: a save made beside a wolf nest. Every nest is full again on load, yet nothing hunts the player there.
    const auto hunters = [&](const GameSession& s, float reach) {
        int n = 0;
        for (const Unit& u : s.Units().Units()) {
            const WildSpecies* sp = s.Wildlife().SpeciesOf(u);
            n += u.kind == UnitKind::Wild && u.alive && sp != nullptr && sp->behavior == WildBehavior::Aggressive &&
                 Distance(u.position, s.GetPlayer().Position()) < reach;
        }
        return n;
    };
    const WildlifeSystem::Nest* den = nullptr;
    for (const WildlifeSystem::Nest& n : session.Wildlife().Nests()) {
        if (den == nullptr && session.Wildlife().Species(n.species)->id == "wolf") den = &n;
    }
    Check(den != nullptr, "there is a wolf nest to save beside");
    if (den == nullptr) return;
    const Vector2 at = den->center;
    session.DevTeleport(at, world);
    const bool wolves = hunters(session, 600.0f) > 0;
    const nlohmann::json save = session.CaptureSave(world);
    std::string error;
    Check(wolves && session.RestoreSave(save, world, &error), "a save made between wolves loads " + error);
    Check(hunters(session, 1250.0f) == 0 && hunters(session, 1.0e6f) > 100, "no hunter in sight after loading, the rest of the world keeps its own");
    Check(session.RespawnProtection() > 4.9f, "loading a save gives the same protection as a respawn");
    const float hp = session.GetPlayer().Hp();
    Run(session, world, {}, 20.0f);
    Check(session.GetPlayer().Hp() >= hp, "20 s standing still after Continue: no damage");
    session.DevTeleport(Add(at, {3000.0f, 0.0f}), world);
    Run(session, world, {}, 1.0f);
    int home = 0;
    for (const Unit& u : session.Units().Units()) {
        const WildSpecies* sp = session.Wildlife().SpeciesOf(u);
        home += u.kind == UnitKind::Wild && u.alive && sp != nullptr && sp->id == "wolf" && Distance(u.position, at) < 400.0f;
    }
    Check(home > 0, "the wolves are back in their nest once the player has left");
}

void TestUiLayout() {
    std::printf("[Inventory & Shop layout]\n");
    const auto inside = [](Rectangle a, Rectangle b) {
        return a.x >= b.x - 0.1f && a.y >= b.y - 0.1f && a.x + a.width <= b.x + b.width + 0.1f && a.y + a.height <= b.y + b.height + 0.1f;
    };
    bool slots = true, bag = true, scrolled = true, shop = true, proportional = true, clear = true, book = true, bar = true, stats = true, fit = true;
    const int sizes[][2] = {{1920, 1080}, {1920, 1200}, {1766, 993}, {1024, 576}, {2560, 1080}};
    for (const auto& size : sizes) {
        ui::Context ctx;
        ctx.screenWidth = size[0];
        ctx.screenHeight = size[1];
        const float layout = std::min(size[0] / 1920.0f, size[1] / 1080.0f);
        const Rectangle screen{0.0f, 0.0f, static_cast<float>(size[0]), static_cast<float>(size[1])};
        for (int pct = 80; pct <= 130; pct += 10) {
            ctx.scale = layout * pct / 100.0f;
            const Rectangle panel = InventoryScreen::PanelRect(ctx), view = InventoryScreen::SlotView(ctx), bagView = InventoryScreen::BagView(ctx);
            slots = slots && inside(panel, screen) && inside(view, panel);
            bag = bag && inside(bagView, panel);
            clear = clear && panel.y + panel.height < HUD::HotbarSlotRect(ctx, 0).y - ctx.S(56.0f);  // the level line over the hotbar
            for (int i = 0; i < Inventory::kSlots; ++i) {
                const Rectangle r = InventoryScreen::SlotRect(ctx, i), b = InventoryScreen::BagRect(ctx, i);
                if (Inventory::IsHotbar(i)) {
                    slots = slots && inside(r, panel) && !CheckCollisionRecs(r, view);
                    bag = bag && inside(b, panel) && !CheckCollisionRecs(b, bagView);
                }
            }
            // Scrolled to the end, the last slot is in view in full.
            const float end = InventoryScreen::SlotRect(ctx, 80).y + InventoryScreen::SlotRect(ctx, 80).height - (view.y + view.height);
            const float bagEnd = InventoryScreen::BagRect(ctx, 80).y + InventoryScreen::BagRect(ctx, 80).height - (bagView.y + bagView.height);
            scrolled = scrolled && end > 0.0f && inside(InventoryScreen::SlotRect(ctx, 80, end / ctx.scale), view) &&
                       bagEnd > 0.0f && inside(InventoryScreen::BagRect(ctx, 80, bagEnd / ctx.scale), bagView);
            // QA 2026-12-28: at 130 % the skill bar used to lie on slot 9, the tables ran under the minimap.
            const Rectangle hotbar = HUD::HotbarPanelRect(ctx);
            bar = bar && inside(hotbar, screen) && !CheckCollisionRecs(hotbar, HUD::SkillPanelRect(ctx)) &&
                  (pct > 110 || std::fabs(hotbar.x + hotbar.width * 0.5f - screen.width * 0.5f) < 0.1f);
            for (const bool pet : {false, true}) {
                const Rectangle tables = HUD::StatsRect(ctx, pet);
                stats = stats && inside(tables, screen) && tables.y + tables.height + ctx.S(46.0f) < HUD::HotbarSlotRect(ctx, 0).y - ctx.S(56.0f);
            }
            {
                const float before = ctx.scale;
                {
                    const ui::FitScale full(ctx, 1920.0f, 1080.0f);
                    fit = fit && ctx.scale <= before && ctx.S(1920.0f) <= screen.width + 0.1f && ctx.S(1080.0f) <= screen.height + 0.1f &&
                          (pct > 100 || ctx.scale == before);
                }
                fit = fit && ctx.scale == before;
            }
            const Rectangle s = ShopMenu::PanelRect(ctx);
            shop = shop && inside(s, screen);
            proportional = proportional && std::fabs(s.width - ctx.S(1000.0f)) < 0.1f && std::fabs(s.height - ctx.S(660.0f)) < 0.1f;
            const Rectangle page = BestiaryScreen::PanelRect(ctx), cards = BestiaryScreen::GridView(ctx);
            std::vector<Rectangle> parts{cards, BestiaryScreen::SearchRect(ctx), BestiaryScreen::DetailRect(ctx), BestiaryScreen::CloseRect(ctx)};
            for (int i = 0; i <= BestiaryScreen::kGroups; ++i) parts.push_back(BestiaryScreen::GroupRect(ctx, i));
            book = book && inside(page, screen);
            for (std::size_t i = 0; i < parts.size(); ++i) {
                book = book && inside(parts[i], page);
                for (std::size_t k = i + 1; k < parts.size(); ++k) book = book && !CheckCollisionRecs(parts[i], parts[k]);
            }
            const Rectangle last = BestiaryScreen::CardRect(ctx, 41, 0.0f);  // 42 animals: the longest group
            const float cardEnd = last.y + last.height - (cards.y + cards.height);
            book = book && cardEnd > 0.0f && inside(BestiaryScreen::CardRect(ctx, 0, 0.0f), cards) &&
                   inside(BestiaryScreen::CardRect(ctx, 41, cardEnd / ctx.scale), cards);
        }
    }
    Check(slots, "Inventory: panel on screen, the grid view inside it and clear of the hotbar row, 80-130 %");
    Check(bag, "gear tabs: the compact bag view inside the panel and clear of its hotbar row");
    Check(scrolled, "the last backpack slot scrolls fully into view");
    Check(clear, "the Inventory stays above the level bar at every scale");
    Check(bar, "hotbar: on screen, never under the skill bar, centred up to 110 %");
    Check(stats, "Statistics tables and their key hint: on screen and above the level bar, 80-130 %");
    Check(fit, "a full-screen page shrinks to the window above 100 % and gives the scale back");
    Check(shop && proportional, "Shop: 1000 x 660 times the Interface Scale (applied once), always on screen");
    Check(book, "Bestiary: on screen at 80-130 %, no part over another, the last card scrolls fully into view");
}

void TestUiSounds() {
    std::printf("[UI sounds & cursor]\n");
    struct Cue {
        float ms = 0.0f, peak = 0.0f, edge = 0.0f, bright = 0.0f;  // bright: share of energy above ~4 kHz
        float early = 0.0f, late = 0.0f;                            // zero crossings per second in the first / later pop
        int variations = 0;
    };
    auto measure = [](const std::string& name) {
        Cue c;
        for (const SkillSoundRecipe& rec : WildlifeSoundRecipes()) {
            if (rec.name != name) continue;
            c.variations = rec.variations;
            for (int v = 0; v < rec.variations; ++v) {
                sfx::Rng rng(7u + static_cast<std::uint32_t>(v));
                const sfx::Buffer b = rec.render(rng, v);
                c.ms = std::max(c.ms, sfx::Duration(b) * 1000.0f);
                c.edge = std::max({c.edge, std::fabs(b.front()), std::fabs(b.back())});
                float total = 0.0f, high = 0.0f, low = 0.0f;
                const float k = 1.0f - std::exp(-2.0f * 3.14159265f * 4000.0f / static_cast<float>(sfx::kRate));
                for (float s : b) {
                    c.peak = std::isfinite(s) ? std::max(c.peak, std::fabs(s)) : 99.0f;
                    low += k * (s - low);
                    total += s * s;
                    high += (s - low) * (s - low);
                }
                c.bright = std::max(c.bright, high / std::max(1e-9f, total));
                auto crossings = [&b](float from, float to) {
                    int n = 0;
                    for (std::size_t i = static_cast<std::size_t>(from * sfx::kRate) + 1; i < static_cast<std::size_t>(to * sfx::kRate); ++i) {
                        n += (b[i] > 0.0f) != (b[i - 1] > 0.0f) ? 1 : 0;
                    }
                    return static_cast<float>(n) / (to - from);
                };
                c.early = crossings(0.0f, 0.012f);
                c.late = crossings(0.025f, 0.045f);
            }
        }
        return c;
    };
    const Cue click = measure("ui/click"), confirm = measure("ui/confirm"), back = measure("ui/back");
    for (const auto& [name, c] : {std::pair<const char*, const Cue&>{"click", click}, {"confirm", confirm}, {"back", back}}) {
        std::printf("    ui/%s: %.0f ms, peak %.2f, edges %.3f, above 4 kHz %.0f %%, pitch %.0f -> %.0f\n", name, c.ms, c.peak, c.edge,
                    c.bright * 100.0f, c.early * 0.5f, c.late * 0.5f);
    }
    Check(click.variations >= 2 && confirm.variations >= 1 && back.variations >= 1, "click, confirm and back exist");
    Check(click.ms >= 50.0f && click.ms <= 120.0f && back.ms >= 50.0f && back.ms <= 120.0f && confirm.ms <= 250.0f, "UI sounds are short");
    Check(back.peak > 0.1f && back.peak < click.peak && click.peak < confirm.peak && confirm.peak < 0.7f, "back is the softest, confirm the clearest, none is loud");
    Check(std::max({click.edge, confirm.edge, back.edge}) < 0.02f, "UI sounds start and end without a tick");
    Check(std::max({click.bright, confirm.bright, back.bright}) < 0.25f, "UI sounds are not sharp");
    Check(click.late > click.early && back.late < back.early, "a click rises, going back falls");
    for (const char* file : {"cursor", "cursor_hover"}) {
        const svg::Document doc = svg::Load(Paths::Assets(std::string("svg/ui/") + file + ".svg"));
        Check(doc.ok && doc.pivot.x < 0.0f && doc.pivot.x > -4.0f && doc.pivot.y < 0.0f && doc.pivot.y > -6.0f,
              std::string(file) + ": the hotspot is the point of the arrow");
    }
}

// The files of the game and the bundle the single-exe release carries (core/GameFiles).
void TestGameFiles() {
    std::printf("[Game files]\n");
    const auto text = [](files::Bytes b) { return std::string(reinterpret_cast<const char*>(b.data), b.size); };
    const auto bytes = [](const std::string& s) { return files::Bytes{reinterpret_cast<const unsigned char*>(s.data()), s.size()}; };

    const std::string song("RIFF\0\1\2\377 not text", 16);
    const std::string blob = files::Pack({{"data/a.json", "{\"a\": 1}"}, {"assets/Music/Town Theme.WAV", song}, {"assets/empty.txt", ""}, {"assets/b.svg", "<svg/>"}, {"assets/c.mp3", "x"}});
    std::string error;
    {
        files::Bundle b;
        Check(b.Open(bytes(blob), &error) && b.Files().size() == 5, "a packed bundle opens with every file " + error);
        Check(text(b.Find("data/a.json")) == "{\"a\": 1}" && text(b.Find("assets/b.svg")) == "<svg/>" && text(b.Find("assets/c.mp3")) == "x", "the contents come back");
        Check(text(b.Find("assets/music/town theme.wav")) == song && b.Find("assets\\Music\\Town Theme.wav"), "names work in any case and with either slash, as on disk");
        Check(b.Find("assets/empty.txt") && b.Find("assets/empty.txt").size == 0 && !b.Find("assets/none.txt") && !b.Find(""), "an empty file is not a missing file");
    }
    bool refused = true;
    for (std::size_t i = 0; i < blob.size(); ++i) {  // any changed byte, any lost tail
        std::string bad = blob;
        bad[i] = static_cast<char>(bad[i] ^ 0x20);
        files::Bundle b, c;
        const bool touched = b.Open(bytes(bad), nullptr), cut = c.Open(bytes(blob.substr(0, i)), nullptr);
        refused = refused && !touched && !cut;
    }
    Check(refused, "a bundle with one changed byte or a missing end does not open");
    files::Bundle none;
    Check(!none.Open({}, &error) && !error.empty(), "no bundle: refused, with a reason");

    // The real files: all of them survive the trip.
    std::vector<files::PackedFile> all;
    int json = 0, svg = 0, music = 0;
    bool readable = true;
    for (const std::string& folder : {Paths::Data("x"), Paths::Assets("x")}) {
        for (const std::string& path : files::List(folder.substr(0, folder.size() - 2))) {
            const files::Bytes b = files::View(path);
            all.push_back({path, b ? text(b) : std::string()});
            json += IsFileExtension(path.c_str(), ".json") ? 1 : 0;
            svg += IsFileExtension(path.c_str(), ".svg") ? 1 : 0;
            music += IsFileExtension(path.c_str(), ".mp3;.wav") ? 1 : 0;
            readable = readable && b && files::Exists(path);
        }
    }
    Check(readable && json >= 12 && svg >= 1639 && music == 3, "the game's files are there: " + std::to_string(json) + " json, " + std::to_string(svg) + " svg, " + std::to_string(music) + " music");
    const std::string whole = files::Pack(all);
    files::Bundle b;
    bool same = b.Open(bytes(whole), &error) && b.Files().size() == all.size();
    for (const files::PackedFile& f : all) same = same && b.Find(f.path) && text(b.Find(f.path)) == f.bytes;
    Check(same, "every file of the game comes back from a bundle byte for byte " + error);
    std::string credits;
    Check(files::ReadText(Paths::Assets("text/credits.txt"), credits) && credits.find("raylib") != std::string::npos &&
              std::all_of(credits.begin(), credits.end(), [](char c) { return c == '\n' || (c >= ' ' && c <= '~'); }),
          "the credits name the libraries and use only letters the font has");
    std::string gone;
    Check(!files::ReadText(Paths::Data("none.json"), gone) && !files::View(Paths::Assets("none.svg")) && !files::Exists(Paths::Assets("none.svg")), "a missing file is reported as missing");
}

void TestMusicAndDeathSounds(const PetDatabase& db) {
    std::printf("[Music & death sounds]\n");
    GameSettings defaults;
    Check(std::abs(defaults.musicVolume - 0.7f) < 1e-4f, "Music Volume defaults to 70 %");
    for (int i = 0; i < kMusicTracks; ++i) {
        const std::string path = Paths::Assets(std::string("audio/music/") + AudioSystem::MusicFile(static_cast<MusicTrack>(i)));
        const files::Bytes file = files::View(path);
        Check(static_cast<bool>(file), "music file present: " + path);
        // Loop seam: what the game streams (the file, or its trimmed copy) has no silence where it wraps.
        float fileGap = 0.0f, playedGap = 0.0f;
        const std::vector<unsigned char> trimmed = AudioSystem::SeamlessMusic(file, GetFileExtension(path.c_str()), &fileGap);
        if (trimmed.empty()) playedGap = fileGap;
        else AudioSystem::SeamlessMusic({trimmed.data(), trimmed.size()}, ".wav", &playedGap);
        std::printf("    %s: silence at the loop point %.0f ms in the file, %.0f ms as played\n",
                    AudioSystem::MusicFile(static_cast<MusicTrack>(i)), fileGap, playedGap);
        Check(playedGap < 10.0f, "the track loops without a gap");
    }

    // Fade: the old track fades out fully before the new one fades in (never two at once).
    AudioSystem audio;  // no device: the fade still runs, nothing is streamed
    audio.SetMusic(MusicTrack::Exploration);
    audio.UpdateMusic(0.1f);
    Check(audio.MusicPlaying() == MusicTrack::Exploration && audio.MusicFade() > 0.0f && audio.MusicFade() < 0.2f,
          "exploring: the theme fades in");
    for (int i = 0; i < 40; ++i) audio.UpdateMusic(0.05f);
    Check(audio.MusicFade() >= 1.0f, "...to full volume within 2 s");
    audio.SetMusic(MusicTrack::Boss);
    audio.UpdateMusic(0.6f);
    Check(audio.MusicPlaying() == MusicTrack::Exploration && audio.MusicFade() > 0.3f && audio.MusicFade() < 0.7f,
          "a boss fight: the theme fades out first");
    audio.UpdateMusic(0.7f);
    Check(audio.MusicPlaying() == MusicTrack::Boss && audio.MusicFade() < 0.5f, "...then the boss track fades in from silence");
    audio.SetMusic(MusicTrack::Boss);
    for (int i = 0; i < 40; ++i) audio.UpdateMusic(0.05f);
    Check(audio.MusicPlaying() == MusicTrack::Boss && audio.MusicFade() >= 1.0f, "the same fight keeps the same track playing");

    // Which track: Sub / Main Boss > Ancient Celestial > exploring; smaller Celestials never change it.
    BossDatabase defs;
    defs.Load(Paths::Data("bosses.json"));
    defs.Append(Paths::Data("celestials.json"));
    int smallCel = -1, ancient = -1;
    for (int i = 0; i < static_cast<int>(defs.Bosses().size()); ++i) {
        const BossDef& d = defs.Bosses()[static_cast<std::size_t>(i)];
        if (d.tier != BossTier::Celestial) continue;
        if (d.crystalTier == 0 && smallCel < 0) smallCel = i;
        if (d.Elite() && ancient < 0) ancient = i;
    }
    auto music = [&](std::vector<std::pair<int, bool>> spawns) {
        BossSystem bosses;
        bosses.Init(&defs);
        UnitSystem units;
        float x = 0.0f;
        for (const auto& [def, engaged] : spawns) bosses.Spawn(def, {x += 900.0f, 0.0f}, units, engaged);
        return GameSession::MusicFor(bosses);
    };
    const int sub = defs.IndexOf("brambleback"), main = defs.IndexOf("ancient_treant");
    Check(music({}) == MusicTrack::Exploration, "no fight: Town Theme");
    Check(music({{sub, false}}) == MusicTrack::Exploration, "a Sub-Boss asleep in its lair: still Town Theme");
    Check(music({{sub, true}}) == MusicTrack::Boss && music({{main, true}}) == MusicTrack::Boss,
          "fighting a Sub-Boss or a Main Boss: Boss Battle Music");
    Check(music({{ancient, true}}) == MusicTrack::Celestial, "fighting an Ancient Celestial: Battle Theme A");
    Check(music({{smallCel, true}}) == MusicTrack::Exploration, "a Small Celestial fight keeps the Town Theme");
    Check(music({{ancient, true}, {sub, true}}) == MusicTrack::Boss, "boss and Ancient Celestial at once: the boss track wins");

    // Pet Death: flagged once when its HP runs out, not again while it lies knocked out.
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    Pet pet;
    pet.Init(db.Pet("red_fox"), cfg.pets, 10);
    pet.TakeDamage(pet.MaxHp() * 0.5f);
    Check(!pet.fainted, "a hurt pet has not died");
    pet.TakeDamage(1.0e6f);
    Check(pet.fainted && pet.IsKnockedOut(), "the pet dies: its death sound is flagged");
    pet.fainted = false;
    pet.TakeDamage(1.0e6f);
    Check(!pet.fainted, "hits on a knocked-out pet do not flag it again");

    // The two stings: 1-2 s, clean, and clearly different (player low and dark, pet high and glassy).
    auto render = [](const std::string& name) {
        for (const SkillSoundRecipe& rec : WildlifeSoundRecipes()) {
            if (rec.name != name) continue;
            sfx::Rng rng(77u);
            return rec.render(rng, 0);
        }
        return sfx::Buffer{};
    };
    auto crossings = [](const sfx::Buffer& b) {  // zero crossings per second ~ brightness
        int n = 0;
        for (std::size_t i = 1; i < b.size(); ++i) n += (b[i - 1] < 0.0f) != (b[i] < 0.0f) ? 1 : 0;
        return static_cast<float>(n) / std::max(0.01f, sfx::Duration(b));
    };
    const sfx::Buffer playerDeath = render("player/death"), petDeath = render("pet/death");
    bool clean = true;
    for (const sfx::Buffer* b : {&playerDeath, &petDeath}) {
        float peak = 0.0f;
        for (float x : *b) {
            clean = clean && std::isfinite(x);
            peak = std::max(peak, std::fabs(x));
        }
        const float len = sfx::Duration(*b);
        clean = clean && peak > 0.2f && peak <= 0.9f && len >= 1.0f && len <= 2.0f;
    }
    Check(clean, "player/death and pet/death: 1-2 s, audible, below clipping");
    Check(crossings(petDeath) > 2.0f * crossings(playerDeath), "the pet's sting is far brighter than the player's");
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // a hang shows where it stopped
    if (const char* dir = std::getenv("ELYMON_DUMP_SOUNDS"); dir != nullptr && *dir != '\0') return DumpMythicSounds(dir);
    if (std::string error; !files::Open(&error)) {
        std::printf("cannot open the game files: %s\n", error.c_str());
        return 1;
    }
    TestHexColor();
    TestTextureBleed();
    TestMoveInput();
    TestStateStack();
    TestSpatialGrid();
    TestWorldGeneration();
    TestCollision();
    TestConfigValidation();
    TestExperience();
    TestEquipment();
    TestGathering();
    TestSessionLoop();
    TestEquipmentConfigValidation();
    PetDatabase db;
    TestDataFiles(db);
    // ELYMON_TEST_ONLY=mythic runs only the Mythical Pets checks (quick iteration on one batch).
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "mythic") {
        TestMythicPets(db);
        TestGlacialFreeze(db);
        TestTidalMechanics(db);
        TestThunderMechanics(db);
        TestQuakeMechanics(db);
        TestVenomMechanics(db);
        TestLavaBurns(db);
        TestMythicSoundSynthesis();
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    // ELYMON_TEST_ONLY=environment: only day & night, weather and their sounds.
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "environment") {
        TestDayNightWeather();
        TestEnvironmentAudio();
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "ui") {
        TestUiLayout();
        TestNoTrainingGround(db);
        TestQaFixes(db);
        TestUiSounds();
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "discord") {
        TestDiscordPresence();
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    // ELYMON_TEST_ONLY=weapons: only the Shop weapon / ElemenStaff / key binding checks.
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "weapons") {
        TestWeapons(db);
        TestElemenStaffSounds(db);
        TestBreakableProps(db);
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    // ELYMON_TEST_ONLY=vfx: only the energy fields, broken ground and the 30 Base Pets' effects.
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "vfx") {
        TestVfxFoundation();
        TestPetEffects(db);
        TestBossEffects();
        TestCelestialEffects();
        TestCelestialSounds();
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "bestiary") {
        TestBestiary(db);
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "events") {
        TestWorldEvents(db);
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    // ELYMON_TEST_ONLY=shift: only the biome rotation.
    if (const char* only = std::getenv("ELYMON_TEST_ONLY"); only != nullptr && std::string(only) == "shift") {
        TestShiftMatchesPlain();
        TestBiomeRotation();
        std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
        return g_failures == 0 ? 0 : 1;
    }
    // ELYMON_TEST_PART=k/n runs every n-th group below, starting at k (0-based): n processes cover the whole suite
    // at once. Give each its own TMP, some groups write scratch files there.
    int part = 0, parts = 1, group = 0;
    if (const char* p = std::getenv("ELYMON_TEST_PART"); p != nullptr && (std::sscanf(p, "%d/%d", &part, &parts) != 2 || parts < 1)) return 2;
    const auto mine = [&] { return group++ % parts == part; };
    if (mine()) TestPetProgression(db);
    if (mine()) TestVfxFoundation();
    if (mine()) TestPetEffects(db);
    if (mine()) TestBossEffects();
    if (mine()) TestCelestialEffects();
    if (mine()) TestStatusEffects();
    if (mine()) TestItemsAndPet(db);
    if (mine()) TestEverySkillCasts(db);
    if (mine()) TestUltimateCharge(db);
    if (mine()) TestCobraUltimate(db);
    if (mine()) TestOwlKit(db);
    if (mine()) TestIceAudio();
    if (mine()) TestRemainingAudio();
    if (mine()) TestRemainingUltimates(db);
    if (mine()) TestRemainingEdges(db);
    if (mine()) TestSharedShields(db);
    if (mine()) TestIceStatusAudio(db);
    if (mine()) TestInfernoProjectile(db);
    if (mine()) TestLavaBurns(db);
    if (mine()) TestCombatSync(db);
    if (mine()) TestD7Regression(db);
    if (mine()) TestTerrain();
    if (mine()) TestDayNightWeather();
    if (mine()) TestEnvironmentAudio();
    if (mine()) TestBiomes();
    if (mine()) TestBiomeRotation();
    if (mine()) TestShiftMatchesPlain();
    if (mine()) TestWildlife(db);
    if (mine()) TestInventory(db);
    if (mine()) TestShopTransactions();
    if (mine()) TestBuildings(db);
    if (mine()) TestSaveSystem(db);
    if (mine()) TestWorldExpansion(db);
    if (mine()) TestTaming(db);
    if (mine()) TestPetSwap(db);
    if (mine()) TestBasePets(db);
    if (mine()) TestMythicPets(db);
    if (mine()) TestGlacialFreeze(db);
    if (mine()) TestTidalMechanics(db);
    if (mine()) TestThunderMechanics(db);
    if (mine()) TestQuakeMechanics(db);
    if (mine()) TestVenomMechanics(db);
    if (mine()) TestMythicSoundSynthesis();
    if (mine()) TestBosses(db);
    if (mine()) TestStamina();
    if (mine()) TestTundraBosses(db);
    if (mine()) TestShadowBosses(db);
    if (mine()) TestDunesBosses(db);
    if (mine()) TestCoastBosses(db);
    if (mine()) TestInfernoBosses(db);
    if (mine()) TestCelestialCrystals(db);
    if (mine()) TestCelestialSounds();
    if (mine()) TestBossBuffs(db);
    if (mine()) TestPlayerArmor(db);
    if (mine()) TestWeapons(db);
    if (mine()) TestElemenStaffSounds(db);
    if (mine()) TestBreakableProps(db);
    if (mine()) TestNpcQuests(db);
    if (mine()) TestMusicAndDeathSounds(db);
    if (mine()) TestUiSounds();
    if (mine()) TestDiscordPresence();
    if (mine()) TestRound1219(db);
    if (mine()) TestLavaCrossing(db);
    if (mine()) TestUiLayout();
    if (mine()) TestBestiary(db);
    if (mine()) TestWorldEvents(db);
    if (mine()) TestGameFiles();
    if (mine()) TestNoTrainingGround(db);
    if (mine()) TestQaFixes(db);
    std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
