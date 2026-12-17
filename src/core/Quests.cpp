// NPCs & Quests (2026-12-16): the twelve quest givers, their quest chains and the quest book (progress, turn-in,
// Biome Shift hold, save). Rewards and placement live in src/core/NpcActions.cpp. Design: docs/NPC_QUEST_DESIGN.md.
// Numbers are trial numbers.
#include "core/Quests.h"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "core/MathUtils.h"

namespace elymon {

using json = nlohmann::json;

const char* QuestTypeName(QuestType type) {
    switch (type) {
        case QuestType::Hunting: return "Hunting";
        case QuestType::Gathering: return "Gathering";
        case QuestType::Exploration: return "Exploration";
        case QuestType::Boss: return "Boss Challenge";
    }
    return "Quest";
}

namespace {

QuestDef Hunt(std::string id, std::string title, std::string objective, std::vector<std::string> targets, int count, int level,
              int gold, int exp, int petExp, ItemId reward, int rewardCount, std::string offer, std::string thanks,
              QuestType type = QuestType::Hunting) {
    QuestDef q;
    q.id = std::move(id);
    q.title = std::move(title);
    q.objective = std::move(objective);
    q.type = type;
    q.targets = std::move(targets);
    q.count = count;
    q.level = level;
    q.gold = gold;
    q.expPct = exp;
    q.petExpPct = petExp;
    q.rewardItem = reward;
    q.rewardCount = rewardCount;
    q.offer = std::move(offer);
    q.thanks = std::move(thanks);
    return q;
}

QuestDef Boss(std::string id, std::string title, std::string objective, std::vector<std::string> targets, int count, int level,
              int gold, int exp, int petExp, ItemId reward, int rewardCount, std::string offer, std::string thanks) {
    return Hunt(std::move(id), std::move(title), std::move(objective), std::move(targets), count, level, gold, exp, petExp, reward,
                rewardCount, std::move(offer), std::move(thanks), QuestType::Boss);
}

QuestDef Gather(std::string id, std::string title, std::string objective, ItemId item, int count, int level, int gold, int exp,
                int petExp, ItemId reward, int rewardCount, std::string offer, std::string thanks) {
    QuestDef q = Hunt(std::move(id), std::move(title), std::move(objective), {}, count, level, gold, exp, petExp, reward, rewardCount,
                      std::move(offer), std::move(thanks), QuestType::Gathering);
    q.item = item;
    return q;
}

QuestDef Explore(std::string id, std::string title, std::string objective, int level, int gold, int exp, std::string offer,
                 std::string thanks) {
    return Hunt(std::move(id), std::move(title), std::move(objective), {}, 1, level, gold, exp, 0, ItemId::None, 0, std::move(offer),
                std::move(thanks), QuestType::Exploration);
}

std::vector<NpcDef> BuildTable() {
    std::vector<NpcDef> t;
    auto npc = [&](std::string id, std::string name, std::string role, std::string kind, Biome biome, std::string greeting,
                   std::string busy, std::string ready, std::string done, std::string locked) -> NpcDef& {
        NpcDef d;
        d.id = std::move(id);
        d.name = std::move(name);
        d.role = std::move(role);
        d.kind = std::move(kind);
        d.biome = biome;
        d.greeting = std::move(greeting);
        d.busy = std::move(busy);
        d.ready = std::move(ready);
        d.done = std::move(done);
        d.locked = std::move(locked);
        t.push_back(std::move(d));
        return t.back();
    };

    // --- Verdant Forest: hunting + boss / gathering + exploration ---
    npc("forest_ranger", "Forest Ranger", "Quest Giver", "Red Fox", Biome::VerdantForest,
        "Hey there, traveller! The forest is our home. Let's keep it safe together!",
        "Still on the trail? The forest is counting on you.",
        "You're back! I can tell from that grin - it's done, isn't it?",
        "Thanks to you, the Verdant Forest sleeps soundly. Drop by any time, partner!",
        "You've got spirit! Grow a little stronger and I'll have work for you.")
        .quests = {
            Hunt("ranger_wolves", "Defeat Forest Wolves", "Defeat Wolves", {"wolf"}, 8, 1, 300, 15, 10, ItemId::None, 0,
                 "Wolf packs keep circling the trails near camp. Thin them out before they reach the travellers.",
                 "Ha! The trails are quiet again. Here, you earned every coin."),
            Boss("ranger_elites", "Kings of the Canopy", "Defeat Elite beasts (Bear, Tiger, Jaguar)", {"bear", "tiger", "jaguar"}, 2, 18,
                 800, 30, 20, ItemId::GuardianEmblem, 1,
                 "Something big stalks the deep woods - bears, tigers, even a jaguar. Elite beasts. Bring down two of them.",
                 "Two kings of the canopy... you're braver than most rangers I know."),
            Boss("ranger_brambleback", "The Thorn-Backed Boar", "Defeat Brambleback (Sub-Boss)", {"brambleback"}, 1, 25, 1500, 45, 30,
                 ItemId::ElementalCore, 1,
                 "Brambleback is tearing up the forest with its thorns again. It's a Sub-Boss - take your strongest pet.",
                 "Brambleback won't trouble the forest for a while. The whole forest owes you!"),
        };
    npc("herbalist", "Herbalist", "Quest Giver", "Myconid", Biome::VerdantForest,
        "Oh! A visitor... the mushrooms whispered you'd come. Would you help an old spore?",
        "Mm, take your time. Good herbs never hurry.",
        "Oh my, what a lovely smell! You found everything, didn't you?",
        "My satchel is full and my heart is fuller. Thank you, dear friend.",
        "Hmm, the woods are still a little wild for you. Come back when you've grown.")
        .quests = {
            Gather("herb_berries", "Collect Forest Herbs", "Bring Berries", ItemId::Berries, 15, 1, 200, 10, 10, ItemId::HealingSalve, 2,
                   "My remedies need fresh berries from the forest bushes. Could you gather fifteen for me?",
                   "Lovely and ripe! These will make wonderful salves - take a couple."),
            Explore("herb_ruins", "The Mossy Ruins", "Visit the marked ruins", 5, 250, 12,
                    "Deep in the forest stand old ruins wrapped in moss. Are the glowcaps still growing there? I'll mark the way on your map.",
                    "Glowcaps still glowing? Oh, wonderful news!"),
            Gather("herb_shards", "Spirit Sap", "Bring Elemental Shards", ItemId::ElementalShard, 2, 12, 600, 20, 15, ItemId::HealingSalve, 4,
                   "A rare tonic needs the spark of Elemental Shards. Wild beasts sometimes carry them...",
                   "Such a bright spark! This tonic will heal half the forest."),
        };

    // --- Frozen Tundra: exploration + hunting / gathering + boss ---
    npc("arctic_explorer", "Arctic Explorer", "Quest Giver", "Arctic Wolf", Biome::FrozenTundra,
        "Brrr-illiant to see a new face out here! Ready for an adventure on the ice?",
        "The tundra doesn't forgive slow feet. Keep moving!",
        "Your fur's all frosty - you did it, didn't you? Tell me everything!",
        "We've charted every frozen corner together. You're a true explorer!",
        "The ice out here would freeze you solid. Get stronger first, friend!")
        .quests = {
            Explore("arctic_edge", "Edge of the Ice", "Reach the marked landmark", 5, 300, 12,
                    "There's an old landmark out on the ice I've been trying to chart. Reach it and tell me what you see!",
                    "Ha! So it IS still standing. My map is finally complete there."),
            Hunt("arctic_wolves", "Pack of the Pale Moon", "Defeat Snow Wolves", {"snow_wolf"}, 8, 10, 500, 20, 15, ItemId::None, 0,
                 "Snow Wolves have been raiding my supply caches. Eight of them should teach the pack a lesson.",
                 "My caches are safe again. Supper's on me tonight!"),
            Hunt("arctic_leopards", "Ghosts of the Snow", "Defeat Snow Leopards", {"snow_leopard"}, 3, 18, 800, 30, 20,
                 ItemId::GuardianEmblem, 1,
                 "Snow Leopards move like ghosts out here. Three of them have been stalking explorers. Can you handle it?",
                 "Three ghosts, gone! You're the bravest explorer I've ever met."),
        };
    npc("crystal_researcher", "Crystal Researcher", "Quest Giver", "Snowy Owl", Biome::FrozenTundra,
        "Hoo... these crystals hold ancient power. Do you feel them humming?",
        "Patience. Research rewards the careful.",
        "Hoo! Your results are in, I see. Let me take a look...",
        "My notes are complete. You've earned a place in my research, friend.",
        "Fascinating... but you're not ready for the deep cold yet. Return when you've grown.")
        .quests = {
            Gather("crystal_berries", "Frostberry Samples", "Bring Frost Berries", ItemId::FrostBerry, 10, 5, 300, 12, 10, ItemId::None, 0,
                   "Frost Berries grow where the crystals' cold is strongest. Ten samples would help my study.",
                   "Perfectly frozen samples. Hoo, excellent work."),
            Boss("crystal_bear", "A Giant of the Ice", "Defeat a Polar Bear (Elite)", {"polar_bear"}, 1, 18, 900, 30, 20,
                 ItemId::CelestialShard, 2,
                 "The Polar Bears here grow huge near the crystals. Defeat one so I can study what the cold does to them.",
                 "Remarkable... the crystal cold truly makes them stronger. Thank you."),
            Boss("crystal_rimefang", "Heart of Rimefang", "Defeat Rimefang (Sub-Boss)", {"rimefang"}, 1, 25, 1500, 45, 30,
                 ItemId::CrystalEssence, 1,
                 "Rimefang, the frost wolf, carries a crystal at its heart. Defeat it - carefully - and my research can continue.",
                 "The heart of Rimefang... hoo, my hands are shaking. A true discovery!"),
        };

    // --- Shadow Woods: hunting + boss / exploration + gathering ---
    npc("shadow_warden", "Shadow Warden", "Quest Giver", "Black Lynx", Biome::ShadowWoods,
        "...You walk quietly. Good. The shadows... they hide more than you think.",
        "Stay sharp. The dark is watching.",
        "It's done. I can smell it on you.",
        "The woods are calmer. I owe you, outsider.",
        "You'd be lost in these woods. Come back stronger.")
        .quests = {
            Hunt("warden_bats", "Silence the Night Wings", "Defeat Bats", {"bat"}, 10, 8, 400, 18, 12, ItemId::None, 0,
                 "Bat swarms screech through the old paths at night. Silence ten of them.",
                 "Quiet at last. Good."),
            Hunt("warden_spiders", "Webs in the Dark", "Defeat Spiders or Tarantulas", {"spider", "tarantula"}, 8, 12, 600, 22, 15,
                 ItemId::None, 0,
                 "Webs are choking the ancient grounds. Spiders, tarantulas... burn their nests out. Eight should do.",
                 "The paths are clear. You fight well, outsider."),
            Boss("warden_duskweaver", "The Duskweaver", "Defeat Duskweaver (Sub-Boss)", {"duskweaver"}, 1, 25, 1500, 45, 30,
                 ItemId::GuardianEmblem, 2,
                 "The Duskweaver splits itself into shadows. Strike the real one. Only then will these woods breathe again.",
                 "The Duskweaver is gone. The shadows... are only shadows again."),
        };
    npc("ancient_scholar", "Ancient Scholar", "Quest Giver", "Spirit Raven", Biome::ShadowWoods,
        "Caw... a seeker of knowledge? These woods remember an age long forgotten.",
        "Knowledge waits for no one, yet rewards the patient.",
        "Caw! You return with knowledge. Show me, show me!",
        "Every page restored. The old age will not be forgotten, thanks to you.",
        "The old secrets are dangerous to the unprepared. Grow, then return.")
        .quests = {
            Explore("scholar_ruins", "The Forgotten Ruins", "Visit the marked ruins", 8, 400, 15,
                    "Beyond the twisted trees lie ruins of the old age. I've marked them on your map. Tell me they still stand.",
                    "They stand! Caw, my theories were right all along."),
            Gather("scholar_grubs", "Lights of the Underwood", "Bring Glow Grubs", ItemId::GlowGrub, 10, 10, 450, 18, 12, ItemId::None, 0,
                   "Glow Grubs light the old texts without burning them. Ten would let me read through the night.",
                   "Such soft light! The old words are glowing again."),
            Gather("scholar_silk", "Silken Pages", "Bring Silk", ItemId::Silk, 12, 14, 700, 25, 15, ItemId::CelestialShard, 1,
                   "The ancient book is falling apart. Spider silk can bind its pages. Twelve threads, please.",
                   "Bound and whole again. Take this shard - the book insists."),
        };

    // --- Golden Dunes: gathering + hunting / exploration + boss ---
    npc("desert_merchant", "Desert Merchant", "Shop & Quest", "Human", Biome::GoldenDunes,
        "Welcome, welcome! Hidden treasures await the brave... and the well supplied!",
        "Business can wait, but sandstorms won't!",
        "My favourite customer returns! Let's see what you've got.",
        "My best partner! The caravans sing your name, friend.",
        "The dunes swallow the unready. Come back when you're tougher - I'll be here!")
        .quests = {
            Gather("merchant_cactus", "Lost Caravan Goods", "Bring Cactus Fruit", ItemId::CactusFruit, 12, 10, 450, 15, 10, ItemId::None, 0,
                   "A sandstorm scattered my cactus fruit all over the dunes. Bring me twelve and I'll pay well!",
                   "Fresh and juicy! My customers will be thrilled."),
            Hunt("merchant_hyenas", "Caravan Raiders", "Defeat Hyenas", {"hyena"}, 8, 12, 600, 22, 15, ItemId::None, 0,
                 "Hyenas keep raiding my caravans at night. Chase off eight of them and the road is safe again.",
                 "No more raiders! The caravans roll on, thanks to you."),
            Gather("merchant_eggs", "Rare Eggs for a Rare Buyer", "Bring Desert Eggs", ItemId::DesertEgg, 6, 15, 900, 25, 15,
                   ItemId::HealingSalve, 5,
                   "A collector in the far east wants Desert Eggs. Six of them - careful, they're fragile!",
                   "Not a crack on them! Here's your share, and a little extra."),
        };
    npc("treasure_hunter", "Treasure Hunter", "Quest Giver", "Desert Scarab", Biome::GoldenDunes,
        "Hah! Another treasure seeker? There's more than sand under these dunes!",
        "Dig deeper, partner! Gold doesn't find itself.",
        "That sparkle in your eye... you found something, didn't you?",
        "Partners for life! Every ruin's been opened. What a haul!",
        "Whoa there - ruins this old bite back. Toughen up first!")
        .quests = {
            Explore("hunter_ruins", "Ruins Beneath the Sand", "Reach the marked ruins", 10, 500, 18,
                    "My map shows ruins half buried in the dunes. Go have a look - I'll mark the spot!",
                    "Real ruins! I knew this old map was worth every coin."),
            Boss("hunter_guardians", "Guardians of the Dunes", "Defeat an Elite beast (Lion, Rhino, Elephant)",
                 {"lion", "rhino", "elephant"}, 1, 20, 1000, 30, 20, ItemId::GuardianEmblem, 1,
                 "Big beasts guard the best digging spots. A lion, a rhino, an elephant... beat one and we dig in peace.",
                 "The way is clear! Grab a shovel, partner."),
            Boss("hunter_scorpion", "The Sandscar Scorpion", "Defeat Sandscar Scorpion (Sub-Boss)", {"sandscar_scorpion"}, 1, 28,
                 1800, 45, 30, ItemId::ElementalCore, 1,
                 "The Sandscar Scorpion sits on the biggest treasure in the dunes. Defeat it and we'll both be rich!",
                 "Rich! We're rich! Here's your half - well, your fair share."),
        };

    // --- Azure Coast: exploration + hunting / gathering + boss ---
    npc("sea_explorer", "Sea Explorer", "Quest Giver", "Sea Otter", Biome::AzureCoast,
        "Ahoy! The ocean is vast... let's uncover its secrets!",
        "Keep your spyglass up and your paws wet!",
        "Ahoy, you're back! Report, crewmate!",
        "We've sailed every tide together. Finest crewmate I've ever had!",
        "Those waves would toss you about like a cork! Come back stronger, matey.")
        .quests = {
            Explore("sea_lighthouse", "The Old Lighthouse Ruins", "Reach the marked landmark", 12, 500, 18,
                    "Through my spyglass I spotted old ruins along the coast. Go see what's there - I've marked it!",
                    "Ruins by the sea! That's going in my logbook."),
            Hunt("sea_crabs", "Crab Invasion", "Defeat Crabs", {"crab", "blue_crab"}, 10, 12, 550, 20, 15, ItemId::None, 0,
                 "Crabs have taken over my favourite beach. Ten of them - show them who's captain!",
                 "My beach is mine again! Three cheers for you!"),
            Hunt("sea_eels", "Shocking Waters", "Defeat Electric Eels", {"electric_eel"}, 6, 18, 850, 28, 20, ItemId::CelestialShard, 1,
                 "Electric Eels are zapping every swimmer near the reef. Six of them, and mind the sparks!",
                 "No more zaps! The reef is safe for swimming again."),
        };
    npc("marine_researcher", "Marine Researcher", "Quest Giver", "Tide Sprite", Biome::AzureCoast,
        "Hello... the tide brought you here. Will you help me study the sea?",
        "Like the tide, it comes in time.",
        "The sea whispered you'd succeed... and so you have.",
        "The sea sings softly now. Thank you, gentle friend.",
        "The deep currents are strong. Please come back when you're ready.")
        .quests = {
            Gather("marine_fish", "Samples from the Shallows", "Bring Fish", ItemId::Fish, 10, 12, 500, 18, 12, ItemId::None, 0,
                   "I study the little fish of the shallows. Could you bring me ten?",
                   "Thank you... they'll swim back to the sea when I'm done."),
            Gather("marine_shells", "Shell Song", "Bring Shells", ItemId::Shell, 8, 15, 650, 22, 15, ItemId::HealingSalve, 3,
                   "Every shell remembers a song of the sea. Eight shells would let me hear them all.",
                   "Listen... can you hear the sea singing?"),
            Boss("marine_reefbreaker", "The Reefbreaker", "Defeat Reefbreaker (Sub-Boss)", {"reefbreaker"}, 1, 28, 1800, 45, 30,
                 ItemId::CrystalEssence, 1,
                 "The Reefbreaker is crushing the coral far out at sea. Please... the reef can't take much more.",
                 "The coral is already growing back. The sea thanks you, and so do I."),
        };

    // --- Inferno Highlands: hunting + exploration / gathering + boss ---
    npc("flame_sentinel", "Flame Sentinel", "Quest Giver", "Ember Drake", Biome::InfernoHighlands,
        "Halt. The flames never fade. Prepare yourself if you mean to walk these lands.",
        "Duty does not rest. Neither should you.",
        "You return unburnt. Speak - is it done?",
        "You have the heart of a dragon. The Highlands honour you.",
        "These fires would turn you to ash. Return when you are worthy.")
        .quests = {
            Hunt("sentinel_toads", "Cinder Toad Cull", "Defeat Cinder Toads", {"cinder_toad"}, 8, 15, 700, 22, 15, ItemId::None, 0,
                 "Cinder Toads spit embers on my patrol routes. Cull eight of them.",
                 "The routes are clear. Acceptable work."),
            Explore("sentinel_watch", "The Caldera Watch", "Reach the marked landmark", 15, 700, 20,
                    "Our old watch post has gone silent. Reach it and confirm it still stands. I have marked it.",
                    "It still stands. Good. The Highlands remain watched."),
            Hunt("sentinel_salamanders", "Ash and Ember", "Defeat Salamanders", {"salamander"}, 10, 20, 1000, 30, 20,
                 ItemId::GuardianEmblem, 1,
                 "Salamanders swarm the lava fields and grow bolder each day. Ten of them. Do not falter.",
                 "You did not falter. I am... impressed."),
        };
    npc("dragon_hunter", "Dragon Hunter", "Quest Giver", "Human", Biome::InfernoHighlands,
        "Name's not important. What matters is the hunt. You any good with a blade?",
        "A hunter finishes the job. Go.",
        "Back in one piece? Then it's done. Good.",
        "We hunted the greatest beast of all. It's been an honour, hunter.",
        "You'd be dragon food out there. Train, then talk to me.")
        .quests = {
            Gather("dragonhunter_embers", "Fuel for the Forge", "Bring Embers", ItemId::Ember, 10, 15, 700, 20, 12, ItemId::None, 0,
                   "My blade needs re-forging, and only Embers burn hot enough. Ten of them.",
                   "That'll do. The blade will sing again."),
            Boss("dragonhunter_beetles", "Molten Shells", "Defeat Magma Beetles (Elite)", {"magma_beetle"}, 2, 22, 1100, 32, 22,
                 ItemId::GuardianEmblem, 1,
                 "Magma Beetles have shells harder than my armour. Crack two of them open and bring back proof you can hunt.",
                 "Two shells cracked. You're a real hunter."),
            Boss("dragonhunter_cindermaw", "Cindermaw", "Defeat Cindermaw (Sub-Boss)", {"cindermaw"}, 1, 30, 2000, 45, 30,
                 ItemId::ElementalCore, 1,
                 "Cindermaw guards the way to the dragon. Kill it, and the Inferno Heart is ours.",
                 "Cindermaw is ash. Now we hunt the real prey."),
            Boss("dragonhunter_dragon", "The Infernal Dragon", "Defeat the Infernal Dragon (Main Boss)", {"infernal_dragon"}, 1, 40, 4000,
                 60, 40, ItemId::CrystalEssence, 2,
                 "The Infernal Dragon. Offer an Inferno Heart at the Inferno Altar and it will come. This is the hunt of a lifetime.",
                 "...It's over. The greatest hunt of all. Take this - you've earned it more than anyone."),
        };
    return t;
}

}  // namespace

const std::vector<NpcDef>& NpcTable() {
    static const std::vector<NpcDef> table = BuildTable();
    return table;
}

int NpcIndex(const std::string& id) {
    const auto& t = NpcTable();
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (t[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

void QuestBook::Reset() {
    npcs_ = {};
    log_.clear();
}

const QuestDef* QuestBook::Current(int npc) const {
    if (npc < 0 || npc >= kNpcCount) return nullptr;
    const auto& quests = NpcTable()[static_cast<std::size_t>(npc)].quests;
    const int step = Npc(npc).step;
    return step >= 0 && step < static_cast<int>(quests.size()) ? &quests[static_cast<std::size_t>(step)] : nullptr;
}

int QuestBook::Progress(int npc, const Inventory& items) const {
    const QuestDef* q = Current(npc);
    if (q == nullptr) return 0;
    const int have = q->type == QuestType::Gathering ? items.Count(q->item) : Npc(npc).progress;
    return std::clamp(have, 0, q->count);
}

QuestState QuestBook::State(int npc, int playerLevel, const Inventory& items) const {
    const QuestDef* q = Current(npc);
    if (q == nullptr) return QuestState::Finished;
    const NpcRecord& r = Npc(npc);
    if (!r.active) return playerLevel >= q->level ? QuestState::Available : QuestState::Locked;
    return Progress(npc, items) >= q->count ? QuestState::Ready : QuestState::Active;
}

bool QuestBook::Accept(int npc, int playerLevel, Vector2 target) {
    const QuestDef* q = Current(npc);
    if (q == nullptr || Npc(npc).active || playerLevel < q->level) return false;
    NpcRecord& r = MutableNpc(npc);
    r.active = true;
    r.progress = 0;
    r.target = target;
    AddLog(0, npc, q->id);
    return true;
}

bool QuestBook::Abandon(int npc) {
    const QuestDef* q = Current(npc);
    if (q == nullptr || !Npc(npc).active) return false;
    NpcRecord& r = MutableNpc(npc);
    r.active = false;
    r.progress = 0;
    AddLog(1, npc, q->id);
    return true;
}

const QuestDef* QuestBook::TurnIn(int npc, int playerLevel, Inventory& items) {
    if (State(npc, playerLevel, items) != QuestState::Ready) return nullptr;
    const QuestDef* q = Current(npc);
    if (q->type == QuestType::Gathering) items.Remove(q->item, q->count);  // Ready: the bag holds them all
    NpcRecord& r = MutableNpc(npc);
    r.active = false;
    r.progress = 0;
    ++r.step;  // before any reward is paid: the same quest can never be turned in twice
    AddLog(2, npc, q->id);
    return q;
}

void QuestBook::OnKill(const std::string& id) {
    for (int i = 0; i < kNpcCount; ++i) {
        const QuestDef* q = Current(i);
        NpcRecord& r = MutableNpc(i);
        if (q == nullptr || !r.active || (q->type != QuestType::Hunting && q->type != QuestType::Boss)) continue;
        if (std::find(q->targets.begin(), q->targets.end(), id) != q->targets.end()) r.progress = std::min(q->count, r.progress + 1);
    }
}

void QuestBook::OnReach(Vector2 player) {
    for (int i = 0; i < kNpcCount; ++i) {
        const QuestDef* q = Current(i);
        NpcRecord& r = MutableNpc(i);
        if (q == nullptr || !r.active || q->type != QuestType::Exploration || r.progress >= 1) continue;
        if (math::Distance(player, r.target) <= kReachRadius) r.progress = 1;
    }
}

bool QuestBook::HoldsShift() const {
    for (const NpcRecord& r : npcs_) {
        if (r.active) return true;
    }
    return false;
}

int QuestBook::ActiveCount() const {
    int n = 0;
    for (const NpcRecord& r : npcs_) n += r.active ? 1 : 0;
    return n;
}

int QuestBook::CompletedCount() const {
    int n = 0;
    for (const NpcRecord& r : npcs_) n += r.step;
    return n;
}

void QuestBook::AddLog(int kind, int npc, const std::string& quest) {
    log_.push_back({kind, npc, quest});
    if (static_cast<int>(log_.size()) > kLogSize) log_.erase(log_.begin());
}

json QuestBook::Save() const {
    json npcs = json::array();
    for (int i = 0; i < kNpcCount; ++i) {
        const NpcRecord& r = Npc(i);
        json n = {{"id", NpcTable()[static_cast<std::size_t>(i)].id}, {"placed", r.placed}, {"x", r.position.x}, {"y", r.position.y},
                  {"step", r.step}, {"active", r.active}, {"progress", r.progress}};
        if (r.active) n["target"] = {r.target.x, r.target.y};
        npcs.push_back(std::move(n));
    }
    json log = json::array();
    for (const LogEntry& e : log_) log.push_back({{"kind", e.kind}, {"npc", NpcTable()[static_cast<std::size_t>(e.npc)].id}, {"quest", e.quest}});
    return {{"npcs", std::move(npcs)}, {"log", std::move(log)}};
}

bool QuestBook::Load(const json& data, std::string* error) {
    auto fail = [&](const std::string& what) {
        if (error != nullptr) *error = "quests: " + what;
        return false;
    };
    if (!data.is_object() || !data.contains("npcs") || !data["npcs"].is_array()) return fail("wrong shape");
    std::array<NpcRecord, kNpcCount> npcs{};
    std::array<bool, kNpcCount> seen{};
    for (const json& n : data["npcs"]) {
        if (!n.is_object() || !n.contains("id") || !n["id"].is_string()) return fail("npc without id");
        const int i = NpcIndex(n["id"].get<std::string>());
        if (i < 0) continue;  // an NPC of a later version: ignored
        if (seen[static_cast<std::size_t>(i)]) return fail("npc listed twice");
        seen[static_cast<std::size_t>(i)] = true;
        NpcRecord& r = npcs[static_cast<std::size_t>(i)];
        r.placed = n.value("placed", false);
        r.position = {n.value("x", 0.0f), n.value("y", 0.0f)};
        const int chain = static_cast<int>(NpcTable()[static_cast<std::size_t>(i)].quests.size());
        r.step = std::clamp(n.value("step", 0), 0, chain);
        r.active = n.value("active", false) && r.step < chain;
        r.progress = std::max(0, n.value("progress", 0));
        if (r.active && n.contains("target") && n["target"].is_array() && n["target"].size() == 2) {
            r.target = {n["target"][0].get<float>(), n["target"][1].get<float>()};
        }
    }
    std::vector<LogEntry> log;
    if (data.contains("log") && data["log"].is_array()) {
        for (const json& e : data["log"]) {
            if (!e.is_object()) continue;
            const int npc = NpcIndex(e.value("npc", std::string()));
            if (npc >= 0) log.push_back({std::clamp(e.value("kind", 0), 0, 2), npc, e.value("quest", std::string())});
        }
    }
    npcs_ = npcs;
    log_ = std::move(log);
    return true;
}

}  // namespace elymon
