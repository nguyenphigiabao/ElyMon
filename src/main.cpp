// ELYMON - Explore. Survive. Evolve.
// Entry point: resolve paths, load balance data, run the game.

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <sstream>
#include <string>

#include "core/Config.h"
#include "core/Game.h"
#include "core/GameFiles.h"
#include "core/Paths.h"
#include "core/ProcessStats.h"
#include "raylib.h"

namespace {

// In the single-exe release players could otherwise change the rules of their own save (--continue --no-cooldown):
// it takes only the flags that check the exe itself. A single exe with ELYMON_DEV_TOOLS takes all of them.
bool FlagAllowed(const std::string& arg) {
#if defined(ELYMON_SINGLE_EXE) && !defined(ELYMON_DEV_TOOLS)
    for (const char* ok : {"--shot", "--shot-frame", "--monitor", "--window", "--save-dir", "--continue"}) {
        if (arg == ok) return true;
    }
    return false;
#else
    (void)arg;
    return true;
#endif
}

// Development launch options (never needed to play the game):
//   --gallery              open the Graphics Preview / Asset Gallery
//   --quickstart <pet id>  skip the menus and start a run with that pet (any of the 48; a Mythical too)
//   --starter-select       open the starter pet selection screen directly
//   --shot <file.png>      save a screenshot after --shot-frame frames, then quit
//   --shot-frame <n>       frame to capture (default 90)
//   --gallery-page <n>     first gallery page
//   --gallery-zoom <x>     gallery zoom
//   --gallery-pan <x> <y>  gallery camera target (world units)
//   --pet-variant <pet>=<v> pet art: classic, a, b or c (e.g. red_fox=b)
//   --gallery-expression <n> force the 3x pet expression: 0 open, 1 blink, 2 happy, 3 focus
//   --hud-demo <1|2>       with --quickstart: pet Lv 12, Q/E/F learned, Q and F cooling down (2: Q < 1 s)
//   --pet-level <N>        with --quickstart: the pet starts at Level N (1-40), every skill point spent (Q/E/F/R)
//   --no-cooldown          with --quickstart: pet skills Q/E/F/R have no cooldown (dev run, no real save)
//   --ui-mouse <x> <y>     fixed UI cursor position (hover / tooltip screenshots)
//   --ui-scale <s>         Interface Scale for this run only, 0.8-1.3 (never saved)
//   --shot-crop <x> <y> <w> <h> [scale]  save only that screen region, enlarged (default 2x)
//   --gallery-pet <n>      Skill Icons page at zoom 2x: which pet (0-5)
//   --vfx-lab [pet]        skill effects preview: pet Lv 40, all ranks, practice targets, no cooldowns
//   --pet-test [pet]       same as --vfx-lab: P opens the Pet Collection with all 30 pets, Equip swaps at once
//   --lab-cast <keys> <frame>  VFX Lab: B/Q/E/F/R on nearest dummy; X/Y petrify/freeze; O = R at obstacle
//   --lab-every <frames>       repeat the --lab-cast keys every N frames (stress test)
//   --lab-speed 0|1|2         simulation speed: 1x / 0.5x / 0.25x
//   --lab-quality 0..3        temporary VFX quality (does not change Settings)
//   --aa off|fxaa|msaa         temporary world anti-aliasing (does not change Settings)
//   --lab-clean               hide range guides
//   --lab-profile             print measured frame times and peak particles/voices on exit
//   --bench-frames <n>        quit after n frames and print the profile (works outside the Lab too)
//   --bench-seconds <s>       quit after s seconds of measuring (after the 120-frame warm-up)
//   --lab-period <s>          repeat the --lab-cast keys every s seconds (same load capped or not)
//   --log-sfx                 log the name of every world sound as it is played
//   --save-dir <dir>          Demo Save System: use this save folder (dev runs only save with it)
//   --continue                start by loading the save (Main Menu > Continue)
//   --save-at-frame <n>       save the run at frame n;  --autosave-seconds <s> auto-save period
//   --open-collection         open the Pet Collection; --own-pets a,b add tamed pets (Level 6, throw-away runs);
//   --swap-pet <id> [frame]   select that pet in the collection, or equip it at that frame
//   --open-bestiary [0-5]     open the Bestiary at frame 90 (Base, Mythical, Wild, Bosses, Celestials, World Events);
//   --bestiary-search <text>  with that text in its search box
//   --event <kind>[:warn]     start a world event at frame 30: meteor_shower, crystal_surge, beast_migration,
//                             elemental_storm (:warn = with its 30 s warning); --event-near <d> that far away
//   --window <w> <h>          start with that window size (UI checks; never below the minimum)
//   --monitor laptop|primary|N  open the window on that screen (extended desktops; laptop = built-in panel)
//   --bench-uncapped          no VSync / FPS cap while benchmarking
//   --bench-walk              the player walks a loop by itself (with --quickstart)
//   --bench-cast <keys> <s>   outside the Lab: the pet attacks (B) / casts (QEFR) at the nearest enemy every s seconds
//   --bench-quality <s>       the next quality level (VFX + graphics) every s seconds, never saved
//   --walk-dir X,Y            the player walks that way by itself (screenshots)
//   --mount-at N              Saddle on the Mythical pet and ride it at frame N
//   --ride-test               (with --quickstart) Lv 50, every weapon and armour, Saddle on the pet, P swaps pets
//   --lab-cycle <frames>      VFX Lab: next pet every n frames (long-session test)
//   --lab-sheet <ids|element|all> <folder>  contact sheet (B Q E F R x 4 moments) of each pet as <folder>/<id>.png, then quit
//   --boss-sheet <boss> <move,move|all> <folder>  the same for a boss: warning + 3 moments after it (--shot-frame a,b,c) of each move
//   --bench-out <file>        append the profile summary to that file (+ <file>.mem.csv timeline)
//   --bench-label <text>      scenario name written with the summary
elymon::LaunchOptions ParseArgs(int argc, char** argv) {
    elymon::LaunchOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasValue = i + 1 < argc;
        if (!FlagAllowed(arg)) {
            TraceLog(LOG_WARNING, "ELYMON: '%s' is not available in this build", arg.c_str());
        } else if (arg == "--gallery") {
            options.gallery = true;
        } else if (arg == "--starter-select") {
            options.starterSelect = true;
        } else if (arg == "--quickstart" && hasValue) {
            options.quickstartPet = argv[++i];
        } else if (arg == "--shot" && hasValue) {
            options.screenshotPath = argv[++i];
        } else if (arg == "--shot-frame" && hasValue) {
            options.screenshotFrames.clear();
            std::stringstream list(argv[++i]);
            for (std::string n; std::getline(list, n, ',');) options.screenshotFrames.push_back(std::atoi(n.c_str()));
        } else if (arg == "--gallery-page" && hasValue) {
            options.galleryPage = std::atoi(argv[++i]);
        } else if (arg == "--gallery-pan" && i + 2 < argc) {
            options.galleryPanX = static_cast<float>(std::atof(argv[++i]));
            options.galleryPanY = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--gallery-expression" && hasValue) {
            options.galleryExpression = std::atoi(argv[++i]);
        } else if (arg == "--pet-variant" && hasValue) {
            const std::string spec = argv[++i];
            const std::size_t eq = spec.find('=');
            if (eq != std::string::npos) options.petVariants.emplace_back(spec.substr(0, eq), spec.substr(eq + 1));
        } else if (arg == "--shot-crop" && i + 4 < argc) {
            options.shotCropX = static_cast<float>(std::atof(argv[++i]));
            options.shotCropY = static_cast<float>(std::atof(argv[++i]));
            options.shotCropW = static_cast<float>(std::atof(argv[++i]));
            options.shotCropH = static_cast<float>(std::atof(argv[++i]));
            if (i + 1 < argc && argv[i + 1][0] != '-') options.shotCropScale = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--vfx-lab" || arg == "--pet-test") {
            options.vfxLab = true;
            if (hasValue && argv[i + 1][0] != '-') options.vfxLabPet = argv[++i];
        } else if (arg == "--lab-demo" && hasValue) {
            options.labDemoFrame = std::atoi(argv[++i]);
        } else if (arg == "--lab-cast" && i + 2 < argc) {
            options.labCastKeys = argv[++i];
            options.labCastFrame = std::atoi(argv[++i]);
        } else if (arg == "--lab-every" && hasValue) {
            options.labCastEvery = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--fixed-step") {
            options.fixedStep = true;
        } else if (arg == "--lab-speed" && hasValue) {
            options.labSpeed = std::clamp(std::atoi(argv[++i]), 0, 2);
        } else if (arg == "--time" && hasValue) {  // the middle of a phase, or seconds into the 900 s cycle
            const std::string v = argv[++i];
            options.dayClock = v == "sunrise" ? 80.0f : v == "day" ? 300.0f : v == "sunset" ? 535.0f : v == "night" ? 740.0f : static_cast<float>(std::atof(v.c_str()));
        } else if (arg == "--weather" && hasValue) {
            options.weather = argv[++i];
        } else if (arg == "--gfx" && hasValue) {
            options.graphicsQuality = std::clamp(std::atoi(argv[++i]), 0, 3);
        } else if (arg == "--gfx-off" && hasValue) {
            options.graphicsOff = argv[++i];
        } else if (arg == "--aa" && hasValue) {
            const std::string v = argv[++i];
            options.antiAliasing = v == "off" ? 0 : v == "fxaa" ? 1 : 2;
        } else if (arg == "--lab-quality" && hasValue) {
            options.labQuality = std::clamp(std::atoi(argv[++i]), 0, 3);
        } else if (arg == "--lab-clean") {
            options.labClean = true;
        } else if (arg == "--lab-profile") {
            options.labProfile = true;
        } else if (arg == "--bench-frames" && hasValue) {
            options.benchFrames = std::max(1, std::atoi(argv[++i]));
            options.labProfile = true;
        } else if (arg == "--bench-seconds" && hasValue) {
            options.benchSeconds = static_cast<float>(std::atof(argv[++i]));
            options.labProfile = true;
        } else if (arg == "--lab-period" && hasValue) {
            options.labPeriod = std::max(0.02f, static_cast<float>(std::atof(argv[++i])));
        } else if (arg == "--monitor" && hasValue) {
            options.monitor = argv[++i];
        } else if (arg == "--window" && i + 2 < argc) {
            options.windowWidth = std::atoi(argv[++i]);
            options.windowHeight = std::atoi(argv[++i]);
        } else if (arg == "--bench-uncapped") {
            options.benchUncapped = true;
        } else if (arg == "--bench-cast" && i + 2 < argc) {
            options.benchCastKeys = argv[++i];
            options.benchCastPeriod = std::max(0.05f, static_cast<float>(std::atof(argv[++i])));
        } else if (arg == "--bench-quality" && hasValue) {
            options.benchQuality = std::max(0.5f, static_cast<float>(std::atof(argv[++i])));
        } else if (arg == "--bench-walk") {
            options.benchWalk = true;
        } else if (arg == "--ride-test") {
            options.rideTest = true;
        } else if (arg == "--staff-test") {
            options.staffTest = true;
        } else if (arg == "--mount-at" && hasValue) {
            options.mountAtFrame = std::atoi(argv[++i]);
        } else if (arg == "--walk-dir" && hasValue) {  // dev: the player walks that way by itself (X,Y)
            const std::string v = argv[++i];
            const auto comma = v.find(',');
            if (comma != std::string::npos) {
                options.walkDir = {static_cast<float>(std::atof(v.substr(0, comma).c_str())), static_cast<float>(std::atof(v.substr(comma + 1).c_str()))};
            }
        } else if (arg == "--lab-mute-at" && hasValue) {
            options.labMuteAt = std::atoi(argv[++i]);
        } else if (arg == "--lab-pause-at" && hasValue) {
            options.labPauseAt = std::atoi(argv[++i]);
        } else if (arg == "--lab-cycle" && hasValue) {
            options.labCycle = std::max(60, std::atoi(argv[++i]));
        } else if (arg == "--lab-sheet" && i + 2 < argc) {
            options.vfxLab = options.labClean = options.fixedStep = options.benchUncapped = true;
            options.labSheet = argv[++i];
            options.labSheetDir = argv[++i];
        } else if (arg == "--boss-sheet" && i + 3 < argc) {
            options.fixedStep = options.benchUncapped = true;
            options.quickstartPet = "red_fox";
            options.spawnBoss = options.bossSheet = argv[++i];
            options.bossSheetMoves = argv[++i];
            options.labSheetDir = argv[++i];
        } else if (arg == "--bench-out" && hasValue) {
            options.benchOut = argv[++i];
        } else if (arg == "--bench-label" && hasValue) {
            options.benchLabel = argv[++i];
        } else if (arg == "--open-settings") {
            options.openSettings = true;
            if (hasValue && std::string(argv[i + 1]) == "keys") options.openKeyBindings = (++i, true);
            else if (hasValue && std::string(argv[i + 1]) == "graphics") options.openGraphics = (++i, true);
        } else if (arg == "--gallery-gray") {
            options.galleryGray = true;
        } else if (arg == "--gallery-pet" && hasValue) {
            options.galleryPet = std::atoi(argv[++i]);
        } else if (arg == "--spawn-crystal" && hasValue) {
            options.spawnCrystal = argv[++i];
        } else if (arg == "--crystal-roll" && hasValue) {
            const std::string v = argv[++i];
            options.crystalRoll = v == "win" ? 1 : v == "lose" ? 0 : -1;
        } else if (arg == "--spawn-wild" && hasValue) {
            options.spawnWild = argv[++i];
        } else if (arg == "--sprint") {
            options.sprint = true;
        } else if (arg == "--spawn-boss" && hasValue) {
            options.spawnBoss = argv[++i];
        } else if (arg == "--celestial-test" && hasValue) {
            options.celestialTest = argv[++i];
        } else if (arg == "--boss-hit" && i + 2 < argc) {
            options.bossHitFrame = std::atoi(argv[++i]);
            options.bossHitDamage = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--pick-at" && hasValue) {
            options.pickAt = std::atoi(argv[++i]);
        } else if (arg == "--boss-move" && hasValue) {
            options.bossMove = argv[++i];
        } else if (arg == "--die-at-frame" && hasValue) {
            options.dieAtFrame = std::atoi(argv[++i]);
        } else if (arg == "--meet-npc" && hasValue) {
            options.meetNpc = argv[++i];
        } else if (arg == "--npc-dialogue" && hasValue) {
            options.npcDialogue = std::atoi(argv[++i]);
        } else if (arg == "--open-journal") {
            options.openJournal = true;
        } else if (arg == "--open-bestiary") {
            options.openBestiary = hasValue && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '5' ? argv[++i][0] - '0' : 0;
        } else if (arg == "--bestiary-search" && hasValue) {
            options.bestiarySearch = argv[++i];
        } else if (arg == "--event" && hasValue) {
            options.event = argv[++i];
        } else if (arg == "--event-near" && hasValue) {
            options.eventNear = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--quest-demo") {
            options.questDemo = true;
        } else if (arg == "--feed-meat-at" && hasValue) {
            options.feedMeatAt = std::atoi(argv[++i]);
        } else if (arg == "--hold-use" && i + 2 < argc) {
            options.holdUseFrom = std::atoi(argv[++i]);
            options.holdUseTo = std::atoi(argv[++i]);
        } else if (arg == "--open-shop") {
            options.openShop = true;
            if (hasValue && std::string(argv[i+1]) == "sell") {
                options.shopPreviewSide = elymon::TradeSide::Sell;
                ++i;
            } else if (hasValue && (std::string(argv[i+1]) == "armor" || std::string(argv[i+1]) == "weapons" ||
                                    std::string(argv[i+1]) == "petgear")) {
                const std::string g = argv[++i];
                options.shopEquipGroup = g == "armor" ? 0 : g == "weapons" ? 1 : 2;
                if (i + 1 < argc && argv[i+1][0] >= '0' && argv[i+1][0] <= '4' && argv[i+1][1] == 0) options.shopArmorSet = std::atoi(argv[++i]);
            } else if (hasValue && std::string(argv[i+1]) == "pets") {
                options.shopPetsElement = 0;
                ++i;
                if (i + 1 < argc && argv[i+1][0] >= '0' && argv[i+1][0] <= '5' && argv[i+1][1] == 0) options.shopPetsElement = std::atoi(argv[++i]);
            }
        } else if (arg == "--unlock-pet-shop" && hasValue) {
            const std::string v = argv[++i];
            options.petShopUnlock = v == "all" ? 0x3Fu : static_cast<std::uint32_t>(std::strtoul(v.c_str(), nullptr, 0));
        } else if (arg == "--open-crafting") {
            options.openCrafting = true;
        } else if (arg == "--open-chest") {
            options.sampleBuildings = true;
            options.openChest = true;
        } else if (arg == "--sample-buildings") {
            options.sampleBuildings = true;
        } else if (arg == "--open-build") {
            options.openBuild = true;
        } else if (arg == "--open-inventory") {
            options.openInventory = true;
        } else if (arg == "--inventory-tab" && i + 1 < argc) {
            options.inventoryTab = std::atoi(argv[++i]);
        } else if (arg == "--armor" && hasValue) {
            const std::string v = argv[++i];
            const char* names[] = {"leather", "knight", "guardian", "elemental", "celestial"};
            for (int k = 0; k < 5; ++k) {
                if (v == names[k]) options.armorSet = k + 1;
            }
        } else if (arg == "--minimap-zoom" && hasValue) {
            options.minimapZoom = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--waypoint" && hasValue) {
            const std::string v = argv[++i];
            const auto comma = v.find(',');
            if (comma != std::string::npos) {
                options.hasWaypoint = true;
                options.waypoint = {static_cast<float>(std::atof(v.substr(0, comma).c_str())), static_cast<float>(std::atof(v.substr(comma + 1).c_str()))};
            }
        } else if (arg == "--glaive-energy" && hasValue) {
            options.glaiveEnergy = std::atoi(argv[++i]);
        } else if (arg == "--tap-every" && hasValue) {
            options.tapEvery = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--log-sfx") {
            options.logSfx = true;
        } else if (arg == "--weapon" && hasValue) {
            options.weapon = argv[++i];
        } else if (arg == "--staff-element" && hasValue) {
            options.staffElement = std::atoi(argv[++i]);
        } else if (arg == "--staff-stacks" && hasValue) {
            options.staffStacks = std::atoi(argv[++i]);
        } else if (arg == "--shop-sample") {
            options.shopSample = true;
        } else if (arg == "--water-gear") {
            options.waterGear = true;
        } else if (arg == "--sample-items") {
            options.giveSample = 1;
        } else if (arg == "--tame-demo" && hasValue) {
            options.tameDemo = argv[++i];
        } else if (arg == "--save-dir" && hasValue) {
            options.saveDir = argv[++i];
        } else if (arg == "--discord") {
            options.discord = true;
        } else if (arg == "--open-pause") {
            options.openPause = true;
        } else if (arg == "--confirm-new-game") {
            options.openNewGameConfirm = true;
        } else if (arg == "--continue") {
            options.continueGame = true;
        } else if (arg == "--save-at-frame" && hasValue) {
            options.saveAtFrame = std::atoi(argv[++i]);
        } else if (arg == "--autosave-seconds" && hasValue) {
            options.autosaveSeconds = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--open-collection") {
            options.openCollection = true;
        } else if (arg == "--own-pets" && hasValue) {
            options.ownPets = argv[++i];
        } else if (arg == "--swap-pet" && hasValue) {
            options.swapPet = argv[++i];
            if (i + 1 < argc && argv[i + 1][0] != '-') options.swapAtFrame = std::atoi(argv[++i]);
        } else if (arg == "--open-map") {
            options.openMap = true;
        } else if (arg == "--map-zoom" && hasValue) {
            options.mapZoom = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--rotation-interval" && hasValue) {
            options.rotationInterval = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--rotation-index" && hasValue) {
            options.rotationIndex = std::atoi(argv[++i]);
        } else if (arg == "--rotate-at-frame" && hasValue) {
            options.rotateAtFrame = std::atoi(argv[++i]);
        } else if (arg == "--rotation-freeze" && hasValue) {
            options.rotationFreeze = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--view" && hasValue) {
            options.viewSpot = argv[++i];
        } else if (arg == "--no-cooldown") {
            options.noCooldown = true;
        } else if (arg == "--pet-level" && hasValue) {
            options.petLevel = std::atoi(argv[++i]);
        } else if (arg == "--hud-demo" && hasValue) {
            options.hudDemo = std::atoi(argv[++i]);
        } else if (arg == "--ui-scale" && hasValue) {
            options.uiScale = std::clamp(static_cast<float>(std::atof(argv[++i])), 0.8f, 1.3f);
        } else if (arg == "--ui-mouse" && i + 2 < argc) {
            options.uiMouseX = static_cast<float>(std::atof(argv[++i]));
            options.uiMouseY = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--gallery-zoom" && hasValue) {
            options.galleryZoom = static_cast<float>(std::atof(argv[++i]));
        } else {
            TraceLog(LOG_WARNING, "ELYMON: Unknown argument '%s'", arg.c_str());
        }
    }
    return options;
}

}  // namespace

int main(int argc, char** argv) {
    elymon::Paths::Init();
    if (std::string error; !elymon::files::Open(&error)) {
        TraceLog(LOG_ERROR, "ELYMON: %s", error.c_str());
        elymon::proc::ShowError("ELYMON cannot start: " + error + ".\nPlease download the game again.");
        return 1;
    }

    elymon::GameConfig config;
    elymon::LoadGameConfig(elymon::Paths::Data("balance.json"), config);
    elymon::LoadBuildingsConfig(elymon::Paths::Data("buildings.json"), config.buildings);

    try {
        const elymon::LaunchOptions options = ParseArgs(argc, argv);
        // Automatic screenshot runs open without taking the keyboard focus, so keys typed in
        // another window cannot leak into the capture (raylib ORs this with the window flags).
        if (!options.screenshotPath.empty() || !options.labSheet.empty() || !options.bossSheet.empty() || options.benchFrames > 0 || options.benchSeconds > 0.0f) {
            SetConfigFlags(FLAG_WINDOW_UNFOCUSED);
            config.window.quiet = true;
            config.window.monitor = "laptop";  // the owner plays on the other screen (2026-12-26); --monitor still wins
        }
        if (options.windowWidth > 0 && options.windowHeight > 0) {  // UI checks at other window sizes
            config.window.width = std::max(config.window.minWidth, options.windowWidth);
            config.window.height = std::max(config.window.minHeight, options.windowHeight);
        }
        if (!options.monitor.empty()) config.window.monitor = options.monitor;
        if (options.benchUncapped) {  // benchmark only: measure the real frame cost, not the cap
            config.window.vsync = false;
            config.window.targetFps = 0;
        }
        elymon::Game game(config, options);
        return game.Run();
    } catch (const std::exception& e) {
        TraceLog(LOG_ERROR, "ELYMON: Fatal error: %s", e.what());
#if defined(ELYMON_SINGLE_EXE)
        elymon::proc::ShowError(std::string("ELYMON has to close: ") + e.what());  // no console to read there
#endif
        return 1;
    }
}
