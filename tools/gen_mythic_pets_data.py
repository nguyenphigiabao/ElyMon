"""Mythical Pets: MAGMA batch (owner spec 2026-12-09: Phoenix, Magma Chimera, Cerberus), GLACIAL
batch (2026-12-10: Yeti, Glacial Qilin, Frost Wyrm) and TIDAL batch (2026-12-10: Leviathan, Kraken,
Hippocampus; Crocodile / Octopus / Otter evolve into them).

Writes the three Mythical forms into data/pets.json and their 18 skills into data/skills.json, and
links each Base Pet to its form ("mythical" block): Red Fox -> Phoenix, Lion -> Magma Chimera,
African Wild Dog -> Cerberus. A form evolves at pet Lv 40 (pets.rules mythicalLevel), keeps the
base's level / EXP / skill ranks, and is drawn `artScale` times bigger (close to a Sub-Boss).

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


# ---------------------------------------------------------------------------------------------
# Phoenix - Ranged Burst Mage / Sustain. Fire from the sky: molten feathers, magma orbs, eruptions,
# a burning dive, and a rebirth that floods the ground with fire and heals.
# ---------------------------------------------------------------------------------------------
PHOENIX_SKILLS = [
    sk("magma_feather", "Magma Feather", "Basic", "basicRanged", "m_feather",
       "Flicks a molten feather that bores into the target.", {"speed": 760, "projectileRadius": 12}, look="magmaFeather"),
    sk("eternal_flame", "Eternal Flame", "Passive", "passive", "m_feather",
       "Feathers leave a deep magma burn that stacks twice.",
       {"burnDps": 8, "burnAttackScaling": 0.18, "burnDuration": 3.5, "maxStacks": 2}, passive="onHitStatus"),
    sk("magma_orb", "Magma Orb", "Q", "projectile", "m_orb",
       "Hurls a sphere of boiling magma. It bursts on impact and leaves a pool of lava.",
       {"damage": L(70, 150), "attackScaling": 0.75, "burnDps": L(8, 16), "burnDuration": 3, "range": 560, "speed": 620,
        "projectileRadius": 22, "explodeRadius": 120, "poolDuration": 3, "poolDps": L(14, 30), "poolRadius": 100,
        "cooldown": L(7, 5)}, targeting="direction", look="magmaOrb"),
    sk("eruption", "Eruption", "E", "groundZone", "m_eruption",
       "Splits the ground at a point: a magma eruption hurls enemies, then the vent keeps spilling lava.",
       {"damage": L(80, 160), "attackScaling": 0.8, "radius": L(130, 150), "range": 520, "stunDuration": 0.4,
        "burnDps": 10, "burnDuration": 3, "tickDamage": L(16, 32), "duration": 3.5, "tickInterval": 0.5,
        "cooldown": L(11, 9)}, targeting="groundPoint"),
    sk("flame_wings", "Flame Wings", "F", "dash", "m_dive",
       "Folds its blazing wings and dives on a spot, exploding in a ring of magma on impact.",
       {"leap": 1, "damage": L(70, 150), "attackScaling": 0.8, "impactRadius": L(130, 150), "dashDistance": L(340, 420),
        "burnDps": 10, "burnDuration": 3, "knockback": 120, "cooldown": L(10, 8)}, targeting="direction"),
    sk("phoenix_rebirth", "Phoenix Rebirth", "R", "nova", "m_rebirth",
       "Rises in a pillar of fire and spreads its wings: a legendary firestorm scorches everything around, the "
       "ground keeps burning, the Phoenix heals and its partner is shielded.",
       {"chargeTime": 0.6, "radius": [300, 330, 360], "damage": [200, 280, 360], "attackScaling": 1.3,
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
       "The goat head bleats and spits three bolts of magma that burst on impact.",
       {"count": 3, "spreadAngle": 26, "damage": L(45, 85), "attackScaling": 0.5, "burnDps": 8, "burnDuration": 3,
        "range": 520, "speed": 700, "projectileRadius": 16, "explodeRadius": 70, "cooldown": L(7, 5)},
       targeting="direction", look="magmaBolt"),
    sk("serpent_lash", "Serpent Lash", "E", "cone", "m_tail",
       "The serpent tail whips a wide arc of lava: enemies are burned and slowed.",
       {"angle": 150, "range": L(210, 250), "damage": L(70, 130), "attackScaling": 0.7, "slowPct": 40, "slowDuration": 2,
        "burnDps": 8, "burnDuration": 3, "cooldown": L(9, 7)}, targeting="cone"),
    sk("molten_pounce", "Molten Pounce", "F", "dash", "m_pounce",
       "Leaps onto a spot and slams down in a magma shockwave that stuns; the armour hardens into a shield.",
       {"leap": 1, "damage": L(80, 160), "attackScaling": 0.85, "impactRadius": L(120, 140), "dashDistance": L(300, 380),
        "stunDuration": L(0.6, 1.0), "selfShield": L(100, 220), "duration": 4, "cooldown": L(11, 9)}, targeting="direction"),
    sk("volcanic_eruption", "Volcanic Eruption", "R", "groundZone", "m_volcano",
       "Roars a volcano out of the ground: it erupts, hurling burning rock over the whole area for four seconds.",
       {"chargeTime": 0.6, "range": 560, "radius": [260, 285, 310], "strikes": [8, 10, 12], "duration": 4,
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
       "Lowers its heads and charges, leaving a river of lava behind; the end of the charge explodes in magma.",
       {"damage": L(60, 120), "attackScaling": 0.7, "dashDistance": L(320, 400), "pathWidth": 80,
        "impactRadius": L(130, 150), "knockback": 150, "trailDps": L(14, 30), "trailDuration": 3, "burnDps": 8,
        "burnDuration": 3, "cooldown": L(10, 8)}, targeting="direction"),
    sk("hellfire_roar", "Hellfire Roar", "F", "selfPulse", "m_roar",
       "All three heads roar: a ring of magma bursts out of the ground, burning, slowing and cracking armour.",
       {"radius": L(220, 260), "damage": L(50, 90), "attackScaling": 0.45, "slowPct": 35, "slowDuration": 2,
        "defenseReductionPct": L(20, 40), "duration": 4, "burnDps": 8, "burnDuration": 3, "cooldown": L(14, 10)},
       targeting="selfArea"),
    sk("gates_of_hell", "Gates of Hell", "R", "nova", "m_hellgate",
       "Tears the ground open: magma fissures spread, giant lava pillars erupt across the area, and the cracks "
       "keep burning. Everything inside is stunned; Cerberus feeds on the damage.",
       {"chargeTime": 0.6, "radius": [340, 370, 400], "damage": [220, 300, 380], "attackScaling": 1.4,
        "burnDps": [16, 20, 24], "burnDuration": 5, "maxStacks": 2, "stunDuration": [0.8, 1.0, 1.2],
        "tickDamage": [28, 36, 44], "duration": 5, "tickInterval": 0.5, "lifestealPct": 15, "cooldown": [60, 54, 48]},
       targeting="selfArea"),
]


# =============================================================================================
# GLACIAL batch (owner spec 2026-12-10): blizzards, cold wind, frost, ice crystals, wide freezes, heavy
# ice impacts. A Glacial freeze holds normal targets 3 s and bosses 2.5 s (StatusRules glacialFreeze /
# glacialBossFreeze, not shortened by the boss hard-CC rule) and shatters off the body when it ends.
# fx names start with "g_" (GlacialVfx).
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
# fx names start with "t_" (TidalVfx). New mechanics: a Tidal zone keeps pulling toward its centre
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
          40, 1.62, stats(1500, 235, 70, 300, 1.35, 320, 3, 6), PHOENIX_SKILLS), PHOENIX_SKILLS),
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
          50, 1.5, stats(3100, 230, 185, 235, 0.9, 125, 2, 10), YETI_SKILLS, "Glacial"), YETI_SKILLS),
    (form("glacial_qilin", "Glacial Qilin", "reindeer", "Mythical Mage / Precision DPS",
          "A proud qilin of living ice: crystal scales, a horn of frost and a mane of ribbons of cold.",
          42, 1.55, stats(1650, 260, 80, 320, 1.3, 330, 2, 7), QILIN_SKILLS, "Glacial"), QILIN_SKILLS),
    (form("frost_wyrm", "Frost Wyrm", "snowy_owl", "Mythical Artillery / AOE DPS",
          "An ancient dragon of the glaciers, steel-blue ice armour split by glowing cold. Where it breathes, the world stops.",
          46, 1.6, stats(1900, 250, 95, 260, 1.05, 360, 1, 9), WYRM_SKILLS, "Glacial"), WYRM_SKILLS),
    # TIDAL (2026-12-10). Crocodile (long armoured jaws, the river ambusher) -> Leviathan, Octopus -> Kraken,
    # Otter (the quick swimmer; its planned block named a Leviathan) -> Hippocampus.
    (form("leviathan", "Leviathan", "crocodile", "Mythical AOE Controller / Heavy DPS",
          "The ancient serpent of the abyss: armoured coils, a crown of bone horns and jaws that crush the sea itself.",
          50, 1.55, stats(2600, 260, 140, 255, 1.0, 140, 2, 9), LEVIATHAN_SKILLS, "Tidal"), LEVIATHAN_SKILLS),
    (form("kraken", "Kraken", "octopus", "Mythical Controller / Multi-target DPS",
          "The terror of the deep: an armoured head, burning eyes and great spiked arms that drag anything under.",
          48, 1.55, stats(2200, 250, 120, 240, 1.15, 300, 2, 11), KRAKEN_SKILLS, "Tidal"), KRAKEN_SKILLS),
    (form("hippocampus", "Hippocampus", "otter", "Mythical Mobility / Burst DPS",
          "A sea warhorse in coral-crusted scale armour, a mane of living water and a great fish tail. Nothing in the sea is faster.",
          42, 1.55, stats(1750, 275, 85, 345, 1.45, 120, 2, 6), HIPPOCAMPUS_SKILLS, "Tidal"), HIPPOCAMPUS_SKILLS),
]
LINKS = {"red_fox": None, "lion": ("magma_chimera", "Magma Chimera", "Magma"),
         "african_wild_dog": ("cerberus", "Cerberus", "Magma"),
         "polar_bear": ("yeti", "Yeti", "Glacial"), "reindeer": ("glacial_qilin", "Glacial Qilin", "Glacial"),
         "crocodile": ("leviathan", "Leviathan", "Tidal"), "octopus": ("kraken", "Kraken", "Tidal")}
# Starters already carry a "mythical" block (planned names): rename the Snowy Owl's to the Frost Wyrm and the
# Otter's (planned Leviathan) to the Hippocampus.
RENAMES = {'"id": "frost_dragon", "name": "Frost Dragon", "element": "Glacial"':
           '"id": "frost_wyrm", "name": "Frost Wyrm", "element": "Glacial"',
           '"id": "leviathan", "name": "Leviathan", "element": "Tidal",\n':
           '"id": "hippocampus", "name": "Hippocampus", "element": "Tidal",\n'}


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
    for p, sks in FORMS:
        pets = strip_pet(pets, p["id"])
        for s in sks:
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
