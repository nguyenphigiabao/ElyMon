"""Mythical Pets: MAGMA batch (owner spec 2026-12-09: Phoenix, Magma Chimera, Cerberus), GLACIAL
batch (2026-12-10: Yeti, Glacial Qilin, Frost Wyrm), TIDAL batch (2026-12-10: Leviathan, Kraken,
Hippocampus; Crocodile / Octopus / Otter evolve into them) and THUNDER batch (2026-12-10: Thunderbird,
Raiju, Storm Pegasus; Golden Eagle / Cheetah / Peregrine Falcon) and QUAKE batch (2026-12-11: Behemoth,
World Turtle, Gargoyle; Elephant / Pangolin / Rhinoceros).

Writes the three Mythical forms into data/pets.json and their 18 skills into data/skills.json, and
links each Base Pet to its form ("mythical" block): Red Fox -> Phoenix, Lion -> Magma Chimera,
African Wild Dog -> Cerberus. Since 2026-12-28 the link only gives the Mythical its element (any Base Pet
of that element at pets.rules mythicalLevel unlocks one of the three) and reads old saves. A Mythical is
drawn `artScale` times bigger (close to a Sub-Boss).

Numbers are trial numbers (stronger than any Base Pet at Lv 40), kept here to rebalance in one place.
Re-running replaces the generated entries (idempotent).

Run:  python tools/gen_mythic_pets_data.py </dev/null
"""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_base_pets_data import compact, skill_text, pet_text, insert_before_last_bracket  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PETS = os.path.join(ROOT, "data", "pets.json")
SKILLS = os.path.join(ROOT, "data", "skills.json")


def L(a, b, n=5, nd=2):
    """n values from a to b (rank table)."""
    out = [a + (b - a) * i / (n - 1) for i in range(n)]
    return [round(v, nd) if isinstance(v, float) and v != int(v) else int(round(v)) for v in out]


def sk(id_, name, slot, behavior, fx, desc, st, targeting=None, passive=None, look=None, element="Magma"):
    s = {"id": id_, "name": name, "slot": slot, "behavior": behavior}
    if targeting:
        s["targeting"] = targeting
    if passive:
        s["passive"] = passive
    s["fx"] = fx
    if look:
        s["look"] = look
    s["element"] = element
    s["description"] = desc
    s["stats"] = st
    return s


def stats(hp, atk, df, ms, aspd, rng, heal=1, control=5):
    return {"hp": hp, "atk": atk, "def": df, "moveSpeed": ms, "attackSpeed": aspd, "attackRange": rng, "heal": heal, "control": control}


# Owner 2026-12-23: whoever stands on the lava of these three burns, and it hurts. The same fire everywhere (half their
# ATK a second, kept up 2 s after stepping off; it never stacks); poolRadius / poolDuration: the lava a blow leaves behind.
LAVA = {"infernoDps": 120, "infernoDuration": 2}

# ---------------------------------------------------------------------------------------------
# Phoenix - Ranged Burst Mage / Sustain. Fire from the sky: molten feathers, magma orbs, eruptions,
# a burning dive, and a rebirth that floods the ground with fire and heals.
# ---------------------------------------------------------------------------------------------
PHOENIX_SKILLS = [
    sk("magma_feather", "Magma Feather", "Basic", "basicRanged", "m_feather",
       "Flicks a molten feather that bores into the target and leaves a spot of burning lava.",
       {"speed": 760, "projectileRadius": 12, "poolDuration": 1.9, "poolRadius": 35, **LAVA}, look="magmaFeather"),
    sk("eternal_flame", "Eternal Flame", "Passive", "passive", "m_feather",
       "Feathers leave a deep magma burn that stacks twice.",
       {"burnDps": 8, "burnAttackScaling": 0.18, "burnDuration": 3.5, "maxStacks": 2}, passive="onHitStatus"),
    sk("magma_orb", "Magma Orb", "Q", "projectile", "m_orb",
       "Hurls a sphere of boiling magma. It bursts on impact and leaves a pool of lava that burns everyone standing in it.",
       {**LAVA, "damage": L(70, 150), "attackScaling": 0.75, "burnDps": L(8, 16), "burnDuration": 3, "range": 560, "speed": 620,
        "projectileRadius": 22, "explodeRadius": 120, "poolDuration": 3, "poolDps": L(14, 30), "poolRadius": 100,
        "cooldown": L(7, 5)}, targeting="direction", look="magmaOrb"),
    sk("eruption", "Eruption", "E", "groundZone", "m_eruption",
       "Splits the ground at a point: a magma eruption hurls enemies, then the vent keeps spilling lava that burns everyone standing in it.",
       {**LAVA, "damage": L(80, 160), "attackScaling": 0.8, "radius": L(130, 150), "range": 520, "stunDuration": 0.4,
        "burnDps": 10, "burnDuration": 3, "tickDamage": L(16, 32), "duration": 3.5, "tickInterval": 0.5,
        "cooldown": L(11, 9)}, targeting="groundPoint"),
    sk("flame_wings", "Flame Wings", "F", "dash", "m_dive",
       "Folds its blazing wings and dives on a spot, exploding on impact and leaving a pool of burning lava.",
       {"leap": 1, "poolDuration": 3.4, "poolRadius": L(124, 143), **LAVA, "damage": L(70, 150), "attackScaling": 0.8, "impactRadius": L(130, 150), "dashDistance": L(340, 420),
        "burnDps": 10, "burnDuration": 3, "knockback": 120, "cooldown": L(10, 8)}, targeting="direction"),
    sk("phoenix_rebirth", "Phoenix Rebirth", "R", "nova", "m_rebirth",
       "Rises in a pillar of fire and spreads its wings: a legendary firestorm scorches everything around, the "
       "ground turns to burning lava, the Phoenix heals and its partner is shielded.",
       {**LAVA, "chargeTime": 0.6, "radius": [300, 330, 360], "damage": [200, 280, 360], "attackScaling": 1.3,
        "burnDps": [16, 20, 24], "burnDuration": 5, "maxStacks": 2, "tickDamage": [24, 32, 40], "duration": 5,
        "tickInterval": 0.5, "knockback": 180, "selfHeal": [300, 450, 600], "healScaling": 0.5,
        "playerShield": [150, 220, 300], "cooldown": [60, 54, 48]}, targeting="selfArea"),
]

# ---------------------------------------------------------------------------------------------
# Magma Chimera - Tank Bruiser / zone control. Lion body in volcanic armour, a goat head that spits
# magma, a serpent tail that lashes lava; its Ultimate opens a volcano.
# ---------------------------------------------------------------------------------------------
CHIMERA_SKILLS = [
    sk("molten_maul", "Molten Maul", "Basic", "basicMelee", "m_maul",
       "Crushing swipes of red-hot claws that also hit enemies beside the target.",
       {"splashRadius": 80, "splashPct": 45, "strikeRadius": 36}),
    sk("volcanic_hide", "Volcanic Hide", "Passive", "passive", "m_maul",
       "Plates of volcanic rock: the Chimera takes 25% less damage.", {"damageReductionPct": 25}, passive="petArmor"),
    sk("goat_hellfire", "Goat's Hellfire", "Q", "projectile", "m_goat",
       "The goat head bleats and spits three bolts of magma that burst into pools of burning lava.",
       {"poolDuration": 3.2, "poolRadius": 70, **LAVA, "count": 3, "spreadAngle": 26, "damage": L(45, 85), "attackScaling": 0.5, "burnDps": 8, "burnDuration": 3,
        "range": 520, "speed": 700, "projectileRadius": 16, "explodeRadius": 70, "cooldown": L(7, 5)},
       targeting="direction", look="magmaBolt"),
    sk("serpent_lash", "Serpent Lash", "E", "cone", "m_tail",
       "The serpent tail whips a wide arc of lava: enemies are burned and slowed.",
       {"angle": 150, "range": L(210, 250), "damage": L(70, 130), "attackScaling": 0.7, "slowPct": 40, "slowDuration": 2,
        "burnDps": 8, "burnDuration": 3, "cooldown": L(9, 7)}, targeting="cone"),
    sk("molten_pounce", "Molten Pounce", "F", "dash", "m_pounce",
       "Leaps onto a spot and slams down in a magma shockwave that stuns and leaves burning lava; the armour hardens into a shield.",
       {"leap": 1, "poolDuration": 3.6, "poolRadius": L(126, 147), **LAVA, "damage": L(80, 160), "attackScaling": 0.85, "impactRadius": L(120, 140), "dashDistance": L(300, 380),
        "stunDuration": L(0.6, 1.0), "selfShield": L(100, 220), "duration": 4, "cooldown": L(11, 9)}, targeting="direction"),
    sk("volcanic_eruption", "Volcanic Eruption", "R", "groundZone", "m_volcano",
       "Roars a volcano out of the ground: it erupts, hurling burning rock over the whole area for four seconds. Everyone standing in the lava burns.",
       {**LAVA, "chargeTime": 0.6, "range": 560, "radius": [260, 285, 310], "strikes": [8, 10, 12], "duration": 4,
        "damage": [40, 50, 60], "attackScaling": 0.3, "burnDps": 14, "burnDuration": 4, "cooldown": [60, 54, 48]},
       targeting="groundPoint"),
]

# ---------------------------------------------------------------------------------------------
# Cerberus - Aggressive Bruiser / Melee DPS (owner spec section 8). Three heads, a lava charge, a
# three-throated roar, and the Gates of Hell.
# ---------------------------------------------------------------------------------------------
CERBERUS_SKILLS = [
    sk("hellfang", "Hellfang", "Basic", "basicMelee", "m_bite",
       "The three heads take turns biting with molten fangs.", {"strikeRadius": 34}),
    sk("three_hungers", "Three Hungers", "Passive", "passive", "m_bite",
       "Every third attack all three heads bite at once: +70% ATK, a burn, and 12% of the damage healed.",
       {"everyNth": 3, "attackScaling": 0.7, "burnDps": 10, "burnDuration": 3, "lifestealPct": 12}, passive="everyNth"),
    sk("triple_bite", "Triple Bite", "Q", "targetDebuff", "m_triple",
       "Lunges onto the prey and the three heads bite one after another; the last bite stuns.",
       {"blink": 1, "hits": 3, "hitInterval": 0.17, "damage": L(45, 85), "attackScaling": 0.55, "burnDps": L(6, 10),
        "burnDuration": 3, "stunDuration": L(0.5, 0.9), "lifestealPct": 10, "range": 320, "cooldown": L(8, 6)},
       targeting="unit"),
    sk("infernal_charge", "Infernal Charge", "E", "dash", "m_charge",
       "Lowers its heads and charges, leaving a river of burning lava behind; the end of the charge explodes in magma.",
       {"poolDuration": 3.6, "poolRadius": L(137, 158), **LAVA, "damage": L(60, 120), "attackScaling": 0.7, "dashDistance": L(320, 400), "pathWidth": 80,
        "impactRadius": L(130, 150), "knockback": 150, "trailDps": L(14, 30), "trailDuration": 3, "burnDps": 8,
        "burnDuration": 3, "cooldown": L(10, 8)}, targeting="direction"),
    sk("hellfire_roar", "Hellfire Roar", "F", "selfPulse", "m_roar",
       "All three heads roar: a ring of magma bursts out of the ground, burning, slowing and cracking armour.",
       {"radius": L(220, 260), "damage": L(50, 90), "attackScaling": 0.45, "slowPct": 35, "slowDuration": 2,
        "defenseReductionPct": L(20, 40), "duration": 4, "burnDps": 8, "burnDuration": 3, "cooldown": L(14, 10)},
       targeting="selfArea"),
    sk("gates_of_hell", "Gates of Hell", "R", "nova", "m_hellgate",
       "Tears the ground open: magma fissures spread, giant lava pillars erupt across the area, and the lava "
       "burns everyone standing in it. Everything inside is stunned; Cerberus feeds on the damage.",
       {**LAVA, "chargeTime": 0.6, "radius": [340, 370, 400], "damage": [220, 300, 380], "attackScaling": 1.4,
        "burnDps": [16, 20, 24], "burnDuration": 5, "maxStacks": 2, "stunDuration": [0.8, 1.0, 1.2],
        "tickDamage": [28, 36, 44], "duration": 5, "tickInterval": 0.5, "lifestealPct": 15, "cooldown": [60, 54, 48]},
       targeting="selfArea"),
]


# =============================================================================================
# GLACIAL batch (owner spec 2026-12-10): blizzards, cold wind, frost, ice crystals, wide freezes, heavy
# ice impacts. A Glacial freeze holds normal targets 3 s and bosses 2.5 s (StatusRules glacialFreeze /
# glacialBossFreeze, not shortened by the boss hard-CC rule) and shatters off the body when it ends.
# fx names start with "g_" (src/systems/pets/GlacialPets.cpp).
# =============================================================================================
def gk(*a, **k):
    return sk(*a, element="Glacial", **k)


# ---------------------------------------------------------------------------------------------
# Yeti - Heavy Tank / Crowd Control. Fists of ice, an avalanche charge, a roar that freezes, and a
# cataclysm of rising ice blocks under a blizzard.
# ---------------------------------------------------------------------------------------------
YETI_SKILLS = [
    gk("frost_fist", "Frost Fist", "Basic", "basicMelee", "g_fist",
       "Crushing blows of ice-armoured fists that also hit enemies beside the target.",
       {"splashRadius": 85, "splashPct": 45, "strikeRadius": 40}),
    gk("glacier_hide", "Glacier Hide", "Passive", "passive", "g_fist",
       "Plates of glacier ice in the fur: the Yeti takes 25% less damage.", {"damageReductionPct": 25}, passive="petArmor"),
    gk("frozen_smash", "Frozen Smash", "Q", "groundZone", "g_smash",
       "Raises an arm and smashes the ground: the ice shatters in a shockwave, stunning, and the broken ice "
       "keeps slowing enemies.",
       {"damage": L(80, 160), "attackScaling": 0.85, "radius": L(130, 150), "range": 240, "stunDuration": 0.5,
        "slowPct": 40, "slowDuration": 0.8, "tickDamage": L(12, 24), "duration": 3, "tickInterval": 0.5,
        "cooldown": L(8, 6)}, targeting="groundPoint"),
    gk("avalanche_charge", "Avalanche Charge", "E", "dash", "g_avalanche",
       "Curls up and rolls forward like a giant snowball, knocking enemies aside; the avalanche bursts at the end.",
       {"damage": L(70, 140), "attackScaling": 0.75, "dashDistance": L(320, 400), "pathWidth": 90,
        "impactRadius": L(120, 140), "knockback": 220, "slowPct": 35, "slowDuration": 2, "cooldown": L(10, 8)},
       targeting="direction"),
    gk("absolute_frost", "Absolute Frost", "F", "selfPulse", "g_roar",
       "A roar that calls a blizzard around the Yeti: every enemy caught is frozen solid for 3 s (bosses 2.5 s), "
       "then stays chilled.",
       {"radius": L(230, 270), "damage": L(50, 100), "attackScaling": 0.5, "freezeDuration": 3, "slowPct": 40,
        "slowDuration": 5, "cooldown": L(16, 12)}, targeting="selfArea"),
    gk("glacial_cataclysm", "Glacial Cataclysm", "R", "nova", "g_cataclysm",
       "Punches the ground: giant blocks of ice burst up one after another, freezing everything inside, then a "
       "violent blizzard grinds the area.",
       {"chargeTime": 0.6, "radius": [320, 350, 380], "damage": [220, 300, 380], "attackScaling": 1.35,
        "freezeDuration": 3, "tickDamage": [26, 34, 42], "duration": 5, "tickInterval": 0.5, "cooldown": [60, 54, 48]},
       targeting="selfArea"),
]

# ---------------------------------------------------------------------------------------------
# Glacial Qilin - Agile Mage / Precision DPS. Rime bolts, a giant frost lance from the horn, a dash
# that leaves a blade of ice, a crystal prison, and an eternal winter of falling ice spears.
# ---------------------------------------------------------------------------------------------
QILIN_SKILLS = [
    gk("rime_bolt", "Rime Bolt", "Basic", "basicRanged", "g_bolt",
       "Fires a sharp bolt of rime from its horn.", {"speed": 820, "projectileRadius": 11}, look="glacialShard"),
    gk("frostbite_precision", "Frostbite Precision", "Passive", "passive", "g_bolt",
       "Every third bolt is a frost lance: +60% ATK and a 30% chill.",
       {"everyNth": 3, "attackScaling": 0.6, "slowPct": 30, "slowDuration": 1.5}, passive="everyNth"),
    gk("frost_lance", "Frost Lance", "Q", "projectile", "g_lance",
       "Forms a giant spear of ice on its horn and hurls it: it pierces every enemy in its path and chills them.",
       {"damage": L(90, 180), "attackScaling": 0.95, "range": 640, "speed": 1000, "projectileRadius": 20, "pierce": 1,
        "slowPct": 30, "slowDuration": 2, "cooldown": L(7, 5)}, targeting="direction", look="glacialLance"),
    gk("glacial_dash", "Glacial Dash", "E", "dash", "g_dash",
       "Dashes through enemies, slashing them, and leaves a trail of jagged ice that cuts and slows.",
       {"damage": L(60, 120), "attackScaling": 0.7, "dashDistance": L(340, 420), "pathWidth": 70,
        "trailDps": L(14, 28), "trailDuration": 3, "slowPct": 35, "slowDuration": 1.5, "cooldown": L(9, 7)},
       targeting="direction"),
    gk("crystal_prison", "Crystal Prison", "F", "targetDebuff", "g_prison",
       "Ice crystals rise around a target and close in: it is frozen solid for 3 s (bosses 2.5 s).",
       {"damage": L(60, 120), "attackScaling": 0.6, "freezeDuration": 3, "range": 480, "cooldown": L(15, 12)},
       targeting="unit"),
    gk("eternal_winter", "Eternal Winter", "R", "groundZone", "g_winter",
       "Raises its horn to the sky: a huge ice storm gathers over the area and spears of ice keep falling for four "
       "seconds, chilling everything they strike.",
       {"chargeTime": 0.6, "range": 600, "radius": [280, 305, 330], "strikes": [10, 12, 14], "duration": 4,
        "damage": [42, 52, 62], "attackScaling": 0.32, "slowPct": 40, "slowDuration": 1.5, "cooldown": [60, 54, 48]},
       targeting="groundPoint"),
]

# ---------------------------------------------------------------------------------------------
# Frost Wyrm - Ranged Artillery / AOE DPS. Frost orbs, a freezing breath, rows of ice spikes, a wing
# beat of blizzard, and Absolute Zero: a beam from the sky that freezes the ground, then ice pillars.
# ---------------------------------------------------------------------------------------------
WYRM_SKILLS = [
    gk("frost_orb", "Frost Orb", "Basic", "basicRanged", "g_orb",
       "Spits an orb of freezing energy.", {"speed": 640, "projectileRadius": 15}, look="glacialOrb"),
    gk("rime_scales", "Rime Scales", "Passive", "passive", "g_orb",
       "The Wyrm's frost clings: every hit chills by 25%.", {"slowPct": 25, "slowDuration": 2}, passive="onHitStatus"),
    gk("frost_breath", "Frost Breath", "Q", "cone", "g_breath",
       "Breathes a wide blast of freezing energy: every enemy in it is frozen for 3 s (bosses 2.5 s).",
       {"angle": 70, "range": L(280, 330), "damage": L(70, 140), "attackScaling": 0.75, "freezeDuration": 3,
        "cooldown": L(12, 10)}, targeting="cone"),
    gk("ice_spikes", "Ice Spikes", "E", "cone", "g_spikes",
       "A row of great ice spikes bursts out of the ground one after another along a line, tossing and chilling.",
       {"angle": 24, "range": L(460, 520), "damage": L(80, 160), "attackScaling": 0.8, "stunDuration": 0.6,
        "slowPct": 30, "slowDuration": 2, "cooldown": L(9, 7)}, targeting="cone"),
    gk("blizzard_wings", "Blizzard Wings", "F", "selfPulse", "g_wings",
       "Beats its great wings: a blizzard of razor ice blows everything away and slows it hard.",
       {"radius": L(240, 280), "damage": L(60, 110), "attackScaling": 0.55, "knockback": 200, "slowPct": 45,
        "slowDuration": 2.5, "cooldown": L(13, 10)}, targeting="selfArea"),
    gk("absolute_zero", "Absolute Zero", "R", "groundZone", "g_zero",
       "Rears up and gathers the cold, then fires a huge beam into the ground: everything in the area freezes for "
       "3 s (bosses 2.5 s) and great ice pillars keep rising for four seconds.",
       {"chargeTime": 0.8, "range": 620, "radius": [300, 330, 360], "burstDamage": [160, 220, 280], "burstScaling": 1.0,
        "freezeDuration": 3, "strikes": [8, 10, 12], "duration": 4, "damage": [40, 50, 60], "attackScaling": 0.3,
        "cooldown": [60, 54, 48]}, targeting="groundPoint"),
]


# =============================================================================================
# TIDAL batch (owner spec 2026-12-10): giant waves, whirlpools, tides, water pressure, the deep sea.
# fx names start with "t_" (src/systems/pets/TidalPets.cpp). New mechanics: a Tidal zone keeps pulling toward its centre
# ("tickPull") and can collapse in a final burst ("endDamage" / "endScaling" / "endStun"); a target skill
# can splash around the target ("splashRadius" / "splashPct").
# =============================================================================================
def tk(*a, **k):
    return sk(*a, element="Tidal", **k)


# ---------------------------------------------------------------------------------------------
# Leviathan - AOE Controller / Heavy DPS. The ancient serpent of the abyss: crushing jaws, a wave that
# throws enemies back, a maelstrom that drags them in and collapses, and the Wrath of the Deep.
# ---------------------------------------------------------------------------------------------
LEVIATHAN_SKILLS = [
    tk("abyssal_fang", "Abyssal Fang", "Basic", "basicMelee", "t_fang",
       "Crushing bites of the abyssal jaws; the water they drag along hits enemies beside the target.",
       {"splashRadius": 90, "splashPct": 45, "strikeRadius": 40}),
    tk("crushing_depths", "Crushing Depths", "Passive", "passive", "t_fang",
       "Every third bite releases the pressure of the deep: +80% ATK and a 30% slow.",
       {"everyNth": 3, "attackScaling": 0.8, "slowPct": 30, "slowDuration": 1.5}, passive="everyNth"),
    tk("abyssal_bite", "Abyssal Bite", "Q", "targetDebuff", "t_bite",
       "Lunges onto the prey and snaps its jaws shut: the water pressure explodes around the target and stuns.",
       {"blink": 1, "damage": L(90, 170), "attackScaling": 0.9, "stunDuration": L(0.4, 0.7), "splashRadius": L(120, 140),
        "splashPct": 60, "range": 340, "cooldown": L(8, 6)}, targeting="unit"),
    tk("abyssal_surge", "Tidal Surge", "E", "cone", "t_surge",
       "Raises a great wave and hurls it forward: everything in front is crushed, swept back and slowed.",
       {"angle": 100, "range": L(300, 360), "damage": L(80, 160), "attackScaling": 0.8, "knockback": 240,
        "slowPct": 30, "slowDuration": 1.5, "cooldown": L(10, 8)}, targeting="cone"),
    tk("maelstrom", "Maelstrom", "F", "groundZone", "t_maelstrom",
       "Opens a huge whirlpool: it drags every enemy toward its centre and grinds them, then collapses in a "
       "burst of water pressure that stuns.",
       {"range": 520, "radius": L(170, 200), "damage": L(30, 60), "attackScaling": 0.3, "tickDamage": L(20, 40),
        "duration": 2.5, "tickInterval": 0.25, "tickPull": L(40, 55), "slowPct": 40, "slowDuration": 0.6,
        "endDamage": L(110, 210), "endScaling": 0.9, "endStun": 0.6, "cooldown": L(14, 11)}, targeting="groundPoint"),
    tk("wrath_of_the_deep", "Wrath of the Deep", "R", "nova", "t_wrath",
       "A colossal water column rises around the Leviathan, then collapses into a tsunami that sweeps the whole "
       "area, throws enemies back and leaves it flooded.",
       {"chargeTime": 0.8, "radius": [360, 390, 420], "damage": [240, 320, 400], "attackScaling": 1.4, "knockback": 200,
        "slowPct": 45, "slowDuration": 3, "tickDamage": [24, 32, 40], "duration": 4, "tickInterval": 0.5,
        "cooldown": [60, 54, 48]}, targeting="selfArea"),
]

# ---------------------------------------------------------------------------------------------
# Kraken - Crowd Control / Multi-target DPS. Abyssal ink orbs, tentacles that slam and grab, a prison
# of tentacles in a whirlpool, and the Kraken's Wrath: every arm rises from the sea and pounds the field.
# ---------------------------------------------------------------------------------------------
KRAKEN_SKILLS = [
    tk("abyssal_ink", "Abyssal Ink", "Basic", "basicRanged", "t_orb",
       "Spits an orb of dark abyssal water.", {"speed": 680, "projectileRadius": 15}, look="abyssOrb"),
    tk("crushing_grip", "Crushing Grip", "Passive", "passive", "t_orb",
       "Every third attack a tentacle slams the target: +70% ATK and a 35% slow.",
       {"everyNth": 3, "attackScaling": 0.7, "slowPct": 35, "slowDuration": 1.5}, passive="everyNth"),
    tk("crushing_tentacles", "Crushing Tentacles", "Q", "groundZone", "t_tentacles",
       "Tentacles burst from the ground around a spot and slam down one after another, stunning; the churned "
       "water keeps grinding and slowing.",
       {"range": 480, "radius": L(140, 160), "damage": L(90, 170), "attackScaling": 0.9, "stunDuration": L(0.5, 0.8),
        "tickDamage": L(10, 20), "duration": 2, "tickInterval": 0.5, "slowPct": 30, "slowDuration": 0.6,
        "cooldown": L(8, 6)}, targeting="groundPoint"),
    tk("abyssal_grasp", "Abyssal Grasp", "E", "targetDebuff", "t_grasp",
       "A giant tentacle shoots out, coils around the target and drags it to the Kraken, holding it.",
       {"damage": L(70, 140), "attackScaling": 0.7, "pull": L(260, 320), "stunDuration": L(0.6, 0.9), "range": 460,
        "cooldown": L(10, 8)}, targeting="unit"),
    tk("tidal_prison", "Tidal Prison", "F", "groundZone", "t_prison",
       "Tentacles rise in a ring around a whirlpool: enemies inside are ground down, slowed hard and held in.",
       {"range": 500, "radius": L(160, 190), "damage": L(50, 90), "attackScaling": 0.5, "tickDamage": L(24, 44),
        "duration": 4, "tickInterval": 0.5, "tickPull": L(24, 32), "slowPct": 55, "slowDuration": 0.8,
        "cooldown": L(15, 12)}, targeting="groundPoint"),
    tk("krakens_wrath", "Kraken's Wrath", "R", "groundZone", "t_kraken",
       "Every giant tentacle rises from the sea and pounds the battlefield again and again for four seconds: "
       "shockwaves of water, stuns and slows.",
       {"chargeTime": 0.7, "range": 560, "radius": [300, 330, 360], "strikes": [9, 11, 13], "duration": 4,
        "damage": [50, 60, 70], "attackScaling": 0.35, "stunDuration": 0.3, "slowPct": 30, "slowDuration": 1.5,
        "cooldown": [60, 54, 48]}, targeting="groundPoint"),
]

# ---------------------------------------------------------------------------------------------
# Hippocampus - High Mobility / Burst DPS. The sea warhorse: hooves of the tide, a high-pressure water
# spear, a rush wrapped in a whirl of water, a spinning kick, and a leap through a tsunami.
# ---------------------------------------------------------------------------------------------
HIPPOCAMPUS_SKILLS = [
    tk("tide_hoof", "Tide Hoof", "Basic", "basicMelee", "t_hoof",
       "Quick strikes of sea-armoured hooves, splashing seawater.", {"strikeRadius": 34}),
    tk("riptide", "Riptide", "Passive", "passive", "t_hoof",
       "Every third strike crashes a wave into the target: +80% ATK and a short knockback.",
       {"everyNth": 3, "attackScaling": 0.8, "knockback": 90}, passive="everyNth"),
    tk("tidal_spear", "Tidal Spear", "Q", "projectile", "t_spear",
       "Hurls a spear of high-pressure water that pierces every enemy in its path.",
       {"damage": L(90, 180), "attackScaling": 0.95, "range": 620, "speed": 1150, "projectileRadius": 18, "pierce": 1,
        "slowPct": 25, "slowDuration": 1.2, "cooldown": L(6, 4.5)}, targeting="direction", look="tideSpear"),
    tk("oceanic_rush", "Oceanic Rush", "E", "dash", "t_rush",
       "Charges forward at full gallop wrapped in a whirl of seawater, slamming aside everything in its path.",
       {"damage": L(70, 140), "attackScaling": 0.75, "dashDistance": L(360, 440), "pathWidth": 80, "knockback": 120,
        "cooldown": L(8, 6)}, targeting="direction"),
    tk("whirlpool_kick", "Whirlpool Kick", "F", "selfPulse", "t_kick",
       "Rears and spins on its tail: a whirlpool bursts around it and kicks every enemy away.",
       {"radius": L(200, 240), "damage": L(70, 130), "attackScaling": 0.65, "knockback": 240, "slowPct": 30,
        "slowDuration": 1.5, "cooldown": L(11, 8)}, targeting="selfArea"),
    tk("tsunami_breaker", "Tsunami Breaker", "R", "dash", "t_breaker",
       "Leaps high and calls a giant wave, then bursts through it at full speed and crashes down in a huge "
       "impact of water that throws enemies back.",
       {"leap": 1, "chargeTime": 0.6, "damage": [230, 310, 390], "attackScaling": 1.4, "dashDistance": [480, 520, 560],
        "impactRadius": [220, 245, 270], "pathWidth": 110, "knockback": 220, "slowPct": 40, "slowDuration": 2,
        "cooldown": [60, 54, 48]}, targeting="direction"),
]


# =============================================================================================
# THUNDER batch (owner spec 2026-12-10): thunder, storms and the energy of the sky. Branching natural
# lightning, storm clouds, flashes, bolts striking the ground, energy jumping between targets; the sound
# is real thunder (clap, rolling, echoing), never a plain electronic zap. fx names start with "s_" (storm,
# src/systems/pets/ThunderPets.cpp). New mechanics: a storm zone of strikes can end in a final thunderclap ("endDamage" /
# "endScaling" / "endStun"); a chain can end in a finishing blow around its last target ("finishRadius" /
# "finishDamage" / "finishScaling" / "finishStun"); Thunder whirlwinds pull toward their centre ("tickPull").
# =============================================================================================
def zk(*a, **k):
    return sk(*a, element="Thunder", **k)


# ---------------------------------------------------------------------------------------------
# Thunderbird - Aerial Artillery / AOE DPS. The storm eagle: lightning feathers, a talon strike that
# discharges, a plunge that explodes, a barrage of bolts, and the Wrath of the Storm.
# ---------------------------------------------------------------------------------------------
THUNDERBIRD_SKILLS = [
    zk("thunder_quill", "Thunder Quill", "Basic", "basicRanged", "s_quill",
       "Flings a storm feather crackling with lightning.", {"speed": 820, "projectileRadius": 14}, look="thunderQuill"),
    zk("skys_judgement", "Sky's Judgement", "Passive", "passive", "s_quill",
       "Every third feather calls a bolt down from the sky onto the target: +80% ATK and a short stun.",
       {"everyNth": 3, "attackScaling": 0.8, "stunDuration": 0.25}, passive="everyNth"),
    zk("thunder_talons", "Thunder Talons", "Q", "targetDebuff", "s_talons",
       "Swoops onto the prey and rakes it with its talons: the lightning they carry explodes around the target.",
       {"blink": 1, "damage": L(90, 170), "attackScaling": 0.9, "stunDuration": L(0.3, 0.5), "splashRadius": L(110, 130),
        "splashPct": 60, "range": 420, "cooldown": L(8, 6)}, targeting="unit"),
    zk("storm_plunge", "Storm Dive", "E", "dash", "s_dive",
       "Climbs into the storm, then plunges like a bolt and explodes in thunder where it lands.",
       {"leap": 1, "damage": L(100, 190), "attackScaling": 0.95, "dashDistance": L(380, 460), "impactRadius": L(150, 175),
        "knockback": 160, "stunDuration": 0.4, "cooldown": L(11, 9)}, targeting="direction"),
    zk("lightning_barrage", "Lightning Barrage", "F", "groundZone", "s_barrage",
       "Calls a storm cloud over an area: bolt after bolt strikes every enemy beneath it.",
       {"range": 560, "radius": L(190, 220), "strikes": [6, 6, 7, 7, 8], "duration": 2.0, "damage": L(35, 60),
        "attackScaling": 0.3, "stunDuration": 0.15, "cooldown": L(13, 10)}, targeting="groundPoint"),
    zk("wrath_of_the_storm", "Wrath of the Storm", "R", "groundZone", "s_wrath",
       "Spreads its wings and calls a great thunderstorm: giant bolts keep striking the battlefield, and it ends "
       "in a thunderclap that stuns everything beneath the storm.",
       {"chargeTime": 0.8, "range": 560, "radius": [320, 350, 380], "strikes": [9, 11, 13], "duration": 4,
        "damage": [50, 60, 70], "attackScaling": 0.35, "stunDuration": 0.2, "endDamage": [180, 240, 300], "endScaling": 1.0,
        "endStun": 0.8, "cooldown": [60, 54, 48]}, targeting="groundPoint"),
]

# ---------------------------------------------------------------------------------------------
# Raiju - Assassin / High Mobility Burst DPS. The thunder beast: lightning claws, a flash step as a bolt,
# chain thunder, and a rampage from enemy to enemy that ends in a thunderclap.
# ---------------------------------------------------------------------------------------------
RAIJU_SKILLS = [
    zk("thunder_rake", "Thunder Rake", "Basic", "basicMelee", "s_rake",
       "Fast rakes of electrified claws.", {"strikeRadius": 36}),
    zk("static_charge", "Static Charge", "Passive", "passive", "s_rake",
       "Every third rake discharges the charge it builds: +90% ATK and a short stun.",
       {"everyNth": 3, "attackScaling": 0.9, "stunDuration": 0.25}, passive="everyNth"),
    zk("lightning_claw", "Lightning Claw", "Q", "targetDebuff", "s_claws",
       "Springs onto the target and tears into it with five lightning-fast claw strikes, each one throwing a spark "
       "of lightning; the last stuns.",
       {"blink": 1, "hits": 5, "hitInterval": 0.09, "followUpPct": 100, "damage": L(34, 62), "attackScaling": 0.32,
        "stunDuration": L(0.3, 0.45), "range": 360, "cooldown": L(7, 5)}, targeting="unit"),
    zk("flashstep", "Flashstep", "E", "dash", "s_flash",
       "Becomes a bolt of lightning and flashes straight through its enemies, leaving a charged trail.",
       {"damage": L(80, 150), "attackScaling": 0.8, "dashDistance": L(360, 440), "pathWidth": 70, "trailDps": L(20, 36),
        "trailDuration": 2.5, "cooldown": L(8, 6)}, targeting="direction"),
    zk("chain_thunder", "Chain Thunder", "F", "chainLightning", "s_chain",
       "Hurls a bolt of thunder at the enemy nearest the cursor; it leaps on from enemy to enemy.",
       {"damage": L(90, 160), "attackScaling": 0.85, "bounces": [3, 3, 4, 4, 5], "bounceRange": 260, "falloff": 0.85,
        "stunDuration": L(0.3, 0.5), "range": 420, "cooldown": L(10, 8)}, targeting="unit"),
    zk("thunder_god_rampage", "Thunder God Rampage", "R", "chainLightning", "s_rampage",
       "Charges with lightning and rampages as a bolt from enemy to enemy, tearing through each, then smashes "
       "down on the last in a giant thunderclap and shockwave.",
       {"chargeTime": 0.6, "blink": 1, "damage": [120, 160, 200], "attackScaling": 0.9, "bounces": [6, 7, 8],
        "bounceRange": 300, "falloff": 1.0, "stunDuration": 0.25, "range": 420, "finishRadius": [200, 220, 240],
        "finishDamage": [200, 260, 320], "finishScaling": 1.2, "finishStun": 0.8, "cooldown": [60, 54, 48]}, targeting="unit"),
]

# ---------------------------------------------------------------------------------------------
# Storm Pegasus - Mobility / Support DPS. The war steed of the storm: thundering hooves, a flight across
# the field, a cyclone from its wings, and Heaven's Thunder; the storm at its back carries its partner.
# ---------------------------------------------------------------------------------------------
PEGASUS_SKILLS = [
    zk("storm_hoof", "Storm Hoof", "Basic", "basicMelee", "s_hoof",
       "Strikes with hooves shod in storm crystal; thunder cracks on every blow.", {"strikeRadius": 36}),
    zk("sky_current", "Sky Current", "Passive", "passive", "s_hoof",
       "The storm at its back carries its partner: +15% move speed nearby.",
       {"auraRadius": 420, "hastePct": 15}, passive="playerHaste"),
    zk("storm_hooves", "Storm Hooves", "Q", "cone", "s_stomp",
       "Rears and stamps both forehooves: a wave of lightning crawls over the ground ahead, stunning and slowing.",
       {"angle": 120, "range": L(240, 290), "damage": L(80, 150), "attackScaling": 0.8, "stunDuration": L(0.4, 0.6),
        "slowPct": 30, "slowDuration": 1.5, "cooldown": L(8, 6)}, targeting="cone"),
    zk("tempest_flight", "Tempest Flight", "E", "dash", "s_flight",
       "Flies low across the field in a gale, striking all in its path and leaving a charged wind; its partner is "
       "shielded by the storm.",
       {"damage": L(70, 140), "attackScaling": 0.7, "dashDistance": L(420, 520), "pathWidth": 90, "knockback": 100,
        "trailDps": L(16, 30), "trailDuration": 2.0, "playerShield": L(80, 160), "duration": 4, "cooldown": L(10, 8)},
       targeting="direction"),
    zk("cyclone_wings", "Cyclone Wings", "F", "groundZone", "s_cyclone",
       "Beats its wings into a great cyclone: it drags enemies in, and bolts of lightning lash out of it to jolt the enemies around it.",
       {"range": 480, "radius": L(170, 200), "damage": L(60, 110), "attackScaling": 0.6, "tickDamage": L(22, 40),
        "duration": 3, "tickInterval": 0.5, "tickPull": L(30, 40), "slowPct": 35, "slowDuration": 0.6,
        "cooldown": L(14, 11)}, targeting="groundPoint"),
    zk("heavens_thunder", "Heaven's Thunder", "R", "dash", "s_heaven",
       "Soars high and calls down a colossal storm, then dives onto the battlefield riding a giant bolt: a "
       "thunderous explosion that stuns, chains of blasts and bolts that keep striking round the crater, and its "
       "partner is shielded.",
       {"leap": 1, "chargeTime": 0.8, "damage": [240, 320, 400], "attackScaling": 1.45, "dashDistance": [460, 500, 540],
        "impactRadius": [240, 265, 290], "knockback": 200, "stunDuration": [0.8, 1.0, 1.2], "playerShield": [200, 280, 360],
        "pillars": [6, 8, 10], "pillarDamage": [30, 38, 46], "pillarScaling": 0.12,
        "duration": 5, "cooldown": [60, 54, 48]}, targeting="direction"),
]


# =============================================================================================
# QUAKE batch (owner spec 2026-12-11, "ĐỢT 4 – QUAKE"): seismic power, mountain rock and the destruction of
# the ground itself. Strata cracking open, giant boulders, dust, shock fronts, tremors and collapsing ground;
# the sound is grinding stone, breaking strata, deep heavy impacts and rumbling quakes. fx names start with
# "q_" (src/systems/pets/QuakePets.cpp). New mechanics: a zone can ride with its pet ("Stone Fortress" aura, the "Fortress Shell"
# that ends in a shockwave: selfBuff + tickDamage / endDamage); the World Turtle's walls of stone push enemies
# out of the ring they enclose (groundZone q_guardian); a leap can raise stone pillars where it lands
# ("pillars" / "pillarDamage" / "pillarScaling", Colossus Awakening).
# =============================================================================================
def qk(*a, **k):
    return sk(*a, element="Quake", **k)


# ---------------------------------------------------------------------------------------------
# Behemoth - Heavy Bruiser / Frontline Tank. A colossal beast in stone armour: crushing tusks, a stomp that
# sends a quake through the ground, a charge that smashes everything in its way, armour that grows into a
# fortress, and the Worldbreaker.
# ---------------------------------------------------------------------------------------------
BEHEMOTH_SKILLS = [
    qk("crag_tusks", "Crag Tusks", "Basic", "basicMelee", "q_tusk",
       "Heavy blows of stone-capped tusks that also crush enemies beside the target.",
       {"splashRadius": 85, "splashPct": 45, "strikeRadius": 40}),
    qk("living_bedrock", "Living Bedrock", "Passive", "passive", "q_tusk",
       "Armour of living rock: the Behemoth takes 25% less damage.", {"damageReductionPct": 25}, passive="petArmor"),
    qk("titan_slam", "Titan Slam", "Q", "selfPulse", "q_slam",
       "Rears up on its hind legs and stamps down: a quake tears through the ground around it, stunning and slowing.",
       {"radius": L(230, 280), "damage": L(90, 170), "attackScaling": 0.9, "stunDuration": L(0.6, 1.0), "slowPct": 30,
        "slowDuration": 2, "cooldown": L(9, 7)}, targeting="selfArea"),
    qk("mountain_charge", "Mountain Charge", "E", "dash", "q_charge",
       "Lowers its tusks and charges like a landslide, smashing through rock and hurling enemies aside; the end of "
       "the charge splits the ground.",
       {"damage": L(80, 150), "attackScaling": 0.8, "dashDistance": L(360, 440), "pathWidth": 100, "knockback": 220,
        "impactRadius": L(130, 150), "stunDuration": 0.5, "cooldown": L(10, 8)}, targeting="direction"),
    qk("stone_fortress", "Stone Fortress", "F", "selfBuff", "q_fortress",
       "Its stone armour grows into a fortress: a shield and extra Defense for it and a stone shield for its partner, and the jagged rock grinds every enemy "
       "close to it.",
       {"shield": L(220, 420), "playerShield": L(150, 300), "defenseBonus": L(40, 80), "duration": 5, "radius": L(160, 190), "tickDamage": L(30, 55),
        "tickInterval": 0.5, "cooldown": L(15, 12)}, targeting="self"),
    qk("worldbreaker", "Worldbreaker", "R", "groundZone", "q_worldbreaker",
       "Drives all its strength into the ground: quake after quake rolls out, giant boulders burst up under its "
       "enemies, then everything collapses in one great seismic blast that stuns.",
       {"chargeTime": 0.8, "radius": [340, 370, 400], "strikes": [8, 10, 12], "duration": 3, "damage": [50, 60, 70],
        "attackScaling": 0.35, "stunDuration": 0.2, "endDamage": [220, 290, 360], "endScaling": 1.2, "endStun": 1.0,
        "cooldown": [60, 54, 48]}, targeting="selfArea"),
]

# ---------------------------------------------------------------------------------------------
# World Turtle - Ultimate Tank / Defensive Support. A mythical turtle bearing a mountain: a stomp that sends
# cracks running ahead, a shell it withdraws into, walls of stone round its partner, and the Continental Collapse.
# ---------------------------------------------------------------------------------------------
TURTLE_SKILLS = [
    qk("strata_jaws", "Strata Jaws", "Basic", "basicMelee", "q_jaw",
       "Crushing bites of a stone beak that also crack the ground under enemies beside the target.",
       {"splashRadius": 75, "splashPct": 40, "strikeRadius": 40}),
    qk("ancient_bulwark", "Ancient Bulwark", "Passive", "passive", "q_jaw",
       "Every 8 seconds the mountain on its back sheds a plate of stone over its partner nearby: a shield (the turtle "
       "keeps a smaller one).",
       {"shield": 140, "shieldPerLevel": 3, "shieldInterval": 8, "auraRadius": 420}, passive="shieldPulse"),
    qk("tectonic_stomp", "Tectonic Stomp", "Q", "cone", "q_stomp",
       "Stamps down one pillar-like foot: the ground splits in cracks that race ahead, stunning and slowing.",
       {"angle": 50, "range": L(340, 420), "damage": L(85, 160), "attackScaling": 0.85, "stunDuration": L(0.4, 0.7),
        "slowPct": 35, "slowDuration": 2, "cooldown": L(8, 6)}, targeting="cone"),
    qk("fortress_shell", "Fortress Shell", "E", "selfBuff", "q_shell",
       "Withdraws into its shell: a huge shield and Defense while the mountain on its back glows; when it comes "
       "out, the stored force bursts out in a shockwave that stuns and throws enemies back.",
       {"shield": L(300, 560), "defenseBonus": L(80, 140), "duration": 3, "radius": L(200, 240), "endDamage": L(120, 220),
        "endScaling": 0.9, "endStun": 0.6, "knockback": 160, "cooldown": L(14, 11)}, targeting="self"),
    qk("earth_guardian", "Earth Guardian", "F", "groundZone", "q_guardian",
       "Raises giant walls of stone in a ring round itself: they burst up through enemies, push them out and keep "
       "them out; its partner nearby is shielded.",
       {"radius": L(200, 240), "duration": 5, "damage": L(60, 110), "attackScaling": 0.5, "tickInterval": 0.25,
        "playerShield": L(120, 240), "cooldown": L(16, 13)}, targeting="selfArea"),
    qk("continental_collapse", "Continental Collapse", "R", "nova", "q_collapse",
       "Pours its strength into the mountain on its back and releases it: giant plates of strata heave up all "
       "around, stunning everything, and the battlefield stays broken, grinding and slowing enemies.",
       {"chargeTime": 0.9, "radius": [360, 390, 420], "damage": [240, 320, 400], "attackScaling": 1.3,
        "stunDuration": [0.9, 1.1, 1.3], "tickDamage": [30, 38, 46], "duration": 5, "tickInterval": 0.5, "slowPct": 35,
        "cooldown": [60, 54, 48]}, targeting="selfArea"),
]

# ---------------------------------------------------------------------------------------------
# Gargoyle - Aerial Bruiser / Ambush DPS. A stone demon with wings of broken rock: talons that shatter stone,
# a dive that cracks the ground, a wing beat of stone shards, and the Colossus Awakening.
# ---------------------------------------------------------------------------------------------
GARGOYLE_SKILLS = [
    qk("granite_claw", "Granite Claw", "Basic", "basicMelee", "q_claw",
       "Rakes of stone talons that chip shards off whatever they hit.", {"strikeRadius": 38}),
    qk("statues_vigil", "Statue's Vigil", "Passive", "passive", "q_claw",
       "Every third rake it strikes like a falling statue: +90% ATK and a short stun.",
       {"everyNth": 3, "attackScaling": 0.9, "stunDuration": 0.3}, passive="everyNth"),
    qk("stone_talons", "Stone Talons", "Q", "targetDebuff", "q_talons",
       "Swoops onto the prey and rakes it with both talons; the stone they tear off bursts over the enemies around it.",
       {"blink": 1, "hits": 2, "hitInterval": 0.16, "followUpPct": 100, "damage": L(70, 130), "attackScaling": 0.7,
        "stunDuration": L(0.3, 0.5), "splashRadius": 90, "splashPct": 50, "range": 400, "cooldown": L(7, 5)},
       targeting="unit"),
    qk("ruinous_dive", "Ruinous Dive", "E", "dash", "q_dive",
       "Beats up into the air, then dives straight down into the ground: a seismic crash and a shock front that "
       "throws enemies back.",
       {"leap": 1, "damage": L(100, 185), "attackScaling": 0.95, "dashDistance": L(380, 460), "impactRadius": L(160, 190),
        "knockback": 150, "stunDuration": 0.5, "cooldown": L(10, 8)}, targeting="direction"),
    qk("earthen_wings", "Earthen Wings", "F", "nova", "q_wings",
       "Spreads its stone wings and beats them down: a whirl of dust and sharp stone shards tears at everything "
       "around it and lingers.",
       {"radius": L(220, 260), "damage": L(70, 130), "attackScaling": 0.7, "slowPct": 35, "slowDuration": 2,
        "tickDamage": L(18, 32), "duration": 2.5, "tickInterval": 0.5, "cooldown": L(13, 10)}, targeting="selfArea"),
    qk("colossus_awakening", "Colossus Awakening", "R", "dash", "q_colossus",
       "Climbs high as seismic power gathers in its stone body, then dives onto the battlefield with colossal force: "
       "the ground shatters, a shock front and a storm of rock burst out, and giant stone pillars erupt one after "
       "another.",
       {"leap": 1, "chargeTime": 0.9, "damage": [260, 340, 420], "attackScaling": 1.5, "dashDistance": [460, 500, 540],
        "impactRadius": [250, 275, 300], "knockback": 200, "stunDuration": [0.9, 1.1, 1.3], "pillars": [6, 7, 8],
        "pillarDamage": [60, 75, 90], "pillarScaling": 0.35, "cooldown": [60, 54, 48]}, targeting="direction"),
]


# =============================================================================================
# VENOM batch (owner spec 2026-12-13, "ĐỢT 6 – VENOM"): deadly venom, corrosion, toxins and destruction from
# within. Toxic mist, corrosive liquid, toxic clouds and pools, venom that spreads and builds up on the target
# (Poison stacks up to 8-10 here). fx names start with "v_" (src/systems/pets/VenomPets.cpp); the poison of a Venom pet is marked
# (StatusEffect::strength2) so every damage tick on its victims plays a corrosive hit that grows fiercer with
# the stacks. New mechanics: a "volley" of bites, one per head, at the enemies around the Hydra ("bites"); a
# dash can leave a pool where it ends ("poolDuration" / "poolDps" / "poolRadius"); a storm can open with a
# petrifying stare ("petrifyDuration" + "burstDamage"); Venom ground zones and pools keep stacking poison.
# =============================================================================================
def vk(*a, **k):
    return sk(*a, element="Venom", **k)


# ---------------------------------------------------------------------------------------------
# Hydra - Multi-target DPS / Sustained Damage. Five serpent heads on one muscular body, each with a mind of its
# own: bites that inject, a barrage of bites in every direction, toxic spit that pools, and the Eternal Venom.
# ---------------------------------------------------------------------------------------------
HYDRA_SKILLS = [
    vk("hydra_fangs", "Hydra Fangs", "Basic", "basicMelee", "v_fang",
       "The heads take turns to bite on their long necks; the venom splashes onto enemies beside the target.",
       {"splashRadius": 90, "splashPct": 45, "strikeRadius": 44}),
    vk("many_fanged_venom", "Many-Fanged Venom", "Passive", "passive", "v_fang",
       "Every bite injects venom: poison that stacks up to 5 times.",
       {"poisonDps": 5, "poisonAttackScaling": 0.03, "poisonDuration": 4, "maxStacks": 5}, passive="onHitStatus"),
    vk("venom_bite", "Venom Bite", "Q", "targetDebuff", "v_bite",
       "One head lunges out on its neck and sinks its fangs in, pumping venom three times: the poison builds up fast and "
       "the wound festers, healing 50% less for 5 s.",
       {"hits": 3, "hitInterval": 0.18, "followUpPct": 40, "damage": L(68, 125), "attackScaling": 0.65,
        "poisonDps": L(7, 11), "poisonAttackScaling": 0.035, "poisonDuration": 5, "maxStacks": 5, "healingReductionPct": 50,
        "range": 380,
        "cooldown": L(8, 6)}, targeting="unit"),
    vk("serpent_barrage", "Serpent Barrage", "E", "chainLightning", "v_barrage",
       "All the heads strike at once in every direction, bite after bite on the enemies around the Hydra.",
       {"volley": 1, "bites": [4, 5, 5, 6, 6], "damage": L(42, 72), "attackScaling": 0.38, "bounceRange": 360, "falloff": 1.0,
        "poisonDps": L(5, 9), "poisonAttackScaling": 0.03, "poisonDuration": 4, "maxStacks": 5, "range": 380,
        "cooldown": L(10, 8)}, targeting="unit"),
    vk("toxic_spit", "Toxic Spit", "F", "projectile", "v_spit",
       "The heads spit streams of toxin that splash on the ground into corrosive pools.",
       {"count": [3, 3, 4, 4, 5], "spreadAngle": 30, "speed": 640, "projectileRadius": 16, "range": 460, "explodeRadius": 80,
        "damage": L(45, 84), "attackScaling": 0.38, "poisonDps": L(5, 9), "poisonAttackScaling": 0.03, "poisonDuration": 4,
        "maxStacks": 5, "poolDuration": 4, "poolDps": L(13, 24), "poolRadius": 95, "cooldown": L(12, 9)},
       targeting="direction", look="venomGlob"),
    vk("eternal_venom", "Eternal Venom", "R", "groundZone", "v_eternal",
       "All the heads rear up together and spew a flood of venom over a wide area: a toxic storm rages there, "
       "corroding everything and piling poison on it, and ends in a burst of venom.",
       {"chargeTime": 0.8, "range": 520, "radius": [330, 360, 390], "strikes": [12, 14, 16], "duration": 5,
        "damage": [25, 31, 37], "attackScaling": 0.16, "slowPct": 30, "slowDuration": 0.8, "poisonDps": [8, 10, 12],
        "poisonAttackScaling": 0.035, "poisonDuration": 5, "maxStacks": 6, "endDamage": [135, 175, 215], "endScaling": 0.7,
        "cooldown": [60, 54, 48]}, targeting="groundPoint"),
]

# ---------------------------------------------------------------------------------------------
# Basilisk - Assassin / Debuff / Control. The serpent king: a gaze that turns flesh to stone, a lightning bite
# that leaves venom behind, a corrosive tail, and the Death Stare.
# ---------------------------------------------------------------------------------------------
BASILISK_SKILLS = [
    vk("basilisk_fang", "Basilisk Fang", "Basic", "basicMelee", "v_strike",
       "Fast bites of long venomous fangs.", {"strikeRadius": 38}),
    vk("baleful_venom", "Baleful Venom", "Passive", "passive", "v_strike",
       "Every third bite carries the full venom of its fangs: +60% ATK, poison and a slow.",
       {"everyNth": 3, "attackScaling": 0.6, "poisonDps": 8, "poisonAttackScaling": 0.035, "poisonDuration": 4,
        "maxStacks": 5, "slowPct": 30, "slowDuration": 1.5}, passive="everyNth"),
    vk("petrifying_gaze", "Petrifying Gaze", "Q", "targetDebuff", "v_gaze",
       "Fixes its glowing eyes on the target: a beam of toxic power turns it briefly to stone, then leaves it "
       "slowed and poisoned.",
       {"damage": L(52, 98), "attackScaling": 0.52, "petrifyDuration": L(0.8, 1.2), "slowPct": 45, "slowDuration": 2.5,
        "poisonDps": L(7, 11), "poisonAttackScaling": 0.035, "poisonDuration": 4, "maxStacks": 5, "range": 460,
        "cooldown": L(9, 7)}, targeting="unit"),
    vk("venom_strike", "Venom Strike", "E", "dash", "v_lunge",
       "Darts forward like a striking snake and bites whatever it reaches, leaving a small pool of venom there.",
       {"damage": L(68, 128), "attackScaling": 0.68, "dashDistance": L(360, 440), "pathWidth": 70, "impactRadius": L(100, 120),
        "poisonDps": L(7, 11), "poisonAttackScaling": 0.035, "poisonDuration": 4, "maxStacks": 5,
        "poolDuration": 4, "poolDps": L(12, 22), "poolRadius": 85, "cooldown": L(9, 7)}, targeting="direction"),
    vk("corrosive_tail", "Corrosive Tail", "F", "nova", "v_tail",
       "Lashes its tail down on the ground: corrosive venom splashes out all around, eats into armour and festers "
       "the wounds: healing 50% less for 4 s.",
       {"radius": L(210, 250), "damage": L(60, 112), "attackScaling": 0.6, "defenseReductionPct": L(20, 30),
        "healingReductionPct": 50, "poisonDps": L(5, 9), "poisonAttackScaling": 0.03, "poisonDuration": 4, "maxStacks": 5,
        "tickDamage": L(14, 24), "duration": 4, "tickInterval": 0.5, "slowPct": 30, "cooldown": L(13, 10)},
       targeting="selfArea"),
    vk("death_stare", "Death Stare", "R", "groundZone", "v_stare",
       "Unleashes all the power of its eyes over a wide area: everything there is turned to stone, crushed by the "
       "stare and soaked in venom, until the venom erupts in a violent burst.",
       {"chargeTime": 0.8, "range": 480, "radius": [300, 330, 360], "strikes": [10, 12, 14], "duration": 4,
        "petrifyDuration": [0.9, 1.1, 1.3], "burstDamage": [60, 80, 100], "burstScaling": 0.3,
        "damage": [26, 32, 38], "attackScaling": 0.18, "slowPct": 50, "slowDuration": 0.8, "poisonDps": [8, 10, 12],
        "poisonAttackScaling": 0.035, "poisonDuration": 5, "maxStacks": 6, "endDamage": [175, 225, 275], "endScaling": 0.85,
        "endStun": 0.8, "cooldown": [60, 54, 48]}, targeting="groundPoint"),
]

# ---------------------------------------------------------------------------------------------
# Manticore - Aggressive Assassin / Burst DPS. A lion with a giant scorpion tail: venomous claws, a rush that
# ends in a sting, a volley of venom spikes, and the Plague Execution.
# ---------------------------------------------------------------------------------------------
MANTICORE_SKILLS = [
    vk("manticore_claws", "Manticore Claws", "Basic", "basicMelee", "v_claw",
       "Savage rakes of a lion's claws.", {"strikeRadius": 40}),
    vk("scorpions_sting", "Scorpion's Sting", "Passive", "passive", "v_claw",
       "Every third blow the scorpion tail stings: +70% ATK and a heavy dose of venom.",
       {"everyNth": 3, "attackScaling": 0.7, "poisonDps": 9, "poisonAttackScaling": 0.04, "poisonDuration": 4,
        "maxStacks": 5}, passive="everyNth"),
    vk("venom_claw", "Venom Claw", "Q", "targetDebuff", "v_rake",
       "Pounces on the prey and rakes it three times; venom drips from the wounds and festers them: healing 50% "
       "less for 5 s.",
       {"blink": 1, "hits": 3, "hitInterval": 0.12, "followUpPct": 100, "damage": L(42, 76), "attackScaling": 0.38,
        "poisonDps": L(5, 9), "poisonAttackScaling": 0.03, "poisonDuration": 4, "maxStacks": 5, "healingReductionPct": 50,
        "range": 380,
        "cooldown": L(7, 5)}, targeting="unit"),
    vk("scorpion_rush", "Scorpion Rush", "E", "dash", "v_rush",
       "Rushes in at full speed, pounces and drives the scorpion tail into what it lands on.",
       {"damage": L(68, 128), "attackScaling": 0.68, "dashDistance": L(380, 460), "pathWidth": 80, "impactRadius": L(120, 140),
        "stunDuration": 0.4, "poisonDps": L(7, 11), "poisonAttackScaling": 0.035, "poisonDuration": 4, "maxStacks": 5,
        "cooldown": L(9, 7)}, targeting="direction"),
    vk("toxic_spikes", "Toxic Spikes", "F", "projectile", "v_spikes",
       "Flicks a volley of venom spikes from its tail; where they strike the ground small pools of venom spread.",
       {"count": [5, 5, 6, 6, 7], "spreadAngle": 46, "speed": 780, "projectileRadius": 13, "range": 420, "explodeRadius": 60,
        "damage": L(38, 68), "attackScaling": 0.34, "poisonDps": L(5, 9), "poisonAttackScaling": 0.03, "poisonDuration": 4,
        "maxStacks": 5, "poolDuration": 3, "poolDps": L(10, 18), "poolRadius": 60, "cooldown": L(12, 9)},
       targeting="direction", look="venomSpike"),
    vk("plague_execution", "Plague Execution", "R", "dash", "v_plague",
       "Leaps high and rains giant venom spikes down on the battlefield, then dives tail first onto its prey: a "
       "devastating explosion of venom, and the plague lingers.",
       {"leap": 1, "chargeTime": 0.8, "damage": [210, 270, 330], "attackScaling": 1.2, "dashDistance": [460, 500, 540],
        "impactRadius": [240, 265, 290], "knockback": 160, "stunDuration": [0.6, 0.8, 1.0], "poisonDps": [9, 11, 13],
        "poisonAttackScaling": 0.04, "poisonDuration": 5, "maxStacks": 6, "pillars": [8, 10, 12],
        "pillarDamage": [34, 42, 50], "pillarScaling": 0.18, "cooldown": [60, 54, 48]}, targeting="direction"),
]


def form(id_, name, base, role, desc, radius, art, st, skills, element="Magma"):
    return {
        "id": id_, "name": name, "element": element, "role": role, "description": desc,
        "evolvesFrom": base, "artScale": art, "radius": radius,
        "stats": st, "peak": st,
        "basicAttack": skills[0]["id"], "passive": skills[1]["id"],
        "skills": {"Q": skills[2]["id"], "E": skills[3]["id"], "F": skills[4]["id"], "R": skills[5]["id"]},
    }


FORMS = [
    (form("phoenix", "Phoenix", "red_fox", "Mythical Mage / Sustain",
          "A firebird of molten plumage. It rains magma from the sky and rises again from its own flames.",
          40, 1.95, stats(1500, 235, 70, 300, 1.35, 320, 3, 6), PHOENIX_SKILLS), PHOENIX_SKILLS),  # 1.62 -> 1.95 (owner 2026-12-13)
    (form("magma_chimera", "Magma Chimera", "lion", "Mythical Tank / Bruiser",
          "A lion clad in volcanic rock, a goat head spitting magma from its back and a serpent for a tail.",
          48, 1.5, stats(2900, 240, 175, 245, 0.95, 125, 2, 8), CHIMERA_SKILLS), CHIMERA_SKILLS),
    (form("cerberus", "Cerberus", "african_wild_dog", "Mythical Bruiser / Melee DPS",
          "The three-headed hellhound, black stone armour split by magma. Each head hunts on its own.",
          46, 1.55, stats(2300, 255, 110, 310, 1.55, 105, 1, 7), CERBERUS_SKILLS), CERBERUS_SKILLS),
    # GLACIAL (2026-12-10). Polar Bear -> Yeti, Reindeer (antlers, hooves) -> Glacial Qilin, Snowy Owl (the
    # starter that already named a Glacial dragon) -> Frost Wyrm.
    (form("yeti", "Yeti", "polar_bear", "Mythical Tank / Crowd Control",
          "A towering beast of the blizzard, white fur armoured in glacier ice. Its fists shatter the ground.",
          50, 1.7, stats(3100, 230, 185, 235, 0.9, 125, 2, 10), YETI_SKILLS, "Glacial"), YETI_SKILLS),
    (form("glacial_qilin", "Glacial Qilin", "reindeer", "Mythical Mage / Precision DPS",
          "A proud qilin of living ice: crystal scales, a horn of frost and a mane of ribbons of cold.",
          42, 2.05, stats(1650, 260, 80, 320, 1.3, 330, 2, 7), QILIN_SKILLS, "Glacial"), QILIN_SKILLS),  # 1.55 -> 1.8 (owner 2026-12-11) -> 2.05 (2026-12-19)
    (form("frost_wyrm", "Frost Wyrm", "snowy_owl", "Mythical Artillery / AOE DPS",
          "An ancient dragon of the glaciers, steel-blue ice armour split by glowing cold. Where it breathes, the world stops.",
          46, 1.8, stats(1900, 250, 95, 260, 1.05, 360, 1, 9), WYRM_SKILLS, "Glacial"), WYRM_SKILLS),
    # TIDAL (2026-12-10). Crocodile (long armoured jaws, the river ambusher) -> Leviathan, Octopus -> Kraken,
    # Otter (the quick swimmer; its planned block named a Leviathan) -> Hippocampus.
    (form("leviathan", "Leviathan", "crocodile", "Mythical AOE Controller / Heavy DPS",
          "The ancient serpent of the abyss: armoured coils, a crown of bone horns and jaws that crush the sea itself.",
          50, 1.55, stats(2600, 260, 140, 255, 1.0, 140, 2, 9), LEVIATHAN_SKILLS, "Tidal"), LEVIATHAN_SKILLS),
    (form("kraken", "Kraken", "octopus", "Mythical Controller / Multi-target DPS",
          "The terror of the deep: an armoured head, burning eyes and great spiked arms that drag anything under.",
          48, 2.05, stats(2200, 250, 120, 240, 1.15, 300, 2, 11), KRAKEN_SKILLS, "Tidal"), KRAKEN_SKILLS),  # 1.55 -> 1.8 (owner 2026-12-11) -> 2.05 (2026-12-19)
    (form("hippocampus", "Hippocampus", "otter", "Mythical Mobility / Burst DPS",
          "A sea warhorse in coral-crusted scale armour, a mane of living water and a great fish tail. Nothing in the sea is faster.",
          42, 1.8, stats(1750, 275, 85, 345, 1.45, 120, 2, 6), HIPPOCAMPUS_SKILLS, "Tidal"), HIPPOCAMPUS_SKILLS),
    # THUNDER (2026-12-10). Golden Eagle -> Thunderbird, Cheetah (the starter, its block already named the Raiju)
    # -> Raiju, Peregrine Falcon (the fastest flier: wings and speed) -> Storm Pegasus.
    (form("thunderbird", "Thunderbird", "golden_eagle", "Mythical Aerial Artillery / AOE DPS",
          "A colossal storm eagle: navy plumage veined with lightning, a white crest of blade feathers and wings that "
          "darken the whole battlefield.",
          48, 1.6, stats(1850, 265, 90, 440, 1.1, 360, 1, 8), THUNDERBIRD_SKILLS, "Thunder"), THUNDERBIRD_SKILLS),
    (form("raiju", "Raiju", "cheetah", "Mythical Assassin / Burst DPS",
          "The thunder beast: a long, powerful cat of storm-blue fur, golden lightning marks and burning eyes. It moves "
          "as a bolt moves.",
          44, 2.1, stats(1700, 285, 85, 360, 1.7, 110, 1, 7), RAIJU_SKILLS, "Thunder"), RAIJU_SKILLS),  # 1.55 -> 1.85 (owner 2026-12-13) -> 2.1 (2026-12-19)
    (form("storm_pegasus", "Storm Pegasus", "peregrine_falcon", "Mythical Mobility / Support DPS",
          "A war steed of the storm: silver hide, great storm-grey wings, storm-crystal armour and a mane of thundercloud.",
          46, 1.55, stats(2000, 255, 110, 460, 1.3, 125, 3, 7), PEGASUS_SKILLS, "Thunder"), PEGASUS_SKILLS),
    # QUAKE (2026-12-11). Elephant (the giant tusked beast) -> Behemoth, Pangolin (the starter, armoured roller that
    # shields its partner; its planned block named the Behemoth) -> World Turtle, Rhinoceros (horned, bedrock hide)
    # -> Gargoyle.
    (form("behemoth", "Behemoth", "elephant", "Mythical Heavy Bruiser / Frontline Tank",
          "A colossal beast clad in stone armour, spikes of rock down its spine and shoulders, great tusks and eyes "
          "glowing like molten ore. It crushes everything in its way.",
          54, 1.6, stats(3000, 255, 170, 240, 0.95, 130, 2, 9), BEHEMOTH_SKILLS, "Quake"), BEHEMOTH_SKILLS),
    (form("world_turtle", "World Turtle", "pangolin", "Mythical Ultimate Tank / Defensive Support",
          "A mythical turtle bearing a mountain: a shell of layered strata crowned with crystals and trees, cracks "
          "glowing with seismic power, legs like pillars of stone and a horned, armoured head.",
          56, 1.6, stats(3400, 215, 210, 225, 0.85, 135, 4, 9), TURTLE_SKILLS, "Quake"), TURTLE_SKILLS),
    (form("gargoyle", "Gargoyle", "rhinoceros", "Mythical Aerial Bruiser / Ambush DPS",
          "An ancient stone demon: great wings of broken rock, curved horns, talons and a spiked tail, its armour "
          "split by cracks of glowing amber. It watches like a statue, and strikes like a landslide.",
          46, 1.9, stats(2150, 275, 120, 320, 1.25, 120, 1, 7), GARGOYLE_SKILLS, "Quake"), GARGOYLE_SKILLS),
    # VENOM (2026-12-13). Cobra (the starter; its planned block already named the Hydra) -> Hydra, Komodo Dragon
    # (the venomous reptile with legs) -> Basilisk, Scorpion (the stinger) -> Manticore.
    (form("hydra", "Hydra", "cobra", "Mythical Multi-target DPS / Sustained Damage",
          "A colossal swamp python with four heads on one long body, each with a mind of its own: hard scales, "
          "spiked frills, glowing venom sacs and long fangs that never stop dripping.",
          50, 1.4, stats(2300, 255, 120, 255, 1.25, 150, 2, 8), HYDRA_SKILLS, "Venom"), HYDRA_SKILLS),
    (form("basilisk", "Basilisk", "komodo_dragon", "Mythical Assassin / Debuff / Control",
          "The serpent king: a long scaled body, a crown of red comb, a cruel beak of a snout, back spines and eyes "
          "of toxic light. Whatever meets its stare turns to stone.",
          44, 1.85, stats(1850, 275, 95, 330, 1.35, 115, 1, 10), BASILISK_SKILLS, "Venom"), BASILISK_SKILLS),
    (form("manticore", "Manticore", "scorpion", "Mythical Aggressive Assassin / Burst DPS",
          "A huge lion with a spiked mane and a snarling face, armoured in black chitin, and over its back the "
          "great segmented tail of a scorpion, its stinger glowing with venom, always searching for an opening.",
          46, 1.95, stats(1950, 290, 100, 340, 1.45, 115, 1, 7), MANTICORE_SKILLS, "Venom"), MANTICORE_SKILLS),
]
LINKS = {"red_fox": None, "lion": ("magma_chimera", "Magma Chimera", "Magma"),
         "african_wild_dog": ("cerberus", "Cerberus", "Magma"),
         "polar_bear": ("yeti", "Yeti", "Glacial"), "reindeer": ("glacial_qilin", "Glacial Qilin", "Glacial"),
         "crocodile": ("leviathan", "Leviathan", "Tidal"), "octopus": ("kraken", "Kraken", "Tidal"),
         "golden_eagle": ("thunderbird", "Thunderbird", "Thunder"),
         "peregrine_falcon": ("storm_pegasus", "Storm Pegasus", "Thunder"),
         "elephant": ("behemoth", "Behemoth", "Quake"), "rhinoceros": ("gargoyle", "Gargoyle", "Quake"),
         "komodo_dragon": ("basilisk", "Basilisk", "Venom"), "scorpion": ("manticore", "Manticore", "Venom")}
# Starters already carry a "mythical" block (planned names): rename the Snowy Owl's to the Frost Wyrm and the
# Otter's (planned Leviathan) to the Hippocampus.
RENAMES = {'"id": "frost_dragon", "name": "Frost Dragon", "element": "Glacial"':
           '"id": "frost_wyrm", "name": "Frost Wyrm", "element": "Glacial"',
           '"id": "leviathan", "name": "Leviathan", "element": "Tidal",\n':
           '"id": "hippocampus", "name": "Hippocampus", "element": "Tidal",\n',
           # The Pangolin's planned block named the Behemoth: the Elephant takes the Behemoth, the Pangolin the World Turtle.
           '"id": "behemoth", "name": "Behemoth", "element": "Quake",\n':
           '"id": "world_turtle", "name": "World Turtle", "element": "Quake",\n',
           # The Cobra's planned Hydra block used the old element name: Blight is now Venom (2026-12-13).
           '"id": "hydra", "name": "Hydra", "element": "Blight",\n':
           '"id": "hydra", "name": "Hydra", "element": "Venom",\n'}


def strip_pet(text, id_):
    return re.sub(r',\n    \{\n      "id": "%s",.*?\n    \}(?=\n|,)' % re.escape(id_), "", text, flags=re.S)


def strip_skill(text, id_):
    return re.sub(r',\n    \{"id": "%s",[^\n]*\n      "description": [^\n]*\n      "stats": [^\n]* \}(?=\n|,)' % re.escape(id_), "",
                  text)


def link(text, base, target):
    # A "mythical" block naming the form, right after the base's "role" line (none for the Red Fox: it has one).
    m = re.search(r'(\n      "id": "%s",\n(?:      [^\n]*\n)*?      "role": [^\n]*\n)' % re.escape(base), text)
    if not m:
        raise SystemExit(f"pets.json: no '{base}' entry")
    block = m.group(1)
    start = m.end()
    nxt = text.find('\n    }', start)
    if '"mythical"' in text[start:nxt]:
        return text
    line = '      "mythical": {"id": "%s", "name": "%s", "element": "%s"},\n' % target
    return text[:start] + line + text[start:]


def main():
    with open(PETS, encoding="utf-8") as f:
        pets = f.read()
    with open(SKILLS, encoding="utf-8") as f:
        skills = f.read()
    before = {s["id"]: s for s in json.loads(skills)["skills"]}
    for p, sks in FORMS:
        pets = strip_pet(pets, p["id"])
        for s in sks:
            # Never strip a skill that belongs to someone else (a Base Pet skill with the same id).
            old = before.get(s["id"])
            if old is not None and old.get("element") != s["element"]:
                raise SystemExit(f"skill id '{s['id']}' already used by a {old.get('element')} skill")
            skills = strip_skill(skills, s["id"])
    existing = {s["id"] for s in json.loads(skills)["skills"]}
    new_ids = [s["id"] for _, sks in FORMS for s in sks]
    clash = existing & set(new_ids)
    if clash:
        raise SystemExit(f"skill id clash: {sorted(clash)}")
    for base, target in LINKS.items():
        if target:
            pets = link(pets, base, target)
    for old, new in RENAMES.items():
        pets = pets.replace(old, new)
    pets = insert_before_last_bracket(pets, ",\n".join(pet_text(p) for p, _ in FORMS))
    skills = insert_before_last_bracket(skills, ",\n".join(skill_text(s) for _, sks in FORMS for s in sks))
    pj = json.loads(pets)
    json.loads(skills)
    ids = [p["id"] for p in pj["pets"]]
    assert len(ids) == len(set(ids)), "duplicate pet"
    with open(PETS, "w", encoding="utf-8", newline="\n") as f:
        f.write(pets)
    with open(SKILLS, "w", encoding="utf-8", newline="\n") as f:
        f.write(skills)
    print(f"{len(FORMS)} Mythical forms, {len(new_ids)} skills written")


if __name__ == "__main__":
    main()
