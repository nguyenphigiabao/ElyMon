"""Base Pet Expansion data: the 24 new Base Pets (data/pets.json) and their 144 skills (data/skills.json).

Six elements x five pets = 30 Base Pets, the six starters included (they are untouched). New pets are
appended after the starters so their combat tags stay stable. Re-running replaces the generated entries
(matched by id), everything else in both files is left as it is.

Numbers are a first balance pass (see docs/BASE_PETS_DESIGN.md): heavy beasts trade attack speed and
mobility for HP/ATK, assassins trade HP for speed and burst, supports and tanks protect the player.

Run:  python tools/gen_base_pets_data.py </dev/null
"""
import json
import os
import re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
PETS = os.path.join(ROOT, "data", "pets.json")
SKILLS = os.path.join(ROOT, "data", "skills.json")

SHOP_PRICE = 850
SHARD = {"Fire": "fire_shard", "Ice": "ice_shard", "Water": "water_shard", "Earth": "earth_shard",
         "Lightning": "lightning_shard", "Poison": "poison_shard"}

# Status bits for bonusVsStatus (HitPayload::kStatus*)
BURN, CHILL, SHOCK, POISON, FREEZE, PETRIFY, DECAY = 1, 2, 4, 8, 16, 32, 64


def L(a, b, n=5, nd=2):
    """n rank values from a to b."""
    if n == 1:
        return a
    out = [round(a + (b - a) * i / (n - 1), nd) for i in range(n)]
    return [int(v) if float(v).is_integer() else v for v in out]


def R(a, b):
    return L(a, b, 3)


CHARGE = 0.35


def stats(hp, atk, df, ms, aspd, rng, heal=1, control=3):
    return {"hp": hp, "atk": atk, "def": df, "moveSpeed": ms, "attackSpeed": aspd, "attackRange": rng, "heal": heal, "control": control}


def sk(id_, name, slot, behavior, fx, desc, st, targeting=None, passive=None, look=None):
    s = {"id": id_, "name": name, "slot": slot, "behavior": behavior}
    if passive:
        s["passive"] = passive
    if targeting:
        s["targeting"] = targeting
    s["fx"] = fx
    if look:
        s["look"] = look
    s["description"] = desc
    s["stats"] = st
    return s


def B(id_, name, fx, desc, melee=True, look=None, **st):
    if melee:
        st.setdefault("strikeRadius", 30)
        return sk(id_, name, "Basic", "basicMelee", fx, desc, st)
    return sk(id_, name, "Basic", "basicRanged", fx, desc, st, look=look)


def P(id_, name, kind, fx, desc, **st):
    return sk(id_, name, "Passive", "passive", fx, desc, st, passive=kind)


PET_LIST = []


# Owner review 2026-12-07: Base Pets are a tier above the starters, so they are bigger and stronger.
# Every pet below is written at its old size / stats; pet() scales them once here.
SIZE_X, HP_X, DEF_X, ATK_X = 1.38, 1.25, 1.2, 1.15


def grow(st):
    st = dict(st)
    st["hp"] = int(round(st["hp"] * HP_X))
    st["def"] = int(round(st["def"] * DEF_X))
    st["atk"] = int(round(st["atk"] * ATK_X))
    return st


def pet(id_, name, element, role, desc, radius, base, peak, skills):
    radius = int(round(radius * SIZE_X + 1))
    base, peak = grow(base), grow(peak)
    for s in skills:
        s["element"] = element
    basic, passive, q, e, f, r = skills
    PET_LIST.append({
        "pet": {"id": id_, "name": name, "element": element, "role": role, "description": desc, "starter": False,
                "price": 0, "shopPrice": SHOP_PRICE, "shopItem": SHARD[element], "radius": radius,
                "stats": base, "peak": peak, "basicAttack": basic["id"], "passive": passive["id"],
                "skills": {"Q": q["id"], "E": e["id"], "F": f["id"], "R": r["id"]}},
        "skills": skills,
    })


# =============================================================================================
# FIRE
# =============================================================================================
pet("african_wild_dog", "African Wild Dog", "Fire", "Assassin / Pack Hunter",
    "A painted ember hound that runs prey down in relays and finishes them in a blur of bites.", 26,
    stats(105, 18, 6, 300, 1.6, 70, 1, 4), stats(880, 150, 38, 350, 2.0, 90, 1, 4), [
        B("searing_bite", "Searing Bite", "bite", "Quick, hot bites."),
        P("relay_hunt", "Relay Hunt", "onHitStatus", "bite", "Bites leave a light burn. Burning prey takes 25% more damage from the pack.",
          burnDps=2, burnAttackScaling=0.1, burnDuration=2.5, maxStacks=1, bonusVsStatus=BURN, bonusPct=25),
        sk("pack_lunge", "Pack Lunge", "Q", "dash", "bite", "Lunges through enemies, biting and burning everything on the way.",
           {"damage": L(28, 68), "attackScaling": 0.55, "burnDps": L(4, 8), "burnDuration": 3, "dashDistance": L(220, 300),
            "pathWidth": 50, "cooldown": L(5, 4)}, "direction"),
        sk("hamstring", "Hamstring", "E", "targetDebuff", "bite", "Snaps at a leg: slows the target and cracks its defense.",
           {"damage": L(22, 54), "attackScaling": 0.45, "slowPct": L(40, 60), "slowDuration": 2.5, "defenseReductionPct": L(10, 20),
            "duration": 3, "range": 300, "cooldown": L(10, 8)}, "unit"),
        sk("rally_howl", "Rally Howl", "F", "selfBuff", "howl", "A rallying howl: faster bites and faster legs.",
           {"attackSpeedPct": L(30, 50), "moveSpeedPct": L(15, 35), "duration": 5, "cooldown": L(16, 12)}, "self"),
        sk("pack_blitz", "Pack Blitz", "R", "chainLightning", "bite",
           "Charges, then blitzes from enemy to enemy, biting each in turn and landing beside the last one.",
           {"chargeTime": CHARGE, "damage": R(50, 100), "attackScaling": 0.6, "bounces": R(4, 6), "bounceRange": 260, "falloff": 0.92,
            "burnDps": R(6, 10), "burnDuration": 3, "blink": 1, "range": 380, "cooldown": R(55, 45)}, "unit"),
    ])

pet("bengal_tiger", "Bengal Tiger", "Fire", "Heavy Melee / Bruiser",
    "A blazing striped hunter: heavy rakes, a crushing pounce and a roar that tears armor.", 30,
    stats(170, 23, 14, 225, 0.85, 80, 1, 5), stats(1500, 185, 90, 260, 1.05, 105, 1, 5), [
        B("tiger_rake", "Tiger Rake", "claw", "Heavy claw rakes that also clip enemies beside the target.", splashRadius=70, splashPct=40),
        P("striped_fury", "Striped Fury", "everyNth", "claw", "Every third rake bursts into flame: +60% ATK damage and a burn.",
          everyNth=3, attackScaling=0.6, burnDps=5, burnDuration=3, maxStacks=2),
        sk("blazing_pounce", "Blazing Pounce", "Q", "dash", "pounce", "Leaps onto a spot and lands with a burning slam that stuns briefly.",
           {"leap": 1, "damage": L(40, 80), "attackScaling": 0.7, "impactRadius": L(90, 110), "stunDuration": 0.4,
            "dashDistance": L(260, 340), "cooldown": L(7, 5)}, "direction"),
        sk("rending_swipe", "Rending Swipe", "E", "cone", "claw", "A wide flaming swipe in front of the tiger.",
           {"damage": L(45, 105), "attackScaling": 0.65, "burnDps": L(5, 9), "burnDuration": 3, "angle": 100, "range": 170,
            "cooldown": L(9, 7)}, "cone"),
        sk("tiger_roar", "Tiger Roar", "F", "selfPulse", "roar", "A roar that shakes nearby enemies and strips their armor.",
           {"damage": L(20, 60), "attackScaling": 0.3, "radius": L(200, 240), "defenseReductionPct": L(20, 40), "duration": 4,
            "cooldown": L(16, 12)}, "selfArea"),
        sk("infernal_maul", "Infernal Maul", "R", "cone", "maul", "Rears up and brings both burning paws down across a huge arc.",
           {"chargeTime": CHARGE, "range": R(260, 300), "angle": 120, "damage": R(110, 210), "attackScaling": 0.9, "burnDps": R(10, 16),
            "burnDuration": 4, "maxStacks": 2, "knockback": 160, "cooldown": R(55, 45)}, "cone"),
    ])

pet("lion", "Lion", "Fire", "Heavy Melee / Bruiser",
    "A sun-maned king: crushing mauls, a royal charge and a roar that stops enemies cold.", 30,
    stats(190, 22, 16, 215, 0.8, 85, 2, 6), stats(1650, 175, 100, 250, 1.0, 110, 2, 6), [
        B("lion_maul", "Lion Maul", "maul", "A crushing paw that also hits enemies beside the target.", splashRadius=60, splashPct=35),
        P("solar_mane", "Solar Mane", "onHitStatus", "maul", "Mauls burn, and burnt wounds heal 25% less.",
          burnDps=3, burnAttackScaling=0.12, burnDuration=3, healingReductionPct=25, duration=3),
        sk("royal_charge", "Royal Charge", "Q", "dash", "charge", "Charges forward, bowling enemies aside.",
           {"damage": L(35, 75), "attackScaling": 0.6, "knockback": L(140, 180), "dashDistance": L(240, 320), "pathWidth": 64,
            "cooldown": L(7, 5)}, "direction"),
        sk("sun_roar", "Sun Roar", "E", "cone", "roar", "A blazing roar that stuns enemies in front of the lion.",
           {"damage": L(30, 70), "attackScaling": 0.4, "stunDuration": L(0.5, 0.9), "angle": 90, "range": 260, "cooldown": L(11, 9)}, "cone"),
        sk("lions_guard", "Lion's Guard", "F", "selfBuff", "roar", "Stands guard: a shield and armor for the lion, and a shield for you.",
           {"shield": L(60, 140), "defenseBonus": L(10, 26), "playerShield": L(40, 100), "duration": 5, "cooldown": L(16, 12)}, "self"),
        sk("pride_sunfall", "Pride Sunfall", "R", "nova", "roar",
           "A sun-bright roar: burns everything around the lion, leaves the ground ablaze and shields the lion.",
           {"chargeTime": CHARGE, "radius": R(220, 260), "damage": R(100, 190), "attackScaling": 0.8, "burnDps": R(8, 14), "burnDuration": 4,
            "tickDamage": R(10, 18), "duration": 3, "tickInterval": 0.5, "selfShield": R(80, 160), "cooldown": R(60, 48)}, "selfArea"),
    ])

pet("fire_salamander", "Fire Salamander", "Fire", "Control / DoT (Ranged)",
    "A glossy ember newt that spits magma and floods the ground with lava.", 26,
    stats(105, 15, 8, 215, 1.1, 210, 2, 8), stats(920, 140, 48, 250, 1.4, 290, 2, 8), [
        B("ember_spit", "Ember Spit", "spit", "Spits a hot ember.", melee=False, look="flameBolt", speed=540, projectileRadius=9),
        P("cinder_skin", "Cinder Skin", "onHitStatus", "spit", "Embers burn and the burn stacks up to 3 times.",
          burnDps=3, burnAttackScaling=0.12, burnDuration=3, maxStacks=3),
        sk("magma_glob", "Magma Glob", "Q", "projectile", "spit", "Lobs a glob of magma that bursts and leaves a burning pool.",
           {"damage": L(26, 58), "attackScaling": 0.45, "explodeRadius": L(70, 90), "poolDuration": 3, "poolDps": L(8, 16), "poolRadius": 80,
            "range": 420, "speed": 520, "projectileRadius": 15, "cooldown": L(6, 4)}, "direction", look="fireball"),
        sk("ember_spray", "Ember Spray", "E", "projectile", "spit", "Sprays five embers in a fan; burns stack.",
           {"count": 5, "spreadAngle": 40, "damage": L(14, 30), "attackScaling": 0.25, "burnDps": L(3, 5), "burnDuration": 2.5, "maxStacks": 3,
            "range": 340, "speed": 700, "projectileRadius": 9, "cooldown": L(9, 7)}, "direction", look="flameBolt"),
        sk("molten_regrowth", "Molten Regrowth", "F", "selfBuff", "aurora", "Sheds its skin in a flash of heat: shield and healing.",
           {"shield": L(50, 110), "selfHeal": L(30, 70), "healScaling": 0.3, "duration": 4, "cooldown": L(15, 12)}, "self"),
        sk("lava_flood", "Firestorm", "R", "groundZone", "spit", "Calls a firestorm on an area: pillars of flame erupt, then the ground keeps burning and slows.",
           {"chargeTime": CHARGE, "range": 420, "radius": R(170, 210), "damage": R(60, 120), "attackScaling": 0.5, "tickDamage": R(14, 26),
            "burnDps": R(6, 10), "burnDuration": 2, "maxStacks": 3, "slowPct": 30, "slowDuration": 0.6, "duration": 5, "tickInterval": 0.5,
            "cooldown": R(55, 45)}, "groundPoint"),
    ])

# =============================================================================================
# ICE
# =============================================================================================
pet("arctic_fox", "Arctic Fox", "Ice", "Assassin / Control",
    "A snow-white trickster that dives out of the snow and freezes its prey.", 26,
    stats(100, 17, 7, 290, 1.5, 70, 1, 7), stats(860, 145, 40, 340, 1.9, 90, 1, 7), [
        B("frost_nip", "Frost Nip", "bite", "Fast chilling nips."),
        P("snowblind", "Snowblind", "onHitStatus", "bite", "Nips chill. Chilled or frozen prey takes 25% more damage.",
          slowPct=15, slowDuration=1.2, bonusVsStatus=CHILL | FREEZE, bonusPct=25),
        sk("snow_dive", "Snow Dive", "Q", "dash", "pounce", "Dives into the snow and bursts out under a spot, freezing what it lands on.",
           {"leap": 1, "damage": L(30, 70), "attackScaling": 0.6, "impactRadius": L(80, 100), "freezeDuration": L(0.5, 0.9),
            "dashDistance": L(240, 320), "cooldown": L(7, 5)}, "direction"),
        sk("blizzard_tail", "Blizzard Tail", "E", "cone", "tail", "Sweeps its brush tail and throws a blizzard forward.",
           {"damage": L(30, 70), "attackScaling": 0.45, "slowPct": L(35, 55), "slowDuration": 2, "angle": 80, "range": 210,
            "cooldown": L(10, 8)}, "cone"),
        sk("whiteout", "Whiteout", "F", "selfBuff", "aurora", "Vanishes in a flurry: faster, quicker bites and a frost shield.",
           {"moveSpeedPct": L(30, 50), "attackSpeedPct": L(20, 40), "shield": L(30, 70), "duration": 4, "cooldown": L(16, 12)}, "self"),
        sk("frostfall_pounce", "Frostfall Pounce", "R", "dash", "pounce", "A huge leap that crashes down in a freezing blast.",
           {"chargeTime": CHARGE, "leap": 1, "dashDistance": R(380, 460), "impactRadius": R(160, 200), "damage": R(90, 170),
            "attackScaling": 0.8, "freezeDuration": R(1.0, 1.4), "cooldown": R(28, 20)}, "direction"),
    ])

pet("polar_bear", "Polar Bear", "Ice", "Heavy Melee / Tank",
    "A glacier-white giant: heavy swipes, freezing slams and a bite that feeds on its prey.", 31,
    stats(220, 21, 20, 195, 0.75, 85, 3, 6), stats(1900, 165, 120, 230, 0.95, 110, 3, 6), [
        B("glacier_swipe", "Glacier Swipe", "maul", "A heavy paw swipe that also hits enemies beside the target.", splashRadius=70, splashPct=40),
        P("permafrost", "Permafrost", "everyNth", "maul", "Every fourth swipe freezes the target for 0.7 s and hits harder.",
          everyNth=4, attackScaling=0.5, freezeDuration=0.7),
        sk("ice_charge", "Ice Charge", "Q", "dash", "charge", "Charges on frozen ground, slowing and shoving everything it hits.",
           {"damage": L(35, 75), "attackScaling": 0.55, "slowPct": 40, "slowDuration": 2, "knockback": 120, "dashDistance": L(220, 300),
            "pathWidth": 66, "cooldown": L(7, 5)}, "direction"),
        sk("maul_slam", "Maul Slam", "E", "selfPulse", "stomp", "Slams both paws down: damage and a stun all around.",
           {"damage": L(40, 100), "attackScaling": 0.55, "stunDuration": L(0.5, 0.9), "radius": L(150, 190), "cooldown": L(11, 9)}, "selfArea"),
        sk("frost_bite", "Frost Bite", "F", "targetDebuff", "bite", "A deep freezing bite that heals the bear for part of the damage.",
           {"damage": L(40, 100), "attackScaling": 0.6, "lifestealPct": L(30, 50), "slowPct": 30, "slowDuration": 2, "range": 220,
            "cooldown": L(14, 11)}, "unit"),
        sk("glacier_crush", "Glacier Crush", "R", "nova", "stomp", "Rears up and crushes the ice: freezes everything around and armors the bear.",
           {"chargeTime": CHARGE, "radius": R(210, 250), "damage": R(110, 210), "attackScaling": 0.8, "freezeDuration": R(1.0, 1.4),
            "selfShield": R(100, 200), "duration": 4, "cooldown": R(60, 48)}, "selfArea"),
    ])

pet("snow_leopard", "Snow Leopard", "Ice", "Assassin",
    "A smoky ghost of the cliffs that finishes wounded prey with frightening speed.", 27,
    stats(100, 19, 6, 300, 1.5, 70, 1, 5), stats(840, 165, 36, 350, 1.9, 90, 1, 5), [
        B("snow_claw", "Snow Claw", "claw", "Fast, frosty claws."),
        P("cold_ambush", "Cold Ambush", "onHitStatus", "claw", "35% more damage to enemies under 40% HP.",
          executeBelowPct=40, bonusPct=35),
        sk("crag_leap", "Crag Leap", "Q", "dash", "pounce", "Leaps from rock to rock and lands on the prey, slowing it.",
           {"leap": 1, "damage": L(40, 80), "attackScaling": 0.7, "impactRadius": L(70, 90), "slowPct": 40, "slowDuration": 2,
            "dashDistance": L(260, 340), "cooldown": L(6, 4)}, "direction"),
        sk("frost_rake", "Frost Rake", "E", "cone", "claw", "Rakes a narrow arc with frozen claws.",
           {"damage": L(40, 90), "attackScaling": 0.6, "slowPct": 30, "slowDuration": 2, "angle": 70, "range": 170, "cooldown": L(9, 7)}, "cone"),
        sk("snow_veil", "Snow Veil", "F", "selfBuff", "aurora", "Wraps itself in drifting snow: much faster claws and paws.",
           {"attackSpeedPct": L(40, 80), "moveSpeedPct": L(25, 45), "duration": L(4, 6), "cooldown": L(16, 12)}, "self"),
        sk("avalanche_strike", "Avalanche Strike", "R", "chainLightning", "claw",
           "Strikes like an avalanche: slashes from enemy to enemy, freezing each one.",
           {"chargeTime": CHARGE, "damage": R(70, 130), "attackScaling": 0.7, "bounces": R(3, 5), "bounceRange": 240, "falloff": 0.95,
            "freezeDuration": R(0.5, 0.7), "blink": 1, "range": 380, "cooldown": R(55, 45)}, "unit"),
    ])

pet("reindeer", "Reindeer", "Ice", "Support / Tank",
    "A steady guide of the snowfields whose aurora heals and whose frost coat shields you.", 29,
    stats(170, 13, 18, 240, 0.9, 90, 7, 6), stats(1500, 110, 110, 280, 1.1, 120, 7, 6), [
        B("antler_jab", "Antler Jab", "gore", "Jabs with its antlers."),
        P("frost_coat", "Frost Coat", "shieldPulse", "aurora", "Every 9 s the Reindeer's frost coat shields you (and a little itself).",
          shield=24, shieldPerLevel=1.6, shieldInterval=9, auraRadius=420),
        sk("antler_charge", "Antler Charge", "Q", "dash", "gore", "Lowers its antlers and charges, throwing enemies aside.",
           {"damage": L(30, 70), "attackScaling": 0.5, "knockback": L(120, 180), "dashDistance": L(220, 300), "pathWidth": 60,
            "cooldown": L(7, 5)}, "direction"),
        sk("aurora_glow", "Aurora Glow", "E", "healAllies", "aurora", "A ripple of aurora light heals you and the Reindeer.",
           {"heal": L(28, 76), "attackScaling": 0.3, "radius": 420, "cooldown": L(11, 9)}, "selfArea"),
        sk("winter_coat", "Winter Coat", "F", "shieldAllies", "aurora", "Shields you and the Reindeer in packed snow.",
           {"shield": L(45, 105), "duration": 4, "petShieldRatio": 0.6, "radius": 450, "cooldown": L(15, 12)}, "self"),
        sk("northern_stampede", "Northern Stampede", "R", "dash", "charge",
           "Leads a ghostly stampede in a wide lane: tramples, slows and shields you.",
           {"chargeTime": CHARGE, "dashDistance": R(420, 500), "pathWidth": 110, "damage": R(70, 130), "attackScaling": 0.6, "slowPct": 50,
            "slowDuration": 2.5, "knockback": 160, "playerShield": R(80, 160), "duration": 4, "cooldown": R(28, 20)}, "direction"),
    ])

# =============================================================================================
# WATER
# =============================================================================================
pet("sea_turtle", "Sea Turtle", "Water", "Tank / Support",
    "An ancient shell-bearer that hardens your defenses and heals you with the tide.", 30,
    stats(210, 11, 24, 170, 0.8, 95, 7, 5), stats(1850, 100, 140, 200, 1.0, 130, 7, 5), [
        B("shell_bash", "Shell Bash", "shell", "Bashes with its shell."),
        P("ancient_shell", "Ancient Shell", "playerDefense", "shell", "Nearby, you gain Defense (more with every level).",
          defenseBonus=5, defensePerLevel=0.3, auraRadius=300),
        sk("tide_slam", "Tide Slam", "Q", "selfPulse", "shell", "Slams the water around it: damage, knockback and a slow.",
           {"damage": L(30, 70), "attackScaling": 0.5, "knockback": L(120, 160), "slowPct": 30, "slowDuration": 1.5, "radius": L(140, 180),
            "cooldown": L(7, 5)}, "selfArea"),
        sk("shell_fortress", "Shell Fortress", "E", "selfBuff", "shell", "Pulls into its shell: big shield and armor, and a shield for you.",
           {"shield": L(70, 150), "defenseBonus": L(12, 28), "playerShield": L(40, 100), "duration": 5, "cooldown": L(13, 10)}, "self"),
        sk("healing_current", "Healing Current", "F", "healAllies", "aurora", "A warm current heals you and the turtle.",
           {"heal": L(35, 95), "attackScaling": 0.35, "radius": 420, "cooldown": L(14, 11)}, "selfArea"),
        sk("ancient_tide", "Ancient Tide", "R", "nova", "shell", "Calls the old tide: a wave pushes enemies away while both of you are shielded.",
           {"chargeTime": CHARGE, "radius": R(230, 270), "damage": R(70, 130), "attackScaling": 0.5, "knockback": R(200, 260),
            "playerShield": R(100, 200), "selfShield": R(120, 220), "duration": 5, "cooldown": R(60, 48)}, "selfArea"),
    ])

pet("crocodile", "Crocodile", "Water", "Heavy Melee / Bruiser",
    "A river ambusher: crushing jaws, a death roll and a surprise attack from below.", 30,
    stats(190, 22, 16, 200, 0.8, 85, 2, 6), stats(1650, 180, 100, 235, 1.0, 110, 2, 6), [
        B("croc_chomp", "Croc Chomp", "bite", "A crushing chomp."),
        P("cold_blood", "Cold Blood", "onHitStatus", "bite", "Chomps heal the crocodile for 12% of the damage.", lifestealPct=12),
        sk("ambush_lunge", "Ambush Lunge", "Q", "dash", "bite", "Lunges from the water and stuns what it bites.",
           {"damage": L(40, 80), "attackScaling": 0.7, "stunDuration": 0.4, "dashDistance": L(220, 300), "pathWidth": 54,
            "cooldown": L(7, 5)}, "direction"),
        sk("tail_whip", "Tail Whip", "E", "cone", "tail", "Swings its heavy tail through a wide arc.",
           {"damage": L(35, 85), "attackScaling": 0.5, "knockback": L(150, 190), "angle": 150, "range": 160, "cooldown": L(10, 8)}, "cone"),
        sk("death_roll", "Death Roll", "F", "targetDebuff", "bite", "Clamps on and rolls: heavy damage, a long stun and healing.",
           {"damage": L(60, 140), "attackScaling": 0.8, "stunDuration": L(0.8, 1.2), "lifestealPct": L(20, 40), "range": 200,
            "cooldown": L(15, 12)}, "unit"),
        sk("river_ambush", "River Ambush", "R", "groundZone", "bite",
           "Vanishes into a pool and erupts under a spot: drags enemies in, stuns and feeds on them.",
           {"chargeTime": CHARGE, "range": 380, "radius": R(150, 180), "damage": R(120, 220), "attackScaling": 0.9,
            "stunDuration": R(1.0, 1.4), "pull": 220, "lifestealPct": 25, "slowPct": 40, "slowDuration": 0.6, "duration": 2.5,
            "tickInterval": 0.5, "cooldown": R(52, 37)}, "groundPoint"),
    ])

pet("octopus", "Octopus", "Water", "Control (Ranged)",
    "A clever reef octopus that blinds with ink and drags enemies into its arms.", 28,
    stats(110, 14, 9, 205, 1.1, 220, 2, 10), stats(960, 130, 55, 240, 1.4, 300, 2, 10), [
        B("ink_jet", "Ink Jet", "ink", "Squirts a jet of inky water.", melee=False, look="bubble", speed=560, projectileRadius=10),
        P("sticky_ink", "Sticky Ink", "onHitStatus", "ink", "Ink slows and softens armor for a moment.",
          slowPct=15, slowDuration=1.5, defenseReductionPct=10, duration=2.5),
        sk("tentacle_grab", "Tentacle Grab", "Q", "targetDebuff", "tentacle", "Shoots out an arm, drags the target closer and dazes it.",
           {"damage": L(30, 70), "attackScaling": 0.5, "pull": L(220, 300), "stunDuration": L(0.3, 0.5), "range": 360,
            "cooldown": L(7, 5)}, "unit"),
        sk("ink_cloud", "Ink Cloud", "E", "groundZone", "ink", "Fills an area with ink that slows and stings.",
           {"radius": L(110, 150), "tickDamage": L(6, 14), "slowPct": L(35, 55), "slowDuration": 0.6, "duration": 4, "tickInterval": 0.5,
            "range": 380, "cooldown": L(11, 9)}, "groundPoint"),
        sk("jet_escape", "Jet Escape", "F", "dash", "ink", "Jets away in a burst of ink: slows what it passes and leaves an ink trail.",
           {"damage": L(20, 60), "attackScaling": 0.4, "slowPct": 40, "slowDuration": 2, "dashDistance": L(240, 320), "pathWidth": 50,
            "trailDps": L(6, 14), "trailDuration": 2, "selfShield": L(30, 70), "duration": 3, "cooldown": L(15, 12)}, "direction"),
        sk("kraken_embrace", "Kraken Embrace", "R", "nova", "tentacle", "Spreads all eight arms: pulls every enemy around in and binds them.",
           {"chargeTime": CHARGE, "radius": R(240, 280), "damage": R(70, 140), "attackScaling": 0.6, "pull": 260,
            "stunDuration": R(1.0, 1.4), "cooldown": R(50, 36)}, "selfArea"),
    ])

pet("blue_crab", "Blue Crab", "Water", "Tank / Bruiser",
    "A stubborn surf crab with iron claws, a bubble barrage and a hard blue shell.", 27,
    stats(180, 16, 22, 190, 0.9, 75, 2, 7), stats(1600, 140, 130, 220, 1.1, 100, 2, 7), [
        B("pincer_snip", "Pincer Snip", "pincer", "Snips with its claws."),
        P("iron_grip", "Iron Grip", "everyNth", "pincer", "Every fourth snip clamps on: stuns for 0.6 s and hits harder.",
          everyNth=4, attackScaling=0.4, stunDuration=0.6),
        sk("bubble_barrage", "Bubble Barrage", "Q", "projectile", "spit", "Blows three heavy bubbles that push enemies back.",
           {"count": 3, "spreadAngle": 24, "damage": L(18, 38), "attackScaling": 0.3, "knockback": 60, "range": 380, "speed": 620,
            "projectileRadius": 11, "cooldown": L(6, 4)}, "direction", look="bubble"),
        sk("shell_guard", "Shell Guard", "E", "selfBuff", "shell", "Raises its shell: a shield and extra armor.",
           {"shield": L(60, 140), "defenseBonus": L(10, 26), "duration": 4, "cooldown": L(12, 9)}, "self"),
        sk("sidestep_crush", "Sidestep Crush", "F", "dash", "pincer", "Scuttles sideways into enemies and crushes them with both claws.",
           {"damage": L(40, 90), "attackScaling": 0.6, "stunDuration": 0.5, "dashDistance": L(160, 220), "pathWidth": 60,
            "impactRadius": 70, "cooldown": L(14, 11)}, "direction"),
        sk("tidal_pincers", "Tidal Pincers", "R", "cone", "pincer", "Slams both giant claws down in a wide arc: stuns and knocks back.",
           {"chargeTime": CHARGE, "range": R(240, 280), "angle": 140, "damage": R(100, 190), "attackScaling": 0.8,
            "stunDuration": R(1.0, 1.4), "knockback": 120, "cooldown": R(50, 36)}, "cone"),
    ])

# =============================================================================================
# EARTH
# =============================================================================================
pet("boar", "Wild Boar", "Earth", "Bruiser",
    "A stubborn forest bruiser that charges first and asks questions never.", 28,
    stats(175, 20, 15, 230, 0.95, 75, 2, 6), stats(1550, 165, 95, 270, 1.15, 100, 2, 6), [
        B("tusk_gore", "Tusk Gore", "gore", "Gores with its tusks."),
        P("bristle_fury", "Bristle Fury", "onHitStatus", "gore", "30% more damage to stunned or petrified enemies.",
          bonusVsStatus=SHOCK | PETRIFY, bonusPct=30),
        sk("tusk_charge", "Tusk Charge", "Q", "dash", "charge", "Charges with lowered tusks, stunning what it hits.",
           {"damage": L(35, 75), "attackScaling": 0.6, "stunDuration": L(0.5, 0.7), "dashDistance": L(260, 340), "pathWidth": 58,
            "cooldown": L(7, 5)}, "direction"),
        sk("mud_wallow", "Mud Wallow", "E", "selfBuff", "burrow", "Rolls in mud: a shield, armor and a little healing.",
           {"shield": L(50, 110), "defenseBonus": L(8, 20), "selfHeal": L(20, 60), "duration": 4, "cooldown": L(13, 10)}, "self"),
        sk("trample", "Trample", "F", "selfPulse", "stomp", "Stamps the ground: damage, a slow and a shove all around.",
           {"damage": L(35, 85), "attackScaling": 0.5, "radius": L(140, 180), "slowPct": 35, "slowDuration": 2, "knockback": 120,
            "cooldown": L(14, 11)}, "selfArea"),
        sk("stampede_quake", "Stampede Quake", "R", "groundZone", "quake", "A thundering stampede shakes an area: stuns, then rumbling ground.",
           {"chargeTime": CHARGE, "range": 400, "radius": R(180, 220), "damage": R(90, 180), "attackScaling": 0.7,
            "stunDuration": R(1.0, 1.4), "tickDamage": R(8, 16), "slowPct": 35, "slowDuration": 0.6, "duration": 3, "tickInterval": 0.5,
            "cooldown": R(56, 40)}, "groundPoint"),
    ])

pet("rhinoceros", "Rhinoceros", "Earth", "Heavy Melee / Tank",
    "A living battering ram with bedrock skin and an unstoppable charge.", 31,
    stats(230, 22, 22, 190, 0.7, 90, 2, 7), stats(2000, 180, 135, 225, 0.9, 115, 2, 7), [
        B("horn_thrust", "Horn Thrust", "gore", "A heavy horn thrust that also hits enemies beside the target.", splashRadius=60, splashPct=40),
        P("bedrock_hide", "Bedrock Hide", "petArmor", "shell", "The rhino takes 15% less damage.", damageReductionPct=15),
        sk("horn_charge", "Horn Charge", "Q", "dash", "charge", "A thundering charge: knocks enemies flying and stuns them.",
           {"damage": L(45, 95), "attackScaling": 0.7, "knockback": L(160, 220), "stunDuration": 0.4, "dashDistance": L(280, 360),
            "pathWidth": 70, "cooldown": L(8, 6)}, "direction"),
        sk("horn_toss", "Horn Toss", "E", "cone", "gore", "Hooks its horn under enemies in front and tosses them.",
           {"damage": L(40, 90), "attackScaling": 0.6, "knockback": L(200, 260), "stunDuration": 0.5, "angle": 70, "range": 150,
            "cooldown": L(10, 8)}, "cone"),
        sk("plated_guard", "Plated Guard", "F", "selfBuff", "shell", "Braces its plates: a big shield and armor, and a shield for you.",
           {"shield": L(80, 160), "defenseBonus": L(15, 35), "playerShield": L(40, 90), "duration": 5, "cooldown": L(16, 13)}, "self"),
        sk("earthshaker", "Earthshaker", "R", "dash", "charge", "An unstoppable charge down a wide lane that ends in a quake.",
           {"chargeTime": CHARGE, "dashDistance": R(480, 560), "pathWidth": 100, "damage": R(110, 210), "attackScaling": 0.9,
            "knockback": 220, "stunDuration": R(0.8, 1.2), "impactRadius": R(170, 210), "cooldown": R(55, 45)}, "direction"),
    ])

pet("elephant", "Elephant", "Earth", "Heavy Melee / Tank",
    "A gentle titan until provoked: trunk slams, earth-shaking stomps and a deafening trumpet.", 33,
    stats(250, 21, 21, 180, 0.7, 105, 3, 7), stats(2200, 175, 130, 215, 0.9, 130, 3, 7), [
        B("trunk_slam", "Trunk Slam", "trunk", "A heavy trunk slam that also hits enemies around the target.", splashRadius=80, splashPct=45),
        P("trunk_sweep", "Trunk Sweep", "everyNth", "trunk", "Every fourth slam sweeps the trunk: +60% ATK, knockback and a short stun.",
          everyNth=4, attackScaling=0.6, knockback=160, stunDuration=0.5),
        sk("tusk_rampage", "Tusk Rampage", "Q", "dash", "gore", "Charges tusks-first, throwing enemies aside.",
           {"damage": L(40, 90), "attackScaling": 0.65, "knockback": L(150, 200), "dashDistance": L(220, 300), "pathWidth": 76,
            "cooldown": L(8, 6)}, "direction"),
        sk("earth_stomp", "Earth Stomp", "E", "selfPulse", "stomp", "Rears and stomps: the ground cracks and enemies around are stunned.",
           {"damage": L(45, 105), "attackScaling": 0.6, "stunDuration": L(0.6, 1.0), "radius": L(170, 210), "cooldown": L(12, 10)}, "selfArea"),
        sk("trumpet_blast", "Trumpet Blast", "F", "cone", "trumpet", "A deafening trumpet that blasts enemies away and slows them.",
           {"damage": L(30, 70), "attackScaling": 0.4, "knockback": L(220, 280), "slowPct": 40, "slowDuration": 2, "angle": 90,
            "range": 300, "cooldown": L(15, 12)}, "cone"),
        sk("titan_quake", "Titan Quake", "R", "nova", "quake", "Rears high and brings the earth down: a huge stunning quake and rumbling ground.",
           {"chargeTime": CHARGE, "radius": R(260, 310), "damage": R(120, 230), "attackScaling": 0.9, "stunDuration": R(1.2, 1.6),
            "tickDamage": R(10, 18), "duration": 3, "tickInterval": 0.5, "cooldown": R(60, 43)}, "selfArea"),
    ])

pet("armadillo", "Armadillo", "Earth", "Tank / Control",
    "A rolling ball of armor that digs, kicks up dust and erupts from below.", 26,
    stats(185, 14, 24, 210, 0.9, 80, 3, 8), stats(1650, 120, 145, 250, 1.1, 105, 3, 8), [
        B("claw_dig", "Claw Dig", "claw", "Scratches with digging claws."),
        P("rolled_armor", "Rolled Armor", "petArmor", "shell", "The armadillo takes 20% less damage.", damageReductionPct=20),
        sk("roll_out", "Roll Out", "Q", "dash", "charge", "Curls into a ball and rolls through enemies, shielded.",
           {"damage": L(30, 70), "attackScaling": 0.5, "knockback": L(120, 160), "dashDistance": L(280, 360), "pathWidth": 54,
            "selfShield": L(30, 70), "duration": 3, "cooldown": L(7, 5)}, "direction"),
        sk("dust_kick", "Dust Kick", "E", "cone", "burrow", "Kicks a cloud of dust and grit that badly slows enemies.",
           {"damage": L(25, 65), "attackScaling": 0.4, "slowPct": L(40, 60), "slowDuration": 2.5, "angle": 80, "range": 200,
            "cooldown": L(10, 8)}, "cone"),
        sk("burrow", "Burrow", "F", "selfBuff", "burrow", "Digs in: a thick shield, armor and some healing.",
           {"shield": L(70, 150), "defenseBonus": L(15, 35), "selfHeal": L(30, 70), "duration": 4, "cooldown": L(16, 13)}, "self"),
        sk("burrow_eruption", "Burrow Eruption", "R", "dash", "burrow", "Tunnels under a spot and erupts: a stunning blast of rock.",
           {"chargeTime": CHARGE, "leap": 1, "dashDistance": R(360, 440), "impactRadius": R(190, 230), "damage": R(90, 180),
            "attackScaling": 0.7, "stunDuration": R(1.2, 1.6), "knockback": 160, "cooldown": R(50, 36)}, "direction"),
    ])

# =============================================================================================
# LIGHTNING
# =============================================================================================
pet("jaguar", "Jaguar", "Lightning", "Assassin / Bruiser",
    "A storm-spotted ambush killer: it springs from the shadows and crushes skulls with one thunderous bite.", 30,
    stats(150, 21, 12, 265, 1.25, 75, 1, 6), stats(1300, 175, 75, 305, 1.55, 95, 1, 6), [
        B("rosette_rake", "Rosette Rake", "claw", "Heavy, savage claw rakes."),
        P("apex_bloodlust", "Apex Bloodlust", "onHitStatus", "bite",
          "Every hit heals the jaguar for 10% of the damage dealt. Stunned prey takes 30% more damage.",
          lifestealPct=10, bonusVsStatus=SHOCK, bonusPct=30),
        sk("skull_crusher", "Skull Crusher", "Q", "targetDebuff", "skull",
           "Springs onto the prey and bites straight through the skull with a thunderclap: heavy damage, a long stun and a high critical chance.",
           {"blink": 1, "damage": L(60, 120), "attackScaling": 0.85, "stunDuration": L(0.9, 1.3), "critPct": L(35, 55),
            "critMultiplier": 2.0, "range": 320, "cooldown": L(8, 6)}, "unit"),
        sk("rending_claws", "Rending Claws", "E", "cone", "maul", "A savage double rake in front: torn armor and wounds that barely heal.",
           {"damage": L(40, 90), "attackScaling": 0.6, "angle": 110, "range": 170, "defenseReductionPct": L(15, 30),
            "healingReductionPct": L(40, 60), "duration": 5, "cooldown": L(10, 8)}, "cone"),
        sk("bloodlust_roar", "Bloodlust Roar", "F", "selfBuff", "roar", "A blood-curdling roar: the jaguar heals, hardens its hide and strikes faster.",
           {"selfHeal": L(40, 110), "shield": L(40, 100), "attackSpeedPct": L(20, 35), "duration": 5, "cooldown": L(16, 12)}, "self"),
        sk("thunder_ambush", "Thunder Ambush", "R", "dash", "pounce",
           "Crouches in the shadows, then pounces from far away: lightning crashes down where it lands, stunning everything with a chance to crit.",
           {"chargeTime": CHARGE, "leap": 1, "dashDistance": R(440, 540), "impactRadius": R(170, 210), "damage": R(130, 240),
            "attackScaling": 1.0, "stunDuration": R(1.0, 1.4), "critPct": R(30, 50), "critMultiplier": 2.0, "cooldown": R(55, 45)}, "direction"),
    ])

pet("golden_eagle", "Golden Eagle", "Lightning", "DPS (Ranged Diver)",
    "A thunder-crowned hunter of the skies: storm feathers from afar, a diving strike up close.", 28,
    stats(105, 18, 7, 250, 1.1, 240, 1, 5), stats(900, 160, 40, 290, 1.4, 320, 1, 5), [
        B("talon_feather", "Talon Feather", "feather", "Throws a charged feather.", melee=False, look="stormFeather", speed=680, projectileRadius=9),
        P("keen_eye", "Keen Eye", "onHitStatus", "feather", "30% more damage to enemies under 35% HP.", executeBelowPct=35, bonusPct=30),
        sk("storm_dive", "Storm Dive", "Q", "dash", "dive", "Dives onto a spot and strikes with charged talons.",
           {"leap": 1, "damage": L(40, 80), "attackScaling": 0.7, "impactRadius": L(90, 110), "stunDuration": 0.4,
            "dashDistance": L(280, 360), "cooldown": L(7, 5)}, "direction"),
        sk("feather_volley", "Feather Volley", "E", "projectile", "feather", "Spreads its wings and throws five piercing feathers.",
           {"count": 5, "spreadAngle": 36, "damage": L(16, 34), "attackScaling": 0.25, "pierce": 1, "range": 460, "speed": 760,
            "projectileRadius": 9, "cooldown": L(9, 7)}, "direction", look="stormFeather"),
        sk("updraft", "Updraft", "F", "selfBuff", "wing", "Rides an updraft: faster, quicker and shielded by the wind.",
           {"moveSpeedPct": L(30, 50), "attackSpeedPct": L(25, 45), "shield": L(30, 70), "duration": 4, "cooldown": L(16, 12)}, "self"),
        sk("tempest_wings", "Tempest Wings", "R", "cone", "wing", "Beats its storm wings once: a thunder gust that stuns and hurls enemies away.",
           {"chargeTime": CHARGE, "range": R(320, 360), "angle": 100, "damage": R(110, 210), "attackScaling": 0.9, "knockback": 200,
            "stunDuration": R(0.8, 1.2), "cooldown": R(55, 45)}, "cone"),
    ])

pet("electric_eel", "Electric Eel", "Lightning", "Control / Burst (Ranged)",
    "A midnight eel that builds charge with every pulse and lets it all out at once.", 27,
    stats(110, 16, 8, 220, 1.0, 220, 1, 9), stats(940, 150, 48, 260, 1.3, 290, 1, 9), [
        B("shock_pulse", "Shock Pulse", "shock", "Fires a pulse of electricity.", melee=False, look="plasma", speed=620, projectileRadius=10),
        P("voltage_build", "Voltage Build", "everyNth", "shock", "Every fourth pulse discharges: +50% ATK and a 0.5 s stun.",
          everyNth=4, attackScaling=0.5, stunDuration=0.5),
        sk("arc_whip", "Arc Whip", "Q", "targetDebuff", "shock", "Whips an arc of lightning at a target and stuns it.",
           {"damage": L(35, 75), "attackScaling": 0.6, "stunDuration": L(0.4, 0.6), "range": 340, "cooldown": L(6, 4)}, "unit"),
        sk("discharge", "Discharge", "E", "selfPulse", "shock", "Discharges all around: damage and a slow.",
           {"damage": L(40, 90), "attackScaling": 0.55, "radius": L(160, 200), "slowPct": 30, "slowDuration": 1.5, "cooldown": L(10, 8)}, "selfArea"),
        sk("eel_coil", "Static Coil", "F", "selfBuff", "shock", "Coils up with static: a shield and faster pulses.",
           {"shield": L(50, 110), "attackSpeedPct": L(25, 45), "duration": 4, "cooldown": L(15, 12)}, "self"),
        sk("megavolt", "Megavolt", "R", "chainLightning", "shock", "A massive bolt that jumps through many enemies and stuns each.",
           {"chargeTime": CHARGE, "damage": R(90, 170), "attackScaling": 0.8, "bounces": R(5, 7), "bounceRange": 260, "falloff": 0.9,
            "stunDuration": R(0.7, 0.9), "range": 400, "cooldown": R(55, 45)}, "unit"),
    ])

pet("peregrine_falcon", "Peregrine Falcon", "Lightning", "Assassin",
    "The fastest thing in the sky: lightning stoops that finish off whatever is weakened.", 25,
    stats(90, 19, 5, 330, 1.7, 70, 1, 4), stats(780, 165, 32, 390, 2.2, 90, 1, 4), [
        B("talon_strike", "Talon Strike", "talon", "Lightning-fast talon strikes."),
        P("stoop_instinct", "Stoop Instinct", "onHitStatus", "talon", "25% more damage to enemies under 50% HP.", executeBelowPct=50, bonusPct=25),
        sk("stoop_dive", "Stoop Dive", "Q", "dash", "dive", "A blinding dive through enemies.",
           {"damage": L(35, 75), "attackScaling": 0.65, "dashDistance": L(260, 340), "pathWidth": 44, "cooldown": L(5, 3.5)}, "direction"),
        sk("gale_feathers", "Gale Feathers", "E", "projectile", "feather", "Flicks three piercing feathers that slow.",
           {"count": 3, "spreadAngle": 18, "damage": L(20, 44), "attackScaling": 0.3, "pierce": 1, "slowPct": 20, "slowDuration": 1.5,
            "range": 480, "speed": 820, "projectileRadius": 9, "cooldown": L(8, 6)}, "direction", look="stormFeather"),
        sk("tailwind", "Tailwind", "F", "selfBuff", "wing", "Catches a tailwind: much faster flight and strikes.",
           {"moveSpeedPct": L(40, 60), "attackSpeedPct": L(30, 50), "duration": 4, "cooldown": L(15, 12)}, "self"),
        sk("thunder_stoop", "Thunder Stoop", "R", "dash", "dive", "A long thunder dive down a lane that ends in a stunning crash.",
           {"chargeTime": CHARGE, "dashDistance": R(520, 640), "pathWidth": 90, "damage": R(110, 210), "attackScaling": 0.9,
            "stunDuration": R(0.6, 0.8), "impactRadius": R(140, 160), "cooldown": R(50, 40)}, "direction"),
    ])

# =============================================================================================
# POISON
# =============================================================================================
pet("scorpion", "Scorpion", "Poison", "Bruiser",
    "An armored desert stinger that crushes with its pincers and floods the sand with venom.", 28,
    stats(165, 19, 18, 210, 0.95, 80, 1, 7), stats(1450, 160, 110, 245, 1.15, 105, 1, 7), [
        B("pincer_sting", "Pincer Sting", "sting", "Pinches and stings."),
        P("venom_gland", "Venom Gland", "onHitStatus", "sting", "Stings poison; the poison stacks up to 2 times.",
          poisonDps=3, poisonAttackScaling=0.12, poisonDuration=4, maxStacks=2),
        sk("stinger_strike", "Stinger Strike", "Q", "targetDebuff", "sting", "Drives the stinger in: heavy poison and a brief stun.",
           {"damage": L(40, 80), "attackScaling": 0.6, "poisonDps": L(5, 11), "poisonDuration": 4, "maxStacks": 3, "stunDuration": 0.3,
            "range": 200, "cooldown": L(6, 4)}, "unit"),
        sk("sand_burrow", "Sand Burrow", "E", "dash", "burrow", "Burrows under the sand and bursts out under a spot, slowing enemies.",
           {"leap": 1, "damage": L(35, 75), "attackScaling": 0.55, "impactRadius": L(90, 110), "slowPct": 40, "slowDuration": 2,
            "dashDistance": L(240, 320), "cooldown": L(10, 8)}, "direction"),
        sk("pincer_crush", "Pincer Crush", "F", "cone", "pincer", "Crushes enemies in front with both pincers and stuns them.",
           {"damage": L(45, 105), "attackScaling": 0.65, "stunDuration": L(0.5, 0.8), "angle": 70, "range": 150, "cooldown": L(14, 11)}, "cone"),
        sk("venom_eruption", "Venom Eruption", "R", "groundZone", "sting", "Stabs the ground: venom erupts and pools across an area.",
           {"chargeTime": CHARGE, "range": 380, "radius": R(170, 200), "damage": R(90, 170), "attackScaling": 0.7, "poisonDps": R(8, 12),
            "poisonDuration": 4, "maxStacks": 3, "tickDamage": R(10, 18), "slowPct": 30, "slowDuration": 0.6, "duration": 4,
            "tickInterval": 0.5, "cooldown": R(55, 45)}, "groundPoint"),
    ])

pet("tarantula", "Tarantula", "Poison", "Control (Ranged)",
    "A hairy dusk spider that pins enemies with webs and wraps them in silk.", 28,
    stats(110, 14, 10, 200, 1.0, 210, 1, 10), stats(950, 130, 60, 235, 1.3, 280, 1, 10), [
        B("urticating_hairs", "Urticating Hairs", "spit", "Flicks stinging hairs.", melee=False, look="venom", speed=560, projectileRadius=9),
        P("barbed_hairs", "Barbed Hairs", "onHitStatus", "spit", "Hairs slow and poison lightly.",
          slowPct=15, slowDuration=1.5, poisonDps=2, poisonDuration=3, maxStacks=2),
        sk("web_shot", "Web Shot", "Q", "projectile", "web", "Shoots a sticky web ball that badly slows.",
           {"damage": L(25, 55), "attackScaling": 0.4, "slowPct": L(40, 60), "slowDuration": 2.5, "range": 420, "speed": 600,
            "projectileRadius": 14, "cooldown": L(6, 4)}, "direction", look="webBall"),
        sk("web_trap", "Web Trap", "E", "groundZone", "web", "Spins a web on the ground that holds and stings.",
           {"radius": L(110, 150), "tickDamage": L(4, 10), "slowPct": L(50, 70), "slowDuration": 0.6, "duration": 4, "tickInterval": 0.5,
            "range": 380, "cooldown": L(12, 9)}, "groundPoint"),
        sk("hair_flick", "Hair Flick", "F", "cone", "spit", "Flicks a cloud of poisonous hairs forward.",
           {"damage": L(30, 70), "attackScaling": 0.45, "poisonDps": L(4, 8), "poisonDuration": 4, "maxStacks": 3, "angle": 80, "range": 230,
            "cooldown": L(12, 9)}, "cone"),
        sk("silk_cocoon", "Silk Cocoon", "R", "nova", "web", "Throws silk all around: everything nearby is wrapped, stunned and poisoned.",
           {"chargeTime": CHARGE, "radius": R(220, 260), "damage": R(60, 120), "attackScaling": 0.5, "stunDuration": R(1.4, 1.8),
            "poisonDps": R(6, 10), "poisonDuration": 4, "maxStacks": 3, "cooldown": R(45, 32)}, "selfArea"),
    ])

pet("poison_dart_frog", "Poison Dart Frog", "Poison", "DPS / DoT (Ranged)",
    "A tiny jewel of a frog with the strongest poison in the jungle.", 25,
    stats(95, 16, 6, 240, 1.2, 230, 1, 6), stats(820, 150, 36, 280, 1.5, 300, 1, 6), [
        B("toxin_dart", "Toxin Dart", "spit", "Spits a toxic dart.", melee=False, look="venom", speed=620, projectileRadius=8),
        P("toxic_skin", "Toxic Skin", "onHitStatus", "croak", "30% more damage to poisoned enemies.", bonusVsStatus=POISON, bonusPct=30),
        sk("tongue_lash", "Tongue Lash", "Q", "targetDebuff", "tongue", "Snaps its tongue out, poisons the target and pulls it in.",
           {"damage": L(30, 70), "attackScaling": 0.5, "pull": L(200, 260), "poisonDps": L(4, 8), "poisonDuration": 3, "maxStacks": 3,
            "range": 320, "cooldown": L(7, 5)}, "unit"),
        sk("toxic_hop", "Toxic Hop", "E", "dash", "pounce", "Hops onto a spot and splashes poison where it lands.",
           {"leap": 1, "damage": L(30, 70), "attackScaling": 0.5, "impactRadius": L(90, 110), "poisonDps": L(5, 9), "poisonDuration": 4,
            "maxStacks": 3, "dashDistance": L(220, 300), "cooldown": L(9, 7)}, "direction"),
        sk("skin_secretion", "Skin Secretion", "F", "selfPulse", "croak", "Sweats toxin: poisons everything around and coats itself in slime.",
           {"damage": L(25, 65), "attackScaling": 0.4, "poisonDps": L(5, 9), "poisonDuration": 4, "maxStacks": 3, "radius": L(150, 190),
            "selfShield": L(30, 70), "duration": 3, "cooldown": L(14, 11)}, "selfArea"),
        sk("toxic_monsoon", "Toxic Monsoon", "R", "groundZone", "croak", "Calls a toxic rain over an area: poison and a slow for 5 s.",
           {"chargeTime": CHARGE, "range": 420, "radius": R(210, 250), "damage": R(50, 100), "attackScaling": 0.4, "tickDamage": R(12, 20),
            "poisonDps": R(6, 10), "poisonDuration": 3, "maxStacks": 3, "slowPct": 25, "slowDuration": 0.6, "duration": 5,
            "tickInterval": 0.5, "cooldown": R(55, 45)}, "groundPoint"),
    ])

pet("komodo_dragon", "Komodo Dragon", "Poison", "Heavy Melee / Bruiser",
    "The biggest lizard alive: a septic bite, a sweeping tail and a feeding frenzy.", 30,
    stats(200, 22, 17, 200, 0.8, 85, 2, 6), stats(1750, 180, 105, 235, 1.0, 110, 2, 6), [
        B("komodo_bite", "Komodo Bite", "bite", "A heavy septic bite that also catches enemies beside the target.", splashRadius=55, splashPct=30),
        P("septic_saliva", "Septic Saliva", "onHitStatus", "bite", "Bites poison (stacking 3 times) and heal the dragon for 8% of the damage.",
          poisonDps=4, poisonAttackScaling=0.15, poisonDuration=5, maxStacks=3, lifestealPct=8),
        sk("dragon_lunge", "Dragon Lunge", "Q", "dash", "bite", "Lunges forward biting and poisoning everything on the way.",
           {"damage": L(40, 85), "attackScaling": 0.65, "poisonDps": L(5, 9), "poisonDuration": 4, "maxStacks": 3, "dashDistance": L(220, 300),
            "pathWidth": 56, "cooldown": L(7, 5)}, "direction"),
        sk("tail_lash", "Tail Lash", "E", "cone", "tail", "Swings its massive tail around in a wide arc.",
           {"damage": L(40, 95), "attackScaling": 0.55, "knockback": L(160, 200), "angle": 160, "range": 170, "cooldown": L(10, 8)}, "cone"),
        sk("venom_tear", "Venom Tear", "F", "targetDebuff", "bite", "Tears into a target: deep poison, much less healing and armor.",
           {"damage": L(45, 105), "attackScaling": 0.6, "healingReductionPct": L(40, 60), "defenseReductionPct": L(15, 30), "duration": 5,
            "poisonDps": L(6, 10), "poisonDuration": 5, "maxStacks": 3, "range": 220, "cooldown": L(15, 12)}, "unit"),
        sk("primal_frenzy", "Primal Frenzy", "R", "nova", "frenzy", "A feeding frenzy: bites everything around, poisons it and feeds on it.",
           {"chargeTime": CHARGE, "radius": R(220, 260), "damage": R(110, 210), "attackScaling": 0.9, "poisonDps": R(8, 14),
            "poisonDuration": 5, "maxStacks": 3, "lifestealPct": 40, "cooldown": R(50, 36)}, "selfArea"),
    ])


# =============================================================================================
# Writers: keep the hand formatting of both files, replace only generated entries.
# =============================================================================================

def compact(obj):
    return json.dumps(obj, ensure_ascii=False, separators=(", ", ": "))


def skill_text(s):
    head = {k: s[k] for k in s if k not in ("description", "stats")}
    text = "    " + compact(head)[:-1] + ",\n"
    text += '      "description": ' + json.dumps(s["description"], ensure_ascii=False) + ",\n"
    text += '      "stats": ' + compact(s["stats"]) + " }"
    return text


def pet_text(p):
    lines = json.dumps(p, ensure_ascii=False, indent=2).split("\n")
    out = []
    for ln in lines:
        out.append("    " + ln)
    text = "\n".join(out)
    # one-line stat blocks
    text = re.sub(r'"(stats|peak|skills)": \{\s*([^{}]*?)\s*\}',
                  lambda m: '"%s": {%s}' % (m.group(1), " ".join(m.group(2).split())), text)
    return text


def strip_generated(text, ids, kind):
    for id_ in ids:
        if f'"id": "{id_}"' in text:
            raise SystemExit(f"{kind}: '{id_}' already present - restore the file (git checkout) before re-running")
    return text


def insert_before_last_bracket(text, block):
    i = text.rstrip().rfind("]")
    j = text.rstrip()[:i].rstrip()
    head = text[:len(j)]
    return head + ",\n" + block + "\n" + text[len(j):].lstrip("\n").replace("]", "  ]", 0)


def main():
    ids_p = [e["pet"]["id"] for e in PET_LIST]
    ids_s = [s["id"] for e in PET_LIST for s in e["skills"]]
    assert len(set(ids_s)) == len(ids_s), "duplicate skill id"
    with open(PETS, encoding="utf-8") as f:
        pets = f.read()
    with open(SKILLS, encoding="utf-8") as f:
        skills = f.read()
    strip_generated(pets, ids_p, "pets.json")
    existing = {s["id"] for s in json.loads(skills)["skills"]}
    clash = existing & set(ids_s)
    if clash:
        raise SystemExit(f"skill id clash with existing skills: {sorted(clash)}")
    pets = insert_before_last_bracket(pets, ",\n".join(pet_text(e["pet"]) for e in PET_LIST))
    skills = insert_before_last_bracket(skills, ",\n".join(skill_text(s) for e in PET_LIST for s in e["skills"]))
    json.loads(pets)
    json.loads(skills)
    with open(PETS, "w", encoding="utf-8", newline="\n") as f:
        f.write(pets)
    with open(SKILLS, "w", encoding="utf-8", newline="\n") as f:
        f.write(skills)
    print(f"{len(ids_p)} pets, {len(ids_s)} skills written")


if __name__ == "__main__":
    main()
