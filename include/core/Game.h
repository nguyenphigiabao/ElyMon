#pragma once

#include <array>
#include <future>
#include <string>
#include <utility>
#include <vector>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "core/DiscordPresence.h"
#include "core/GameSession.h"
#include "core/GameSettings.h"
#include "core/GameStateManager.h"
#include "core/GameWindow.h"
#include "core/InputManager.h"
#include "core/SaveManager.h"
#include "data/PetDatabase.h"
#include "data/WildlifeDatabase.h"
#include "render/GalleryScene.h"
#include "render/Minimap.h"
#include "render/WorldAntiAliasing.h"
#include "render/WorldPost.h"
#include "render/WorldRenderer.h"
#include "systems/AmbientAudio.h"
#include "systems/EnvironmentSystem.h"
#include "systems/AudioSystem.h"
#include "ui/BestiaryScreen.h"
#include "ui/QuestScreens.h"
#include "ui/CraftingMenu.h"
#include "ui/Cursor.h"
#include "ui/ShopMenu.h"
#include "ui/DeathScreen.h"
#include "ui/HUD.h"
#include "ui/InventoryScreen.h"
#include "ui/MainMenu.h"
#include "ui/PauseMenu.h"
#include "ui/PetCollectionScreen.h"
#include "ui/SettingsMenu.h"
#include "ui/StarterSelect.h"
#include "world/CameraController.h"
#include "world/World.h"

namespace elymon {

// Development-only launch options (command line, see main.cpp). Defaults = normal game.
struct LaunchOptions {
    bool gallery = false;           // open the Graphics Preview / Asset Gallery
    std::string quickstartPet;      // skip the menus and start a run with this starter
    bool starterSelect = false;     // open the starter pet selection directly
    std::string screenshotPath;     // save one screenshot, then quit
    std::vector<int> screenshotFrames{90};  // several (--shot-frame 90,120,200): each saved as <name>_<frame>.png
    int galleryPage = 0;
    float galleryZoom = 1.0f;
    float galleryPanX = 0.0f;
    float galleryPanY = 0.0f;
    int galleryExpression = -1;  // -1 auto, 0 open, 1 blink, 2 happy, 3 focus
    std::vector<std::pair<std::string, std::string>> petVariants;  // --pet-variant red_fox=b
    bool galleryGray = false; // --gallery-gray: Skill Icons page starts in the grayscale test
    int galleryPet = 0;      // --gallery-pet n: pet shown on the Skill Icons page at zoom 2x
    int hudDemo = 0;         // --hud-demo 1|2: skill bar in mixed states (with --quickstart)
    bool noCooldown = false; // --no-cooldown: with --quickstart, pet skills (Q/E/F/R) never cool down (dev testing)
    int petLevel = 0;        // --pet-level N: with --quickstart, the pet starts at Level N with every skill point spent
    float uiScale = 0.0f;     // --ui-scale S: Interface Scale of this run only, never saved (0 = the setting)
    float uiMouseX = -1.0f;   // --ui-mouse X Y: fixed UI cursor (hover / tooltip screenshots)
    float uiMouseY = -1.0f;
    float shotCropX = 0.0f, shotCropY = 0.0f, shotCropW = 0.0f, shotCropH = 0.0f;  // --shot-crop
    float shotCropScale = 2.0f;
    bool vfxLab = false;          // --vfx-lab [pet]: skill effects preview (Phase 3.5H-D)
    std::string vfxLabPet = "red_fox";
    int labDemoFrame = -1;        // --lab-demo N: fire the foundation demo at frame N (screenshots)
    std::string labCastKeys;      // --lab-cast <keys> N: B/Q/E/F/R, X/Y = petrify/freeze, O = R at an obstacle
    int labCastEvery = 0;         // --lab-every M: repeat that every M frames (stress test)
    int labCastFrame = -1;
    int labSpeed = 0;            // --lab-speed 0/1/2 = 1x/0.5x/0.25x
    bool fixedStep = false;      // --fixed-step: every frame advances 1/60 s (exact timing for --shot captures)
    int labQuality = -1;         // --lab-quality 0..3, temporary override
    float dayClock = -1.0f;      // --time sunrise|day|sunset|night|<seconds>: where the day & night cycle starts (screenshots)
    std::string weather;         // --weather <clear|rain|heavy_rain|thunderstorm|snow|blizzard|fog|ashfall|heat_haze|light_rain>
    int graphicsQuality = -1;    // --gfx 0..3: temporary override
    std::string graphicsOff;     // --gfx-off lighting,bloom,shadows,fog,weather,particles,post,day | all (comparisons, benchmarks)
    int antiAliasing = -1;       // --aa off|fxaa|msaa: temporary override (screenshot comparisons)
    bool labClean = false;       // --lab-clean hides range guides
    bool labProfile = false;     // --lab-profile logs frame-time statistics after warmup
    // Benchmark (D7). Development tools only: they never change gameplay or rendering.
    int benchFrames = 0;         // --bench-frames N: quit after N frames (also turns the profile on)
    bool benchUncapped = false;  // --bench-uncapped: no VSync / FPS cap, to see the real frame cost
    Vector2 walkDir{0.0f, 0.0f};  // --walk-dir X,Y: the player walks that way by itself (screenshots)
    bool rideTest = false;        // --ride-test: Ride Test kit (Test Ride.cmd)
    bool staffTest = false;       // --staff-test: Staff Test kit (Test Staff.cmd)
    int mountAtFrame = -1;        // --mount-at N: put the Saddle on the (Mythical) pet and ride at frame N
    bool benchWalk = false;      // --bench-walk: the player walks a loop by itself (normal gameplay)
    int labCycle = 0;            // --lab-cycle N: VFX Lab switches to the next pet every N frames
    std::string labSheet;        // --lab-sheet <pets> <folder>: a contact sheet of every skill of each pet, then quit
    std::string labSheetDir;
    std::string bossSheet;       // --boss-sheet <boss> <moves|all> <folder>: a contact sheet of the boss's moves, then quit
    std::string bossSheetMoves;
    int labPauseAt = -1;         // --lab-pause-at N: VFX Lab pauses at frame N (screenshots of the PAUSED banner)
    int labMuteAt = -1;          // --lab-mute-at N: VFX Lab mutes at frame N (screenshots of the MUTED banner)
    float labPeriod = 0.0f;      // --lab-period S: repeat --lab-cast every S seconds (instead of frames)
    std::string benchCastKeys;   // --bench-cast <keys> <S>: outside the Lab, the pet attacks (B) / casts (QEFR) at the nearest enemy every S seconds
    float benchCastPeriod = 0.0f;
    float benchQuality = 0.0f;   // --bench-quality S: the next VFX + graphics quality every S seconds (never saved)
    float benchSeconds = 0.0f;   // --bench-seconds S: quit after S seconds of measuring
    std::string monitor;         // --monitor laptop|primary|N: which screen opens the window
    int windowWidth = 0;         // --window W H: start size (UI checks at other resolutions)
    int windowHeight = 0;
    std::string benchOut;        // --bench-out file: append the summary (and a memory timeline)
    std::string benchLabel;      // --bench-label text: name of the scenario in that file
    bool openSettings = false;    // --open-settings: start on the Settings screen (screenshots)
    bool openGraphics = false;    // --open-settings graphics: on its Lighting & Weather page
    bool openKeyBindings = false; // --open-settings keys: on its Key Bindings page
    float mapZoom = 1.0f;         // --map-zoom Z: the World Map opened by --open-map starts zoomed on the player
    bool openMap = false;         // --open-map: with --quickstart, open the World Map (screenshots)
    bool openInventory = false;   // --open-inventory: with --quickstart, open the inventory (screenshots)
    int inventoryTab = 0;         // --inventory-tab N: 0 Items, 1 Player Equipments, 2 Pet Equipments, 3 Statistics
    bool waterGear = false;       // --water-gear: wear DuckFeed Boots + Pet Float, carry the Serpent Fang (screenshots)
    bool openBuild = false;       // --open-build: preview the build menu
    bool openChest = false;       // --open-chest: show a stocked chest for UI review
    bool sampleBuildings = false; // --sample-buildings: populated camp for screenshots
    bool openShop = false;
    TradeSide shopPreviewSide = TradeSide::Buy;
    int shopPetsElement = -1;      // --open-shop pets [element 0-5]: opens the Advanced Pet Shop tab
    int shopEquipGroup = -1;       // --open-shop armor|weapons|petgear [set 0-4]: the Player Equipments tab
    int shopArmorSet = 0;
    int armorSet = 0;              // --armor leather|knight|guardian|elemental|celestial: wear a set (dev runs)
    std::string weapon;            // --weapon <key>|all: the Shop weapon(s) in the bag, the first one in hand
    int staffElement = -1;         // --staff-element N: the ElemenStaff's element (0 Nature .. 6 Poison)
    int glaiveEnergy = 0;          // --glaive-energy N: Starfall Glaive energy at the start
    int tapEvery = 0;              // --tap-every N: with --hold-use FROM TO, tap LMB every N frames instead of holding
    int staffStacks = -1;          // --staff-stacks N: Arcane Staff evolution stacks
    bool logSfx = false;           // --log-sfx: log the name of every world sound as it is played
    bool shopSample = false;       // --shop-sample: Lv 30, Gold and materials, part of the Knight set worn
    float minimapZoom = 0.0f;      // --minimap-zoom Z: start the minimap at that zoom (screenshots)
    bool hasWaypoint = false;      // --waypoint X,Y: a waypoint at that world point (screenshots)
    Vector2 waypoint{0.0f, 0.0f};
    std::uint32_t petShopUnlock = 0;  // --unlock-pet-shop all|mask: opens Advanced Pet Shop pages (dev)
    bool openCrafting = false;    // --open-crafting: with --quickstart, open the Crafting screen (screenshots)
    int giveSample = 0;
    bool openCollection = false;  // --open-collection: opens the Pet Collection (screenshots)
    std::string ownPets;          // --own-pets a,b: adds tamed pets at Level 6 (throw-away runs, screenshots)
    std::string swapPet;          // --swap-pet id [frame]: selects it in the collection / equips it at that frame
    int swapAtFrame = 0;
    std::string tameDemo;         // --tame-demo indicator|trust|foods|bond|spirit (screenshots)
    int holdUseFrom = -1;         // --hold-use FROM TO: dev, hold the left mouse button over these frames (with --ui-mouse: on the UI),
    int holdUseTo = -1;           // aiming 450 units to the right of the player (bow / tool screenshots)           // --sample-items N: dev, a filled inventory (Lv 6, bow, arrows, drops) for screenshots
    // Phase 4A biome rotation (dev): --rotation-interval S, --rotation-index K (start on layout K),
    // --rotate-at-frame N (start a shift at frame N), --rotation-freeze T (hold a shift at 0..1).
    float rotationInterval = 0.0f;
    int rotationIndex = 0;
    int rotateAtFrame = -1;
    float rotationFreeze = -1.0f;
    // Phase 4B: --spawn-wild id[,id...] puts these animals around the player (with --quickstart),
    // --die-at-frame N kills the player at frame N (Death Screen screenshots).
    std::string spawnWild;
    // Celestial Crystal System: --spawn-crystal biome:tier[,...] (or "all" = the 18 kinds in a grid) in front of the
    // player, --crystal-roll win|lose forces the 70 % roll.
    std::string spawnCrystal;
    int crystalRoll = -1;
    std::string spawnBoss;  // Phase 4G: --spawn-boss <id>
    std::string celestialTest;  // --celestial-test <biome>[:<small|large|ancient>[:<level>]]
    std::string bossMove;   // --boss-move <id>: its first move
    int pickAt = -1;        // --pick-at N: confirm the Starter Select at frame N (Boss Test screenshots)
    bool sprint = false;    // --sprint: hold Shift (screenshots)
    int bossHitFrame = -1;  // --boss-hit <frame> <damage>: damages the boss (-1 = breaks its weak points)
    float bossHitDamage = 0.0f;
    int dieAtFrame = -1;
    // --feed-meat-at N: at frame N the pet loses half its HP next to the player and 3 Meat are given;
    // G (feed Meat) is pressed at N + 40 (screenshots of the hint and the feeding).
    int feedMeatAt = -1;
    // NPCs & Quests (2026-12-16): --meet-npc <id> (player beside that NPC), --npc-dialogue N (0 greeting, 1 quest
    // details, 2 turn-in page), --open-journal, --quest-demo (Lv 20, three quests accepted, one ready to turn in).
    std::string meetNpc;
    int npcDialogue = -1;
    bool openJournal = false;
    std::string event;            // --event <kind>[:warn]: that world event at frame 30 (:warn = with its warning first)
    float eventNear = 0.0f;       // --event-near D: it happens D units away (0 = the usual distance)
    int openBestiary = -1;        // --open-bestiary [0-4]: at frame 90 on that group; --bestiary-search TEXT
    std::string bestiarySearch;
    bool questDemo = false;
    std::string viewSpot;         // --view NAME: with --quickstart, start at a terrain showcase spot
                                  // (spawn, lake, ford, river, grove, edge) or "X,Y"
    // Demo Save System. Dev runs (--quickstart, --vfx-lab, --shot, --bench-*) never touch the
    // player's save unless --save-dir points them at a test folder.
    std::string saveDir;          // --save-dir DIR: save folder (instead of %LOCALAPPDATA%/ELYMON)
    bool continueGame = false;    // --continue: start by loading the save (like Continue)
    int saveAtFrame = -1;         // --save-at-frame N: save the run at frame N
    float autosaveSeconds = 0.0f; // --autosave-seconds S: auto-save period (default 60)
    bool discord = false;         // --discord: Discord Rich Presence in a dev run too (they are silent by default)
    bool openPause = false;       // --open-pause: with --quickstart, open the Pause menu (screenshots)
    bool openNewGameConfirm = false; // --confirm-new-game: Main Menu with the New Game warning open
};

// Owns every system and runs the main loop: input -> update -> render.
class Game {
public:
    explicit Game(GameConfig config, LaunchOptions options = {});
    int Run();

private:
    enum class Command {
        None,
        NewGame,       // opens the starter pet selection
        StartRun,      // starter chosen
        OpenSettings,
        OpenCrafting,
        TradeLot,
        BuyPet,        // Shop > Pets > Buy
        CloseOverlay,
        EquipPet,      // Pet Collection > Equip Pet
        UnlockMythical,  // Pet Collection > Mythical Pets > Unlock
        Craft,
        ToMainMenu,
        Respawn,
        ToggleFullscreen,
        Quit,
        SaveGame,      // Pause > Save Game
        SaveAndMenu,   // Pause / Death Screen > Save & Return to Menu
        Continue       // Main Menu > Continue
    };

    // Demo Save System (docs/SAVE_SYSTEM.md).
    static constexpr float kAutosaveSeconds = 60.0f;
    bool SavingAllowed() const;
    // Playing, or the World Map open over it (2026-12-22: the map does not stop the world).
    bool WorldRunning() const { return states_.Current() == GameState::Playing || states_.Current() == GameState::WorldMap; }
    void ReportSave(const std::string& error, bool announce);  // log line and message; an empty error = saved
    bool SaveGameNow(bool announce);   // false when saving is off or the write failed (message shown)
    void ContinueGame();
    bool ApplyLoadedSave(const nlohmann::json& data, std::string* error);
    void EnterLoadedRun();

    void DrawLoadingFrame(float done);  // 0..1; at most 30 a second, so loading does not wait for the screen
    void SetUpHudDemo();
    bool BossTestPicksPet() const;  // --spawn-boss without --quickstart: choose the pet first
    // Boss, Celestial and Ride Test: the Pet Collection swaps to any of the 48 forms at once.
    bool AnyPetTest() const { return !options_.spawnBoss.empty() || !options_.celestialTest.empty() || options_.rideTest; }
    void SetUpBossTest();           // after the run starts: spawn the boss, Lv 50 player, Lv 40 pet
    struct CelestialSpec { int biome = -1, tier = -1, level = 0; };  // biome -1 = unreadable
    CelestialSpec ParseCelestialTest() const;  // --celestial-test
    // VFX Lab (--vfx-lab): pet Lv 40 with every rank, beside the practice targets, unlimited casting.
    void SetUpVfxLab(const std::string& petId);
    void UpdateVfxLab();
    void UpdateBenchScript();  // --bench-cast / --bench-quality
    void UpdateLabSheet();   // --lab-sheet: sets up pet after pet, casts key after key
    void CaptureLabSheet();
    void UpdateBossSheet();  // --boss-sheet: forces move after move with the player at a fair distance
    void CaptureBossSheet();
    void DrawVfxLabOverlay(ui::Context& ctx);
    void SaveSettingsNow();
    void UpdatePresence();  // Discord Rich Presence: tells it what the player is doing now
    void ApplyFrameLimit();
    void CaptureScreenshotIfRequested();
    void HandleGlobalInput();
    void HandleDevTools();
    void Update(float dt);
    void UpdateGameplay(float dt);
    void UpdateMenuCamera(float dt);
    void Render(float dt);
    void ExecuteCommand();
    void StartNewGame(const std::string& petId, const std::string& playerName);
    ui::Context MakeUIContext(float dt) const;
    void ApplyEnvironmentFlags();  // --time, --weather
    RenderScene MakeScene(bool inSession) const;

    // Declaration order matters: the window is created first and destroyed last,
    // so GPU and audio resources are released while it still exists.
    GameConfig config_;
    LaunchOptions options_;
    EquipmentConfig equipmentConfig_;
    PetDatabase pets_;
    WildlifeDatabase wildlifeDb_;
    BossDatabase bossDb_;
    GameWindow window_;
    AssetManager assets_;
    AudioSystem audio_;
    AmbientAudio ambient_;  // Phase 4A environment sound
    EnvironmentSystem environment_;  // day & night, weather (presentation only, never saved)
    GraphicsOptions Graphics() const;  // the settings, with the dev flags on top
    InputManager input_;
    GameStateManager states_;
    GameSettings settings_;

    World world_;
    GameSession session_;
    SaveManager saves_;
    float autosaveTimer_ = 0.0f;
    CameraController camera_;
    CameraController menuCamera_;
    WorldAntiAliasing worldAa_;  // after window_: its GPU objects are freed before the window closes
    WorldPost worldPost_;  // lighting, bloom, fog, colour grading of the world layer
    WorldRenderer worldRenderer_;
    Minimap minimap_;  // Phase 4A: minimap + World Map picture
    std::future<Minimap::Picture> mapJob_;  // next biome layout's picture (worker thread)
    int mapJobIndex_ = -1;
    int mapRevision_ = -1;
    void SyncMinimap();

    MainMenu mainMenu_;
    PauseMenu pauseMenu_;
    SettingsMenu settingsMenu_;
    CraftingMenu craftingMenu_;
    ShopMenu shopMenu_;
    PetCollectionScreen petCollection_;
    DialogueScreen dialogue_;  // NPCs & Quests (2026-12-16)
    JournalScreen journal_;
    BestiaryScreen bestiary_;
    std::vector<ShopOffer> shopOffers_;
    int pendingOffer_ = -1;
    DeathScreen deathScreen_;
    InventoryScreen inventoryScreen_;
    enum class BuildMode { Closed, Menu, Place, Remove, Chest };
    BuildMode buildMode_ = BuildMode::Closed;
    BuildingKind buildKind_ = BuildingKind::Spike;
    int chestId_ = -1;
    std::array<ui::Scroll, 2> chestScroll_;  // open chest: the bag beside it, the chest itself
    void DrawBuildingUI(ui::Context& ctx);
    Vector2 BuildPoint() const;
    bool inventoryOpen_ = false;  // Phase 4C-1: an overlay that does not pause the world
    // Player Equipment update (2026-12-14): the Shop is a non-pausing overlay too, opened from the HUD Shop button.
    bool shopOpen_ = false;
    // Celestial Test (2026-12-15): K cycles the player's armour (none, Leather ... Celestial), kept over respawns.
    int testArmor_ = 0;
    void WearTestArmor(bool announce);
    ui::ButtonAnim shopButton_, bestiaryButton_;
    void OpenShopOverlay();
    void OpenBestiary(int group = 0);
    bool OverInventory(const ui::Context& ctx) const;  // on the open inventory or its Statistics tables
    bool OverShop(const ui::Context& ctx, Vector2 mouse) const;  // on the open Shop: the HUD under it takes nothing
    void OpenDialogue(int npc, int page = 0);
    void CloseDialogue();
    void DrawQuestUI(ui::Context& ctx);
    Rectangle MinimapRect(const ui::Context& ctx) const;
    Rectangle ShopButtonRect(const ui::Context& ctx) const;
    Rectangle BestiaryButtonRect(const ui::Context& ctx) const;  // right under it
    void DrawHudButtons(ui::Context& ctx);
    bool HudButton(ui::Context& ctx, Rectangle r, ui::ButtonAnim& anim, bool active, const char* sprite, const char* label, const char* tooltip);
    // Minimap (2026-12-14): wheel zoom, click = waypoint (world point), right click clears it.
    static constexpr float kMinimapSpan = 3200.0f;   // world units across the minimap at zoom 1
    static constexpr float kWaypointReach = 180.0f;  // "Waypoint reached" within this distance
    Minimap::Markers MapMarkers() const;
    bool OverMinimap(const ui::Context& ctx, Vector2 mouse) const;
    void UpdateMinimapInput(const ui::Context& ctx, Vector2 mouse, float dt);
    void DrawWaypointGuide(ui::Context& ctx);
    StarterSelect starterSelect_;
    HUD hud_;
    GalleryScene gallery_;
    bool galleryActive_ = false;
    std::vector<std::string> sfxLog_;  // --log-sfx
    long long frameIndex_ = 0;

    Command pending_ = Command::None;
    ToolKind pendingTool_ = ToolKind::Sword;
    ItemId pendingItem_ = ItemId::None;
    float time_ = 0.0f;
    float feedPromptSince_ = -1.0f;  // when the "G Feed Meat" banner became due; it shows for kFeedPromptSeconds
    bool mountTapArmed_ = false;  // Left Ctrl pressed with no other key since: its release gets on / off the mount
    bool panelOpenedThisFrame_ = false;  // the J / L that opened the Journal / Bestiary must not close it in the same frame
    static constexpr float kFeedPromptSeconds = 5.0f;
    float fade_ = 1.0f;
    float hintTimer_ = 0.0f;
    float lastFrameMs_ = 0.0f;
    ui::Cursor cursor_;
    ui::Sound uiCue_ = ui::Sound::None;  // this frame's menu sound, played once after the frame's command (PlayUiCue)
    ui::Sound CommandSound(Command command, ui::Sound asked) const;
    void PlayUiCue();
    bool quit_ = false;
    // VFX Lab state (visual tools only).
    bool labActive_ = false;
    bool labPaused_ = false;
    bool labOverlay_ = false;   // H: real skill ranges
    int labSpeed_ = 0;         // T: 1x / 0.5x / 0.25x
    char labReplayKey_ = 'R';
    int labPet_ = 0;
    int labSlot_ = 0;          // weapon in hand, kept when the lab pet changes
    bool labSecondRow_ = false;  // K: the other weapons are on the hotbar
    std::vector<std::string> sheetPets_;  // --lab-sheet: still to do, last one first
    int sheetKey_ = 0, sheetFrame_ = 0;
    int sheetWait_ = 0;                      // --boss-sheet: frames spent waiting for the move
    int sheetStruck_ = 0, sheetComing_ = 0;  // --boss-sheet: blows landed / still coming, last frame
    bool sheetWarned_ = false;  // --boss-sheet: the warning of this move is in the picture
    Image sheet_{};
    // Benchmark (D7, development only).
    double startupMs_ = 0.0;
    float labPeriodTimer_ = 0.0f;
    float benchCastTimer_ = 0.0f, benchQualityTimer_ = 0.0f;
    double minimizedSince_ = -1.0;  // window minimized: no drawing, world sounds paused
    std::vector<std::pair<std::string, double>> startupPhases_;
    // Discord Rich Presence. The facts are kept between updates: a biome counts once it is clearly entered, and the
    // boss keeps its name while the battle track holds.
    DiscordPresence presence_;
    PresenceFacts presenceFacts_;
    PresenceActivity presenceShown_;
    bool presenceInRun_ = false, presenceConnected_ = false;
    double presenceNext_ = 0.0;
    struct BenchPeaks {
        int particles = 0, voices = 0, projectiles = 0, zones = 0, decals = 0;
        double wallSeconds = 0.0, cpuSeconds = 0.0;
        double memStartMB = 0.0, memEndMB = 0.0, memPeakMB = 0.0, privateStartMB = 0.0, privateEndMB = 0.0;
        double privatePeakMB = 0.0;
        int stalls = 0;              // frames > 100 ms by the wall clock (window event loop blocked)
        double stallSeconds = 0.0;
    };
    void WriteBenchReport(std::vector<float>& frameMs, std::vector<float>& updateMs, const BenchPeaks& peaks);
};

}  // namespace elymon
