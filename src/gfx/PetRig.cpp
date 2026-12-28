#include "gfx/PetRig.h"

#include <map>
#include <memory>

#include "core/AssetManager.h"
#include "core/GameFiles.h"
#include "gfx/PetArt.h"
#include "gfx/SvgLite.h"

namespace elymon {

namespace {

std::map<std::string, PetRig>& Registry() {
    static std::map<std::string, PetRig> rigs;
    return rigs;
}

std::string Key(const std::string& petId, const std::string& variant) { return petId + "/" + variant; }

// Design metadata for each authored variant: name, intent and motion personality.
struct VariantInfo {
    const char* petId;
    const char* variant;
    const char* name;
    const char* note;
    Vector2 frontPaw;
    Vector2 backPaw;
    float pawRadius;
    float stride;
    RigMotion motion;
    bool isDefault = false;
    int tailSegments = 4;
};

std::vector<VariantInfo> Variants() {
    std::vector<VariantInfo> list;
    {
        RigMotion m;
        m.earRestDeg = 0.0f;
        m.tailSwayDeg = 10.0f;
        m.hop = 0.08f;
        m.lookDeg = 26.0f;
        list.push_back({"red_fox", "a", "A - Ember Kit", "Round, playful pup: big head, huge brush tail",
                        {0.22f, 0.45f}, {-0.64f, 0.42f}, 0.15f, 0.18f, m});
    }
    {
        RigMotion m;
        m.earRestDeg = -4.0f;
        m.earSpring = 160.0f;
        m.tailSwayDeg = 7.0f;
        m.tailRunDeg = 3.0f;
        m.hop = 0.06f;
        m.lookDeg = 20.0f;
        m.lungeHead = 0.26f;
        list.push_back({"red_fox", "b", "B - Blaze Runner", "Lean, cocky sprinter: long snout, flame-tipped tail",
                        {0.26f, 0.40f}, {-0.76f, 0.37f}, 0.14f, 0.22f, m});
    }
    {
        RigMotion m;
        m.earRestDeg = 4.0f;
        m.earSpring = 90.0f;
        m.tailSwayDeg = 12.0f;
        m.tailLag = 0.14f;
        m.tailSpring = 40.0f;
        m.hop = 0.05f;
        m.breathe = 0.028f;
        m.lookDeg = 30.0f;
        list.push_back({"red_fox", "c", "C - Spirit Ember", "Mystic fire spirit: ember markings, twin-flame tail",
                        {0.22f, 0.46f}, {-0.66f, 0.43f}, 0.15f, 0.17f, m, true});
    }
    // Spirit series (owner approved Red Fox C as the standard, 2026-11-27): each species
    // has its own body plan, a pale face mask, element markings and contrasting eyes.
    {
        RigMotion m;  // Snowy Owl: no legs, wings, owl head swivel, gentle bob
        m.earRestDeg = 0.0f;
        m.earFlattenDeg = 14.0f;
        m.earSpring = 70.0f;
        m.tailSwayDeg = 4.0f;
        m.tailRunDeg = 2.0f;
        m.hop = 0.06f;
        m.breathe = 0.03f;
        m.lookDeg = 55.0f;
        m.headLeadMax = 1.0f;
        m.wingFlapDeg = 38.0f;
        list.push_back({"snowy_owl", "a", "Snowy Owl - Frost Spirit", "Round snow owl, ice-crystal tufts, golden eyes",
                        {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 2});
    }
    {
        RigMotion m;  // Otter: bouncy, playful, thick rudder tail
        m.earSpring = 140.0f;
        m.tailSwayDeg = 9.0f;
        m.tailRunDeg = 6.0f;
        m.tailSpring = 50.0f;
        m.hop = 0.09f;
        m.lookDeg = 32.0f;
        list.push_back({"otter", "a", "Otter - Tide Spirit", "Sleek otter, pale face, wave markings",
                        {0.22f, 0.42f}, {-0.64f, 0.38f}, 0.14f, 0.16f, m, true});
    }
    {
        RigMotion m;  // Pangolin: heavy, slow, sturdy
        m.earSpring = 60.0f;
        m.earFlattenDeg = 8.0f;
        m.tailSwayDeg = 5.0f;
        m.tailRunDeg = 4.0f;
        m.tailSpring = 35.0f;
        m.hop = 0.03f;
        m.headBob = 0.035f;
        m.breathe = 0.03f;
        m.lookDeg = 18.0f;
        list.push_back({"pangolin", "a", "Pangolin - Grove Spirit", "Armoured shingles, moss sprouts, amber glow",
                        {0.18f, 0.50f}, {-0.52f, 0.50f}, 0.15f, 0.12f, m, true, 5});
    }
    {
        RigMotion m;  // Cheetah: fast, alert, long whippy tail
        m.earSpring = 170.0f;
        m.tailSwayDeg = 8.0f;
        m.tailRunDeg = 5.0f;
        m.tailLag = 0.16f;
        m.tailSpring = 70.0f;
        m.hop = 0.10f;
        m.lookDeg = 22.0f;
        m.lungeHead = 0.26f;
        list.push_back({"cheetah", "a", "Cheetah - Storm Spirit", "Lean sprinter, rosettes, lightning markings",
                        {0.24f, 0.36f}, {-0.70f, 0.33f}, 0.12f, 0.24f, m, true, 6});
    }
    {
        RigMotion m;  // Cobra: no legs, slithers, hood sways, tongue flicks
        m.tailSwayDeg = 14.0f;
        m.tailRunDeg = 18.0f;
        m.tailSpring = 45.0f;
        m.hop = 0.0f;
        m.headBob = 0.0f;
        m.lookDeg = 26.0f;
        m.headLeadMax = 0.8f;
        m.slither = true;
        m.crestMode = 1;
        list.push_back({"cobra", "a", "Cobra - Venom Spirit", "Coiled violet cobra, glowing hood eyespots",
                        {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 3});
    }
    // Phase 4B wildlife (natural animals, tools/gen_wildlife_svg.py). Same rig, own motion personality.
    {
        RigMotion m;  // Wild Fox: the Red Fox C silhouette, a little warier
        m.earRestDeg = 6.0f;
        m.earSpring = 120.0f;
        m.tailSwayDeg = 9.0f;
        m.tailLag = 0.12f;
        m.hop = 0.05f;
        m.lookDeg = 34.0f;
        list.push_back({"wild_fox", "a", "Wild Fox", "Red Fox C silhouette in a natural coat",
                        {0.22f, 0.46f}, {-0.66f, 0.43f}, 0.15f, 0.17f, m, true});
    }
    {
        RigMotion m;  // Rabbit: springy hops, twitchy ears
        m.earRestDeg = 0.0f;
        m.earSpring = 190.0f;
        m.earFlattenDeg = 10.0f;
        m.tailSwayDeg = 3.0f;
        m.hop = 0.16f;
        m.breathe = 0.04f;
        m.lookDeg = 28.0f;
        list.push_back({"wild_rabbit", "a", "Rabbit", "Round brown hare, long ears laid back",
                        {0.10f, 0.34f}, {-0.70f, 0.38f}, 0.12f, 0.20f, m, true, 1});
    }
    {
        RigMotion m;  // Deer: long, graceful strides, calm head
        m.earSpring = 120.0f;
        m.tailSwayDeg = 6.0f;
        m.hop = 0.05f;
        m.headBob = 0.03f;
        m.lookDeg = 24.0f;
        m.crestMode = 2;
        list.push_back({"wild_deer", "a", "Deer", "Tan deer, white rump, branching antlers",
                        {0.16f, 0.30f}, {-1.12f, 0.30f}, 0.10f, 0.24f, m, true, 1});
    }
    {
        RigMotion m;  // Wild Boar: stocky trot, heavy head
        m.earSpring = 90.0f;
        m.tailSwayDeg = 14.0f;
        m.tailSpring = 80.0f;
        m.hop = 0.04f;
        m.headBob = 0.04f;
        m.lookDeg = 14.0f;
        m.lungeHead = 0.22f;
        list.push_back({"wild_boar", "a", "Wild Boar", "Dark barrel body, bristle ridge, tusks",
                        {0.20f, 0.46f}, {-0.88f, 0.46f}, 0.12f, 0.14f, m, true, 2});
    }
    {
        RigMotion m;  // Wolf: loping run, low head when hunting
        m.earRestDeg = 2.0f;
        m.earSpring = 150.0f;
        m.tailSwayDeg = 7.0f;
        m.tailRunDeg = 4.0f;
        m.tailLag = 0.15f;
        m.hop = 0.07f;
        m.lookDeg = 22.0f;
        m.lungeHead = 0.28f;
        list.push_back({"wild_wolf", "a", "Wolf", "Lean grey wolf, scalloped ruff, dark tail tip",
                        {0.22f, 0.38f}, {-0.94f, 0.36f}, 0.13f, 0.22f, m, true, 5});
    }
    {
        RigMotion m;  // Bear: heavy, slow rolling gait, big head swing on swipes
        m.earSpring = 80.0f;
        m.tailSwayDeg = 4.0f;
        m.hop = 0.03f;
        m.headBob = 0.045f;
        m.breathe = 0.03f;
        m.lookDeg = 18.0f;
        m.lungeHead = 0.26f;
        list.push_back({"wild_bear", "a", "Bear", "Massive brown bear, shoulder hump, clawed paws",
                        {0.24f, 0.52f}, {-0.86f, 0.5f}, 0.17f, 0.16f, m, true, 1});
    }
    {
        RigMotion m;  // Tiger: smooth prowl, long swishing tail
        m.earSpring = 130.0f;
        m.tailSwayDeg = 10.0f;
        m.tailRunDeg = 5.0f;
        m.tailLag = 0.16f;
        m.hop = 0.04f;
        m.headBob = 0.02f;
        m.lookDeg = 20.0f;
        m.lungeHead = 0.3f;
        list.push_back({"wild_tiger", "a", "Tiger", "Orange tiger, dark chevron stripes, ringed tail",
                        {0.2f, 0.42f}, {-0.96f, 0.4f}, 0.14f, 0.24f, m, true, 6});
    }
    {
        RigMotion m;  // Lion: proud, steady walk; tufted tail flicks
        m.tailSwayDeg = 8.0f;
        m.tailLag = 0.14f;
        m.hop = 0.04f;
        m.headBob = 0.03f;
        m.lookDeg = 16.0f;
        m.lungeHead = 0.28f;
        list.push_back({"wild_lion", "a", "Lion", "Tawny lion, great dark mane, tufted tail",
                        {0.22f, 0.44f}, {-0.94f, 0.42f}, 0.15f, 0.22f, m, true, 5});
    }
    // Phase 4B-2 (tools/gen_wildlife2_svg.py). Wild forms of the starter pets move like their pets.
    {
        RigMotion m;  // Snow Owl (wild): as the Snowy Owl rig
        m.earSpring = 140.0f;
        m.tailSwayDeg = 5.0f;
        m.tailRunDeg = 2.0f;
        m.hop = 0.06f;
        m.breathe = 0.03f;
        m.lookDeg = 55.0f;
        m.headLeadMax = 1.0f;
        m.wingFlapDeg = 38.0f;
        list.push_back({"wild_snow_owl", "a", "Snow Owl", "Wild snowy owl, natural barred plumage", {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 2});
    }
    {
        RigMotion m;  // Wild Pangolin
        m.earSpring = 60.0f;
        m.earFlattenDeg = 8.0f;
        m.tailSwayDeg = 5.0f;
        m.tailRunDeg = 4.0f;
        m.tailSpring = 35.0f;
        m.hop = 0.03f;
        m.headBob = 0.035f;
        m.breathe = 0.03f;
        m.lookDeg = 18.0f;
        list.push_back({"wild_pangolin", "a", "Wild Pangolin", "Natural brown scales", {0.18f, 0.50f}, {-0.52f, 0.50f}, 0.15f, 0.12f, m, true, 5});
    }
    {
        RigMotion m;  // Wild Cobra
        m.tailSwayDeg = 14.0f;
        m.tailRunDeg = 18.0f;
        m.tailSpring = 45.0f;
        m.hop = 0.0f;
        m.headBob = 0.0f;
        m.lookDeg = 26.0f;
        m.headLeadMax = 0.8f;
        m.slither = true;
        m.crestMode = 1;
        list.push_back({"wild_cobra", "a", "Wild Cobra", "Desert olive cobra, sand hood marks", {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 3});
    }
    {
        RigMotion m;  // Wild Cheetah
        m.earSpring = 170.0f;
        m.tailSwayDeg = 8.0f;
        m.tailRunDeg = 5.0f;
        m.tailLag = 0.16f;
        m.tailSpring = 70.0f;
        m.hop = 0.10f;
        m.lookDeg = 22.0f;
        m.lungeHead = 0.26f;
        list.push_back({"wild_cheetah", "a", "Wild Cheetah", "Natural spotted coat", {0.24f, 0.36f}, {-0.70f, 0.33f}, 0.12f, 0.24f, m, true, 6});
    }
    {
        RigMotion m;  // Wild Otter
        m.earSpring = 140.0f;
        m.tailSwayDeg = 9.0f;
        m.tailRunDeg = 6.0f;
        m.tailSpring = 50.0f;
        m.hop = 0.09f;
        m.lookDeg = 32.0f;
        list.push_back({"wild_otter", "a", "Wild Otter", "River-otter browns, cream throat", {0.22f, 0.42f}, {-0.64f, 0.38f}, 0.14f, 0.16f, m, true});
    }
    {
        RigMotion m;  // Reindeer: like the deer, heavier
        m.earSpring = 110.0f;
        m.tailSwayDeg = 5.0f;
        m.hop = 0.04f;
        m.headBob = 0.035f;
        m.lookDeg = 20.0f;
        m.crestMode = 2;
        list.push_back({"wild_reindeer", "a", "Reindeer", "Grey-brown deer, white neck ruff, wide antlers", {0.16f, 0.32f}, {-1.12f, 0.32f}, 0.11f, 0.22f, m, true, 1});
    }
    {
        RigMotion m;  // Snow Wolf
        m.earRestDeg = 2.0f;
        m.earSpring = 150.0f;
        m.tailSwayDeg = 7.0f;
        m.tailLag = 0.15f;
        m.hop = 0.07f;
        m.lookDeg = 22.0f;
        m.lungeHead = 0.28f;
        list.push_back({"wild_snow_wolf", "a", "Snow Wolf", "Pale wolf, thick white ruff, ice-blue eyes", {0.22f, 0.38f}, {-0.94f, 0.36f}, 0.13f, 0.22f, m, true, 5});
    }
    {
        RigMotion m;  // Polar Bear
        m.earSpring = 80.0f;
        m.tailSwayDeg = 4.0f;
        m.hop = 0.03f;
        m.headBob = 0.045f;
        m.breathe = 0.03f;
        m.lookDeg = 18.0f;
        m.lungeHead = 0.26f;
        list.push_back({"wild_polar_bear", "a", "Polar Bear", "Huge cream-white bear", {0.24f, 0.52f}, {-0.86f, 0.5f}, 0.17f, 0.16f, m, true, 1});
    }
    {
        RigMotion m;  // Hyena: sloping, jittery
        m.earSpring = 150.0f;
        m.tailSwayDeg = 9.0f;
        m.hop = 0.08f;
        m.headBob = 0.04f;
        m.lookDeg = 26.0f;
        m.lungeHead = 0.3f;
        list.push_back({"wild_hyena", "a", "Hyena", "Spotted sandy coat, round ears, dark muzzle", {0.22f, 0.38f}, {-0.94f, 0.36f}, 0.13f, 0.22f, m, true, 3});
    }
    {
        RigMotion m;  // Wildcat
        m.earSpring = 160.0f;
        m.tailSwayDeg = 11.0f;
        m.tailLag = 0.16f;
        m.hop = 0.05f;
        m.lookDeg = 26.0f;
        m.lungeHead = 0.28f;
        list.push_back({"wild_wildcat", "a", "Wildcat", "Grey-tan tabby, lynx ear tufts", {0.2f, 0.42f}, {-0.96f, 0.4f}, 0.14f, 0.24f, m, true, 5});
    }
    {
        RigMotion m;  // Bat: always fluttering
        m.earSpring = 180.0f;
        m.hop = 0.0f;
        m.headBob = 0.05f;
        m.lookDeg = 30.0f;
        m.wingRestDeg = 6.0f;
        m.wingFlapDeg = 46.0f;
        list.push_back({"wild_bat", "a", "Bat", "Small dark bat, leathery wings", {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 1});
    }
    {
        RigMotion m;  // Spider: scuttles low
        m.hop = 0.02f;
        m.headBob = 0.0f;
        m.breathe = 0.04f;
        m.lookDeg = 10.0f;
        m.lungeHead = 0.18f;
        list.push_back({"wild_spider", "a", "Spider", "Dark spider, red hourglass, eight legs", {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 1});
    }
    {
        RigMotion m;  // Scorpion: tail sways, quick jabs
        m.tailSwayDeg = 12.0f;
        m.tailRunDeg = 8.0f;
        m.tailSpring = 50.0f;
        m.hop = 0.02f;
        m.headBob = 0.0f;
        m.lookDeg = 12.0f;
        m.lungeHead = 0.22f;
        list.push_back({"wild_scorpion", "a", "Scorpion", "Sand-amber scorpion, big pincers, segmented tail", {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 4});
    }
    {
        RigMotion m;  // Crab: stiff, claws snap
        m.hop = 0.03f;
        m.headBob = 0.0f;
        m.lookDeg = 8.0f;
        m.lungeHead = 0.2f;
        list.push_back({"wild_crab", "a", "Crab", "Red shore crab, two big claws", {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 1});
    }
    {
        RigMotion m;  // Sea Turtle: slow paddling
        m.tailSwayDeg = 4.0f;
        m.hop = 0.01f;
        m.headBob = 0.03f;
        m.breathe = 0.02f;
        m.lookDeg = 16.0f;
        list.push_back({"wild_sea_turtle", "a", "Sea Turtle", "Green domed shell, paddle flippers", {0.25f, 0.56f}, {-0.62f, 0.46f}, 0.22f, 0.1f, m, true, 1});
    }
    {
        RigMotion m;  // Crocodile: low, heavy tail
        m.tailSwayDeg = 6.0f;
        m.tailRunDeg = 7.0f;
        m.tailSpring = 40.0f;
        m.hop = 0.01f;
        m.headBob = 0.01f;
        m.lookDeg = 12.0f;
        m.lungeHead = 0.3f;
        list.push_back({"wild_crocodile", "a", "Crocodile", "Long armoured crocodile, toothy snout", {0.2f, 0.42f}, {-0.98f, 0.42f}, 0.12f, 0.14f, m, true, 6});
    }
    {
        RigMotion m;  // Salamander: wriggling lizard
        m.tailSwayDeg = 12.0f;
        m.tailRunDeg = 10.0f;
        m.tailSpring = 55.0f;
        m.hop = 0.02f;
        m.headBob = 0.02f;
        m.lookDeg = 24.0f;
        list.push_back({"wild_salamander", "a", "Salamander", "Charcoal lizard with warm ember spots", {0.12f, 0.34f}, {-0.76f, 0.32f}, 0.1f, 0.2f, m, true, 6});
    }
    {
        RigMotion m;  // Magma Beetle: armoured, heavy
        m.hop = 0.015f;
        m.headBob = 0.0f;
        m.breathe = 0.015f;
        m.lookDeg = 10.0f;
        m.lungeHead = 0.18f;
        list.push_back({"wild_magma_beetle", "a", "Magma Beetle", "Basalt beetle, lava cracks, hooked horn", {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 1});
    }
    {
        RigMotion m;  // Cinder Toad: hops
        m.hop = 0.18f;
        m.headBob = 0.02f;
        m.breathe = 0.05f;
        m.lookDeg = 14.0f;
        m.lungeHead = 0.22f;
        list.push_back({"wild_cinder_toad", "a", "Cinder Toad", "Squat rocky toad with ember warts", {0.24f, 0.56f}, {-0.6f, 0.6f}, 0.2f, 0.12f, m, true, 1});
    }
    // Base Pet Expansion (tools/gen_base_pets_svg.py): Spirit forms of every Base Pet + the new wild
    // species. A Spirit pet moves like its wild cousin (same motion), so one entry adds both rigs.
    auto pair = [&list](const char* wild, const char* wildName, const char* wildNote, const char* pet, const char* petName,
                        const char* petNote, Vector2 front, Vector2 back, float pawR, float stride, const RigMotion& m, int segs) {
        if (wild) list.push_back({wild, "a", wildName, wildNote, front, back, pawR, stride, m, true, segs});
        if (pet) list.push_back({pet, "a", petName, petNote, front, back, pawR, stride, m, true, segs});
    };
    auto find = [&list](const char* id) -> const VariantInfo& {
        for (const VariantInfo& v : list)
            if (std::string(v.petId) == id) return v;
        return list.front();
    };
    // Spirit forms of species that already roam the world: copy the wild rig's layout and motion.
    struct Clone { const char* wild; const char* pet; const char* name; const char* note; };
    const Clone clones[] = {
        {"wild_tiger", "bengal_tiger", "Bengal Tiger - Blaze Spirit", "Blazing orange coat, crimson stripes, ember licks"},
        {"wild_lion", "lion", "Lion - Sun Spirit", "Golden lion, burning mane, ember sigil"},
        {"wild_salamander", "fire_salamander", "Fire Salamander - Cinder Spirit", "Glossy black, vivid ember stripes"},
        {"wild_polar_bear", "polar_bear", "Polar Bear - Glacier Spirit", "Frost-white coat, crystal streaks"},
        {"wild_reindeer", "reindeer", "Reindeer - Aurora Spirit", "Frosty coat, antlers of living ice"},
        {"wild_sea_turtle", "sea_turtle", "Sea Turtle - Tide Spirit", "Ocean shell, glowing aqua seams"},
        {"wild_crocodile", "crocodile", "Crocodile - River Spirit", "River-blue scales, wave markings"},
        {"wild_boar", "boar", "Wild Boar - Grove Spirit", "Earthy coat, moss ridge, amber sigil"},
        {"wild_scorpion", "scorpion", "Scorpion - Venom Spirit", "Violet carapace, glowing lime stinger"},
    };
    for (const Clone& c : clones) {
        VariantInfo v = find(c.wild);
        v.petId = c.pet;
        v.name = c.name;
        v.note = c.note;
        list.push_back(v);
    }
    {
        RigMotion m;  // Elephant: slow, heavy sway, ears flap
        m.earRestDeg = 4.0f;
        m.earFlattenDeg = 14.0f;
        m.earSpring = 45.0f;
        m.tailSwayDeg = 8.0f;
        m.hop = 0.02f;
        m.headBob = 0.05f;
        m.breathe = 0.03f;
        m.lookDeg = 14.0f;
        m.lungeHead = 0.24f;
        m.headLeadMax = 0.4f;
        pair("wild_elephant", "Elephant", "Grey elephant, fan ears, ivory tusks", "elephant", "Elephant - Grove Titan",
             "Moss-marked hide, amber-tipped tusks", {0.30f, 0.62f}, {-0.94f, 0.6f}, 0.2f, 0.12f, m, 2);
    }
    {
        RigMotion m;  // Rhinoceros: stiff, charging head
        m.earSpring = 160.0f;
        m.tailSwayDeg = 10.0f;
        m.hop = 0.025f;
        m.headBob = 0.04f;
        m.breathe = 0.025f;
        m.lookDeg = 12.0f;
        m.lungeHead = 0.32f;
        m.headLeadMax = 0.45f;
        pair("wild_rhino", "Rhinoceros", "Grey rhino, two horns, skin folds", "rhinoceros", "Rhinoceros - Bedrock Spirit",
             "Sandstone hide, amber horn, glowing folds", {0.26f, 0.56f}, {-0.98f, 0.54f}, 0.18f, 0.13f, m, 1);
    }
    {
        RigMotion m;  // Armadillo: quick scurry
        m.earSpring = 150.0f;
        m.tailSwayDeg = 6.0f;
        m.tailRunDeg = 5.0f;
        m.hop = 0.05f;
        m.headBob = 0.03f;
        m.lookDeg = 22.0f;
        pair("wild_armadillo", "Armadillo", "Banded tan shell, long snout", "armadillo", "Armadillo - Burrow Spirit",
             "Dark banded shell with amber seams", {0.16f, 0.42f}, {-0.74f, 0.42f}, 0.13f, 0.16f, m, 3);
    }
    {
        RigMotion m;  // Raptors: head scans, wings open on casts
        m.tailSwayDeg = 4.0f;
        m.tailRunDeg = 2.0f;
        m.hop = 0.04f;
        m.breathe = 0.025f;
        m.lookDeg = 40.0f;
        m.headLeadMax = 0.9f;
        m.wingFlapDeg = 40.0f;
        m.lungeHead = 0.24f;
        pair("wild_golden_eagle", "Golden Eagle", "Dark brown eagle, golden nape, hooked bill", "golden_eagle",
             "Golden Eagle - Thunder Spirit", "Storm-blue plumage, gold crown, bolt markings", {0, 0}, {0, 0}, 0.0f, 0.0f, m, 2);
        m.wingFlapDeg = 46.0f;
        m.lookDeg = 34.0f;
        pair("wild_peregrine", "Peregrine Falcon", "Slate falcon, dark hood, white cheeks", "peregrine_falcon",
             "Peregrine Falcon - Gale Spirit", "Sky-blue falcon, ice-white cheeks, bolt streaks", {0, 0}, {0, 0}, 0.0f, 0.0f, m, 2);
    }
    {
        RigMotion m;  // Electric Eel: swims with the whole body
        m.tailSwayDeg = 16.0f;
        m.tailRunDeg = 20.0f;
        m.tailSpring = 45.0f;
        m.hop = 0.0f;
        m.headBob = 0.0f;
        m.lookDeg = 20.0f;
        m.headLeadMax = 0.8f;
        m.slither = true;
        pair("wild_electric_eel", "Electric Eel", "Olive eel, orange belly", "electric_eel", "Electric Eel - Volt Spirit",
             "Midnight eel, gold belly, bolt rows", {0, 0}, {0, 0}, 0.0f, 0.0f, m, 6);
    }
    {
        RigMotion m;  // Octopus: arms sway, soft bob
        m.tailSwayDeg = 14.0f;
        m.tailRunDeg = 10.0f;
        m.tailSpring = 40.0f;
        m.hop = 0.03f;
        m.headBob = 0.03f;
        m.breathe = 0.05f;
        m.lookDeg = 18.0f;
        pair("wild_octopus", "Octopus", "Red reef octopus, curling arms", "octopus", "Octopus - Deep Spirit",
             "Ocean-blue octopus, glowing wave rings", {0, 0}, {0, 0}, 0.0f, 0.0f, m, 3);
    }
    {
        const RigMotion crab = find("wild_crab").motion;  // copy: pair() grows the list
        pair("wild_blue_crab", "Blue Crab", "Slate-blue crab, bright blue claws", "blue_crab", "Blue Crab - Surf Spirit",
             "Deep-blue shell, glowing claw tips", {0, 0}, {0, 0}, 0.0f, 0.0f, crab, 1);
    }
    {
        RigMotion m;  // Poison Dart Frog: hops
        m.hop = 0.2f;
        m.headBob = 0.02f;
        m.breathe = 0.06f;
        m.lookDeg = 16.0f;
        m.lungeHead = 0.2f;
        pair("wild_dart_frog", "Poison Dart Frog", "Glossy blue frog, black spots", "poison_dart_frog",
             "Poison Dart Frog - Toxin Spirit", "Violet frog, lime-ringed spots", {0.14f, 0.42f}, {-0.44f, 0.46f}, 0.16f, 0.1f, m, 1);
    }
    {
        RigMotion m;  // Komodo Dragon: low sprawl, swinging tail, tongue flicks
        m.tailSwayDeg = 9.0f;
        m.tailRunDeg = 9.0f;
        m.tailSpring = 40.0f;
        m.hop = 0.015f;
        m.headBob = 0.02f;
        m.lookDeg = 18.0f;
        m.lungeHead = 0.3f;
        m.crestMode = 1;
        pair("wild_komodo", "Komodo Dragon", "Grey-brown monitor, beaded scales", "komodo_dragon", "Komodo Dragon - Venom Spirit",
             "Dusky violet scales, toxic drool", {0.18f, 0.5f}, {-0.86f, 0.5f}, 0.14f, 0.18f, m, 6);
    }
    {
        RigMotion m;  // Tarantula: slow creep
        m.hop = 0.015f;
        m.headBob = 0.0f;
        m.breathe = 0.04f;
        m.lookDeg = 8.0f;
        m.lungeHead = 0.18f;
        pair("wild_tarantula", "Tarantula", "Hairy brown tarantula, orange knees", "tarantula", "Tarantula - Silk Spirit",
             "Dusk-violet hair, lime knee bands", {0, 0}, {0, 0}, 0.0f, 0.0f, m, 1);
    }
    {
        VariantInfo w = find("wild_wolf");
        RigMotion m = w.motion;  // Painted dog: wolf gait, bigger ears
        m.earSpring = 170.0f;
        m.hop = 0.08f;
        pair("wild_painted_dog", "African Wild Dog", "Painted coat of tan, black and cream", "african_wild_dog",
             "African Wild Dog - Ember Pack", "Ember-orange painted coat, white tail tip", w.frontPaw, w.backPaw, w.pawRadius, w.stride, m, 5);
    }
    {
        VariantInfo w = find("wild_fox");
        pair("wild_arctic_fox", "Arctic Fox", "Snow-white fox, small round ears", "arctic_fox", "Arctic Fox - Frost Spirit",
             "Ice-blue frosted coat, crystal streaks", w.frontPaw, w.backPaw, w.pawRadius, w.stride, w.motion, w.tailSegments);
    }
    {
        VariantInfo w = find("wild_tiger");
        RigMotion m = w.motion;
        m.tailSwayDeg = 12.0f;
        pair("wild_snow_leopard", "Snow Leopard", "Smoky pale coat, dark rosettes, thick tail", "snow_leopard",
             "Snow Leopard - Crag Spirit", "Frost coat, ice-blue rosettes", w.frontPaw, w.backPaw, w.pawRadius, w.stride, m, 6);
    }
    {
        VariantInfo w = find("wild_tiger");
        RigMotion m = w.motion;  // Jaguar (2026-12-07): heavier prowl than the tiger, low head, short tail flicks
        m.hop = 0.03f;
        m.headBob = 0.03f;
        m.tailSwayDeg = 8.0f;
        m.lungeHead = 0.36f;
        pair("wild_jaguar", "Jaguar", "Stocky golden cat, black rosettes, massive head", "jaguar", "Jaguar - Thunder Spirit",
             "Amber coat, storm-lit rosettes, bolt sigil", {w.frontPaw.x, w.frontPaw.y * 1.1f}, {w.backPaw.x, w.backPaw.y * 1.1f},
             w.pawRadius * 1.1f, w.stride, m, 5);
    }
    // Mythical Pets, MAGMA (2026-12-09, tools/gen_mythic_pets_svg.py): heavy, slow strides, ears and tails
    // that barely sway, a long reach on attacks.
    {
        RigMotion m;  // Cerberus: three heads, heavy hound gait
        m.earSpring = 90.0f;
        m.earFlattenDeg = 14.0f;
        m.tailSwayDeg = 7.0f;
        m.tailRunDeg = 5.0f;
        m.tailSpring = 45.0f;
        m.hop = 0.035f;
        m.headBob = 0.03f;
        m.breathe = 0.03f;
        m.lookDeg = 12.0f;
        m.lungeHead = 0.32f;
        m.gaitRate = 0.72f;
        m.sideHeadDeg = 30.0f;
        m.mythic = true;
        list.push_back({"cerberus", "a", "Cerberus - Hellhound", "Three heads, curved horns, black volcanic armour, magma seams",
                        {0.22f, 0.5f}, {-0.66f, 0.46f}, 0.17f, 0.16f, m, true, 5});
    }
    {
        RigMotion m;  // Magma Chimera: the heaviest, slow prowl, serpent tail with its own sway
        m.tailSwayDeg = 12.0f;
        m.tailRunDeg = 8.0f;
        m.tailSpring = 38.0f;
        m.hop = 0.025f;
        m.headBob = 0.035f;
        m.breathe = 0.035f;
        m.lookDeg = 10.0f;
        m.lungeHead = 0.28f;
        m.gaitRate = 0.62f;
        m.mythic = true;
        list.push_back({"magma_chimera", "a", "Magma Chimera", "Volcanic lion, goat head on the back, serpent tail",
                        {0.24f, 0.56f}, {-0.7f, 0.52f}, 0.19f, 0.15f, m, true, 6});
    }
    {
        RigMotion m;  // Phoenix: hovers, wings beat slowly and widely, long streaming tail
        m.tailSwayDeg = 8.0f;
        m.tailRunDeg = 4.0f;
        m.tailSpring = 50.0f;
        m.hop = 0.05f;
        m.headBob = 0.02f;
        m.lookDeg = 18.0f;
        m.lungeHead = 0.26f;
        m.headLeadMax = 0.8f;
        m.wingRestDeg = 6.0f;
        m.wingFlapDeg = 30.0f;
        m.gaitRate = 0.8f;
        m.mythic = true;
        list.push_back({"phoenix", "a", "Phoenix - Firebird", "Huge burning wings, obsidian armour, hooked beak", {0, 0}, {0, 0}, 0.0f, 0.0f, m,
                        true, 3});
    }
    // Mythical Pets, GLACIAL (2026-12-10, tools/gen_glacial_pets_svg.py): the Yeti lumbers, the Qilin strides
    // high and fast, the Wyrm hovers on slow heavy wing beats.
    {
        RigMotion m;  // Yeti: knuckle-walking ape, the slowest and heaviest gait, horns static
        m.tailSwayDeg = 0.0f;
        m.hop = 0.04f;
        m.headBob = 0.045f;
        m.breathe = 0.04f;
        m.lookDeg = 10.0f;
        m.lungeHead = 0.24f;
        m.gaitRate = 0.58f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"yeti", "a", "Yeti - Glacier Titan", "Shaggy white ape, curled horns, glacier armour, huge dark hands",
                        {0.34f, 0.74f}, {-0.62f, 0.5f}, 0.24f, 0.14f, m, true, 1});
    }
    {
        RigMotion m;  // Glacial Qilin: proud, high-stepping, ribbon tail streaming
        m.tailSwayDeg = 10.0f;
        m.tailRunDeg = 6.0f;
        m.tailSpring = 48.0f;
        m.hop = 0.04f;
        m.headBob = 0.03f;
        m.lookDeg = 14.0f;
        m.lungeHead = 0.3f;
        m.gaitRate = 0.85f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"glacial_qilin", "a", "Glacial Qilin", "Dragon scales, ice antlers and horn, ribbon mane",
                        {0.24f, 0.36f}, {-0.86f, 0.34f}, 0.12f, 0.2f, m, true, 5});
    }
    {
        RigMotion m;  // Frost Wyrm: hovers, slow wide wing beats, long serpentine tail
        m.tailSwayDeg = 10.0f;
        m.tailRunDeg = 5.0f;
        m.tailSpring = 40.0f;
        m.hop = 0.04f;
        m.headBob = 0.02f;
        m.lookDeg = 12.0f;
        m.lungeHead = 0.3f;
        m.headLeadMax = 0.7f;
        m.wingRestDeg = 4.0f;
        m.wingFlapDeg = 24.0f;
        m.gaitRate = 0.62f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"frost_wyrm", "a", "Frost Wyrm - Ancient Ice Dragon", "Steel-blue scales, crown of ice spikes, cyan wings", {0, 0}, {0, 0},
                        0.0f, 0.0f, m, true, 7});
    }
    // Mythical Pets, TIDAL (2026-12-10, tools/gen_tidal_pets_svg.py): the Leviathan swims in great slow
    // S-curves, the Kraken hauls itself on eight arms that each move on their own, the Hippocampus gallops.
    {
        RigMotion m;  // Leviathan: a long serpent, the whole body sways, horns static, fins row slowly
        m.slither = true;
        m.tailSwayDeg = 9.0f;
        m.tailRunDeg = 7.0f;
        m.tailSpring = 34.0f;
        m.tailLag = 0.16f;
        m.hop = 0.0f;
        m.headBob = 0.0f;
        m.breathe = 0.03f;
        m.lookDeg = 10.0f;
        m.lungeHead = 0.36f;
        m.headLeadMax = 0.5f;
        m.wingRestDeg = 8.0f;
        m.wingFlapDeg = 16.0f;
        m.gaitRate = 0.55f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"leviathan", "a", "Leviathan - Wrath of the Deep", "Long armoured sea serpent, dorsal spines, horned bony head, abyssal lights",
                        {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 6});
    }
    {
        RigMotion m;  // Kraken: heavy, the mantle heaves, the head barely bobs; the arms carry the motion
        m.hop = 0.015f;
        m.headBob = 0.015f;
        m.breathe = 0.05f;
        m.lookDeg = 14.0f;
        m.lungeHead = 0.2f;
        m.headLeadMax = 0.45f;
        m.gaitRate = 0.6f;
        m.mythic = true;
        list.push_back({"kraken", "a", "Kraken - Terror of the Deep", "Armoured mantle and brow, burning eyes, eight great spiked arms",
                        {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 3});
    }
    {
        RigMotion m;  // Hippocampus: a warhorse at the gallop, mane of water flickering, fish tail lashing
        m.earSpring = 110.0f;
        m.earFlattenDeg = 22.0f;
        m.tailSwayDeg = 12.0f;
        m.tailRunDeg = 9.0f;
        m.tailSpring = 52.0f;
        m.hop = 0.06f;
        m.headBob = 0.045f;
        m.lookDeg = 16.0f;
        m.lungeHead = 0.3f;
        m.wingRestDeg = 6.0f;
        m.wingFlapDeg = 22.0f;
        m.gaitRate = 1.05f;
        m.crestMode = 0;
        m.mythic = true;
        list.push_back({"hippocampus", "a", "Hippocampus - Sea Warhorse", "Warhorse front in sea-scale armour, water mane, coral, fish tail",
                        {0.44f, 0.6f}, {-0.16f, 0.2f}, 0.16f, 0.24f, m, true, 5});
    }
    // Mythical Pets, THUNDER (2026-12-10, tools/gen_thunder_pets_svg.py, after the owner's three reference images):
    // the Thunderbird hovers on huge slow wing beats, the Raiju prowls low and fast, the Pegasus gallops with its
    // great wings half raised.
    {
        RigMotion m;  // Thunderbird: hovering storm eagle, wide heavy wing beats, crest static, fanned tail
        m.tailSwayDeg = 6.0f;
        m.tailRunDeg = 3.0f;
        m.tailSpring = 55.0f;
        m.hop = 0.05f;
        m.headBob = 0.02f;
        m.lookDeg = 18.0f;
        m.lungeHead = 0.28f;
        m.headLeadMax = 0.8f;
        m.wingRestDeg = 6.0f;
        m.wingFlapDeg = 32.0f;
        m.gaitRate = 0.78f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"thunderbird", "a", "Thunderbird - Storm Eagle", "White head, hooked beak, navy storm plumage, gold under-feathers, lightning wings",
                        {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 2});
    }
    {
        RigMotion m;  // Raiju: a low, fast prowl, ears pinned, the spiked tail lashing
        m.earSpring = 120.0f;
        m.earFlattenDeg = 24.0f;
        m.tailSwayDeg = 14.0f;
        m.tailRunDeg = 10.0f;
        m.tailSpring = 60.0f;
        m.hop = 0.035f;
        m.headBob = 0.03f;
        m.lookDeg = 16.0f;
        m.lungeHead = 0.34f;
        m.gaitRate = 1.15f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"raiju", "a", "Raiju - Thunder Beast", "Long muscular cat, spiked blue fur, gold brow marks, lightning spine",
                        {0.34f, 0.42f}, {-0.74f, 0.4f}, 0.13f, 0.2f, m, true, 6});
    }
    {
        RigMotion m;  // Storm Pegasus: a war-horse gallop, wings half raised and beating, storm mane flickering
        m.earSpring = 110.0f;
        m.earFlattenDeg = 20.0f;
        m.tailSwayDeg = 11.0f;
        m.tailRunDeg = 8.0f;
        m.tailSpring = 48.0f;
        m.hop = 0.055f;
        m.headBob = 0.045f;
        m.lookDeg = 15.0f;
        m.lungeHead = 0.3f;
        m.wingRestDeg = -12.0f;  // owner 2026-12-13: wings smaller against the body, folded back a little (was 8)
        m.wingFlapDeg = 22.0f;
        m.gaitRate = 1.0f;
        m.crestMode = 0;
        m.mythic = true;
        list.push_back({"storm_pegasus", "a", "Storm Pegasus - Storm War Steed", "Silver-grey war horse, storm-steel armour, crystal brow crest, huge grey wings",
                        {0.46f, 0.5f}, {-0.66f, 0.46f}, 0.15f, 0.22f, m, true, 4});
    }
    // QUAKE batch (2026-12-11): slow, ground-shaking gaits; heads that lower before a blow.
    {
        RigMotion m;  // Behemoth: a mountain on legs - slow heavy stride, head swinging the tusks, short tail
        m.earRestDeg = -6.0f;
        m.earFlattenDeg = 8.0f;
        m.tailSwayDeg = 12.0f;
        m.tailRunDeg = 6.0f;
        m.tailSpring = 40.0f;
        m.hop = 0.025f;
        m.headBob = 0.05f;
        m.breathe = 0.035f;
        m.lookDeg = 12.0f;
        m.lungeHead = 0.26f;
        m.headLeadMax = 0.4f;
        m.gaitRate = 0.55f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"behemoth", "a", "Behemoth - Walking Mountain", "Shaggy brown mammoth, slate armour with gold trim and teal crystal, vast tusks, rock spikes",
                        {0.42f, 0.52f}, {-0.72f, 0.5f}, 0.2f, 0.13f, m, true, 2});
    }
    {
        RigMotion m;  // World Turtle: pillar legs plodding, the shell barely rocking, the head thrust out
        m.tailSwayDeg = 8.0f;
        m.tailRunDeg = 4.0f;
        m.tailSpring = 40.0f;
        m.hop = 0.015f;
        m.headBob = 0.035f;
        m.breathe = 0.02f;
        m.lookDeg = 16.0f;
        m.lungeHead = 0.3f;
        m.headLeadMax = 0.5f;
        m.gaitRate = 0.5f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"world_turtle", "a", "World Turtle - The Living Continent", "Mountain shell of strata with trees and crystals, pillar legs, horned spiked head",
                        {0.44f, 0.66f}, {-0.8f, 0.6f}, 0.2f, 0.11f, m, true, 2});
    }
    {
        RigMotion m;  // Gargoyle: still as a statue at rest, then heavy wing beats and a low prowl
        m.earRestDeg = 4.0f;
        m.earSpring = 90.0f;
        m.tailSwayDeg = 10.0f;
        m.tailRunDeg = 7.0f;
        m.tailSpring = 44.0f;
        m.hop = 0.04f;
        m.headBob = 0.03f;
        m.breathe = 0.008f;  // a statue barely breathes
        m.lookDeg = 18.0f;
        m.lungeHead = 0.34f;
        m.wingRestDeg = -26.0f;  // folded back along the body like a statue; they spread to beat and to cast
        m.wingFlapDeg = 22.0f;
        m.gaitRate = 0.85f;
        m.crestMode = 2;
        m.mythic = true;
        list.push_back({"gargoyle", "a", "Gargoyle - Stone Demon", "Grey stone demon, torn stone bat wings, curved horns, spiked tail, glowing cracks",
                        {0.38f, 0.42f}, {-0.6f, 0.38f}, 0.13f, 0.2f, m, true, 5});
    }
    // Mythical Pets, VENOM (2026-12-13, tools/gen_venom_pets_svg.py, after the owner's three reference images): the
    // Hydra slithers on a long python body with four necks swaying each on its own, the Basilisk crawls on two clawed
    // forelimbs with its comb raised, the Manticore prowls like a lion with its scorpion tail arched over its back.
    {
        RigMotion m;  // Hydra: four heads on a long python body
        m.tailSwayDeg = 15.0f;
        m.tailRunDeg = 11.0f;
        m.tailSpring = 40.0f;
        m.hop = 0.02f;
        m.headBob = 0.02f;
        m.breathe = 0.03f;
        m.lookDeg = 10.0f;
        m.lungeHead = 0.3f;
        m.headLeadMax = 0.4f;
        m.gaitRate = 0.7f;
        m.slither = true;
        m.mythic = true;
        list.push_back({"hydra", "a", "Hydra - The Many-Headed", "Long swamp python: four different heads on long necks, spiked frills, venom sacs",
                        {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 6});
    }
    {
        RigMotion m;  // Basilisk: a serpent king on two forelimbs, head held high, comb fixed
        m.tailSwayDeg = 12.0f;
        m.tailRunDeg = 9.0f;
        m.tailSpring = 44.0f;
        m.hop = 0.02f;
        m.headBob = 0.02f;
        m.breathe = 0.025f;
        m.lookDeg = 14.0f;
        m.lungeHead = 0.36f;
        m.headLeadMax = 0.55f;
        m.gaitRate = 0.8f;
        m.slither = true;
        m.crestMode = 2;
        m.twoLegs = true;
        m.mythic = true;
        list.push_back({"basilisk", "a", "Basilisk - The Serpent King", "Green serpent, red comb and wattle, hooked beak, spines, two clawed forelimbs",
                        {0.34f, 0.5f}, {0, 0}, 0.16f, 0.2f, m, true, 6});
    }
    {
        RigMotion m;  // Manticore: a lion's prowl, the scorpion tail searching over its back
        m.earSpring = 100.0f;
        m.tailSwayDeg = 9.0f;
        m.tailRunDeg = 6.0f;
        m.tailSpring = 42.0f;
        m.hop = 0.05f;
        m.headBob = 0.035f;
        m.breathe = 0.03f;
        m.lookDeg = 16.0f;
        m.lungeHead = 0.32f;
        m.gaitRate = 0.85f;
        m.tailOver = true;
        m.mythic = true;
        list.push_back({"manticore", "a", "Manticore - The Plague Lion", "Lion with a spiky dark-red mane, chitin plates, a great scorpion tail",
                        {0.3f, 0.48f}, {-0.7f, 0.44f}, 0.17f, 0.18f, m, true, 6});
    }
    return list;
}

RigPart LoadPart(AssetManager& assets, const std::string& dir, const std::string& idBase, const char* file) {
    RigPart part;
    const std::string path = dir + file + ".svg";
    if (!files::Exists(path)) return part;
    svg::Document doc = svg::Load(path);
    if (!doc.ok) {
        TraceLog(LOG_WARNING, "SVG: %s", doc.error.c_str());
        return part;
    }
    const float units = doc.unitsPerWorld > 0.0f ? doc.unitsPerWorld : 4.0f;
    SpriteDefinition def;
    def.id = idBase + file;
    def.worldWidth = doc.viewBox.width / units;
    def.worldHeight = doc.viewBox.height / units;
    def.baseRadius = sprites::kPetArtRadius;
    def.supersample = 6.0f;
    def.pivot = {(doc.pivot.x - doc.viewBox.x) / doc.viewBox.width, (doc.pivot.y - doc.viewBox.y) / doc.viewBox.height};
    auto shared = std::make_shared<svg::Document>(std::move(doc));
    def.painter = [shared, units](const BakeCanvas& c) {
        const float ppu = c.scale / units;
        const Vector2 origin{c.center.x - shared->viewBox.width * ppu * 0.5f, c.center.y - shared->viewBox.height * ppu * 0.5f};
        svg::Rasterize(*shared, origin, ppu);
    };
    part.sprite = def.id;
    part.pivot = {shared->pivot.x / units, shared->pivot.y / units};
    assets.Register(std::move(def));
    return part;
}

}  // namespace

void RegisterPetRigs(AssetManager& assets, const std::string& assetRoot) {
    std::string root = assetRoot;
    if (!root.empty() && root.back() != '/') root += '/';
    for (const VariantInfo& v : Variants()) {
        const std::string dir = root + "svg/pets/" + v.petId + "/" + v.variant + "/";
        const std::string idBase = std::string("pets/rig/") + v.petId + "/" + v.variant + "/";
        PetRig rig;
        rig.petId = v.petId;
        rig.variant = v.variant;
        rig.name = v.name;
        rig.note = v.note;
        rig.frontPaw = v.frontPaw;
        rig.backPaw = v.backPaw;
        rig.pawRadius = v.pawRadius;
        rig.stride = v.stride;
        rig.motion = v.motion;
        rig.isDefault = v.isDefault;
        rig.tailSegments = v.tailSegments;
        rig.body = LoadPart(assets, dir, idBase, "body");
        rig.head = LoadPart(assets, dir, idBase, "head");
        if (!rig.body.Valid() || !rig.head.Valid()) continue;  // variant not authored
        rig.ear = LoadPart(assets, dir, idBase, "ear");
        rig.tail = LoadPart(assets, dir, idBase, "tail");
        rig.crest = LoadPart(assets, dir, idBase, "crest");
        rig.paw = LoadPart(assets, dir, idBase, "paw");
        rig.wing = LoadPart(assets, dir, idBase, "wing");
        rig.head2 = LoadPart(assets, dir, idBase, "head2");
        rig.back = LoadPart(assets, dir, idBase, "back");
        rig.arm = LoadPart(assets, dir, idBase, "arm");
        rig.arms = rig.arm.Valid() ? 8 : 0;
        rig.neck = LoadPart(assets, dir, idBase, "neck");
        rig.head3 = LoadPart(assets, dir, idBase, "head3");
        rig.head4 = LoadPart(assets, dir, idBase, "head4");
        rig.necks = rig.neck.Valid() ? 4 : 0;
        rig.eyeOpen = LoadPart(assets, dir, idBase, "eye_open");
        rig.eyeClosed = LoadPart(assets, dir, idBase, "eye_closed");
        rig.eyeHappy = LoadPart(assets, dir, idBase, "eye_happy");
        rig.eyeFocus = LoadPart(assets, dir, idBase, "eye_focus");
        Registry()[Key(rig.petId, rig.variant)] = rig;
        TraceLog(LOG_INFO, "PETS: SVG rig '%s' variant %s loaded", v.petId, v.variant);
    }
}

const PetRig* FindPetRig(const std::string& petId, const std::string& variant) {
    const auto it = Registry().find(Key(petId, variant));
    return it == Registry().end() ? nullptr : &it->second;
}

std::string DefaultPetVariant(const std::string& petId) {
    std::string any;
    for (const auto& [key, rig] : Registry()) {
        if (rig.petId != petId) continue;
        if (rig.isDefault) return rig.variant;
        if (any.empty()) any = rig.variant;
    }
    return any;
}

std::vector<const PetRig*> PetRigsFor(const std::string& petId) {
    std::vector<const PetRig*> out;
    for (const auto& [key, rig] : Registry()) {
        if (rig.petId == petId) out.push_back(&rig);
    }
    return out;
}

}  // namespace elymon
