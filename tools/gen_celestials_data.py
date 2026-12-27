"""Celestial Crystal System (2026-12-13): writes data/celestials.json - the crystal rules and the 18 Celestials
(6 biomes x Small / Large / Ancient). Trial numbers for play-testing; edit here and re-run.

A Celestial's numbers are given at the bottom of its level band; the game scales them per level (hp +5 %, damage
+4 % a level, CelestialSystem). EXP follows the owner's brief: Small 300-500, Large 800-1200, Ancient 2000-3000
(level band low..high). Move "kind" picks the shape of the move in src/systems/CelestialBosses.cpp:
  combo   quick melee cones while stepping in (count = hits)        smash   one heavy cone in front
  lane    a beam / whip along a lane towards the target              dash    charges along a lane, hitting on the way
  leap    jumps onto the target, a blast where it lands              blink   vanishes, reappears behind the target, strikes
  volley  a fan of crystal shards (count)                            bolt    one aimed shard (ranged basic)
  burst   a blast around itself                                      rings   waves of crystal rising outwards (count)
  rain    blasts falling on and around the target (count)            pillars a line of blasts marching to the target
  pool    lingering ground (the patch move named in "patch")         pull    a whirlpool dragging inwards, then bursting
  heal    heals itself and nearby Celestials, shields them          shield  a crystal shield on itself
  elite   the Ancient's signature: strikes the player AND the pet at once
Afflictions per biome: Verdant bind, Glacial frost stacks, Shadow poison, Solar stun, Tidal chill (slow), Magma burn.

Run:  python tools/gen_celestials_data.py </dev/null
"""
import json
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "celestials.json")

BIOMES = {
    # key: (Biome enum name, display, role, hp x, dmg x, speed x, def +)
    "verdant": ("VerdantForest", "Verdant", "Agile Fighter", 1.0, 1.0, 1.12, 0),
    "glacial": ("FrozenTundra", "Glacial", "Frost Tank", 1.3, 0.9, 0.88, 10),
    "shadow": ("ShadowWoods", "Shadow", "Assassin", 0.82, 1.15, 1.2, -2),
    "solar": ("GoldenDunes", "Solar", "Support", 0.95, 0.92, 1.0, 2),
    "tidal": ("AzureCoast", "Tidal", "Mage", 0.86, 1.0, 1.0, 0),
    "magma": ("InfernoHighlands", "Magma", "Brute", 1.18, 1.15, 0.92, 6),
}

# Owner's balance passes: extra damage factor for one Celestial, key (biome, tier 0 Small / 1 Large / 2 Ancient).
DAMAGE_TUNE = {
    ("magma", 2): 0.8,  # 2026-12-14: Ancient Magma hit too hard, -20 %
}

TIERS = [
    # name, crystal, build, levelMin, levelMax, hp, defense, speed, radius, artRadius, exp, gold
    ("Celestial", "small", "s", 15, 20, 1300, 10, 205, 34, 62, (300, 500), 45),
    ("Celestial Titan", "large", "h", 25, 30, 4300, 22, 132, 58, 96, (800, 1200), 130),
    ("Ancient Celestial", "ancient", "h", 35, 40, 16000, 34, 138, 74, 124, (2000, 3000), 420),
]


# Bestiary texts (2026-12-27): Small, Large, Ancient.
DESCRIPTIONS = {
    "verdant": ("A slender guardian grown from a green crystal. It moves like wind through leaves: quick cuts, lashing vines, sudden leaps.",
                "A titan with the weight of an old tree. Thorns march across the ground wherever it points.",
                "The memory of the forest, given a body. When it calls, the undergrowth rises against you and your pet at once."),
    "glacial": ("A frost guardian behind a shield of ice. Slow to anger, slower to fall, and every punch leaves frost.",
                "A titan of packed snow and blue ice. Each of its blows shakes loose another winter.",
                "The cold at the heart of the tundra. It never hurries: in the end, everything near it stops moving."),
    "shadow": ("A thin guardian that is never where you last saw it. It steps through the dark and strikes from behind.",
               "A titan of black crystal that tears rifts in the ground and drowns the field in gloom.",
               "Two shadows with one will. It hunts you and your pet together, and neither can watch its back for long."),
    "solar": ("A guardian of warm light. It throws bolts of sun, blinds with its flares and mends its own cracks.",
              "It carries noon on its shoulders. The hammer falls, the rays follow, and its cracks close again.",
              "A crown of sunlight on a body of golden crystal. Under its judgement there is no shade left to stand in."),
    "tidal": ("A guardian that fights like the tide: it pulls you in, holds you in a bubble and breaks over you.",
              "A titan with the sea in its arms. Its waves roll in lanes and its whirlpools do not let go easily.",
              "The deep itself, standing upright. Its maelstrom drags in everything that swims, walks or flies."),
    "magma": ("A guardian of fire and black rock that settles everything with its fists.",
              "A titan with a furnace for a chest. The ground cracks where it lands and glows where it has been.",
              "The last guardian of the deep fires. It brings the volcano along: meteors above, lava below."),
}


def mv(id_, kind, damage, windup, recover, cooldown, rng, **kw):
    m = {"id": id_, "kind": kind, "damage": damage, "windup": windup, "recover": recover, "cooldown": cooldown, "range": rng}
    m.update(kw)
    return m


def moves(biome, tier):
    """Basic + Q/E/R (Small) or + Q/E/F/R (Large, Ancient); the Ancient adds its elite move."""
    heavy = tier > 0
    a = {"verdant": {"bind": 0.7}, "glacial": {"frost": 1}, "shadow": {"poison": 1}, "solar": {"stun": 0.55},
         "tidal": {"slow": 0.4}, "magma": {"burn": 1}}[biome]
    a2 = {k: (v * 2 if k in ("frost", "poison", "burn") else v * 1.4) for k, v in a.items()}
    L = []
    if biome == "verdant":
        if not heavy:
            L += [mv("crystal_slash", "combo", 22, 0.42, 0.35, 1.6, 150, radius=118, spread=110, count=3),
                  mv("vine_lash", "lane", 30, 0.6, 0.5, 5.0, 430, width=36, **a),
                  mv("verdant_leap", "leap", 34, 0.62, 0.55, 7.0, 520, radius=96, speed=900),
                  mv("leaf_volley", "volley", 18, 0.55, 0.5, 8.0, 600, radius=16, count=5, spread=60, speed=620)]
        else:
            L += [mv("crystal_cleave", "smash", 48, 0.7, 0.6, 2.2, 190, radius=190, spread=120),
                  mv("thorn_march", "pillars", 50, 0.8, 0.7, 6.0, 640, radius=78, count=6, **a),
                  mv("verdant_leap", "leap", 60, 0.78, 0.7, 8.0, 600, radius=150, speed=820),
                  mv("bramble_bloom", "pool", 26, 0.75, 0.6, 11.0, 520, radius=110, count=3, patch="bramble"),
                  mv("thorn_ring", "rings", 58, 0.9, 0.8, 12.0, 420, radius=420, width=70, count=3, **a2),
                  mv("bramble", "patch", 10, 0, 0, 0, 0, radius=110, duration=6.0, slow=0.45)]
    elif biome == "glacial":
        if not heavy:
            L += [mv("frost_fists", "combo", 20, 0.48, 0.4, 1.8, 140, radius=110, spread=100, count=2, **a),
                  mv("frost_ray", "lane", 28, 0.7, 0.55, 5.5, 520, width=34, **a),
                  mv("ice_ward", "shield", 0, 0.5, 0.4, 12.0, 900, duration=0.22),
                  mv("rime_burst", "burst", 34, 0.75, 0.6, 8.0, 260, radius=210, **a2)]
        else:
            L += [mv("glacier_smash", "smash", 50, 0.75, 0.65, 2.4, 190, radius=190, spread=110, **a),
                  mv("glacier_slam", "rain", 62, 0.85, 0.7, 6.5, 560, radius=170, count=1, patch="frost", **a2),
                  mv("ice_ward", "shield", 0, 0.6, 0.5, 13.0, 1200, duration=0.25),
                  mv("ice_spikes", "pillars", 52, 0.8, 0.7, 7.0, 700, radius=80, count=7, **a),
                  mv("frost_rings", "rings", 56, 0.9, 0.8, 12.0, 440, radius=440, width=72, count=3, **a2),
                  mv("frost", "patch", 8, 0, 0, 0, 0, radius=130, duration=6.0, slow=0.35, frost=1)]
    elif biome == "shadow":
        if not heavy:
            L += [mv("shadow_claws", "combo", 18, 0.36, 0.28, 1.3, 140, radius=112, spread=120, count=3, **a),
                  mv("shadow_step", "blink", 36, 0.5, 0.5, 6.0, 640, radius=105, spread=140, **a2),
                  mv("dagger_fan", "volley", 16, 0.5, 0.45, 7.0, 560, radius=15, count=5, spread=70, speed=700, **a),
                  mv("shade_rush", "dash", 34, 0.6, 0.55, 8.0, 520, width=46, speed=1150, **a2)]
        else:
            L += [mv("void_rend", "smash", 46, 0.62, 0.55, 2.0, 190, radius=185, spread=130, **a),
                  mv("shadow_step", "blink", 58, 0.6, 0.6, 7.0, 720, radius=150, spread=150, **a2),
                  mv("void_rifts", "rain", 48, 0.85, 0.7, 7.5, 620, radius=110, count=5, **a),
                  mv("gloom_veil", "pool", 22, 0.7, 0.6, 11.0, 560, radius=120, count=3, patch="gloom"),
                  mv("shade_rush", "dash", 58, 0.7, 0.65, 9.0, 620, width=70, speed=1100, **a2),
                  mv("gloom", "patch", 8, 0, 0, 0, 0, radius=120, duration=6.0, slow=0.4, poison=1)]
    elif biome == "solar":
        if not heavy:
            L += [mv("sun_bolt", "bolt", 20, 0.45, 0.4, 1.7, 560, radius=16, speed=680),
                  mv("sun_ray", "lane", 28, 0.7, 0.55, 5.5, 560, width=34, **a),
                  mv("dawn_blessing", "heal", 0, 0.65, 0.5, 11.0, 900, radius=520, duration=0.12),
                  mv("solar_flare", "rain", 30, 0.8, 0.6, 7.5, 560, radius=105, count=3, **a)]
        else:
            L += [mv("sun_hammer", "smash", 48, 0.72, 0.6, 2.3, 190, radius=190, spread=110, **a),
                  mv("sun_ray", "lane", 52, 0.8, 0.65, 6.0, 680, width=52, **a),
                  mv("dawn_blessing", "heal", 0, 0.75, 0.6, 12.0, 1200, radius=640, duration=0.1),
                  mv("judgement", "rain", 52, 0.9, 0.7, 8.0, 640, radius=120, count=5, **a),
                  mv("sunburst", "rings", 56, 0.9, 0.8, 12.0, 420, radius=420, width=74, count=2, **a2)]
    elif biome == "tidal":
        if not heavy:
            L += [mv("tide_orb", "bolt", 20, 0.42, 0.35, 1.5, 600, radius=17, speed=620, **a),
                  mv("crashing_wave", "smash", 26, 0.6, 0.5, 5.0, 260, radius=250, spread=100, **a),
                  mv("bubble_snare", "rain", 24, 0.7, 0.5, 6.5, 560, radius=100, count=2, **a2),
                  mv("whirlpool", "pull", 34, 0.7, 0.6, 9.0, 560, radius=230, duration=1.6, speed=230)]
        else:
            L += [mv("tide_volley", "volley", 24, 0.55, 0.5, 2.4, 640, radius=18, count=3, spread=36, speed=640, **a),
                  mv("tide_lanes", "lane", 48, 0.85, 0.7, 6.0, 720, width=48, count=3, **a),
                  mv("crashing_wave", "smash", 46, 0.7, 0.6, 5.5, 300, radius=300, spread=110, **a),
                  mv("whirlpool", "pull", 58, 0.8, 0.7, 9.0, 640, radius=300, duration=2.0, speed=260),
                  mv("geyser_rings", "rings", 52, 0.9, 0.8, 12.0, 440, radius=440, width=72, count=3, **a2)]
    elif biome == "magma":
        if not heavy:
            L += [mv("molten_fists", "combo", 22, 0.42, 0.35, 1.6, 140, radius=115, spread=105, count=3, **a),
                  mv("magma_charge", "dash", 32, 0.65, 0.6, 6.0, 520, width=50, speed=950, **a),
                  mv("eruption", "rain", 30, 0.8, 0.6, 7.0, 560, radius=100, count=3, patch="lava", **a),
                  mv("magma_burst", "burst", 36, 0.75, 0.6, 9.0, 240, radius=220, **a2),
                  mv("lava", "patch", 9, 0, 0, 0, 0, radius=80, duration=4.0, slow=0.2, burn=1)]
        else:
            L += [mv("magma_smash", "smash", 56, 0.72, 0.62, 2.3, 195, radius=195, spread=120, **a),
                  mv("magma_charge", "dash", 62, 0.8, 0.7, 7.0, 620, width=80, speed=880, **a),
                  mv("eruption", "rain", 54, 0.9, 0.7, 7.5, 640, radius=130, count=4, patch="lava", **a),
                  mv("molten_quake", "rings", 58, 0.9, 0.8, 11.0, 440, radius=440, width=76, count=3, **a2),
                  mv("meteor_fall", "rain", 70, 1.05, 0.8, 13.0, 700, radius=170, count=3, patch="lava", **a2),
                  mv("lava", "patch", 12, 0, 0, 0, 0, radius=110, duration=5.0, slow=0.25, burn=1)]
    if tier == 2:
        elite = {"verdant": "overgrowth", "glacial": "absolute_zero", "shadow": "twin_shadows",
                 "solar": "solar_crown", "tidal": "maelstrom", "magma": "cataclysm"}[biome]
        L.append(mv(elite, "elite", 80, 1.15, 1.0, 16.0, 1100, radius=150, count=3, **a2))
    return L


def build():
    bosses = []
    for key, (biome, disp, role, hpx, dmgx, spdx, defp) in BIOMES.items():
        for t, (suffix, crystal, bld, lmin, lmax, hp, df, spd, rad, art, exp, gold) in enumerate(TIERS):
            ms = moves(key, t)
            for m in ms:
                if m["damage"]:
                    m["damage"] = round(m["damage"] * dmgx * (1.0 if t < 2 else 1.45) * DAMAGE_TUNE.get((key, t), 1.0))
            name = f"{disp} {suffix}" if t < 2 else f"Ancient {disp} Celestial"
            bosses.append({
                "id": f"celestial_{key}_{crystal}", "name": name, "title": f"{role} - woken from a {disp} Crystal",
                "description": DESCRIPTIONS[key][t],
                "biome": biome, "tier": "celestial", "crystal": crystal, "build": bld,
                "level": lmin, "levelMin": lmin, "levelMax": lmax,
                "hp": round(hp * hpx), "defense": df + defp + (6 if t == 2 else 0), "speed": round(spd * spdx),
                "radius": rad, "artRadius": art, "detect": 640 if t < 2 else 760, "leash": 1500 if t < 2 else 1700,
                "enrageAt": 0.5 if t == 2 else 0.35,
                "exp": exp[0], "expMin": exp[0], "expMax": exp[1], "petExp": exp[0], "gold": gold, "shards": 0,
                "roarSound": f"celestial/roar_{key}", "hurtSound": f"celestial/roar_{key}", "dieSound": f"celestial/die_{key}",
                "openText": "CRACKED!",
                "moves": ms,
            })
    rules = {
        "_comment": "Crystal rules (CelestialSystem). Counts are per region and cycle, not scaled with the map.",
        "summonChance": 0.7,
        "activateRange": [150, 210, 280],
        "chargeSeconds": 0.7,
        "awakenSeconds": [1.3, 1.6, 2.2],
        "perRegion": {"singles": 140, "clusters": 16, "large": 22, "ancientChance": 0.35, "ancientClusterChance": 0.06},
        "biomeScale": {"verdant": 1.0, "glacial": 0.9, "shadow": 1.0, "solar": 0.85, "tidal": 0.7, "magma": 0.9},
        "spacing": 900,
        "clusterSpread": 300,
        "campDistance": 2600,
        "fightRoom": 300,
        "clusterCap": 2,
        "globalCap": 6,
        "drops": {
            "small": {"celestial_shard": [2, 3], "elemental_core": [0, 1, 0.25]},
            "large": {"celestial_shard": [4, 6], "elemental_core": [1, 2, 0.5]},
            "ancient": {"celestial_shard": [10, 14], "elemental_core": [3, 4, 0.5], "crystal_essence": [1, 2, 0.3]},
        },
    }
    data = {"_comment": "Generated by tools/gen_celestials_data.py (2026-12-13). Celestial Crystal System; trial numbers.",
            "crystals": rules, "bosses": bosses}
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(data, fh, indent=1)
        fh.write("\n")
    print(f"wrote {len(bosses)} celestials")


if __name__ == "__main__":
    build()
