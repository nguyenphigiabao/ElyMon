#include "gfx/WeaponArt.h"

#include <memory>

#include "core/GameFiles.h"
#include "gfx/ItemArt.h"
#include "gfx/SvgLite.h"
#include "raylib.h"

namespace elymon {

namespace {

const char* Key(WeaponKind kind) {
    switch (kind) {
        case WeaponKind::HeavyCrossbow: return "heavy_crossbow";
        case WeaponKind::ArcaneStaff: return "arcane_staff";
        case WeaponKind::CrystalLauncher: return "crystal_launcher";
        case WeaponKind::Greatsword: return "greatsword";
        case WeaponKind::DualDaggers: return "dual_daggers";
        case WeaponKind::Warhammer: return "warhammer";
        case WeaponKind::Spear: return "spear";
        case WeaponKind::ElemenStaff: return "elemenstaff";
        case WeaponKind::StarfallGlaive: return "starfall_glaive";
        default: return "";
    }
}

}  // namespace

void RegisterSvgSprite(AssetManager& assets, const std::string& path, const std::string& id, float supersample, float baseRadius) {
    if (!files::Exists(path)) {
        TraceLog(LOG_WARNING, "SVG: missing art '%s'", path.c_str());
        return;
    }
    svg::Document doc = svg::Load(path);
    if (!doc.ok) {
        TraceLog(LOG_WARNING, "SVG: %s", doc.error.c_str());
        return;
    }
    const float units = doc.unitsPerWorld > 0.0f ? doc.unitsPerWorld : 4.0f;
    SpriteDefinition def;
    def.id = id;
    def.worldWidth = doc.viewBox.width / units;
    def.worldHeight = doc.viewBox.height / units;
    def.baseRadius = baseRadius;
    def.supersample = supersample;
    def.pivot = {(doc.pivot.x - doc.viewBox.x) / doc.viewBox.width, (doc.pivot.y - doc.viewBox.y) / doc.viewBox.height};
    auto shared = std::make_shared<svg::Document>(std::move(doc));
    def.painter = [shared, units](const BakeCanvas& c) {
        const float ppu = c.scale / units;
        svg::Rasterize(*shared, {c.center.x - shared->viewBox.width * ppu * 0.5f, c.center.y - shared->viewBox.height * ppu * 0.5f}, ppu);
    };
    assets.Register(std::move(def));
}

std::string sprites::WeaponHeld(WeaponKind kind) { return std::string("weapon/") + Key(kind) + "_held"; }
std::string sprites::ElemenHeld(int element) { return std::string("weapon/elemenstaff_") + StaffElementKey(element) + "_held"; }
std::string sprites::ElemenIcon(int element) { return std::string("items/elemenstaff_") + StaffElementKey(element); }

void RegisterWeaponArt(AssetManager& assets, const std::string& assetRoot) {
    std::string root = assetRoot;
    if (!root.empty() && root.back() != '/') root += '/';
    for (int w = 1; w <= kWeaponCount; ++w) {
        const WeaponKind kind = static_cast<WeaponKind>(w);
        RegisterSvgSprite(assets, root + "svg/items/" + Key(kind) + ".svg", ItemSpriteId(WeaponItem(kind)), 6.0f, 16.0f);
        RegisterSvgSprite(assets, root + "svg/items/" + Key(kind) + "_held.svg", sprites::WeaponHeld(kind), 3.0f, 40.0f);
    }
    for (int e = 0; e < kStaffElements; ++e) {
        const std::string file = root + "svg/items/elemenstaff_" + StaffElementKey(e);
        RegisterSvgSprite(assets, file + ".svg", sprites::ElemenIcon(e), 6.0f, 16.0f);
        RegisterSvgSprite(assets, file + "_held.svg", sprites::ElemenHeld(e), 3.0f, 40.0f);
    }
    RegisterSvgSprite(assets, root + "svg/items/weapon_bolt.svg", sprites::kWeaponBolt, 4.0f, 20.0f);
    RegisterSvgSprite(assets, root + "svg/items/weapon_crystal_shell.svg", sprites::kCrystalShell, 4.0f, 20.0f);
    RegisterSvgSprite(assets, root + "svg/items/weapon_crystal_shard.svg", sprites::kCrystalShard, 4.0f, 12.0f);
}

}  // namespace elymon
