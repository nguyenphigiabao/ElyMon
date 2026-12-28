#include "core/Game.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <future>
#include <random>
#include <utility>

#include "core/ProcessStats.h"
#include "core/Profiler.h"

#include "core/MathUtils.h"
#include "core/Paths.h"
#include "gfx/PetArt.h"
#include "gfx/BossArt.h"
#include "gfx/ItemArt.h"
#include "gfx/ArmorArt.h"
#include "gfx/NpcArt.h"
#include "gfx/WeaponArt.h"
#include "ui/ItemIcon.h"
#include "gfx/PetRig.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "gfx/SkillIcons.h"
#include "systems/SkillAudio.h"
#include "systems/BossAudio.h"
#include "systems/WildlifeAudio.h"
#include "systems/BeastAudio.h"
#include "systems/MythicAudio.h"
#include "rlgl.h"

namespace elymon {

using namespace elymon::math;

namespace {
EquipmentConfig LoadEquipment() {
    EquipmentConfig equipment = EquipmentConfig::Defaults();
    LoadEquipmentConfig(Paths::Data("equipment.json"), equipment);
    return equipment;
}

WildlifeDatabase LoadWildlife() {
    std::string itemError;  // Phase 4C-1: item names / stacks (code keeps the defaults if the file is missing)
    if (!LoadItemTable(Paths::Data("items.json"), &itemError)) TraceLog(LOG_WARNING, "ELYMON: %s", itemError.c_str());
    WildlifeDatabase db;
    db.Load(Paths::Data("wildlife.json"));
    for (const std::string& e : db.Errors()) TraceLog(LOG_WARNING, "ELYMON: %s", e.c_str());
    return db;
}

BossDatabase LoadBosses() {
    BossDatabase db;
    db.Load(Paths::Data("bosses.json"));
    db.Append(Paths::Data("celestials.json"));  // the eighteen Celestials (Celestial Crystal System)
    for (const std::string& e : db.Errors()) TraceLog(LOG_WARNING, "ELYMON: %s", e.c_str());
    return db;
}

PetDatabase LoadPets() {
    PetDatabase db;
    db.Load(Paths::Data("pets.json"), Paths::Data("skills.json"));
    for (const std::string& e : db.Errors()) TraceLog(LOG_WARNING, "ELYMON: %s", e.c_str());
    TraceLog(LOG_INFO, "ELYMON: loaded %d pets (%d starters)", static_cast<int>(db.Pets().size()),
             static_cast<int>(db.Starters().size()));
    return db;
}

// raylib logs ten lines per baked texture: seconds of waiting on a slow console. Everything else still gets through.
void LogWithoutTextures(int level, const char* text, va_list args) {
    if (level <= LOG_INFO && (std::strncmp(text, "TEXTURE:", 8) == 0 || std::strncmp(text, "FBO:", 4) == 0)) return;
    char line[1024];
    std::vsnprintf(line, sizeof(line), text, args);
    std::printf("%s: %s\n", level <= LOG_INFO ? "INFO" : level == LOG_WARNING ? "WARNING" : "ERROR", line);
    std::fflush(stdout);
}
}  // namespace

Game::Game(GameConfig config, LaunchOptions options)
    : config_(std::move(config)),
      options_(std::move(options)),
      equipmentConfig_(LoadEquipment()),
      pets_(LoadPets()),
      wildlifeDb_(LoadWildlife()),
      bossDb_(LoadBosses()),
      window_(config_.window),
      assets_(Paths::Assets()) {
    config_.world.training.enabled = options_.vfxLab;  // Pet Test: the only run with practice targets
    // Startup timing (logged once): where the loading time goes.
    using Clock = std::chrono::steady_clock;
    const Clock::time_point start = Clock::now();
    Clock::time_point mark = start;
    auto phase = [&](const char* name) {
        const Clock::time_point now = Clock::now();
        const double ms = std::chrono::duration<double, std::milli>(now - mark).count();
        TraceLog(LOG_INFO, "STARTUP: %-18s %8.1f ms  %6.0f MB private", name, ms, proc::Read().privateMB);
        startupPhases_.emplace_back(name, ms);
        mark = now;
    };
    DrawLoadingFrame(0.0f);
    shopOffers_ = LoadShopOffers(Paths::Data("economy.json"));
    if (shopOffers_.empty()) TraceLog(LOG_WARNING, "ELYMON: shop catalog unavailable");

    settings_.showFps = config_.ui.showFps;
    settings_.uiScale = config_.ui.baseScale;
    saves_.SetDirectory(options_.saveDir.empty() ? SaveManager::DefaultDirectory() : std::filesystem::path(options_.saveDir));
    // Saved choices override the defaults. Up to v0.4.0 they were in saves/ beside the game: read from there until
    // the new file exists (written when Settings closes and on exit). The old file stays.
    if (!LoadSettings(saves_.Directory() / "settings.json", settings_)) LoadSettings(Paths::Saves("settings.json"), settings_);
    EnvironmentConfig environment;
    if (!LoadEnvironmentConfig(Paths::Data("environment.json"), environment)) TraceLog(LOG_WARNING, "ENVIRONMENT: data/environment.json not read, using defaults");
    environment_.SetConfig(environment);
    input_.ApplyOverrides(settings_.keyBinds);
    if (!config_.window.quiet && settings_.fullscreen != window_.IsFullscreen()) window_.ToggleFullscreen();
    ApplyFrameLimit();
    phase("settings");

    RegisterProceduralArt(assets_, config_.world.greenForest, equipmentConfig_);
    RegisterSkillIcons(assets_, pets_, Paths::Assets());  // before RegisterPetArt: SVG icons win
    RegisterPetArt(assets_, pets_);
    RegisterPetRigs(assets_, Paths::Assets());
    RegisterItemArt(assets_);  // Phase 4C-1 item icons + loot bag
    RegisterArmorArt(assets_);  // Player Equipment: armour layers, icons, HUD Shop button
    RegisterBossArt(assets_, Paths::Assets());  // Phase 4G boss parts + Heartseed icon
    RegisterWeaponArt(assets_, Paths::Assets());  // Weapon Expansion: 7 weapons, held sprites, projectiles
    RegisterSvgSprite(assets_, Paths::Assets("svg/ui/cursor.svg"), ui::kCursorSprite, 6.0f, 16.0f);
    RegisterSvgSprite(assets_, Paths::Assets("svg/ui/cursor_hover.svg"), ui::kCursorHoverSprite, 6.0f, 16.0f);
    RegisterSvgSprite(assets_, Paths::Assets("svg/ui/attack_bar.svg"), ui::kAttackBarSprite, 6.0f, 16.0f);
    RegisterSvgSprite(assets_, Paths::Assets("svg/ui/attack_bar_fill.svg"), ui::kAttackBarFillSprite, 6.0f, 16.0f);
    RegisterNpcArt(assets_, Paths::Assets());  // NPCs & Quests: 12 quest givers, four layers each
    phase("register sprites");
    assets_.LoadFonts();
    phase("fonts");
    SetTraceLogCallback(LogWithoutTextures);  // before the workers start and until they are done: they log too
    // The world and the sounds need no GPU: they are made on workers while this thread bakes the sprites.
    std::future<void> worldJob = std::async(std::launch::async, [this]() { world_.Generate(config_.world); });
    InitAudioDevice();  // on the thread that closes it again
    std::future<void> audioJob = std::async(std::launch::async, [this]() {
        audio_.Init(Paths::Assets(), settings_.masterVolume);
        RegisterSkillSounds(audio_);
        RegisterEnvironmentSounds(audio_);
        RegisterWildlifeSounds(audio_);
        RegisterBeastSounds(audio_);
        RegisterMythicSounds(audio_);
        RegisterBossSounds(audio_);
        audio_.LoadBank();
        audio_.SetVolumes(settings_.masterVolume, settings_.sfxVolume, settings_.musicVolume);
    });
    phase("audio device");
    DrawLoadingFrame(0.05f);
    assets_.LoadAllSprites([this](float done) { DrawLoadingFrame(0.05f + 0.75f * done); });
    BindNpcArt(assets_);
    phase("bake sprites");
    for (std::future<void>* job : {&audioJob, &worldJob}) {
        while (job->wait_for(std::chrono::milliseconds(5)) != std::future_status::ready) DrawLoadingFrame(0.8f);
        job->get();
    }
    SetTraceLogCallback(nullptr);
    phase("audio + world");
    session_.SetWildlife(&wildlifeDb_);
    session_.SetBosses(&bossDb_);
    session_.LoadCelestials(Paths::Data("celestials.json"));
    session_.LoadEvents(Paths::Data("world_events.json"));
    if (!SavingAllowed()) session_.MutableEvents().SetEnabled(false);  // test fights and screenshots: only with --event
    session_.Init(config_, equipmentConfig_, &pets_, world_, &audio_);
    phase("session");
    DrawLoadingFrame(0.9f);
    worldAa_.Init();
    worldPost_.Init(environment_.Config());
    worldRenderer_.Init(assets_, config_.world.greenForest);
    phase("VFX atlas");
    DrawLoadingFrame(0.95f);
    worldRenderer_.InitTerrain(world_, config_.world.terrain);
    minimap_.Init(world_, config_.world.terrain);
    mapRevision_ = world_.ShiftRevision();
    phase("terrain + map");
    for (const auto& [petId, variant] : options_.petVariants) worldRenderer_.SetPetVariant(petId, variant);
    hud_.Init(assets_);
    cursor_.Init(assets_);
    petCollection_.Init(assets_);
    inventoryScreen_.Init(assets_);
    craftingMenu_.Init(assets_);
    starterSelect_.Init(assets_, pets_);

    camera_.Init(config_.camera, world_.SpawnPoint());
    menuCamera_.Init(config_.camera, world_.SpawnPoint());
    menuCamera_.SnapTo(world_.SpawnPoint(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    mainMenu_.ResetIntro();

    gallery_.Init(assets_, pets_, config_, equipmentConfig_);
    gallery_.SetWorld(&world_);
    gallery_.SetWildlife(&wildlifeDb_);
    gallery_.SetView(options_.galleryPage, options_.galleryZoom, {options_.galleryPanX, options_.galleryPanY});
    gallery_.SetForcedExpression(options_.galleryExpression);
    gallery_.SetIconPet(options_.galleryPet);
    gallery_.SetIconsGray(options_.galleryGray);
    phase("UI + gallery");
    startupMs_ = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    TraceLog(LOG_INFO, "STARTUP: total %.1f ms (after the window opened), %d sprites, %d textures %.1f MB",
             startupMs_, assets_.SpriteCount(), assets_.TextureCount(), assets_.TextureBytes() / (1024.0 * 1024.0));
    // Demo Save System: one slot in %LOCALAPPDATA%/ELYMON (or --save-dir).
    TraceLog(LOG_INFO, "SAVE: folder '%s' (saving %s)", saves_.Directory().u8string().c_str(), SavingAllowed() ? "on" : "off for this dev run");
    galleryActive_ = options_.gallery;
    if ((options_.starterSelect || BossTestPicksPet()) && !galleryActive_) {
        starterSelect_.Reset();
        states_.Push(GameState::StarterSelect);
    }
    if (BossTestPicksPet() && !options_.celestialTest.empty()) {
        static const char* kTier[3] = {"Small", "Large", "Ancient"};
        static const char* kKind[6] = {"Verdant", "Glacial", "Shadow", "Solar", "Tidal", "Magma"};
        const CelestialSpec s = ParseCelestialTest();
        const std::string what = s.biome < 0 ? options_.celestialTest
                                             : std::string(kKind[s.biome]) + " " + kTier[s.tier] +
                                                   (s.level > 0 ? " Lv " + std::to_string(s.level) : "");
        starterSelect_.SetHeading("Celestial Test: " + what,
                                  "Pick a pet: you at Level 50 in Celestial armour with the ElemenStaff, your pet at Level 40 with every skill. N = another crystal.");
    } else if (BossTestPicksPet()) {
        const int def = bossDb_.IndexOf(options_.spawnBoss);
        const std::string name = def >= 0 ? bossDb_.Bosses()[static_cast<std::size_t>(def)].name : options_.spawnBoss;
        starterSelect_.SetHeading("Boss Test: " + name,
                                  "Pick a pet and fight " + name + " right away: you at Level 50 with every weapon and 10,000 Gold, your pet at Level 40. P in the fight = any of the 48 pets.");
    }
    if (!options_.quickstartPet.empty() && !galleryActive_) {
        StartNewGame(options_.quickstartPet, config_.player.defaultName);
        fade_ = 0.0f;
        if (options_.hudDemo > 0) SetUpHudDemo();
        if (options_.petLevel > 1) session_.DevSetPetLevel(options_.petLevel);
        if (options_.rotationInterval > 0.0f) session_.DevSetRotationInterval(options_.rotationInterval);
        if (options_.rotationIndex > 0) session_.DevJumpRotation(world_, options_.rotationIndex);
        if (options_.rotationFreeze >= 0.0f) session_.DevFreezeShift(options_.rotationFreeze);
        if (!options_.viewSpot.empty()) {
            Vector2 at = world_.SpawnPoint();
            bool found = false;
            for (const auto& [name, spot] : world_.GetTerrain().Showcase()) {
                if (name == options_.viewSpot) {
                    at = spot;
                    found = true;
                }
            }
            // Swimming showcase (2026-12-05): the water spot of that kind closest to the camp.
            const std::string& v = options_.viewSpot;
            if (!found && (v == "swim" || v == "sea" || v == "deepsea" || v == "ice")) {
                const Terrain& t = world_.GetTerrain();
                const Vector2 camp = world_.SpawnPoint();
                float best = 1e30f;
                for (int y = 2; y < t.Rows() - 2; ++y) {
                    for (int x = 2; x < t.Columns() - 2; ++x) {
                        const Vector2 q{static_cast<float>(x) * t.CellSize(), static_cast<float>(y) * t.CellSize()};
                        const float depth = t.Water(q);
                        if (depth <= 0.0f || t.Edge(q) < 300.0f) continue;
                        const Terrain::Liquid l = t.LiquidAt(q);
                        const bool ok = v == "swim"    ? l == Terrain::Liquid::Water && t.Free(q) < -20.0f && t.Free(q) > -60.0f
                                        : v == "sea"   ? l == Terrain::Liquid::Sea && depth > 90.0f && depth < 200.0f
                                        : v == "ice"   ? l == Terrain::Liquid::Ice && depth > 60.0f && depth < 160.0f
                                                       : l == Terrain::Liquid::Sea && depth > Terrain::kSeaDeep + 30.0f &&
                                                           depth < Terrain::kSeaDeep + 90.0f;
                        const float d = DistanceSq(q, camp);
                        if (ok && d < best) {
                            best = d;
                            at = q;
                            found = true;
                        }
                    }
                }
            }
            const std::size_t comma = options_.viewSpot.find(',');
            if (!found && comma != std::string::npos) {
                at = {static_cast<float>(std::atof(options_.viewSpot.substr(0, comma).c_str())),
                      static_cast<float>(std::atof(options_.viewSpot.substr(comma + 1).c_str()))};
            }
            session_.DevTeleport(at, world_);
            camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
        }
        if (!options_.spawnWild.empty()) {
            // Dev: the listed animals in a ring in front of the player (screenshots, play-tests).
            std::vector<std::string> ids;
            std::string cur;
            for (char c : options_.spawnWild + ",") {
                if (c == ',') {
                    if (!cur.empty()) ids.push_back(cur);
                    cur.clear();
                } else {
                    cur += c;
                }
            }
            const Vector2 p = session_.GetPlayer().Position();
            for (std::size_t i = 0; i < ids.size(); ++i) {
                const float a = -0.9f + 1.8f * (ids.size() > 1 ? static_cast<float>(i) / static_cast<float>(ids.size() - 1) : 0.5f);
                session_.DevSpawnWild(ids[i], {p.x + std::cos(a) * 300.0f, p.y + std::sin(a) * 300.0f});
            }
        }
        if (options_.crystalRoll >= 0) session_.MutableCelestials().DevForceRoll(options_.crystalRoll);
        if (!options_.spawnCrystal.empty()) {
            // Dev: crystals in front of the player. "all" = the 18 kinds, biomes across, Small / Large / Ancient down.
            static const char* kKeys[6] = {"verdant", "glacial", "shadow", "solar", "tidal", "magma"};
            const Vector2 p = session_.GetPlayer().Position();
            if (options_.spawnCrystal == "all") {
                for (int t = 0; t < 3; ++t) {
                    for (int b = 0; b < 6; ++b) {
                        static const float kRowY[3] = {-420.0f, -130.0f, 440.0f};  // out of reach of the player standing in the middle
                        session_.DevPlaceCrystal({p.x - 825.0f + 330.0f * static_cast<float>(b), p.y + kRowY[t]},
                                                 static_cast<Biome>(b), t);
                    }
                }
            } else {
                std::vector<std::pair<int, int>> list;
                std::string cur;
                for (char c : options_.spawnCrystal + ",") {
                    if (c != ',') {
                        cur += c;
                        continue;
                    }
                    const std::size_t colon = cur.find(':');
                    const std::string key = cur.substr(0, colon);
                    const int tier = colon == std::string::npos ? 0 : std::atoi(cur.substr(colon + 1).c_str());
                    for (int b = 0; b < 6; ++b) {
                        if (key == kKeys[b]) list.push_back({b, std::clamp(tier, 0, 2)});
                    }
                    cur.clear();
                }
                for (std::size_t i = 0; i < list.size(); ++i) {
                    // Just inside its reach above the player: it starts glowing at once (awakening screenshots).
                    const float a = -1.5708f + (static_cast<float>(i) - 0.5f * static_cast<float>(list.size() - 1)) * 0.9f;
                    const float reach = session_.Celestials().Rules().activateRange[static_cast<std::size_t>(list[i].second)] - 30.0f;
                    session_.DevPlaceCrystal({p.x + std::cos(a) * reach, p.y + std::sin(a) * reach}, static_cast<Biome>(list[i].first),
                                             list[i].second);
                }
            }
        }
        SetUpBossTest();
        if (options_.staffTest) {
            session_.DevStaffKit();
            if (options_.event.empty()) {  // Test Events.cmd borrows the kit without the animals
                session_.DevStaffTargets();
                session_.Notifications().Push("Staff Test: 1 ElemenStaff (press 1 again = next element, hold LMB = Elemental Orb), "
                                              "2 Starfall Glaive, 3 Crystal Launcher. N = more animals.", Color{200, 150, 255, 255}, 12.0f);
            }
        }
        if (options_.rideTest) {
            session_.DevRideKit();
            session_.Notifications().Push("Ride Test: Left Ctrl near your pet = ride / get off, Shift = gallop. P = swap pet. 9 = Starfall Glaive. Tab = armour and weapons.",
                                          Color{150, 220, 255, 255}, 10.0f);
        }
        if (options_.viewSpot == "rock-hit" || options_.viewSpot == "tree-hit") {
            const bool rock = options_.viewSpot == "rock-hit";
            session_.DevSampleItems();
            session_.SelectSlot(rock ? 2 : 1);
            for (const WorldProp& node : world_.Props()) {
                if (!node.active || node.kind != (rock ? PropKind::Rock : PropKind::Tree)) continue;
                session_.DevTeleport({node.position.x - node.colliderRadius - 23.f, node.position.y}, world_);
                GameSession::FrameInput swing;
                swing.aimWorld = node.position;
                swing.useHeld = true;
                for (int i = 0; i < 60; ++i) {
                    session_.Update(1.f/60.f, swing, world_);
                    if (session_.GetPlayer().Experience() > 0) break;
                }
                camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
                break;
            }
        }
        if (options_.giveSample > 0) session_.DevSampleItems();
        if (!options_.tameDemo.empty()) {
            Inventory& inv = session_.GetPlayer().Items();
            inv.Add(ItemId::Berries, 10);
            inv.Add(ItemId::Fish, 6);
            inv.Add(ItemId::FrostBerry, 7);
            inv.Add(ItemId::GlowGrub, 7);
            inv.Add(ItemId::DesertEgg, 8);
            inv.Add(ItemId::CactusFruit, 8);
            int berrySlot = -1;
            for (int i = 0; i < Inventory::kHotbar; ++i) {
                if (inv.Slot(i).id == ItemId::Berries) { berrySlot = i; break; }
            }
            if (berrySlot >= 0) session_.SelectSlot(berrySlot);
            if (options_.tameDemo == "indicator" || options_.tameDemo == "trust" ||
                options_.tameDemo == "fail" || options_.tameDemo == "bond" || options_.tameDemo == "spirit") {
                session_.DevClearWildlife();
                if (options_.tameDemo == "spirit") {
                    session_.StartNewRun(world_, "", "Tamer");
                    session_.DevClearWildlife();
                    session_.GetPlayer().Items().Add(ItemId::Berries, 10);
                    for (int i = 0; i < Inventory::kHotbar; ++i) {
                        if (session_.GetPlayer().Items().Slot(i).id == ItemId::Berries) {
                            session_.SelectSlot(i);
                            break;
                        }
                    }
                }
                const Vector2 fp = session_.GetPlayer().Position();
                const int wid = session_.DevSpawnWild("wild_fox", {fp.x + 88.0f, fp.y});
                if (const Unit* u = session_.Units().Get(wid)) const_cast<Unit*>(u)->fade = 1.0f;
                Unit* demoAnimal = const_cast<Unit*>(session_.Units().Get(wid));
                if (demoAnimal) {
                    demoAnimal->bondGoal = 4;
                    demoAnimal->bondSuccess = options_.tameDemo != "fail";
                }
                const int feeds = options_.tameDemo == "trust" ? 3 : (options_.tameDemo == "fail" || options_.tameDemo == "bond" || options_.tameDemo == "spirit" ? 4 : 0);
                for (int f = 0; f < feeds; ++f) {
                    if (f > 0) {
                        for (int t = 0; t < 130; ++t) session_.Update(1.0f / 60.0f, {}, world_);
                    }
                    if (const Unit* u = session_.Units().Get(wid)) {
                        const_cast<Unit*>(u)->position = {fp.x + 88.0f, fp.y};
                    }
                    GameSession::FrameInput fin;
                    fin.aimWorld = {fp.x + 88.0f, fp.y};
                    fin.usePressed = true;
                    session_.Update(1.0f / 60.0f, fin, world_);
                }
                if (feeds == 4) {
                    for (int i = 0; i < 32; ++i) session_.Update(1.f / 60.f, {}, world_);
                }
                if (options_.tameDemo == "spirit") {
                    for (int t = 0; t < 80; ++t) session_.Update(1.0f / 60.0f, {}, world_);
                }
            }
        }
        if (options_.sampleBuildings) {
            session_.DevGrantResources(140);
            const Vector2 p = session_.GetPlayer().Position();
            session_.PlaceBuilding(world_, BuildingKind::Spike, Add(p, {-160, 120}));
            session_.PlaceBuilding(world_, BuildingKind::Wall, Add(p, {-130, -95}));
            session_.PlaceBuilding(world_, BuildingKind::Windmill, Add(p, {0, -128}));
            if (session_.PlaceBuilding(world_, BuildingKind::Chest, Add(p, {92, 0}))) {
                const int id = session_.NearbyChest(world_);
                for (int i = 0; i < Inventory::kSlots; ++i) {
                    const ItemId item = session_.GetPlayer().Items().Slot(i).id;
                    if (item == ItemId::Stone || item == ItemId::Hide) session_.TransferChest(world_, id, true, i);
                }
            }
        }
        if (options_.openChest && (chestId_ = session_.NearbyChest(world_)) >= 0) buildMode_ = BuildMode::Chest;
        if (options_.openBuild) buildMode_ = BuildMode::Menu;
        if (options_.waterGear) session_.DevWaterGear();
        if (options_.shopSample) session_.DevShopSample();
        if (!options_.weapon.empty()) {
            const char* keys[] = {"", "heavy_crossbow", "arcane_staff", "crystal_launcher", "greatsword", "dual_daggers", "warhammer", "spear", "elemenstaff", "starfall_glaive"};
            for (int w = kWeaponCount; w >= 1; --w) {
                if (options_.weapon == "all" || options_.weapon == keys[w]) session_.DevGiveWeapon(static_cast<WeaponKind>(w), options_.weapon == keys[w] || w == 1);
            }
        }
        if (options_.glaiveEnergy > 0) session_.DevGlaiveEnergy(std::min(options_.glaiveEnergy, kGlaiveEnergyMax));
        if (options_.staffStacks >= 0) session_.DevStaffStacks(options_.staffStacks);
        for (int e = 0; e < options_.staffElement; ++e) session_.CycleStaffElement();
        if (options_.minimapZoom > 0.0f) minimap_.SetZoom(options_.minimapZoom);
        if (options_.hasWaypoint) session_.SetWaypoint(options_.waypoint);
        if (options_.armorSet > 0) session_.DevWearArmor(static_cast<ArmorSet>(options_.armorSet));
        if (options_.petShopUnlock != 0) session_.DevUnlockPetShop(options_.petShopUnlock);
        if (options_.openInventory) {
            inventoryOpen_ = true;
            inventoryScreen_.Reset();
            inventoryScreen_.SetTab(static_cast<InventoryScreen::Tab>(std::clamp(options_.inventoryTab, 0, 3)));
        }
        if (options_.openShop) {
            OpenShopOverlay();
            shopMenu_.Reset(options_.shopPreviewSide);
            if (options_.shopPetsElement >= 0) shopMenu_.OpenPets(options_.shopPetsElement);
            if (options_.shopEquipGroup >= 0) shopMenu_.OpenEquipment(options_.shopEquipGroup, options_.shopArmorSet);
        }
        if (options_.questDemo) session_.DevQuestDemo(world_);
        if (!options_.meetNpc.empty()) session_.DevMeetNpc(NpcIndex(options_.meetNpc), world_);
        if (options_.openMap) {
            const Rectangle b = world_.Bounds();
            const Vector2 p = session_.GetPlayer().Position();
            minimap_.SetWorldMapView(options_.mapZoom, {(p.x - b.x) / b.width, (p.y - b.y) / b.height});
            states_.Push(GameState::WorldMap);
        }
        if (options_.openCrafting) {
            craftingMenu_.Reset();
            states_.Push(GameState::Crafting);
        }
    }
    if (options_.continueGame && !galleryActive_) {
        ContinueGame();
        if (options_.openMap && states_.Current() == GameState::Playing) states_.Push(GameState::WorldMap);
    }
    if (options_.openPause && states_.Current() == GameState::Playing) {
        pauseMenu_.Reset();
        states_.Push(GameState::Paused);
    }
    // The lab first, so --open-collection / --swap-pet also work in the Pet Test.
    if (options_.vfxLab && !galleryActive_) SetUpVfxLab(options_.vfxLabPet);
    if (!options_.ownPets.empty()) {  // Phase 4F screenshots: tamed pets at Level 6 in reserve
        std::string id;
        for (const char c : options_.ownPets + ",") {
            if (c != ',') {
                id.push_back(c);
                continue;
            }
            session_.OwnPet(id, 6);
            id.clear();
        }
    }
    if (options_.openCollection && states_.Current() == GameState::Playing) {
        petCollection_.Reset(session_, labActive_ || AnyPetTest());
        if (!options_.swapPet.empty()) petCollection_.Select(options_.swapPet);
        states_.Push(GameState::Collection);
    }
    if (options_.openNewGameConfirm && states_.Current() == GameState::MainMenu) mainMenu_.OpenNewGameConfirm();
    if (options_.openSettings && !galleryActive_) {
        settingsMenu_.Reset();
        if (options_.openKeyBindings) settingsMenu_.OpenKeys();
        if (options_.openGraphics) settingsMenu_.OpenGraphics();
        states_.Push(GameState::Settings);
    }
}

void Game::ApplyFrameLimit() {
    const bool unlock = settings_.unlockFps || options_.benchUncapped;
    if (!unlock && config_.window.vsync) SetWindowState(FLAG_VSYNC_HINT);
    else if (IsWindowState(FLAG_VSYNC_HINT)) ClearWindowState(FLAG_VSYNC_HINT);
    SetTargetFPS(unlock ? 0 : config_.window.targetFps);
}

void Game::SaveSettingsNow() {
    // Automatic screenshot / benchmark runs never write the player's settings: a stray click on
    // their window (or a temporary --lab-quality) must not change the saved Master Volume etc.
    if (!options_.screenshotPath.empty() || !options_.labSheet.empty() || !options_.bossSheet.empty() || options_.benchFrames > 0 || options_.benchSeconds > 0.0f || options_.benchQuality > 0.0f) return;
    settings_.fullscreen = window_.IsFullscreen();
    SaveSettings(saves_.Directory() / "settings.json", settings_);
}

void Game::UpdatePresence() {
    presence_.SetEnabled(settings_.discordPresence);
    if (GetTime() < presenceNext_) return;
    presenceNext_ = GetTime() + 0.5;
    using Scene = PresenceFacts::Scene;
    PresenceFacts& f = presenceFacts_;
    const bool inRun = states_.Contains(GameState::Playing);
    if (f.start == 0 || inRun != presenceInRun_) {  // New Game, Continue, or back in the Main Menu
        f = {};
        f.start = static_cast<std::int64_t>(std::time(nullptr));
        presenceInRun_ = inRun;
    }
    if (!inRun) {
        f.scene = states_.Contains(GameState::StarterSelect) ? Scene::StarterSelect : Scene::MainMenu;
    } else {
        const Vector2 at = session_.GetPlayer().Position();
        const Biome here = world_.BiomeAt(at);
        // The threshold of "Discovered": walking along a border does not flip the text.
        if (f.biome == Biome::Count || world_.GetTerrain().BiomeWeight(at, here) > 0.7f) f.biome = here;
        f.level = session_.GetPlayer().Level();
        f.pet = session_.HasPet() ? session_.ActivePet().Data()->name : "";
        const MusicTrack fight = session_.Music();  // ranks the fights and holds them a moment, no flicker
        bool main = false;
        for (const Boss& b : session_.Bosses().Bosses()) {
            const BossDef* d = session_.Bosses().DefOf(b);
            if (!b.engaged || d == nullptr || d->tier == BossTier::Celestial || main) continue;
            f.boss = d->name;
            main = d->tier == BossTier::Main;
        }
        // The Shop, bag, map, collection, dialogue and journal are part of playing.
        f.scene = session_.PlayerDead()                    ? Scene::Defeated
                  : states_.Contains(GameState::Paused)    ? Scene::Break
                  : fight == MusicTrack::Boss              ? Scene::BossFight
                  : fight == MusicTrack::Celestial         ? Scene::AncientCelestial
                                                           : Scene::Exploring;
    }
    const PresenceActivity now = DescribePresence(f);
    if (!(now == presenceShown_)) {
        presenceShown_ = now;
        presence_.Set(now);
        TraceLog(LOG_INFO, "DISCORD: %s / %s", now.details.c_str(), now.state.c_str());
    }
    if (presence_.Connected() != presenceConnected_) {
        presenceConnected_ = !presenceConnected_;
        TraceLog(LOG_INFO, "DISCORD: %s", presenceConnected_ ? "connected" : "not connected");
    }
}

namespace {
constexpr float kLabSpeeds[3] = {1.0f, 0.5f, 0.25f};
}  // namespace

void Game::SetUpVfxLab(const std::string& petId) {
    // Preview only: a fresh throw-away run (nothing is saved), beside the practice targets.
    labActive_ = true;
    labPaused_ = false;  // a new pet always starts running
    labSpeed_ = options_.labSpeed;
    if (options_.labClean) labOverlay_ = false;
    // Every pet in pets.json (6 starters, then the Base Pet Expansion), `[` `]` cycle through them.
    const auto& all = pets_.Pets();
    const int count = std::max(1, static_cast<int>(all.size()));
    for (int i = 0; i < count && i < static_cast<int>(all.size()); ++i) {
        if (petId == all[static_cast<std::size_t>(i)].id) labPet_ = i;
    }
    labPet_ = std::clamp(labPet_, 0, count - 1);
    StartNewGame(all.empty() ? petId : all[static_cast<std::size_t>(labPet_)].id, "VFX Lab");
    const Vector2 c = world_.TrainingCenter();
    // Keep the nearest dummy inside a self-centred ultimate (Owl, Tarantula, Elephant...) in the preview.
    bool selfUltimate = petId == "snowy_owl";
    if (const PetData* data = pets_.Pet(all.empty() ? petId : all[static_cast<std::size_t>(labPet_)].id)) {
        const SkillData* r = pets_.Skill(data->skills[3]);
        selfUltimate = selfUltimate || (r != nullptr && !r->fx.empty() && r->targeting == SkillTargeting::SelfArea);
    }
    session_.DevPrepareLab(40, {c.x - (selfUltimate ? 100.0f : 250.0f), c.y + 60.0f}, world_);
    // Pet Test (2026-12-08): every lab pet is in the collection, so P (or `) opens it and Equip swaps at once.
    session_.DevOwnAllPets();
    session_.DevArsenal();  // owner 2026-12-23: every weapon in the same test run
    if (labSecondRow_) session_.DevSwapHotbar();
    session_.SelectSlot(labSlot_);  // a new pet keeps the weapon in hand
    camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    hintTimer_ = 0.0f;
    fade_ = 0.0f;
}

namespace {
// --lab-sheet: the moments of each key worth looking at, frames after the cast (R charges for 21 frames first).
constexpr char kSheetKeys[] = {'B', 'Q', 'E', 'F', 'R'};
constexpr int kSheetFrames[5][4] = {{6, 12, 18, 30}, {6, 16, 28, 50}, {5, 13, 25, 48}, {5, 13, 25, 48}, {15, 32, 54, 90}};
constexpr int kSheetCellW = 480, kSheetCellH = 330, kSheetSettle = 20;
}  // namespace

void Game::UpdateLabSheet() {
    if (sheetPets_.empty() && sheetFrame_ == 0) {
        for (const PetData& p : pets_.Pets()) {
            const bool named = ("," + options_.labSheet + ",").find("," + p.id + ",") != std::string::npos;
            if (named || (options_.labSheet == "all" ? !p.IsMythicalForm() : options_.labSheet == ElementName(p.element))) sheetPets_.insert(sheetPets_.begin(), p.id);
        }
        if (sheetPets_.empty()) { quit_ = true; return; }
        sheet_ = GenImageColor(kSheetCellW * 4, kSheetCellH * 5, BLACK);
    }
    if (sheetFrame_ == 0) SetUpVfxLab(sheetPets_.back());
    ++sheetFrame_;
    if (sheetFrame_ != kSheetSettle) return;
    const Unit* target = nullptr;
    for (const Unit& u : session_.Units().Units()) {
        if (u.alive && u.kind == UnitKind::TrainingDummy && (target == nullptr || DistanceSq(u.position, session_.ActivePet().position) < DistanceSq(target->position, session_.ActivePet().position))) target = &u;
    }
    if (target == nullptr) return;
    const SkillData* q = pets_.Skill(session_.ActivePet().Data()->skills[0]);
    if (sheetKey_ == 0 || sheetKey_ == 2 || sheetKey_ == 3 || (sheetKey_ == 1 && q != nullptr && q->behavior == SkillBehavior::TargetDebuff)) {
        // From close by: a basic attack would be all walking, short skills would miss.
        session_.ActivePet().position = {target->position.x - session_.ActivePet().Radius() - (sheetKey_ == 0 ? 60.0f : 95.0f), target->position.y - 10.0f};
    }
    if (sheetKey_ == 0) session_.DevAttack(target->id);
    else session_.DevCast(static_cast<SkillSlot>(static_cast<int>(SkillSlot::Q) + sheetKey_ - 1), target->position);
}

void Game::CaptureLabSheet() {
    if (options_.labSheet.empty() || sheetPets_.empty()) return;
    const auto& moments = kSheetFrames[sheetKey_];
    for (int i = 0; i < 4; ++i) {
        if (sheetFrame_ != kSheetSettle + moments[i]) continue;
        rlDrawRenderBatchActive();
        Image shot = LoadImageFromScreen();
        const float h = static_cast<float>(shot.height) * 0.76f, w = h * static_cast<float>(kSheetCellW) / static_cast<float>(kSheetCellH);
        ImageCrop(&shot, {(static_cast<float>(shot.width) - w) * 0.5f, static_cast<float>(shot.height) * 0.12f, w, h});
        ImageResize(&shot, kSheetCellW - 3, kSheetCellH - 3);
        const Vector2 corner{static_cast<float>(i * kSheetCellW), static_cast<float>(sheetKey_ * kSheetCellH)};
        ImageDrawImageRec(&sheet_, shot, {0.0f, 0.0f, static_cast<float>(shot.width), static_cast<float>(shot.height)}, corner, WHITE);
        const char label[] = {kSheetKeys[sheetKey_], '\0'};
        ImageDrawText(&sheet_, TextFormat("%s +%d", label, moments[i]), static_cast<int>(corner.x) + 6, static_cast<int>(corner.y) + 4, 20, WHITE);
        UnloadImage(shot);
    }
    if (sheetFrame_ <= kSheetSettle + moments[3]) return;
    sheetFrame_ = 0;
    if (++sheetKey_ < 5) return;
    sheetKey_ = 0;
    ExportImage(sheet_, (options_.labSheetDir + "/" + sheetPets_.back() + ".png").c_str());
    sheetPets_.pop_back();
    if (!sheetPets_.empty()) return;
    UnloadImage(sheet_);
    quit_ = true;
}

namespace {
const Boss* SheetBoss(const BossSystem& s, const std::string& id) {  // an ordinary Celestial is never the "active" boss
    for (const Boss& b : s.Bosses()) {
        if (const BossDef* d = s.DefOf(b); d != nullptr && d->id == id && d->tier == BossTier::Celestial && b.state != BossState::Emerge) return &b;
    }
    return s.ActiveBoss();
}
}  // namespace

// --boss-sheet: one row per move, the warning and then three moments counted from its first blow or shot.
void Game::UpdateBossSheet() {
    if (options_.bossSheet.empty() || states_.Current() != GameState::Playing) return;
    const Boss* b = SheetBoss(session_.Bosses(), options_.bossSheet);
    const Unit* u = b != nullptr ? session_.Units().Get(b->unit) : nullptr;
    if (u == nullptr) return;
    const BossDef& d = *session_.Bosses().DefOf(*b);
    session_.GetPlayer().Heal(1.0e6f);
    if (sheetPets_.empty()) {
        for (auto m = d.moves.rbegin(); m != d.moves.rend(); ++m) {
            static const std::string kGroundOnly = ",bramble,frost,gloom,cloud,ink_pool,lava,ice,";  // what a move leaves, not a move
            const bool named = ("," + options_.bossSheetMoves + ",").find("," + m->id + ",") != std::string::npos;
            if (named || (options_.bossSheetMoves == "all" && kGroundOnly.find("," + m->id + ",") == std::string::npos)) sheetPets_.push_back(m->id);
        }
        if (sheetPets_.empty()) { quit_ = true; return; }
        sheet_ = GenImageColor(kSheetCellW * 4, kSheetCellH * static_cast<int>(sheetPets_.size()), BLACK);
        sheetFrame_ = -1;
    }
    const std::string& move = sheetPets_.back();
    int coming = 0, struck = static_cast<int>(session_.Bosses().Shots().size());
    for (const BossStrike& k : session_.Bosses().Strikes()) ++(k.fired ? struck : coming);
    const bool blow = struck > sheetStruck_ || coming < sheetComing_;
    sheetStruck_ = struck;
    sheetComing_ = coming;
    if (sheetFrame_ < 0 && ++sheetWait_ > 1500) {  // a move only the enraged boss has, or one it cannot use here
        TraceLog(LOG_WARNING, "BOSS SHEET: no %s", move.c_str());
        sheetWait_ = 0;
        sheetWarned_ = false;
        sheetFrame_ = -1;
        ++sheetKey_;
        sheetPets_.pop_back();
        quit_ = quit_ || sheetPets_.empty();
        return;
    }
    if (sheetFrame_ == -1 && !b->enraged && (move == "circle" || move == "quills")) {
        if (u->hp > u->maxHp * d.enrageAt * 0.98f) session_.DevDamageBoss(d.id, u->maxHp * 0.1f, false);
        return;
    }
    if (sheetFrame_ == -1 && (b->state == BossState::Hunt || b->state == BossState::Recover) && coming + struck == 0) {  // from where the move is meant to be used
        const float dist = std::clamp(d.Move(move)->range * 0.5f, u->radius + 90.0f, 330.0f);
        const float side = u->position.x > b->home.x + 1.0f ? -1.0f : 1.0f;  // always back towards its home: never out of the leash
        session_.DevTeleport({u->position.x + side * dist, u->position.y + (u->position.y > b->home.y ? -40.0f : 40.0f)}, world_);
        session_.DevForceBossMove(move);
        sheetFrame_ = -2;
    } else if (sheetFrame_ == -2 && b->move == move && b->state == BossState::Windup) {
        sheetFrame_ = -3;
    } else if (sheetFrame_ == -3 && (blow || b->state == BossState::Recover)) {
        sheetFrame_ = 0;
    } else if (sheetFrame_ >= 0) {
        ++sheetFrame_;
    }
}

void Game::CaptureBossSheet() {
    if (options_.bossSheet.empty() || sheetPets_.empty()) return;
    const Boss* b = SheetBoss(session_.Bosses(), options_.bossSheet);
    static const std::vector<int> kMoments{4, 16, 40};
    const std::vector<int>& moments = options_.screenshotFrames.size() == 3 ? options_.screenshotFrames : kMoments;
    int column = sheetFrame_ == -3 && !sheetWarned_ && b != nullptr && (b->state != BossState::Windup || b->stateTime > b->stateLength * 0.8f) ? 0 : -1;
    for (int i = 0; i < 3; ++i) column = sheetFrame_ == moments[static_cast<std::size_t>(i)] ? i + 1 : column;
    if (column >= 0) {
        sheetWarned_ = true;
        rlDrawRenderBatchActive();
        Image shot = LoadImageFromScreen();
        const float h = static_cast<float>(shot.height) * 0.76f, w = h * static_cast<float>(kSheetCellW) / static_cast<float>(kSheetCellH);
        ImageCrop(&shot, {(static_cast<float>(shot.width) - w) * 0.5f, static_cast<float>(shot.height) * 0.12f, w, h});
        ImageResize(&shot, kSheetCellW - 3, kSheetCellH - 3);
        const Vector2 corner{static_cast<float>(column * kSheetCellW), static_cast<float>(sheetKey_ * kSheetCellH)};
        ImageDrawImageRec(&sheet_, shot, {0.0f, 0.0f, static_cast<float>(shot.width), static_cast<float>(shot.height)}, corner, WHITE);
        const std::string label = sheetPets_.back() + (column == 0 ? " warn" : " +" + std::to_string(sheetFrame_));
        ImageDrawText(&sheet_, label.c_str(), static_cast<int>(corner.x) + 6, static_cast<int>(corner.y) + 4, 20, WHITE);
        UnloadImage(shot);
    }
    if (sheetFrame_ < moments[2]) return;
    ExportImage(sheet_, (options_.labSheetDir + "/" + options_.bossSheet + (options_.bossSheetMoves == "all" ? "" : "_" + options_.bossSheetMoves) + ".png").c_str());
    ++sheetKey_;
    sheetFrame_ = -1;
    sheetWait_ = 0;
    sheetWarned_ = false;
    sheetPets_.pop_back();
    quit_ = quit_ || sheetPets_.empty();
}

// Scripted load for the benchmark, on the game's own paths (TryCast, CommandAttack): nothing here runs without its flag.
void Game::UpdateBenchScript() {
    const float dt = GetFrameTime();
    if (options_.benchQuality > 0.0f && (benchQualityTimer_ -= dt) <= 0.0f) {
        benchQualityTimer_ = options_.benchQuality;
        settings_.vfxQuality = static_cast<VfxQuality>((static_cast<int>(settings_.vfxQuality) + 1) % 4);
        settings_.graphics.quality = settings_.vfxQuality;
    }
    if (options_.benchCastPeriod <= 0.0f || labActive_ || states_.Current() != GameState::Playing || !session_.HasPet()) return;
    if ((benchCastTimer_ -= dt) > 0.0f) return;
    benchCastTimer_ = options_.benchCastPeriod;
    const Unit* target = nullptr;
    float best = 900.0f;
    for (const Unit& u : session_.Units().Units()) {
        const float d = Distance(u.position, session_.ActivePet().position);
        if (u.alive && (u.kind == UnitKind::Boss || u.kind == UnitKind::Wild) && d < best) {
            best = d;
            target = &u;
        }
    }
    if (target == nullptr) return;
    const int id = target->id;
    const Vector2 at = target->position;
    static constexpr char kKeys[] = "QEFR";
    for (char key : options_.benchCastKeys) {
        if (key == 'B') session_.DevAttack(id);
        for (int slot = 0; slot < 4; ++slot) {
            if (key == kKeys[slot]) session_.DevCast(static_cast<SkillSlot>(slot), at);
        }
    }
}

void Game::UpdateVfxLab() {
    if (!labActive_ || states_.Current() != GameState::Playing) return;
    if (!options_.labSheet.empty()) UpdateLabSheet();
    if (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_RIGHT_BRACKET)) {
        const int count = std::max(1, static_cast<int>(pets_.Pets().size()));
        labPet_ = (labPet_ + (IsKeyPressed(KEY_RIGHT_BRACKET) ? 1 : count - 1)) % count;
        SetUpVfxLab(pets_.Pets()[static_cast<std::size_t>(labPet_)].id);
    }
    if (options_.labCycle > 0 && frameIndex_ % options_.labCycle == 0) {  // --lab-cycle: long-session test
        labPet_ = (labPet_ + 1) % std::max(1, static_cast<int>(pets_.Pets().size()));
        SetUpVfxLab(pets_.Pets()[static_cast<std::size_t>(labPet_)].id);
    }
    if (IsKeyPressed(KEY_T)) labSpeed_ = (labSpeed_ + 1) % 3;
    if (IsKeyPressed(KEY_K)) {
        labSecondRow_ = !labSecondRow_;
        session_.DevSwapHotbar();
    }
    labSlot_ = session_.SelectedSlot();
    // Pause on Backspace: O sat next to P (the Pet Collection) and was hit by mistake (owner, 2026-12-08).
    if (IsKeyPressed(KEY_BACKSPACE)) labPaused_ = !labPaused_;
    if (options_.labPauseAt >= 0 && frameIndex_ == options_.labPauseAt) labPaused_ = true;
    if (options_.labMuteAt >= 0 && frameIndex_ == options_.labMuteAt) audio_.SetMuted(true);
    if (IsKeyPressed(KEY_M)) audio_.SetMuted(!audio_.Muted());
    if (IsKeyPressed(KEY_H)) labOverlay_ = !labOverlay_;
    if (IsKeyPressed(KEY_V)) session_.DevVfxDemo(camera_.ScreenToWorld(input_.MouseScreen()));
    auto nearestDummy = [&]() -> const Unit* {
        const Unit* target = nullptr;
        float best = 1e9f;
        for (const Unit& u : session_.Units().Units()) {
            const float d = Distance(u.position, session_.ActivePet().position);
            if (u.alive && u.kind == UnitKind::TrainingDummy && d < best) {
                best = d;
                target = &u;
            }
        }
        return target;
    };
    for (int key : {KEY_Q, KEY_E, KEY_F, KEY_R}) {
        if (IsKeyPressed(key)) labReplayKey_ = static_cast<char>(key);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) labReplayKey_ = 'B';
    if (IsKeyPressed(KEY_J)) {
        if (const Unit* target = nearestDummy()) {
            if (labReplayKey_ == 'B') session_.DevAttack(target->id);
            else session_.DevCast(labReplayKey_ == 'Q' ? SkillSlot::Q : labReplayKey_ == 'E' ? SkillSlot::E :
                                  labReplayKey_ == 'F' ? SkillSlot::F : SkillSlot::R, target->position);
        }
    }
    if (IsKeyPressed(KEY_Y)) {
        const int id = session_.Units().UnitAt(camera_.ScreenToWorld(input_.MouseScreen()), 400.0f);
        if (id >= 0) session_.DevFreeze(id, 1.4f);
    }
    // X: Petrify preview on the target nearest the cursor (the status look and its sounds, 3 s).
    if (IsKeyPressed(KEY_X)) {
        const int id = session_.Units().UnitAt(camera_.ScreenToWorld(input_.MouseScreen()), 400.0f);
        if (id >= 0) session_.DevPetrify(id, 3.0f);
    }
    // --lab-cast KEYS N [--lab-every M] (screenshots, stress tests): each key in turn on the nearest dummy.
    bool castNow = !options_.labCastKeys.empty() && options_.labCastFrame >= 0 &&
                   (frameIndex_ == options_.labCastFrame ||
                    (options_.labCastEvery > 0 && frameIndex_ > options_.labCastFrame &&
                     (frameIndex_ - options_.labCastFrame) % options_.labCastEvery == 0));
    // --lab-period S: the same in seconds of game time, so capped and uncapped runs get the same load.
    if (options_.labPeriod > 0.0f && !options_.labCastKeys.empty() && frameIndex_ >= options_.labCastFrame) {
        labPeriodTimer_ -= GetFrameTime();
        castNow = labPeriodTimer_ <= 0.0f;
        if (castNow) labPeriodTimer_ += options_.labPeriod;
    }
    if (castNow) {
        const Unit* target = nearestDummy();
        for (char key : options_.labCastKeys) {
            if (target == nullptr) break;
            switch (key) {
                case 'B': session_.DevAttack(target->id); break;
                case 'Q': session_.DevCast(SkillSlot::Q, target->position); break;
                case 'E': session_.DevCast(SkillSlot::E, target->position); break;
                case 'F': session_.DevCast(SkillSlot::F, target->position); break;
                case 'R': session_.DevCast(SkillSlot::R, target->position); break;
                case 'O': { // preview an ultimate aimed at the nearest solid obstacle
                    const WorldProp* obstacle = nullptr;
                    float distance = 1e9f;
                    for (const auto& prop : world_.Props()) {
                        const float d = DistanceSq(prop.position, session_.ActivePet().position);
                        if (prop.active && prop.colliderRadius > 0.0f && d < distance) {
                            obstacle = &prop;
                            distance = d;
                        }
                    }
                    if (obstacle != nullptr) session_.DevCast(SkillSlot::R, obstacle->position);
                    break;
                }
                case 'X': session_.DevPetrify(target->id, 3.0f); break;
                case 'Y': session_.DevFreeze(target->id, 1.4f); break;
                default: break;
            }
        }
    }
    if (frameIndex_ == options_.labDemoFrame) {  // --lab-demo N (screenshots)
        const Vector2 p = session_.GetPlayer().Position();
        session_.DevVfxDemo({p.x + 170.0f, p.y - 30.0f});
    }
    session_.DevLabTick();
}

void Game::SetUpHudDemo() {
    // Development aid (--hud-demo 1|2): puts the skill bar into a mix of states for screenshots,
    // through the same calls a player would trigger (levels, Ctrl+Q/E/F, cooldowns).
    // Pet level 12: Q rank 2 and E, F rank 1 learned, one Skill Point left for E (+ button).
    session_.DevAddPetLevels(11);
    session_.UpgradeSkill(SkillSlot::Q);
    session_.UpgradeSkill(SkillSlot::Q);
    session_.UpgradeSkill(SkillSlot::E);
    session_.UpgradeSkill(SkillSlot::F);
    Pet& pet = session_.ActivePet();
    pet.StartCooldown(SkillSlot::Q, pet.CooldownTotal(SkillSlot::Q) > 0.0f ? pet.CooldownTotal(SkillSlot::Q) : 5.5f);
    if (options_.hudDemo == 2) pet.TickCooldowns(4.2f);  // Q almost ready: shows tenths of a second
    pet.StartCooldown(SkillSlot::F, 15.0f);
}

void Game::CaptureScreenshotIfRequested() {
    CaptureLabSheet();
    CaptureBossSheet();
    // Development aid (--shot): grabs the finished back buffer before it is presented.
    const std::vector<int>& frames = options_.screenshotFrames;
    if (options_.screenshotPath.empty() || std::find(frames.begin(), frames.end(), frameIndex_) == frames.end()) return;
    rlDrawRenderBatchActive();  // flush queued UI draws, or they are missing from the capture
    Image image = LoadImageFromScreen();
    if (options_.shotCropW > 0.0f && options_.shotCropH > 0.0f) {
        // --shot-crop X Y W H [scale]: close-up of one screen region (e.g. the skill bar).
        ImageCrop(&image, {options_.shotCropX, options_.shotCropY, options_.shotCropW, options_.shotCropH});
        const float k = std::max(1.0f, options_.shotCropScale);
        ImageResize(&image, static_cast<int>(static_cast<float>(image.width) * k),
                    static_cast<int>(static_cast<float>(image.height) * k));
    }
    std::string path = options_.screenshotPath;
    if (frames.size() > 1) path.insert(path.rfind('.'), "_" + std::to_string(frameIndex_));
    if (ExportImage(image, path.c_str())) {
        TraceLog(LOG_INFO, "ELYMON: Screenshot saved to '%s'", path.c_str());
    }
    UnloadImage(image);
    quit_ = frameIndex_ >= *std::max_element(frames.begin(), frames.end());
}

void Game::DrawLoadingFrame(float done) {
    static double last = -1.0;
    if (GetTime() - last < 1.0 / 30.0) return;
    last = GetTime();
    BeginDrawing();
    ClearBackground(config_.world.greenForest.outsideColor);
    const char* text = "Loading ELYMON...";
    const int size = 30;
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, GetScreenHeight() / 2 - size / 2, size,
             Color{255, 246, 226, 255});
    const Rectangle bar{GetScreenWidth() * 0.5f - 160.0f, GetScreenHeight() * 0.5f + 34.0f, 320.0f, 12.0f};
    DrawRectangleRounded(bar, 1.0f, 8, Color{0, 0, 0, 110});
    if (done > 0.0f) DrawRectangleRounded({bar.x, bar.y, std::max(bar.height, bar.width * std::min(1.0f, done)), bar.height}, 1.0f, 8, Color{255, 214, 110, 255});
    EndDrawing();  // also answers Windows, so the window never counts as hung
    if (WindowShouldClose()) quit_ = true;  // closed while loading: Run() ends at once
}

int Game::Run() {
    // Profile (--lab-profile / --bench-frames): frame times after a 120-frame warm-up, peaks,
    // process memory and CPU. Measuring never changes what is simulated or drawn.
    std::vector<float> labFrameMs, labUpdateMs;
    const bool presenceOn = options_.discord || (SavingAllowed() && options_.saveDir.empty());  // dev and test runs stay silent
    BenchPeaks peaks;
    const bool profiling = options_.labProfile;
#if defined(ELYMON_PROFILER)
    if (profiling) prof::Enable();
#endif
    if (profiling) {
        labFrameMs.reserve(200000);
        labUpdateMs.reserve(200000);
    }
    proc::Sample benchStart;
    double benchWallStart = 0.0, nextSample = 0.0, lastFrameStart = 0.0;
    FILE* memFile = nullptr;
    while (!quit_ && !WindowShouldClose()) {
        if (IsWindowMinimized()) {
            // Minimized: Windows blocks the buffer swap, so the game was frozen anyway while the
            // audio thread kept looping zone sounds. Now nothing is drawn, the world sounds pause
            // with the frozen simulation, and only window events are handled until it is restored.
            if (states_.Contains(GameState::Playing)) audio_.SetWorldPaused(true);
            if (minimizedSince_ < 0.0) {
                minimizedSince_ = GetTime();
                TraceLog(LOG_INFO, "WINDOW: minimized, world paused");
            }
            PollInputEvents();
            audio_.UpdateMusic(0.05f);  // keep the stream fed while the window is down
            WaitTime(0.05);
            continue;
        }
        if (minimizedSince_ >= 0.0) {
            TraceLog(LOG_INFO, "WINDOW: restored after %.1f s", GetTime() - minimizedSince_);
            minimizedSince_ = -1.0;
        }
        const float rawDt = GetFrameTime();
        const float dt = options_.fixedStep ? 1.0f / 60.0f : std::min(rawDt, config_.window.maxFrameTime);
        lastFrameMs_ = rawDt * 1000.0f;
        time_ += dt;
        ++frameIndex_;
        const double frameStart = GetTime();
        if (options_.benchFrames > 0 && frameIndex_ >= options_.benchFrames) quit_ = true;

        input_.Update();
        HandleGlobalInput();
        UpdateBenchScript();
        UpdateBossSheet();
        {
            ELYMON_PROF_CPU(Update);
            Update(dt);
            for (int i = 0; i < 7 && !options_.bossSheet.empty() && sheetFrame_ < 0 && !quit_; ++i) {  // no need to draw the waiting
                UpdateBossSheet();
                if (sheetFrame_ >= 0 || (sheetFrame_ == -3 && !sheetWarned_)) break;
                Update(dt);
            }
        }

        // Presentation-only systems: mixer volumes, VFX quality, screen shake (visual only).
        audio_.SetVolumes(settings_.masterVolume, settings_.sfxVolume, settings_.musicVolume);
        audio_.SetListener(camera_.Camera().target);
        // A run that is not being simulated (menus over it, VFX Lab pause) is silent and still.
        const bool inRun = states_.Contains(GameState::Playing);
        const bool frozen = inRun && (!WorldRunning() || (labActive_ && labPaused_));
        audio_.SetWorldPaused(frozen);
        if (inRun && !frozen) {
            // World time: Pause stops the day, the weather and their sounds together. A biome shift only moves weights.
            const Vector2 here = camera_.Camera().target;
            const GraphicsOptions gfx = Graphics();
            std::array<float, kBiomes> weights{};
            for (int b = 0; b < kBiomes; ++b) weights[static_cast<std::size_t>(b)] = world_.GetTerrain().BiomeWeight(here, static_cast<Biome>(b));
            ELYMON_PROF_CPU(Environment);
            if (const Weather sky = session_.EventSky(); sky != Weather::Count) environment_.Hold(session_.Events().Now().biome, sky);
            environment_.Update(dt, weights, gfx.dayNight, gfx.weather);
            ambient_.Update(dt, audio_, world_, here, environment_.State(), environment_.TakeThunder());
        }
        {
            ELYMON_PROF_CPU(Audio);
            audio_.Update(dt);
        }
        // Music (2026-12-17): the fight's track in a run (silent under the Death Screen), the explorer's theme
        // in the menus. It keeps playing under Pause / Settings so the Music slider is heard as it moves.
        audio_.SetMusic(!inRun ? MusicTrack::Exploration
                        : session_.PlayerDead() ? MusicTrack::None
                                                : session_.Music());
        audio_.UpdateMusic(rawDt);
        if (inRun && !WorldRunning()) {
            // Window size / fullscreen changes made from Settings must re-centre the paused view.
            camera_.Update(0.0f, session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
        }
        session_.SetVfxQuality(labActive_ && options_.labQuality >= 0 ? options_.labQuality : static_cast<int>(settings_.vfxQuality));
        camera_.SetShake(settings_.screenShake, settings_.shakeIntensity);
        camera_.AddTrauma(session_.TakeShakeTrauma());
        camera_.UpdateShake(frozen ? 0.0f : dt);
        const double updateEnd = GetTime();

        {
            ELYMON_PROF_CPU(Render);
            Render(dt);
        }
        ExecuteCommand();
        PlayUiCue();
        if (presenceOn) UpdatePresence();
        const double renderEnd = GetTime();
        if (profiling) {
            // Long frames: say which part took the time (the next frame's rawDt is this whole frame).
            const double updateMs = (updateEnd - frameStart) * 1000.0;
            const double renderMs = (renderEnd - updateEnd) * 1000.0;
            if (updateMs + renderMs > 50.0) {
                TraceLog(LOG_WARNING, "SPIKE: frame %lld update %.1f ms, render+present %.1f ms, particles %d, voices %d",
                         frameIndex_, updateMs, renderMs, session_.Effects().AliveParticles(), audio_.ActiveVoices());
            }
            if (rawDt > 0.05f) TraceLog(LOG_WARNING, "SPIKE: frame %lld measured %.1f ms between frames", frameIndex_, rawDt * 1000.0f);
        }

#if defined(ELYMON_PROFILER)
        if (profiling) prof::EndFrame();
#endif
        if (profiling && frameIndex_ == 120) {
            benchStart = proc::Read();
            benchWallStart = GetTime();
            peaks.memStartMB = peaks.memPeakMB = benchStart.workingSetMB;
            peaks.privateStartMB = peaks.privatePeakMB = benchStart.privateMB;
            if (!options_.benchOut.empty()) {  // timeline written as it goes (survives a killed run)
                const std::string memPath =
                    options_.benchOut + "." + (options_.benchLabel.empty() ? "run" : options_.benchLabel) + ".mem.csv";
                memFile = std::fopen(memPath.c_str(), "w");
                if (memFile != nullptr) std::fprintf(memFile, "seconds,working_set_mb,private_mb,particles,voices\n");
            }
        }
        // Wall time between two frame starts: unlike GetFrameTime() it also contains the window
        // event polling, which Windows can block (window minimized, moved or resized).
        if (profiling && frameIndex_ > 121 && frameStart - lastFrameStart > 0.1) {
            ++peaks.stalls;
            peaks.stallSeconds += frameStart - lastFrameStart;
            TraceLog(LOG_WARNING, "SPIKE: frame %lld stalled %.1f ms (wall clock)", frameIndex_,
                     (frameStart - lastFrameStart) * 1000.0);
        }
        lastFrameStart = frameStart;
        if (profiling && frameIndex_ > 120 && options_.benchSeconds > 0.0f &&
            GetTime() - benchWallStart >= options_.benchSeconds) {
            quit_ = true;
        }
        if (profiling && frameIndex_ > 120) {
            // rawDt is the previous frame: the whole loop including Render, the buffer swap and any wait.
            labFrameMs.push_back(rawDt * 1000.0f);
            labUpdateMs.push_back(static_cast<float>((updateEnd - frameStart) * 1000.0));
            const EffectsSystem& fx = session_.Effects();
            peaks.particles = std::max(peaks.particles, fx.AliveParticles());
            peaks.voices = std::max(peaks.voices, audio_.ActiveVoices());
            peaks.projectiles = std::max(peaks.projectiles, static_cast<int>(session_.Combat().Projectiles().size()));
            peaks.zones = std::max(peaks.zones, static_cast<int>(session_.Combat().Zones().size()));
            peaks.decals = std::max(peaks.decals, static_cast<int>(fx.Decals().size() + fx.Shockwaves().size()));
            const double now = GetTime() - benchWallStart;
            if (now >= nextSample) {  // memory timeline, once per second
                const proc::Sample m = proc::Read();
                peaks.memPeakMB = std::max(peaks.memPeakMB, m.workingSetMB);
                peaks.privatePeakMB = std::max(peaks.privatePeakMB, m.privateMB);
                char line[128];
                std::snprintf(line, sizeof(line), "%.0f,%.1f,%.1f,%d,%d", now, m.workingSetMB, m.privateMB, fx.AliveParticles(),
                              audio_.ActiveVoices());
                if (memFile != nullptr) {
                    std::fprintf(memFile, "%s\n", line);
                    std::fflush(memFile);
                }
                nextSample += 1.0;
            }
        }
    }
    if (!labFrameMs.empty()) {
        const proc::Sample end = proc::Read();
        peaks.wallSeconds = GetTime() - benchWallStart;
        peaks.cpuSeconds = end.cpuSeconds - benchStart.cpuSeconds;
        peaks.memEndMB = end.workingSetMB;
        peaks.privateEndMB = end.privateMB;
        peaks.memPeakMB = std::max(peaks.memPeakMB, end.workingSetMB);
        WriteBenchReport(labFrameMs, labUpdateMs, peaks);
#if defined(ELYMON_PROFILER)
        if (!options_.benchOut.empty()) prof::Report(options_.benchOut + ".prof.csv", options_.benchLabel.empty() ? "run" : options_.benchLabel);
#endif
    }
    if (memFile != nullptr) std::fclose(memFile);
    SaveSettingsNow();
    // Closing the window during a run keeps the progress (the next Continue starts here).
    if (states_.Contains(GameState::Playing)) SaveGameNow(false);
    presence_.SetEnabled(false);
    return 0;
}

void Game::WriteBenchReport(std::vector<float>& frameMs, std::vector<float>& updateMs, const BenchPeaks& peaks) {
    auto mean = [](const std::vector<float>& v) {
        double total = 0.0;
        for (float x : v) total += x;
        return v.empty() ? 0.0 : total / static_cast<double>(v.size());
    };
    const double meanMs = mean(frameMs);
    const double meanUpdate = mean(updateMs);
    std::sort(frameMs.begin(), frameMs.end());
    const std::size_t n = frameMs.size();
    auto pct = [&](double q) { return frameMs[static_cast<std::size_t>(static_cast<double>(n - 1) * q)]; };
    // 1% low = average FPS of the slowest 1% of frames.
    const std::size_t worst = std::max<std::size_t>(1, n / 100);
    double worstTotal = 0.0;
    for (std::size_t i = n - worst; i < n; ++i) worstTotal += frameMs[i];
    const double low1 = 1000.0 / (worstTotal / static_cast<double>(worst));
    int over16 = 0, over33 = 0;
    for (float ms : frameMs) {
        over16 += ms > 1000.0f / 60.0f ? 1 : 0;
        over33 += ms > 1000.0f / 30.0f ? 1 : 0;
    }
    const double cpuOneCore = peaks.wallSeconds > 0.0 ? 100.0 * peaks.cpuSeconds / peaks.wallSeconds : 0.0;
    const int cores = proc::LogicalCores();

    char summary[1600];
    std::snprintf(summary, sizeof(summary),
                  "label=%s frames=%d mean_ms=%.3f avg_fps=%.1f low1_fps=%.1f p50_ms=%.2f p95_ms=%.2f p99_ms=%.2f max_ms=%.2f "
                  "frames_over_16.7ms=%d frames_over_33ms=%d update_ms=%.3f cpu_pct_one_core=%.1f cpu_pct_total=%.2f "
                  "ram_ws_start=%.1f ram_ws_end=%.1f ram_ws_peak=%.1f ram_private_start=%.1f ram_private_end=%.1f "
                  "ram_private_peak=%.1f peak_particles=%d peak_voices=%d peak_projectiles=%d peak_zones=%d "
                  "peak_decals_waves=%d particles_overwritten=%lld stalls_over_100ms=%d stall_seconds=%.1f startup_ms=%.0f textures_mb=%.1f uncapped=%d quality=%d",
                  options_.benchLabel.empty() ? "-" : options_.benchLabel.c_str(), static_cast<int>(n), meanMs, 1000.0 / meanMs,
                  low1, pct(0.5), pct(0.95), pct(0.99), frameMs.back(), over16, over33, meanUpdate, cpuOneCore,
                  cpuOneCore / std::max(1, cores), peaks.memStartMB, peaks.memEndMB, peaks.memPeakMB, peaks.privateStartMB,
                  peaks.privateEndMB, peaks.privatePeakMB, peaks.particles, peaks.voices, peaks.projectiles, peaks.zones,
                  peaks.decals, session_.Effects().OverwrittenAlive(), peaks.stalls, peaks.stallSeconds, startupMs_, assets_.TextureBytes() / (1024.0 * 1024.0), (options_.benchUncapped || settings_.unlockFps) ? 1 : 0,
                  labActive_ && options_.labQuality >= 0 ? options_.labQuality : static_cast<int>(settings_.vfxQuality));
    TraceLog(LOG_INFO, "LAB PROFILE: %s", summary);
    if (options_.benchOut.empty()) return;
    if (FILE* f = std::fopen(options_.benchOut.c_str(), "a")) {
        std::fprintf(f, "%s\n", summary);
        std::fclose(f);
    }
}

void Game::HandleGlobalInput() {
    if (input_.IsPressed(Action::ToggleFullscreen)) window_.ToggleFullscreen();
    if (input_.IsPressed(Action::ToggleDebug)) settings_.showDebug = !settings_.showDebug;
}

void Game::HandleDevTools() {
#if defined(ELYMON_DEV_TOOLS)
    // Testing shortcuts, only compiled in with -DELYMON_DEV_TOOLS=ON.
    if (IsKeyPressed(KEY_F6)) session_.DevGrantResources(100);
    if (IsKeyPressed(KEY_F7)) session_.DevAddLevels(1, world_);
    if (IsKeyPressed(KEY_F8)) session_.DevAddLevels(10, world_);
    if (IsKeyPressed(KEY_F9)) session_.DevAddPetLevels(1);
    if (IsKeyPressed(KEY_F10)) session_.DevAddPetLevels(5);
    // Phase 4A biome rotation: F1 shift now, F2 reset the timer, F4 pause / resume it, F5 jump to the next layout.
    if (IsKeyPressed(KEY_F1)) session_.DevForceShift(world_);
    if (IsKeyPressed(KEY_F2)) session_.DevResetRotationTimer();
    if (IsKeyPressed(KEY_F4)) session_.DevToggleRotationPause();
    if (IsKeyPressed(KEY_F5)) session_.DevJumpRotation(world_, session_.RotationIndex() + 1);
#endif
}

void Game::Update(float dt) {
    SetStaffIconElement(session_.StaffElement());
    if (galleryActive_) {
        if (gallery_.Update(dt, input_) == GalleryScene::Action::Exit) {
            galleryActive_ = false;
            states_.Reset(GameState::MainMenu);
            mainMenu_.ResetIntro();
            fade_ = 1.0f;
        }
        return;
    }
    // Pet Test screenshots: --open-collection --swap-pet id N presses Equip Pet in the open collection at frame N.
    if ((labActive_ || AnyPetTest()) && options_.swapAtFrame > 0 && frameIndex_ == options_.swapAtFrame && states_.Current() == GameState::Collection) {
        pending_ = Command::EquipPet;
    }
    auto closeByKey = [this] {
        states_.Pop();
        uiCue_ = ui::Sound::Back;
    };
    switch (states_.Current()) {
        case GameState::Playing:
            if (!options_.celestialTest.empty() && !inventoryOpen_ && !shopOpen_ && IsKeyPressed(KEY_N)) {
                const CelestialSpec s = ParseCelestialTest();
                if (s.biome >= 0) session_.DevCelestialTest(static_cast<Biome>(s.biome), s.tier, s.level, false, world_);
            }
            if (options_.staffTest && !inventoryOpen_ && !shopOpen_ && IsKeyPressed(KEY_N)) session_.DevStaffTargets();
            if (!options_.celestialTest.empty() && !inventoryOpen_ && !shopOpen_ && IsKeyPressed(KEY_K)) {
                testArmor_ = (testArmor_ + 1) % (kArmorSetCount + 1);
                WearTestArmor(true);
            }
            if (!options_.spawnBoss.empty() && !inventoryOpen_ && !shopOpen_ && IsKeyPressed(KEY_K)) session_.DevSwapHotbar();
            if (!labActive_ && input_.IsPressed(Action::Build)) {
                buildMode_ = buildMode_ == BuildMode::Closed ? BuildMode::Menu : BuildMode::Closed;
                uiCue_ = buildMode_ == BuildMode::Closed ? ui::Sound::Back : ui::Sound::Click;
                inventoryOpen_ = false;
                shopOpen_ = false;  // one panel at a time: a click must never reach both
                session_.CancelAim();
            } else if (!labActive_ && !inventoryOpen_ && !shopOpen_ && buildMode_ == BuildMode::Closed &&
                       (input_.IsPressed(Action::PetSkill2) || input_.IsPressed(Action::Interact)) && session_.NearbyNpc() >= 0) {
                OpenDialogue(session_.NearbyNpc());  // E (or G) next to an NPC talks; the pet's E waits
                break;
            } else if (!labActive_ && !inventoryOpen_ && !shopOpen_ && buildMode_ == BuildMode::Closed && input_.IsPressed(Action::Journal)) {
                session_.CancelAim();
                journal_.Reset();
                panelOpenedThisFrame_ = true;
                states_.Push(GameState::Journal);
                uiCue_ = ui::Sound::Click;
                break;
            } else if (!labActive_ && !inventoryOpen_ && !shopOpen_ && buildMode_ == BuildMode::Closed && input_.IsPressed(Action::Bestiary)) {
                OpenBestiary();
                panelOpenedThisFrame_ = true;
                uiCue_ = ui::Sound::Click;
                break;
            } else if (!labActive_ && !inventoryOpen_ && input_.IsPressed(Action::Interact)) {
                if (buildMode_ == BuildMode::Chest) {
                    buildMode_ = BuildMode::Closed;
                    uiCue_ = ui::Sound::Back;
                } else if (buildMode_ == BuildMode::Closed && (chestId_ = session_.NearbyChest(world_)) >= 0) {
                    buildMode_ = BuildMode::Chest;
                    chestScroll_ = {};
                    shopOpen_ = false;
                    uiCue_ = ui::Sound::Click;
                    session_.CancelAim();
                } else if (buildMode_ == BuildMode::Closed && session_.NearbyShrine(world_) >= 0) {
                    session_.OfferSummonItem(world_);  // Phase 4G
                } else if (buildMode_ == BuildMode::Closed && session_.PetWithinMeatReach()) {
                    session_.FeedPetMeat();  // owner 2026-12-09: G next to the pet feeds it Meat
                }
            }
            if (buildMode_ != BuildMode::Closed) {
                const bool cancel = input_.IsPressed(Action::Pause) || input_.IsPressed(Action::CommandPet);
                HandleDevTools();
                UpdateGameplay(dt);
                if (cancel) {
                    buildMode_ = BuildMode::Closed;
                    uiCue_ = ui::Sound::Back;
                }
                break;
            }
            if (input_.IsPressed(Action::Pause) && shopOpen_) {
                shopOpen_ = false;  // Esc closes the Shop first; the next Esc pauses
                uiCue_ = ui::Sound::Back;
                HandleDevTools();
                UpdateGameplay(dt);
                break;
            }
            if (input_.IsPressed(Action::Statistics) && !labActive_) {  // Tab: inventory (Phase 4C-1)
                inventoryOpen_ = !inventoryOpen_;
                shopOpen_ = false;
                if (inventoryOpen_) inventoryScreen_.Reset();
                session_.CancelAim();
            }
            if (input_.IsPressed(Action::Pause) && inventoryOpen_) {
                inventoryOpen_ = false;  // Esc closes the inventory first
                HandleDevTools();
                UpdateGameplay(dt);
                break;
            }
            if (input_.IsPressed(Action::Pause) && session_.IsAiming()) {
                session_.CancelAim();  // ESC cancels a skill indicator first
                break;
            }
            if (input_.IsPressed(Action::Pause)) {
                session_.CancelAim();
                pauseMenu_.Reset();
                states_.Push(GameState::Paused);
                uiCue_ = ui::Sound::Click;
                break;
            }
            if (input_.IsPressed(Action::Crafting)) {
                session_.CancelAim();
                craftingMenu_.Reset();
                states_.Push(GameState::Crafting);
                uiCue_ = ui::Sound::Click;
                break;
            }
            if (input_.IsPressed(Action::PetCollection)) {  // VFX Lab too: the Pet Test swaps pets here
                session_.CancelAim();
                petCollection_.Reset(session_, labActive_ || AnyPetTest());  // the test runs: every form
                states_.Push(GameState::Collection);
                uiCue_ = ui::Sound::Click;
                break;
            }
            if (input_.IsPressed(Action::WorldMap) && !labActive_) {  // Phase 4A-2 (VFX Lab keeps M = mute)
                session_.CancelAim();
                minimap_.ResetWorldMap();
                states_.Push(GameState::WorldMap);
                uiCue_ = ui::Sound::Click;
                break;
            }
            HandleDevTools();
            UpdateVfxLab();
            // VFX Lab: pause and slow motion apply to the whole simulation (gameplay + effects).
            UpdateGameplay(labActive_ ? (labPaused_ ? 0.0f : dt * kLabSpeeds[labSpeed_]) : dt);
            break;
        case GameState::Paused:
            if (input_.IsPressed(Action::Pause)) closeByKey();
            break;
        case GameState::Settings:
            if (input_.IsPressed(Action::MenuBack) && !settingsMenu_.OnSubPage()) {  // Esc there goes back a page
                SaveSettingsNow();  // like the Back button
                closeByKey();
            }
            break;
        case GameState::Crafting:
            if (input_.IsPressed(Action::MenuBack) || input_.IsPressed(Action::Crafting)) closeByKey();
            break;
        case GameState::Collection:
            if (input_.IsPressed(Action::MenuBack) || input_.IsPressed(Action::PetCollection)) closeByKey();
            break;
        case GameState::WorldMap: {
            // 2026-12-22: the world keeps running under the map (only walking reaches the player, see UpdateGameplay).
            const bool close = input_.IsPressed(Action::MenuBack) || input_.IsPressed(Action::WorldMap);
            UpdateGameplay(dt);
            if (close && states_.Current() == GameState::WorldMap) closeByKey();
            break;
        }
        case GameState::Dialogue:
        case GameState::Journal:
        case GameState::Bestiary:
            break;  // their panels read the keys (Esc closes; J closes the Journal, L the Bestiary)
        case GameState::Dead:
            break;  // only the Death Screen's buttons
        case GameState::MainMenu:
        case GameState::StarterSelect:
            break;
    }

    // Auto-save on world time (Pause, menus and the Death Screen stop it).
    if (WorldRunning() && !labActive_ && SavingAllowed()) {
        autosaveTimer_ += dt;
        if (autosaveTimer_ >= (options_.autosaveSeconds > 0.0f ? options_.autosaveSeconds : kAutosaveSeconds)) {
            autosaveTimer_ = 0.0f;
            saves_.WriteLater(session_.CaptureSave(world_));  // no other save waits like this: they all finish before the game goes on
        }
    }
    if (const auto done = saves_.TakeLaterResult(); done.has_value()) ReportSave(*done, false);
    if (!states_.Contains(GameState::Playing)) UpdateMenuCamera(dt);
    if (states_.Current() == GameState::Playing) hintTimer_ = std::max(0.0f, hintTimer_ - dt);
    fade_ = std::max(0.0f, fade_ - dt * 2.5f);
}

void Game::UpdateGameplay(float dt) {
    const ui::Context ctx = MakeUIContext(dt);
    const Vector2 mouse = input_.MouseScreen();
    const bool onMap = states_.Current() == GameState::WorldMap;  // the World Map is open over the running world
    if (!labActive_ && !onMap) UpdateMinimapInput(ctx, mouse, dt);
    // The open Shop takes every click (it is a modal panel over a running world); the HUD Shop button and the minimap too.
    const bool overHud = HUD::IsOverHud(ctx, mouse, session_.HasPet()) || shopOpen_ ||
                         (!labActive_ && (CheckCollisionPointRec(mouse, ShopButtonRect(ctx)) || CheckCollisionPointRec(mouse, BestiaryButtonRect(ctx)) || OverMinimap(ctx, mouse))) ||
                         OverInventory(ctx) || (inventoryOpen_ && inventoryScreen_.Dragging());
    const bool underShop = OverShop(ctx, mouse);
    const int hoveredSlot = underShop ? -1 : HUD::HotbarSlotAt(ctx, mouse);
    const bool leftPressed = input_.IsPressed(Action::UseTool);

    GameSession::FrameInput frame;
    frame.move = input_.MoveVector();
    if (options_.walkDir.x != 0.0f || options_.walkDir.y != 0.0f) frame.move = options_.walkDir;
    if (options_.benchWalk) {  // benchmark: walk a slow loop through the forest, the pet follows
        const float a = time_ * 0.35f;
        frame.move = {std::cos(a), std::sin(a)};
    }
    frame.aimWorld = camera_.ScreenToWorld(mouse);
    frame.useHeld = input_.IsDown(Action::UseTool) && !overHud;  // clicks on the HUD never swing
    frame.usePressed = leftPressed && !overHud;
    if (options_.holdUseFrom >= 0 && frameIndex_ >= options_.holdUseFrom && frameIndex_ < options_.holdUseTo) {
        frame.useHeld = true;
        frame.usePressed = frameIndex_ == options_.holdUseFrom;
        if (options_.tapEvery > 0) {
            frame.usePressed = (frameIndex_ - options_.holdUseFrom) % options_.tapEvery == 0;
            frame.useHeld = frame.usePressed;
        }
        const Vector2 p = session_.GetPlayer().Position();
        frame.aimWorld = {p.x + 450.0f, p.y - 40.0f};
    } else if (options_.holdUseFrom >= 0 && frameIndex_ >= options_.holdUseTo && frameIndex_ < options_.holdUseTo + 120) {
        const Vector2 p = session_.GetPlayer().Position();
        frame.aimWorld = {p.x + 450.0f, p.y - 40.0f};
    }

    const Action itemKeys[HUD::kHotbarSlots] = {Action::SelectSword,     Action::SelectAxe,   Action::SelectPickaxe,
                                                Action::SelectBareHands, Action::SelectApple, Action::SelectFeeder,
                                                Action::SelectSlot7,     Action::SelectSlot8, Action::SelectSlot9};
    for (int i = 0; i < HUD::kHotbarSlots; ++i) {
        if (input_.IsPressed(itemKeys[i])) frame.selectItem = i;  // hotbar slot (keys 1-9)
    }
    if (buildMode_ == BuildMode::Closed && hoveredSlot >= 0 && leftPressed && !onMap) frame.selectItem = hoveredSlot;

    // "+" buttons on the skill bar spend a Skill Point (same as Ctrl+key).
    if (leftPressed && buildMode_ == BuildMode::Closed && !onMap && !underShop) {
        const int plus = HUD::SkillPlusAt(ctx, mouse, session_);
        if (plus >= 0) session_.UpgradeSkill(static_cast<SkillSlot>(plus));
    }

    frame.commandPressed = input_.IsPressed(Action::CommandPet) && !overHud;
    frame.commandHeld = input_.IsDown(Action::CommandPet) && !overHud;
    frame.recallPressed = input_.IsPressed(Action::RecallPet);
    frame.sprint = input_.IsDown(Action::Sprint) || options_.sprint;
    frame.allowTaming = !labActive_ && !inventoryOpen_ && buildMode_ == BuildMode::Closed;
    const Action skillKeys[kSkillSlotCount] = {Action::PetSkill1, Action::PetSkill2, Action::PetSkill3, Action::PetUltimate};
    for (int i = 0; i < kSkillSlotCount; ++i) {
        frame.skillPressed[static_cast<std::size_t>(i)] = input_.IsPressed(skillKeys[i]);
        frame.skillReleased[static_cast<std::size_t>(i)] = input_.IsReleased(skillKeys[i]);
    }
    frame.ctrlDown = input_.CtrlDown();
    // Saddle: the Ride key (Left Ctrl) tapped on its own (Ctrl+Q/E/F/R rank skills up, so any other key or click disarms it).
    if (input_.IsPressed(Action::Mount)) mountTapArmed_ = true;
    if (input_.IsDown(Action::Mount) && (GetKeyPressed() != 0 || leftPressed || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))) {
        mountTapArmed_ = input_.IsPressed(Action::Mount);
    }
    if (input_.IsReleased(Action::Mount)) {
        frame.mountToggle = mountTapArmed_;
        mountTapArmed_ = false;
    }
    if (frameIndex_ == options_.mountAtFrame) session_.DevMount();
    frame.castMode = settings_.castWithIndicator ? CastMode::Indicator : CastMode::Instant;

    if (onMap) {  // clicks and keys belong to the map; the player can still walk
        const Vector2 move = frame.move;
        const bool sprint = frame.sprint;
        frame = {};
        frame.cancelBowDraw = true;
        frame.aimWorld = camera_.ScreenToWorld(mouse);
        frame.move = move;
        frame.sprint = sprint;
    } else if (buildMode_ != BuildMode::Closed) {
        const Vector2 move = frame.move;
        frame = {};
        frame.cancelBowDraw = true;
        frame.aimWorld = camera_.ScreenToWorld(mouse);
        if (buildMode_ == BuildMode::Place || buildMode_ == BuildMode::Remove) frame.move = move;
        if (leftPressed && !overHud) {
            if (buildMode_ == BuildMode::Place) session_.PlaceBuilding(world_, buildKind_, BuildPoint());
            if (buildMode_ == BuildMode::Remove) {
                for (const auto& b : world_.Buildings()) {
                    if (!CheckCollisionPointRec(frame.aimWorld, BuildingSelectionRect(b, world_.BuildingSpecOf(b.kind)))) continue;
                    session_.RemoveBuilding(world_, b.id);
                    break;
                }
            }
        }
    }
    if (options_.logSfx) session_.DevTapSfx(&sfxLog_);
    session_.Update(dt, frame, world_);
    for (const std::string& name : sfxLog_) {
        TraceLog(LOG_INFO, "SFX: frame %lld %s%s", frameIndex_, name.c_str(), audio_.Has(name) ? "" : " (no such sound)");
    }
    sfxLog_.clear();
    if (options_.noCooldown) session_.DevClearCooldowns();  // --no-cooldown (skill testing)
    if (buildMode_ == BuildMode::Chest && session_.NearbyChest(world_) != chestId_) buildMode_ = BuildMode::Closed;
    // --rotate-at-frame N: start a biome shift at that frame (screenshots of the transition).
    if (options_.rotateAtFrame >= 0 && frameIndex_ == options_.rotateAtFrame) session_.DevForceShift(world_);
    if (options_.bossHitFrame >= 0 && frameIndex_ == options_.bossHitFrame) {
        const bool nodes = options_.bossHitDamage < 0.0f;
        session_.DevDamageBoss(options_.spawnBoss, nodes ? 1.0e5f : options_.bossHitDamage, nodes);
    }
    if (options_.dieAtFrame >= 0 && frameIndex_ == options_.dieAtFrame) session_.DevKillPlayer(true);
    if (!options_.event.empty() && frameIndex_ == 30) {
        const std::string kind = options_.event.substr(0, options_.event.find(':'));
        for (int i = 0; i < kWorldEventCount; ++i) {
            const auto k = static_cast<WorldEventKind>(i);
            if (session_.Events().Def(k).id == kind) session_.DevStartEvent(k, options_.event != kind, options_.eventNear, world_);
        }
    }
    if (frameIndex_ == 90 && states_.Current() == GameState::Playing) {  // NPC screenshots: once the camera is there
        if (options_.npcDialogue >= 0 && session_.NearbyNpc() >= 0) OpenDialogue(session_.NearbyNpc(), options_.npcDialogue);
        else if (options_.openJournal) states_.Push(GameState::Journal);
        else if (options_.openBestiary >= 0) {
            OpenBestiary(options_.openBestiary);
            bestiary_.Search(options_.bestiarySearch);
        }
    }
    if (options_.feedMeatAt >= 0 && session_.HasPet()) {  // dev: --feed-meat-at N
        Pet& pet = session_.ActivePet();
        const Player& player = session_.GetPlayer();
        if (frameIndex_ == options_.feedMeatAt) {
            pet.position = Add(player.Position(), {player.Radius() + pet.Radius() + 50.0f, 0.0f});
            pet.TakeDamage(pet.MaxHp() * 0.5f);
            session_.GetPlayer().Items().Add(ItemId::Meat, 3);
        } else if (frameIndex_ == options_.feedMeatAt + 40) {
            session_.FeedPetMeat();
        }
    }
    if (options_.saveAtFrame >= 0 && frameIndex_ == options_.saveAtFrame) SaveGameNow(true);
    if (options_.swapAtFrame > 0 && frameIndex_ == options_.swapAtFrame) {
        if (labActive_) {  // Pet Test: same path as Equip in the collection
            if (states_.Current() == GameState::Collection) states_.Pop();
            SetUpVfxLab(options_.swapPet);
        } else if (AnyPetTest()) {
            if (states_.Current() == GameState::Collection) states_.Pop();
            session_.DevSwapPet(options_.swapPet, world_);
        } else {
            session_.EquipPet(options_.swapPet, world_);
        }
    }
    if (session_.PlayerDead() && WorldRunning()) {
        // Phase 4B: the world stops under the Death Screen (simulation and world sounds).
        if (states_.Current() == GameState::WorldMap) states_.Pop();
        session_.CancelAim();
        buildMode_ = BuildMode::Closed;
        shopOpen_ = false;
        deathScreen_.Reset();
        states_.Push(GameState::Dead);
        SoundParams p;
        p.priority = SoundPriority::Ui;
        p.volume = 0.9f;
        p.pitchJitter = 0.0f;
        audio_.Play("player/death", p);  // once: this block runs only on the frame the run turns to the Death Screen
        // Saved right after the death penalty: quitting now and loading never brings the lost items back.
        SaveGameNow(false);
    }
    // Phase 4G: the view pulls back and leans towards a boss so its whole body and telegraphs stay visible.
    Vector2 focus = session_.GetPlayer().Position();
    float zoom = 1.0f;
    if (const Boss* boss = session_.Bosses().ActiveBoss()) {
        const BossDef* def = session_.Bosses().DefOf(*boss);
        const Unit* body = session_.Units().Get(boss->unit);
        if (def != nullptr && body != nullptr && Distance(body->position, focus) < 1400.0f) {
            zoom = def->tier == BossTier::Main ? 0.74f : 0.86f;
            Vector2 lean = Scale(Sub(body->position, focus), 0.32f);
            const float length = Length(lean);
            if (length > 210.0f) lean = Scale(lean, 210.0f / length);
            focus = Add(focus, lean);
        }
    }
    camera_.SetZoomScale(zoom);
    camera_.Update(dt, focus, world_.Bounds(), GetScreenWidth(), GetScreenHeight());
}

void Game::SyncMinimap() {
    // Phase 4A rotation: the next layout's map picture is baked on a worker thread as soon as the
    // session has prepared that layout; it is uploaded when the shift ends.
    if (session_.PreparedEcology() != nullptr && !mapJob_.valid() && mapJobIndex_ != session_.RotationIndex() + 1) {
        mapJobIndex_ = session_.RotationIndex() + 1;
        mapJob_ = std::async(std::launch::async, [terrain = &world_.GetTerrain(), bounds = world_.Bounds(), cfg = config_.world.terrain,
                                                  assignment = session_.PendingAssignment(),
                                                  trees = Minimap::TreesOf(*session_.PreparedEcology())]() {
            return Minimap::Bake(*terrain, bounds, cfg, assignment, trees);
        });
    }
    minimap_.Pump();
    if (world_.ShiftRevision() == mapRevision_) return;
    mapRevision_ = world_.ShiftRevision();
    if (mapJob_.valid() && mapJobIndex_ == session_.RotationIndex()) {
        minimap_.UploadQueued(mapJob_.get());
    } else {
        if (mapJob_.valid()) mapJob_.wait();
        mapJob_ = {};
        minimap_.Upload(Minimap::Bake(world_.GetTerrain(), world_.Bounds(), config_.world.terrain, world_.GetTerrain().Assignment(),
                                      Minimap::TreesOf(world_.Props())));
    }
    mapJob_ = {};
    mapJobIndex_ = -1;
}

void Game::UpdateMenuCamera(float dt) {
    // Slow drift across the forest behind the main menu.
    const float t = time_ * config_.camera.menuDriftSpeed;
    const Vector2 c = world_.SpawnPoint();
    // Phase 4A: the loop stays inside the Verdant Forest (the map is much larger than the forest).
    const float r = config_.world.terrain.verdantRadius;
    const Vector2 focus{c.x + std::cos(t) * r * 0.42f, c.y + std::sin(t * 0.73f) * r * 0.34f};
    menuCamera_.Update(dt * 0.5f, focus, world_.Bounds(), GetScreenWidth(), GetScreenHeight());
}

ui::Context Game::MakeUIContext(float dt) const {
    ui::Context ctx;
    ctx.font = &assets_.GetFont(FontRole::UI);
    ctx.titleFont = &assets_.GetFont(FontRole::Title);
    ctx.scale = window_.LayoutScale() * (options_.uiScale > 0.0f ? options_.uiScale : settings_.uiScale);
    ctx.dt = dt;
    ctx.time = time_;
    ctx.screenWidth = GetScreenWidth();
    ctx.screenHeight = GetScreenHeight();
    ctx.mouse = input_.MouseScreen();
    if (options_.uiMouseX >= 0.0f) ctx.mouse = {options_.uiMouseX, options_.uiMouseY};  // --ui-mouse (screenshots)
    ctx.mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    ctx.mouseDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    if (options_.uiMouseX >= 0.0f && frameIndex_ >= options_.holdUseFrom && frameIndex_ < options_.holdUseTo) {  // dev: a real UI click
        const long long n = frameIndex_ - options_.holdUseFrom;
        ctx.mousePressed = options_.tapEvery > 0 ? n % options_.tapEvery == 0 : n == 0;
        ctx.mouseDown = options_.tapEvery <= 0 || ctx.mousePressed;
    }
    return ctx;
}

RenderScene Game::MakeScene(bool inSession) const {
    RenderScene scene;
    scene.resources = &session_.Resources();
    scene.font = &assets_.GetFont(FontRole::UI);
    if (inSession) {
        scene.player = &session_.GetPlayer();
        scene.effects = &session_.Effects();
        scene.session = &session_;
        scene.item = session_.Equipment().SelectedItem();
        scene.toolTier = session_.CurrentTier();
    }
    return scene;
}

GraphicsOptions Game::Graphics() const {
    GraphicsOptions o = settings_.graphics;
    if (options_.graphicsQuality >= 0) o.quality = static_cast<VfxQuality>(options_.graphicsQuality);
    if (!options_.graphicsOff.empty()) {
        auto off = [&](const char* name, bool& value) {
            if (options_.graphicsOff == "all" || options_.graphicsOff.find(name) != std::string::npos) value = false;
        };
        off("lighting", o.lighting);
        off("bloom", o.bloom);
        off("shadows", o.shadows);
        off("fog", o.fog);
        off("weather", o.weather);
        off("particles", o.particles);
        off("post", o.post);
        off("day", o.dayNight);
    }
    return o;
}

void Game::Render(float dt) {
    ui::Context ctx = MakeUIContext(dt);
    if (galleryActive_) {
        BeginDrawing();
        gallery_.Draw(ctx, worldRenderer_, time_, dt);
        cursor_.Draw(ctx, options_.uiMouseX >= 0.0f);
        CaptureScreenshotIfRequested();
        EndDrawing();
        return;
    }
    const bool inSession = states_.Contains(GameState::Playing);

    BeginDrawing();
    worldAa_.Begin(options_.antiAliasing >= 0 ? static_cast<AntiAliasing>(options_.antiAliasing) : settings_.antiAliasing);
    ClearBackground(config_.world.greenForest.outsideColor);

    const RenderScene scene = MakeScene(inSession);
    const CameraController& view = inSession ? camera_ : menuCamera_;
    static const EnvironmentState kFairDay;  // the main menu
    const GraphicsOptions gfx = Graphics();
    const bool lit = worldPost_.Ready() && (gfx.lighting || gfx.fog || gfx.post || (inSession && (gfx.dayNight || gfx.weather)));
    worldRenderer_.SetEnvironment(inSession ? environment_.State() : kFairDay, gfx, lit);
    worldRenderer_.Render(world_, view, scene, time_, dt);
    ELYMON_PROF_DRAW(Resolve);
    worldAa_.End();  // texts and the UI below are drawn straight to the screen, never through FXAA
    if (lit) {
        PostFrame post;
        {
            ELYMON_PROF_CPU(LightList);
            post = worldRenderer_.MakePostFrame(world_, view, scene, time_);
        }
        worldPost_.Apply(post);
    }
    ELYMON_PROF_DRAW(Overlays);
    worldRenderer_.RenderOverlays(world_, view, scene, time_, inSession && settings_.showDebug);
    ELYMON_PROF_DRAW(Ui);

    if (inSession) {
        HudInfo info;
        info.fps = GetFPS();
        info.frameMs = lastFrameMs_;
        info.showFps = settings_.showFps;
        info.debug = settings_.showDebug;
        info.showStats = states_.Current() == GameState::Playing && inventoryOpen_ &&
                         inventoryScreen_.CurrentTab() == InventoryScreen::Tab::Statistics;
        info.biome = world_.BiomeAt(session_.GetPlayer().Position());
        info.hintAlpha = Clamp(hintTimer_, 0.0f, 1.0f);
        info.propsDrawn = worldRenderer_.Stats().drawn;
        info.propsTotal = static_cast<int>(world_.Props().size());
        info.collisionTests = session_.LastCollision().tested;
        info.particles = session_.Effects().AliveParticles();
        info.depletedNodes = session_.Resources().DepletedCount();
        info.cameraZoom = camera_.Camera().zoom;
        info.rotationEnabled = session_.RotationEnabled();
        if (info.debug) {
            static const char* kPhase[3] = {"calm", "warning", "shifting"};
            static const char* kShort[6] = {"Verdant", "Tundra", "Shadow", "Dunes", "Coast", "Inferno"};
            static const char* kRegion[6] = {"centre", "N", "W", "E", "SE", "SW"};
            const BiomeAssignment& a = world_.GetTerrain().Assignment();
            info.rotationDebug[0] = TextFormat("Biome layout #%d  %s  %.0f s%s", session_.RotationIndex(),
                                               kPhase[static_cast<int>(session_.RotationPhase())], session_.SecondsToShift(),
                                               session_.RotationPaused() ? "  (paused)" : "");
            info.rotationDebug[1] = TextFormat("%s:%s %s:%s %s:%s", kRegion[0], kShort[static_cast<int>(a[0])], kRegion[1],
                                               kShort[static_cast<int>(a[1])], kRegion[2], kShort[static_cast<int>(a[2])]);
            info.rotationDebug[2] = TextFormat("%s:%s %s:%s %s:%s   pending %s", kRegion[3], kShort[static_cast<int>(a[3])], kRegion[4],
                                               kShort[static_cast<int>(a[4])], kRegion[5], kShort[static_cast<int>(a[5])],
                                               world_.Settled() ? "0" : "yes");
        }
        const Vector2 realMouse = ctx.mouse;
        const bool buildPanel = buildMode_ == BuildMode::Menu || buildMode_ == BuildMode::Chest;
        if (buildPanel || OverShop(ctx, realMouse)) ctx.mouse = {-10000.0f, -10000.0f};  // the HUD below a panel neither lights up nor takes the click
        const Vector2 panelMouse = ctx.mouse;
        if (OverInventory(ctx)) ctx.mouse = {-10000.0f, -10000.0f};  // drawn over the HUD, the minimap and the buttons
        // The Pet Collection covers the whole screen and shows the pet details itself.
        if (states_.Current() != GameState::Collection) {
            ELYMON_PROF_CPU(Hud);
            hud_.Draw(ctx, session_, info);
        }
        if (!labActive_ && states_.Current() == GameState::Playing) DrawWaypointGuide(ctx);  // under the panels
        if (!labActive_ && states_.Current() != GameState::Collection) {
            ELYMON_PROF_CPU(Minimap);
            SyncMinimap();
            Minimap::Markers m = MapMarkers();
            Minimap::AddBosses(m, world_, session_);
            minimap_.Draw(ctx, MinimapRect(ctx), m, kMinimapSpan);
            if (states_.Current() == GameState::Playing && !shopOpen_ && OverMinimap(ctx, ctx.mouse)) {
                ctx.tooltip = "Scroll: zoom   Left click: set a waypoint   Right click: clear it";
            }
            if (states_.Current() == GameState::Playing) {
                DrawHudButtons(ctx);
                const Rectangle mm = MinimapRect(ctx);
                ELYMON_PROF_CPU(QuestTracker);
                DrawQuestTracker(ctx, session_, {static_cast<float>(ctx.screenWidth) - ctx.S(18.0f), mm.y + mm.height + ctx.S(34.0f)});
            }
        }
        ctx.mouse = panelMouse;
        if (info.showStats) hud_.DrawStats(ctx, session_);
        if (inventoryOpen_ && states_.Current() == GameState::Playing) {
            const InventoryScreen::Request r = inventoryScreen_.Draw(ctx, input_, session_);
            ctx.sound = ui::Sound::None;  // the inventory has no UI sounds, its Sort button included
            switch (r.kind) {
                case InventoryScreen::Request::Kind::Move: session_.InventoryMove(r.from, r.to); break;
                case InventoryScreen::Request::Kind::QuickMove: session_.InventoryQuickMove(r.from); break;
                case InventoryScreen::Request::Kind::Split: session_.InventorySplit(r.from); break;
                case InventoryScreen::Request::Kind::Sort: session_.InventorySort(); break;
                case InventoryScreen::Request::Kind::Drop: session_.InventoryDrop(r.from); break;
                case InventoryScreen::Request::Kind::Close: inventoryOpen_ = false; break;
                case InventoryScreen::Request::Kind::Equip: session_.EquipFromSlot(r.from); break;
                case InventoryScreen::Request::Kind::Unequip: session_.UnequipGear(r.to == 1, r.from); break;
                case InventoryScreen::Request::Kind::None: break;
            }
        }
        ctx.mouse = realMouse;
        if (shopOpen_ && states_.Current() == GameState::Playing) {
            ui::DimScreen(ctx, 0.22f);  // light: the world keeps running behind the Shop
            pendingOffer_ = shopMenu_.Draw(ctx, session_.GetPlayer().Items(), shopOffers_, assets_, &session_);
            if (pendingOffer_ == ShopMenu::kBack) {
                shopOpen_ = false;
                ctx.sound = ui::Sound::Back;
            }
            if (pendingOffer_ == ShopMenu::kBuyPet) pending_ = Command::BuyPet;
            if (pendingOffer_ >= 0) pending_ = Command::TradeLot;
        }
        if (labActive_ && states_.Current() != GameState::Collection) DrawVfxLabOverlay(ctx);
        else if (states_.Current() == GameState::Playing) DrawBuildingUI(ctx);
    }

    switch (states_.Current()) {
        case GameState::MainMenu: {
            const MainMenu::Action action = mainMenu_.Draw(ctx, input_, SavingAllowed() && saves_.HasSave());
            if (action == MainMenu::Action::NewGame) pending_ = Command::NewGame;
            if (action == MainMenu::Action::Continue) pending_ = Command::Continue;
            if (action == MainMenu::Action::Settings) pending_ = Command::OpenSettings;
            if (action == MainMenu::Action::Exit) pending_ = Command::Quit;
            break;
        }
        case GameState::StarterSelect: {
            const StarterSelect::Action action = starterSelect_.Draw(ctx, input_);
            if (action == StarterSelect::Action::Confirm) pending_ = Command::StartRun;
            if (action == StarterSelect::Action::Back) pending_ = Command::CloseOverlay;
            if (options_.pickAt >= 0 && frameIndex_ >= options_.pickAt && pending_ == Command::None) pending_ = Command::StartRun;
            break;
        }
        case GameState::Paused: {
            const PauseMenu::Action action = pauseMenu_.Draw(ctx, input_, SavingAllowed());
            if (action == PauseMenu::Action::Resume) pending_ = Command::CloseOverlay;
            if (action == PauseMenu::Action::Crafting) pending_ = Command::OpenCrafting;
            if (action == PauseMenu::Action::Settings) pending_ = Command::OpenSettings;
            if (action == PauseMenu::Action::Save) pending_ = Command::SaveGame;
            if (action == PauseMenu::Action::SaveAndMenu) pending_ = SavingAllowed() ? Command::SaveAndMenu : Command::ToMainMenu;
            break;
        }
        case GameState::Settings: {
            if (!inSession) ui::DimScreen(ctx, 0.35f);
            const bool wasUnlocked = settings_.unlockFps;
            const bool wasPresence = settings_.discordPresence;
            const SettingsMenu::Action action = settingsMenu_.Draw(ctx, input_, settings_, window_.IsFullscreen(), worldAa_.MsaaAvailable());
            if (wasUnlocked != settings_.unlockFps) {
                ApplyFrameLimit();
                SaveSettingsNow();
            }
            if (wasPresence != settings_.discordPresence) SaveSettingsNow();
            if (action == SettingsMenu::Action::KeysChanged) {
                settings_.keyBinds = input_.ExportOverrides();
                SaveSettingsNow();
            }
            if (action == SettingsMenu::Action::Back) pending_ = Command::CloseOverlay;
            if (action == SettingsMenu::Action::ToggleFullscreen) pending_ = Command::ToggleFullscreen;
            break;
        }
        case GameState::Crafting: {
            const CraftingMenu::Result result = craftingMenu_.Draw(ctx, input_, session_);
            if (result.kind == CraftingMenu::Result::Kind::Close) pending_ = Command::CloseOverlay;
            if (result.kind == CraftingMenu::Result::Kind::Craft) {
                pending_ = Command::Craft;
                pendingTool_ = result.tool;
                pendingItem_ = result.item;
            }
            break;
        }
        case GameState::Collection: {
            const PetCollectionScreen::Action action = petCollection_.Draw(ctx, input_, session_);
            if (action == PetCollectionScreen::Action::Close) pending_ = Command::CloseOverlay;
            if (action == PetCollectionScreen::Action::Equip) pending_ = Command::EquipPet;
            if (action == PetCollectionScreen::Action::Unlock) pending_ = Command::UnlockMythical;
            break;
        }
        case GameState::WorldMap: {
            Minimap::Markers m = MapMarkers();
            Minimap::AddBosses(m, world_, session_);
            minimap_.UpdateFog(session_.Explored(), session_.ExploredColumns(), session_.ExploredRevision());
            ctx.tooltip.clear();  // the HUD under the map (hotbar hover) must not show its tooltip over the map
            minimap_.ZoomWorldMap(ctx, GetMouseWheelMove());
            if (minimap_.DrawWorldMap(ctx, world_, session_, m)) pending_ = Command::CloseOverlay;
            // 2026-12-15: left click on the World Map sets the waypoint (the HUD arrow then guides you), right click clears it.
            if (CheckCollisionPointRec(ctx.mouse, Minimap::WorldMapArea(ctx))) {
                const Rectangle b = world_.Bounds();
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    const Vector2 w = minimap_.WorldMapToWorld(ctx, b, ctx.mouse);
                    session_.SetWaypoint({Clamp(w.x, b.x, b.x + b.width), Clamp(w.y, b.y, b.y + b.height)});
                    session_.Notifications().Push("Waypoint set", Color{120, 230, 255, 255}, 1.6f);
                    ctx.sound = ui::Sound::Click;
                } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && session_.HasWaypoint()) {
                    session_.ClearWaypoint();
                    session_.Notifications().Push("Waypoint cleared", Color{200, 210, 230, 255}, 1.4f);
                }
            }
            break;
        }
        case GameState::Dialogue:
        case GameState::Journal:
            DrawQuestUI(ctx);
            break;
        case GameState::Bestiary: {
            ctx.tooltip.clear();  // as over the World Map
            const bool typing = bestiary_.Typing();  // L is a letter then
            const bool close = bestiary_.Draw(ctx, input_, session_, assets_, worldRenderer_);
            if (close || (input_.IsPressed(Action::Bestiary) && !typing && !panelOpenedThisFrame_)) {
                states_.Pop();
                ctx.sound = ui::Sound::Back;
            }
            panelOpenedThisFrame_ = false;
            break;
        }
        case GameState::Dead: {
            const DeathScreen::Action action = deathScreen_.Draw(ctx, input_, session_, SavingAllowed());
            if (action == DeathScreen::Action::Respawn) pending_ = Command::Respawn;
            if (action == DeathScreen::Action::SaveAndQuit) pending_ = Command::SaveAndMenu;
            break;
        }
        case GameState::Playing:
            break;
    }

    ui::DrawTooltip(ctx);
    if (fade_ > 0.0f) ui::DimScreen(ctx, fade_);
    const bool fighting = states_.Current() == GameState::Playing && !inventoryOpen_ && !shopOpen_;
    if (fighting) cursor_.DrawAttackBar(ctx, options_.uiMouseX >= 0.0f, session_.AttackReady());
    cursor_.Draw(ctx, options_.uiMouseX >= 0.0f);
    CaptureScreenshotIfRequested();
    ELYMON_PROF_DRAWN();
    {
        ELYMON_PROF_CPU(Present);
        EndDrawing();
    }
    const ui::Sound cue = CommandSound(pending_, ctx.sound);
    if (cue != ui::Sound::None) uiCue_ = cue;
}

// The sound of a menu command, the same for the mouse and the keyboard. None: the action answers with its own sound.
ui::Sound Game::CommandSound(Command command, ui::Sound asked) const {
    switch (command) {
        case Command::None: return asked;
        case Command::CloseOverlay: return states_.Current() == GameState::Paused ? ui::Sound::Click : ui::Sound::Back;  // Resume clicks
        case Command::StartRun:
        case Command::TradeLot:
        case Command::SaveGame:
        case Command::SaveAndMenu:
        case Command::ToMainMenu: return ui::Sound::Confirm;
        case Command::BuyPet:
        case Command::EquipPet:
        case Command::UnlockMythical:
        case Command::Craft:
        case Command::Respawn: return ui::Sound::None;
        default: return asked != ui::Sound::None ? asked : ui::Sound::Click;
    }
}

void Game::PlayUiCue() {
    const ui::Sound cue = std::exchange(uiCue_, ui::Sound::None);
    if (cue == ui::Sound::None) return;
    const char* name = cue == ui::Sound::Confirm ? "ui/confirm" : cue == ui::Sound::Back ? "ui/back" : "ui/click";
    SoundParams p;
    p.priority = SoundPriority::Ui;
    p.volume = 0.6f;
    p.pitchJitter = 0.03f;
    const bool heard = audio_.Play(name, p);
    if (options_.uiMouseX >= 0.0f) TraceLog(LOG_INFO, "UI SOUND: frame %lld %s%s", frameIndex_, name, heard ? "" : " (not played)");
    if (quit_ && heard) WaitTime(0.12);  // Exit Game: let the click end before the audio device closes
}

void Game::ExecuteCommand() {
    const Command command = std::exchange(pending_, Command::None);
    switch (command) {
        case Command::None: break;
        case Command::NewGame:
            if (pets_.Starters().empty()) {
                StartNewGame({}, {});  // data missing: play without a pet rather than blocking the game
            } else {
                starterSelect_.Reset();
                states_.Push(GameState::StarterSelect);
            }
            break;
        case Command::StartRun:
            StartNewGame(starterSelect_.SelectedPetId(), starterSelect_.PlayerName());
            if (BossTestPicksPet()) SetUpBossTest();
            break;
        case Command::OpenSettings:
            settingsMenu_.Reset();
            states_.Push(GameState::Settings);
            break;
        case Command::TradeLot: {
            const ShopOffer& offer = shopOffers_.at(static_cast<std::size_t>(pendingOffer_));
            const TradeResult result = session_.TradeAtShop(offer, shopMenu_.Side());
            if (result == TradeResult::Success) shopMenu_.Confirm(offer);
            else {
                shopMenu_.Refuse(result);
                uiCue_ = ui::Sound::None;
                audio_.Play(SoundId::Deny, 0.5f);
            }
            break;
        }
        case Command::BuyPet: {
            const std::string id = shopMenu_.PendingPet();
            const PetBuyResult result = session_.BuyPet(id, world_);
            const PetData* data = session_.PetDb() != nullptr ? session_.PetDb()->Pet(id) : nullptr;
            shopMenu_.ConfirmPet(result == PetBuyResult::Success && data != nullptr
                                     ? "Bought " + data->name + "! Press P to equip it."
                                     : session_.PetBuyMessage(result, id),
                                 result == PetBuyResult::Success);
            if (result != PetBuyResult::Success) audio_.Play(SoundId::Deny, 0.5f);
            break;
        }
        case Command::EquipPet: {
            const std::string id = petCollection_.SelectedPetId();
            if (labActive_) {  // Pet Test: a fresh lab run with that pet (Lv 40, every rank), no swap cooldown
                states_.Pop();
                SetUpVfxLab(id);
                break;
            }
            if (AnyPetTest()) {  // any form at once
                states_.Pop();
                session_.DevSwapPet(id, world_);
                break;
            }
            const PetSwapBlock block = session_.EquipPet(id, world_);
            if (block == PetSwapBlock::None) {
                states_.Pop();  // back to the world at once: the new pet is there
            } else {
                petCollection_.Refused();
                audio_.Play(SoundId::Deny, 0.5f);
            }
            break;
        }
        case Command::UnlockMythical:
            if (session_.UnlockMythical(petCollection_.SelectedPetId(), world_)) {
                states_.Pop();  // back to the world: it awakens beside the player
            } else {
                petCollection_.Refused();
                audio_.Play(SoundId::Deny, 0.5f);
            }
            break;
        case Command::OpenCrafting:
            craftingMenu_.Reset();
            states_.Push(GameState::Crafting);
            break;
        case Command::CloseOverlay:
            if (states_.Current() == GameState::Settings) SaveSettingsNow();  // keep choices after quitting
            states_.Pop();
            break;
        case Command::Craft:
            if (pendingItem_ != ItemId::None) session_.CraftItem(pendingItem_);
            else session_.Craft(pendingTool_);
            break;
        case Command::ToMainMenu:
            session_.SilenceWorld();  // zones of the abandoned run must not keep sounding
            inventoryOpen_ = false;
            shopOpen_ = false;
            states_.Reset(GameState::MainMenu);
            mainMenu_.ResetIntro();
            fade_ = 1.0f;
            break;
        case Command::Respawn: {
            session_.Respawn(world_);
            if (!options_.celestialTest.empty()) {
                session_.DevCelestialKit();  // the test player stays Lv 50
                WearTestArmor(false);        // and gets the armour back (player gear is lost on death)
            }
            if (!options_.spawnBoss.empty()) session_.DevBossKit(options_.spawnBoss);  // Boss Test: the kit comes back
            if (options_.rideTest) session_.DevRideKit();  // Ride Test: the kit comes back
            if (options_.staffTest) session_.DevStaffKit();  // Staff Test: the kit comes back
            if (states_.Current() == GameState::Dead) states_.Pop();
            camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
            fade_ = 0.8f;
            SoundParams p;
            p.priority = SoundPriority::Ui;
            p.volume = 0.8f;
            audio_.Play("ui/respawn", p);
            break;
        }
        case Command::SaveGame: SaveGameNow(true); break;
        case Command::SaveAndMenu:
            if (!SaveGameNow(true)) break;  // a failed save keeps the player in the run (message shown)
            session_.SilenceWorld();
            inventoryOpen_ = false;
            shopOpen_ = false;
            buildMode_ = BuildMode::Closed;
            states_.Reset(GameState::MainMenu);
            mainMenu_.ResetIntro();
            fade_ = 1.0f;
            break;
        case Command::Continue: ContinueGame(); break;
        case Command::ToggleFullscreen: window_.ToggleFullscreen(); break;
        case Command::Quit: quit_ = true; break;
    }
}

// Boss Test (dev): --spawn-boss <id> alone opens the Starter Select; the chosen pet goes straight into the fight.
bool Game::BossTestPicksPet() const {
    return (!options_.spawnBoss.empty() || !options_.celestialTest.empty()) && options_.quickstartPet.empty() && !options_.vfxLab;
}

// --celestial-test verdant|glacial|shadow|solar|tidal|magma [:small|large|ancient|0-2 [:level]].
Game::CelestialSpec Game::ParseCelestialTest() const {
    static const char* kBiomes[6] = {"verdant", "glacial", "shadow", "solar", "tidal", "magma"};
    static const char* kTiers[3] = {"small", "large", "ancient"};
    CelestialSpec s;
    std::string parts[3];
    int n = 0;
    for (char c : options_.celestialTest) {
        if (c == ':') { if (++n > 2) break; continue; }
        parts[n] += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    for (int b = 0; b < 6; ++b) s.biome = parts[0] == kBiomes[b] ? b : s.biome;
    for (int t = 0; t < 3; ++t) s.tier = parts[1] == kTiers[t] || parts[1] == std::to_string(t) ? t : s.tier;
    if (!parts[1].empty() && s.tier < 0) s.biome = -1;
    if (s.tier < 0) s.tier = 0;
    s.level = std::clamp(std::atoi(parts[2].c_str()), 0, 99);
    return s;
}

void Game::WearTestArmor(bool announce) {
    const ArmorSet set = static_cast<ArmorSet>(testArmor_);
    session_.DevWearArmor(set);  // the four pieces (none: all four slots empty), full HP for a fair start
    if (!announce) return;
    const GearStats& g = session_.Gear();
    const std::string text = testArmor_ == 0 ? std::string("Armour: none")
                                             : std::string("Armour: ") + ArmorSetName(set) + "  (Armor +" + std::to_string(g.armor) +
                                                   ", Max HP +" + std::to_string(g.hp) + ")";
    session_.Notifications().Push(text, Color{150, 220, 255, 255}, 3.5f);
    if (*ArmorSetBonusText(set)) session_.Notifications().Push(ArmorSetBonusText(set), Color{255, 220, 140, 255}, 3.5f);
}

void Game::SetUpBossTest() {
    if (!options_.celestialTest.empty()) {
        const CelestialSpec s = ParseCelestialTest();
        if (s.biome < 0) {
            TraceLog(LOG_WARNING, "CELESTIAL TEST: bad '%s' (biome[:small|large|ancient[:level]])", options_.celestialTest.c_str());
            return;
        }
        session_.DevCelestialTest(static_cast<Biome>(s.biome), s.tier, s.level, true, world_);
        testArmor_ = options_.armorSet > 0 ? options_.armorSet : static_cast<int>(ArmorSet::Celestial);  // owner 2026-12-26: armoured from the start
        WearTestArmor(false);
        session_.Notifications().Push("1-7: weapons, 8: Meat, 9: Starfall Glaive.  6 again: next element.  K: next armour set", Color{150, 220, 255, 255}, 8.0f);
        camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
        return;
    }
    if (options_.spawnBoss.empty()) return;
    if (!options_.bossMove.empty()) session_.DevForceBossMove(options_.bossMove);
    if (session_.DevSpawnBoss(options_.spawnBoss, world_)) {
        session_.DevBossKit(options_.spawnBoss);
        camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    } else {
        TraceLog(LOG_WARNING, "BOSS TEST: could not spawn '%s'", options_.spawnBoss.c_str());
    }
}

bool Game::OverMinimap(const ui::Context& ctx, Vector2 mouse) const {
    const Rectangle a = MinimapRect(ctx);
    const Vector2 mc{a.x + a.width * 0.5f, a.y + a.height * 0.5f};
    if (Length(Sub(mouse, mc)) <= a.width * 0.5f + ctx.S(10.0f)) return true;  // the disc and its rim
    for (int i = 0; i < 2; ++i) {
        float br = 0.0f;
        if (Length(Sub(mouse, Minimap::ZoomButton(a, i, &br))) <= br + 3.0f) return true;
    }
    return false;
}

Minimap::Markers Game::MapMarkers() const {
    Minimap::Markers m;
    m.player = session_.GetPlayer().Position();
    m.playerFacing = session_.GetPlayer().Facing();
    m.hasPet = session_.HasPet() && !session_.ActivePet().IsKnockedOut();
    if (m.hasPet) m.pet = session_.ActivePet().position;
    m.camp = world_.SpawnPoint();
    m.hasWaypoint = session_.HasWaypoint();
    m.waypoint = session_.Waypoint();
    return m;
}

void Game::UpdateMinimapInput(const ui::Context& ctx, Vector2 mouse, float dt) {
    const Rectangle area = MinimapRect(ctx);
    const Vector2 player = session_.GetPlayer().Position();
    // Round minimap (2026-12-15): the map is the disc; + / - buttons sit on its rim.
    const Vector2 mc{area.x + area.width * 0.5f, area.y + area.height * 0.5f};
    const bool covered = shopOpen_ || OverInventory(ctx);
    const bool over = !covered && Length(Sub(mouse, mc)) <= area.width * 0.5f;
    minimap_.UpdateView(area, player, kMinimapSpan, covered ? Vector2{-1.0f, -1.0f} : mouse, over ? GetMouseWheelMove() : 0.0f, dt);
    for (int i = 0; i < 2 && !covered; ++i) {
        float br = 0.0f;
        const Vector2 bc = Minimap::ZoomButton(area, i, &br);
        if (Length(Sub(mouse, bc)) <= br + 2.0f && input_.IsPressed(Action::UseTool)) {
            minimap_.ZoomBy(i == 0 ? 1.5f : 1.0f / 1.5f);
            uiCue_ = ui::Sound::Click;
            return;
        }
    }
    if (over && input_.IsPressed(Action::UseTool)) {
        const Rectangle b = world_.Bounds();
        const Vector2 w = minimap_.ScreenToWorld(area, player, kMinimapSpan, mouse);
        session_.SetWaypoint({Clamp(w.x, b.x, b.x + b.width), Clamp(w.y, b.y, b.y + b.height)});  // replaces the old one
        session_.Notifications().Push("Waypoint set", Color{120, 230, 255, 255}, 1.6f);
        uiCue_ = ui::Sound::Click;
    } else if (over && session_.HasWaypoint() && input_.IsPressed(Action::CommandPet)) {
        session_.ClearWaypoint();
        session_.Notifications().Push("Waypoint cleared", Color{200, 210, 230, 255}, 1.4f);
    }
    if (session_.HasWaypoint() && Length(Sub(session_.Waypoint(), player)) < kWaypointReach) {
        session_.ClearWaypoint();
        session_.Notifications().Push("Waypoint reached", Color{120, 230, 255, 255}, 2.4f);
        SoundParams p;
        p.priority = SoundPriority::Ui;
        p.volume = 0.7f;
        audio_.Play("ui/discover", p);
    }
}

void Game::DrawWaypointGuide(ui::Context& ctx) {
    if (!session_.HasWaypoint()) return;
    const Vector2 player = session_.GetPlayer().Position();
    const float dist = Length(Sub(session_.Waypoint(), player));
    const std::string label = TextFormat("%d m", static_cast<int>(std::lround(dist / 50.0f)));  // 50 world units = 1 m
    const Color wc{90, 230, 255, 255};
    const Vector2 sp = GetWorldToScreen2D(session_.Waypoint(), camera_.Camera());
    const float W = static_cast<float>(ctx.screenWidth), H = static_cast<float>(ctx.screenHeight);
    const float margin = ctx.S(60.0f);
    if (sp.x > margin && sp.x < W - margin && sp.y > margin && sp.y < H - margin) {
        // On screen: a beacon pin over the spot.
        const float bob = ctx.S(4.0f) * std::sin(ctx.time * 4.0f);
        const float pulse = 0.5f + 0.5f * std::sin(ctx.time * 3.0f);
        DrawCircleLinesV(sp, ctx.S(18.0f + 10.0f * pulse), gfx::WithAlpha(wc, 0.7f * (1.0f - pulse)));
        const Vector2 head{sp.x, sp.y - ctx.S(34.0f) + bob};
        gfx::FillTriangle({head.x - ctx.S(11.0f), head.y + ctx.S(5.0f)}, {sp.x, sp.y + bob * 0.2f}, {head.x + ctx.S(11.0f), head.y + ctx.S(5.0f)},
                          ui::theme::kOutline);
        DrawCircleV(head, ctx.S(14.0f), ui::theme::kOutline);
        DrawCircleV(head, ctx.S(11.0f), wc);
        DrawCircleV(head, ctx.S(4.5f), WHITE);
        ui::DrawTextCentered(*ctx.font, label, {head.x, head.y - ctx.S(28.0f)}, ctx.S(18.0f), WHITE, ui::theme::kOutline, ctx.S(1.8f));
        return;
    }
    // Off screen: an arrow round the player pointing at it, with the distance.
    const Vector2 pp = GetWorldToScreen2D(player, camera_.Camera());
    const Vector2 dir = Normalize(Sub(session_.Waypoint(), player));
    const Vector2 side{-dir.y, dir.x};
    const Vector2 at = Add(pp, Scale(dir, ctx.S(110.0f)));
    const float k = ctx.S(15.0f);
    gfx::FillTriangle(Add(at, Scale(dir, k * 1.35f)), Add(Sub(at, Scale(dir, k * 0.5f)), Scale(side, k * 1.05f)),
                      Sub(Sub(at, Scale(dir, k * 0.5f)), Scale(side, k * 1.05f)), ui::theme::kOutline);
    gfx::FillTriangle(Add(at, Scale(dir, k)), Add(Sub(at, Scale(dir, k * 0.3f)), Scale(side, k * 0.75f)),
                      Sub(Sub(at, Scale(dir, k * 0.3f)), Scale(side, k * 0.75f)), wc);
    ui::DrawTextCentered(*ctx.font, label, Add(pp, Scale(dir, ctx.S(150.0f))), ctx.S(18.0f), WHITE, ui::theme::kOutline, ctx.S(1.8f));
}

bool Game::OverInventory(const ui::Context& ctx) const {
    if (!inventoryOpen_ || states_.Current() != GameState::Playing) return false;
    return !InventoryScreen::OutsidePanel(ctx) || (inventoryScreen_.CurrentTab() == InventoryScreen::Tab::Statistics &&
                                                   CheckCollisionPointRec(ctx.mouse, HUD::StatsRect(ctx, session_.HasPet())));
}

bool Game::OverShop(const ui::Context& ctx, Vector2 mouse) const {
    return shopOpen_ && states_.Current() == GameState::Playing && CheckCollisionPointRec(mouse, ShopMenu::PanelRect(ctx));
}

void Game::OpenShopOverlay() {
    shopOpen_ = true;
    inventoryOpen_ = false;
    buildMode_ = BuildMode::Closed;
    session_.CancelAim();
    shopMenu_.Reset();
}

Rectangle Game::MinimapRect(const ui::Context& ctx) const {
    // Under the resources panel, the FPS badge and the region badge (HUD right column).
    const float W = static_cast<float>(ctx.screenWidth);
    const float top = ctx.S(18.0f + 210.0f + 10.0f) + (settings_.showFps ? ctx.S(44.0f) : 0.0f) + ctx.S(36.0f + 18.0f) +
                      (session_.RotationEnabled() ? ctx.S(42.0f) : 0.0f);
    const float size = ctx.S(178.0f);
    return {W - ctx.S(24.0f) - size, top, size, size};
}

Rectangle Game::ShopButtonRect(const ui::Context& ctx) const {
    const Rectangle m = MinimapRect(ctx);
    const float s = ctx.S(66.0f);
    return {m.x - s - ctx.S(12.0f), m.y, s, s};
}

Rectangle Game::BestiaryButtonRect(const ui::Context& ctx) const {
    Rectangle r = ShopButtonRect(ctx);
    r.y += r.height + ctx.S(12.0f);
    return r;
}

void Game::OpenBestiary(int group) {
    shopOpen_ = false;
    inventoryOpen_ = false;
    buildMode_ = BuildMode::Closed;
    session_.CancelAim();
    bestiary_.Open(static_cast<BestiaryGroup>(std::clamp(group, 0, BestiaryScreen::kGroups - 1)));
    if (group == BestiaryScreen::kGroups) bestiary_.OpenEvents();
    states_.Push(GameState::Bestiary);
}

void Game::DrawHudButtons(ui::Context& ctx) {
    if (HudButton(ctx, ShopButtonRect(ctx), shopButton_, shopOpen_, sprites::kShopButton, "Shop", "Shop: armour, weapons, pets (click)")) {
        ctx.sound = shopOpen_ ? ui::Sound::Back : ui::Sound::Click;
        if (shopOpen_) shopOpen_ = false;
        else OpenShopOverlay();
    }
    const auto& keys = input_.Bindings(Action::Bestiary);
    const std::string tip = (keys.empty() ? "Bestiary" : "Bestiary (" + InputManager::BindingName(keys.front()) + ")") + ": every creature you have met";
    if (HudButton(ctx, BestiaryButtonRect(ctx), bestiaryButton_, false, sprites::kBestiaryButton, "Bestiary", tip.c_str())) {
        ctx.sound = ui::Sound::Click;
        OpenBestiary();
    }
}

// Returns true on click.
bool Game::HudButton(ui::Context& ctx, Rectangle r, ui::ButtonAnim& a, bool active, const char* sprite, const char* label, const char* tooltip) {
    const bool hovered = CheckCollisionPointRec(ctx.mouse, r);
    const bool clicked = hovered && ctx.mousePressed;
    a.hover += ((hovered || active ? 1.0f : 0.0f) - a.hover) * std::min(1.0f, ctx.dt * 10.0f);
    a.press = std::max(0.0f, a.press - ctx.dt * 5.0f);
    if (hovered) {
        ctx.wantsHandCursor = true;
        ctx.tooltip = tooltip;
    }
    if (clicked) {
        a.press = 1.0f;
        ctx.mousePressed = false;  // the panel opens under the cursor in this very frame: the click must not reach it
    }
    const float grow = 1.0f + 0.07f * a.hover - 0.08f * a.press;
    const Vector2 c{r.x + r.width * 0.5f, r.y + r.height * 0.5f};
    const float h = r.width * 0.5f * grow;
    const Rectangle body{c.x - h, c.y - h, h * 2.0f, h * 2.0f};
    DrawRectangleRounded({body.x, body.y + ctx.S(4.0f), body.width, body.height}, 0.3f, 12, Color{0, 0, 0, 90});
    DrawRectangleRounded(body, 0.3f, 12, gfx::Mix(ui::theme::kPanel, ui::theme::kPanelHover, a.hover));
    ui::DrawRoundedBorder(body, ctx.S(14.0f), ctx.S(2.0f + a.hover), gfx::Mix(ui::theme::kBorder, ui::theme::kGold, a.hover));
    const SpriteHandle sh = assets_.Find(sprite);
    if (sh != kInvalidSprite) DrawSprite(assets_.Get(sh), {c.x, c.y - ctx.S(5.0f)}, h * 0.72f, 0.0f, WHITE);
    ui::DrawTextCentered(*ctx.font, label, {c.x, body.y + body.height - ctx.S(11.0f)}, ctx.S(17.0f) * grow,
                         gfx::Mix(ui::theme::kText, ui::theme::kGoldLight, a.hover), ui::theme::kOutline, ctx.S(1.6f));
    return clicked;
}

void Game::StartNewGame(const std::string& petId, const std::string& playerName) {
    inventoryOpen_ = false;
    shopOpen_ = false;
    buildMode_ = BuildMode::Closed;
    // A fresh run starts at the Green Forest spawn with bare hands, a free Apple
    // Crossbow and the chosen starter pet at Level 1 (Phase 3).
    session_.StartNewRun(world_, petId, playerName);
    bestiary_.StartRun(session_);
    environment_.Reset(static_cast<std::uint32_t>(std::random_device{}()));
    ApplyEnvironmentFlags();
    camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    hintTimer_ = config_.ui.controlsHintSeconds;
    fade_ = 1.0f;
    states_.Reset(GameState::Playing);
    autosaveTimer_ = 0.0f;
    SaveGameNow(false);  // the new run replaces the old save at once (the old one stays as the backup)
}

// ---------------------------------------------------------------------------------------------
// Demo Save System (docs/SAVE_SYSTEM.md): one slot, auto-save every 60 s of play, Save Game and
// Save & Return to Menu (Pause, Death Screen), Continue (Main Menu), a save right after death.
// ---------------------------------------------------------------------------------------------
void Game::ApplyEnvironmentFlags() {
    if (options_.dayClock >= 0.0f) environment_.DevSetClock(options_.dayClock);
    if (!options_.weather.empty()) environment_.DevForceWeather(WeatherFromId(options_.weather));
}

bool Game::SavingAllowed() const {
    if (labActive_ || galleryActive_) return false;
    if (!options_.saveDir.empty()) return true;  // test runs with their own folder
    // Dev / automatic runs are throw-away: they never overwrite the player's save.
    const bool devRun = !options_.quickstartPet.empty() || !options_.spawnBoss.empty() || !options_.celestialTest.empty() || !options_.ownPets.empty() || !options_.swapPet.empty() ||
                        options_.vfxLab || !options_.screenshotPath.empty() ||
                        options_.benchFrames > 0 || options_.benchSeconds > 0.0f || options_.benchCastPeriod > 0.0f || options_.benchQuality > 0.0f;
    return !devRun;
}

bool Game::SaveGameNow(bool announce) {
    if (!SavingAllowed() || !states_.Contains(GameState::Playing)) return false;
    autosaveTimer_ = 0.0f;
    std::string error;
    const bool ok = saves_.Write(session_.CaptureSave(world_), &error);
    ReportSave(error, announce);
    return ok;
}

void Game::ReportSave(const std::string& error, bool announce) {
    if (error.empty()) {
        TraceLog(LOG_INFO, "SAVE: game saved to '%s'", saves_.SavePath().u8string().c_str());
        if (announce) session_.Notifications().Push("Game saved.", Color{170, 230, 160, 255}, 2.5f);
    } else {
        TraceLog(LOG_WARNING, "SAVE: failed - %s", error.c_str());
        session_.Notifications().Push("Save failed: " + error, Color{255, 150, 120, 255}, 6.0f);
    }
}

bool Game::ApplyLoadedSave(const nlohmann::json& data, std::string* error) {
    const std::uint32_t seed = GameSession::SavedWorldSeed(data);
    if (seed == 0u) {
        if (error != nullptr) *error = "the save has no world seed";
        return false;
    }
    if (seed != world_.Config().seed) {
        // The world comes from its seed: rebuild it (terrain, props, minimap) before the run is restored.
        TraceLog(LOG_INFO, "SAVE: world seed %u differs from %u, regenerating", seed, world_.Config().seed);
        // Two workers may still be reading the old terrain: the next layout and its map picture.
        session_.CancelPreparing();
        if (mapJob_.valid()) mapJob_.wait();
        mapJob_ = {};
        mapJobIndex_ = -1;
        config_.world.seed = seed;
        world_.Generate(config_.world);
        session_.Init(config_, equipmentConfig_, &pets_, world_, &audio_);
        worldRenderer_.InitTerrain(world_, config_.world.terrain);
        minimap_.Init(world_, config_.world.terrain);
        mapRevision_ = world_.ShiftRevision();
    }
    return session_.RestoreSave(data, world_, error);
}

void Game::ContinueGame() {
    if (!SavingAllowed()) return;
    SaveManager::LoadResult result = saves_.Load();
    if (!result.Loaded()) {
        TraceLog(LOG_WARNING, "SAVE: %s", result.message.c_str());
        mainMenu_.SetNotice(result.message);
        return;
    }
    std::string error;
    if (!ApplyLoadedSave(result.data, &error)) {
        // The file was intact but its contents could not be used: try the backup once.
        TraceLog(LOG_WARNING, "SAVE: could not apply the save (%s)", error.c_str());
        SaveManager::LoadResult backup;
        if (result.status == SaveManager::LoadStatus::Ok) backup = saves_.LoadBackup();
        std::string backupError;
        if (!backup.Loaded() || !ApplyLoadedSave(backup.data, &backupError)) {
            mainMenu_.SetNotice("The saved game could not be loaded: " + error);
            session_.StartNewRun(world_);  // nothing half-loaded stays behind the menu
            return;
        }
        result.message = "The save could not be used. The last good backup was loaded.";
    }
    EnterLoadedRun();
    TraceLog(LOG_INFO, "SAVE: game loaded from '%s'", saves_.Directory().u8string().c_str());
    if (!result.message.empty()) session_.Notifications().Push(result.message, Color{255, 196, 110, 255}, 7.0f);
    else session_.Notifications().Push("Welcome back!", Color{170, 230, 160, 255}, 3.0f);
}

void Game::EnterLoadedRun() {
    inventoryOpen_ = false;
    shopOpen_ = false;
    buildMode_ = BuildMode::Closed;
    autosaveTimer_ = 0.0f;
    hintTimer_ = 0.0f;
    bestiary_.StartRun(session_);
    environment_.Reset(static_cast<std::uint32_t>(std::random_device{}()));  // the day is not part of the save
    ApplyEnvironmentFlags();
    camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    fade_ = 1.0f;
    states_.Reset(GameState::Playing);
    if (session_.PlayerDead()) {
        // Saved on the Death Screen: the penalty is already applied; only Respawn (or leave) remains.
        deathScreen_.Reset();
        states_.Push(GameState::Dead);
    }
}

void Game::DrawVfxLabOverlay(ui::Context& ctx) {
    const Pet& pet = session_.ActivePet();
    if (!pet.Valid()) return;

    // H: real gameplay ranges / areas of the pet's skills (same numbers the game uses).
    if (labOverlay_) {
        const Camera2D cam = camera_.RenderCamera();
        const Vector2 at = GetWorldToScreen2D(pet.position, cam);
        const Color colors[4] = {Color{120, 220, 255, 255}, Color{150, 255, 140, 255}, Color{255, 200, 90, 255},
                                 Color{255, 110, 200, 255}};
        float labelY = at.y - ctx.S(150.0f);
        for (int i = 0; i < kSkillSlotCount; ++i) {
            const SkillSlot slot = static_cast<SkillSlot>(i);
            const SkillData* s = session_.Skills().Skill(pet, slot);
            if (s == nullptr) continue;
            const int r = std::max(0, pet.SkillRank(slot) - 1);
            const float range = s->Get("range", r, 0.0f);
            float area = s->Get("radius", r, 0.0f);
            if (area <= 0.0f) area = s->Get("explodeRadius", r, 0.0f);
            if (area <= 0.0f && s->Has("dashDistance")) area = s->Get("dashDistance", r, 0.0f);
            const Color c = colors[i];
            if (range > 0.0f) DrawRing(at, range * cam.zoom - 1.5f, range * cam.zoom, 0.0f, 360.0f, 96, gfx::WithAlpha(c, 0.55f));
            if (area > 0.0f && !s->Has("range")) {
                DrawRing(at, area * cam.zoom - 2.5f, area * cam.zoom, 0.0f, 360.0f, 96, gfx::WithAlpha(c, 0.8f));
            }
            char text[128];
            std::snprintf(text, sizeof(text), "%s %s  range %d  area %d%s", SkillSlotKey(slot), s->name.c_str(),
                          static_cast<int>(range), static_cast<int>(area),
                          s->Has("angle") ? (std::string("  cone ") + std::to_string(static_cast<int>(s->Get("angle", r)))).c_str() : "");
            ui::DrawTextOutlined(*ctx.font, text, {at.x + ctx.S(80.0f), labelY}, ctx.S(16.0f), c, ui::theme::kOutline,
                                 ctx.S(1.5f));
            labelY += ctx.S(22.0f);
        }
    }

    // Info panel, top centre.
    const EffectsSystem& fx = session_.Effects();
    char line1[192];
    std::snprintf(line1, sizeof(line1), "VFX LAB  -  %s (Lv %d, %s form)   %s%s   VFX %s   particles %d/%d   voices %d   %d FPS",
                  pet.Data()->name.c_str(), pet.Level(), pet.Data()->IsMythicalForm() ? "Mythical" : "Base", labPaused_ ? "PAUSED " : "",
                  labSpeed_ == 0 ? "1x" : (labSpeed_ == 1 ? "0.5x" : "0.25x"), VfxQualityName(static_cast<VfxQuality>(fx.Quality())),
                  fx.AliveParticles(), fx.Capacity(), audio_.ActiveVoices(), GetFPS());
    const char* line2 =
        "P / [ ] change pet   Q/E/F/R skills   RMB basic   J replay   X petrify   Y freeze   V demo   "
        "T speed   Backspace pause   M mute   H ranges   ESC menu";
    const char* line3 = "1-9 weapons   K other weapons   LMB attack, hold LMB = charged attack   8 again = next ElemenStaff element";
    const float w = std::max(ui::MeasureText(*ctx.font, line1, ctx.S(18.0f)).x, ui::MeasureText(*ctx.font, line2, ctx.S(15.0f)).x) +
                    ctx.S(36.0f);
    const Rectangle panel{static_cast<float>(ctx.screenWidth) * 0.5f - w * 0.5f, ctx.S(12.0f), w, ctx.S(84.0f)};
    ui::DrawPanel(panel, ctx.S(12.0f), ctx.S(2.0f), Color{14, 16, 22, 225}, ui::theme::kBorder);
    ui::DrawTextOutlined(*ctx.font, line1, {panel.x + ctx.S(18.0f), panel.y + ctx.S(8.0f)}, ctx.S(18.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(1.5f));
    ui::DrawTextOutlined(*ctx.font, line2, {panel.x + ctx.S(18.0f), panel.y + ctx.S(35.0f)}, ctx.S(15.0f),
                         audio_.Muted() ? ui::theme::kBad : ui::theme::kTextMuted, ui::theme::kOutline, ctx.S(1.0f));
    ui::DrawTextOutlined(*ctx.font, line3, {panel.x + ctx.S(18.0f), panel.y + ctx.S(57.0f)}, ctx.S(15.0f), ui::theme::kTextMuted,
                         ui::theme::kOutline, ctx.S(1.0f));
    // Impossible to miss: a paused lab looks like a frozen game, a muted one like lost sound (owner, 2026-12-08).
    float bannerY = panel.y + panel.height + ctx.S(14.0f);
    auto banner = [&](const char* text) {
        const float size = ctx.S(34.0f);
        const Vector2 m = ui::MeasureText(*ctx.font, text, size);
        const Rectangle box{static_cast<float>(ctx.screenWidth) * 0.5f - m.x * 0.5f - ctx.S(24.0f), bannerY, m.x + ctx.S(48.0f),
                            m.y + ctx.S(18.0f)};
        ui::DrawPanel(box, ctx.S(12.0f), ctx.S(2.0f), Color{60, 18, 18, 230}, ui::theme::kBad);
        ui::DrawTextOutlined(*ctx.font, text, {box.x + ctx.S(24.0f), box.y + ctx.S(9.0f)}, size, WHITE, ui::theme::kOutline, ctx.S(2.0f));
        bannerY += box.height + ctx.S(10.0f);
    };
    if (labPaused_) banner("PAUSED  -  press Backspace to resume");
    if (audio_.Muted()) banner("SOUND MUTED  -  press M to unmute");
}

// NPCs & Quests (2026-12-16): the dialogue and the Quest Journal hold the world still, like the World Map.
void Game::OpenDialogue(int npc, int page) {
    session_.CancelAim();
    session_.SetTalkingNpc(npc);
    dialogue_.Open(npc, page);
    states_.Push(GameState::Dialogue);
    uiCue_ = ui::Sound::Click;
}

void Game::CloseDialogue() {
    session_.SetTalkingNpc(-1);
    if (states_.Current() == GameState::Dialogue) states_.Pop();
}

void Game::DrawQuestUI(ui::Context& ctx) {
    if (states_.Current() == GameState::Journal) {
        const JournalScreen::Result r = journal_.Draw(ctx, input_, session_);
        if (r.kind == JournalScreen::Result::Kind::Abandon) session_.AbandonQuest(r.npc);
        if (r.kind == JournalScreen::Result::Kind::Close || (input_.IsPressed(Action::Journal) && !panelOpenedThisFrame_)) {
            states_.Pop();
            ctx.sound = ui::Sound::Back;
        }
        panelOpenedThisFrame_ = false;
        return;
    }
    const int npc = dialogue_.Npc();
    switch (dialogue_.Draw(ctx, input_, session_)) {
        case DialogueScreen::Action::Close:
            CloseDialogue();
            ctx.sound = ui::Sound::Back;
            break;
        case DialogueScreen::Action::Accept:
            ctx.sound = ui::Sound::None;  // accepting and turning in have their own sounds
            if (session_.AcceptQuest(npc, world_)) CloseDialogue();
            break;
        case DialogueScreen::Action::TurnIn: {
            ctx.sound = ui::Sound::None;
            const QuestDef* q = session_.Quests().Current(npc);
            const std::string thanks = q != nullptr ? q->thanks : std::string();
            if (session_.TurnInQuest(npc)) dialogue_.AfterTurnIn(thanks);
            break;
        }
        case DialogueScreen::Action::Abandon:
            session_.AbandonQuest(npc);
            CloseDialogue();
            break;
        case DialogueScreen::Action::None: break;
    }
}

}  // namespace elymon
