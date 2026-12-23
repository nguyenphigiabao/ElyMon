"""Weapon Expansion art (2026-12-15): the seven Shop weapons after the owner's reference sheet.

Writes assets/svg/items/<weapon>.svg (inventory / shop icon, 100x100) and <weapon>_held.svg (held in the hand, along
+X, pivot on the grip, 4 SVG units = 1 world unit like the Execution Cleaver), plus the projectile sprites
weapon_bolt.svg, weapon_crystal_shell.svg and weapon_crystal_shard.svg (along +X, centred).
SvgLite rules: paths / circles / ellipses / polygons only, no arcs, no gradients, no holes. Ink #2B1D1A.
Run: python tools/gen_weapon_svg.py </dev/null
"""
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "svg", "items")
INK = "#2B1D1A"


def save(name, view, body, pivot="0 0"):
    os.makedirs(ROOT, exist_ok=True)
    with open(os.path.join(ROOT, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="%s" data-units="4" data-pivot="%s">\n' % (view, pivot))
        f.write(body)
        f.write("</svg>\n")


def p(d, fill="none", stroke=None, w=0.0):
    s = '<path d="%s" fill="%s"' % (d, fill)
    if stroke:
        s += ' stroke="%s" stroke-width="%g" stroke-linejoin="round" stroke-linecap="round"' % (stroke, w)
    return s + "/>\n"


def poly(pts, fill, stroke=INK, w=2.0):
    d = "M" + " L".join("%g,%g" % (x, y) for x, y in pts) + " Z"
    return p(d, fill, stroke, w)


def circle(cx, cy, r, fill="none", stroke=None, w=0.0):
    s = '<circle cx="%g" cy="%g" r="%g" fill="%s"' % (cx, cy, r, fill)
    if stroke:
        s += ' stroke="%s" stroke-width="%g"' % (stroke, w)
    return s + "/>\n"


def ellipse(cx, cy, rx, ry, fill, stroke=None, w=0.0):
    s = '<ellipse cx="%g" cy="%g" rx="%g" ry="%g" fill="%s"' % (cx, cy, rx, ry, fill)
    if stroke:
        s += ' stroke="%s" stroke-width="%g"' % (stroke, w)
    return s + "/>\n"


def band(x, h, fill, w=3.0):
    """A metal band round a haft at x, half-height h."""
    return poly([(x - w / 2, -h), (x + w / 2, -h), (x + w / 2, h), (x - w / 2, h)], fill, INK, 1.4)


def crystal(cx, cy, length, width, angle_pts, lit, shade, light="#FFFFFF"):
    """A kite crystal from (cx,cy) along the unit direction angle_pts=(dx,dy): lit half, shaded half, glint."""
    dx, dy = angle_pts
    nx, ny = -dy, dx
    tip = (cx + dx * length, cy + dy * length)
    base = (cx - dx * length * 0.18, cy - dy * length * 0.18)
    a = (cx + nx * width, cy + ny * width)
    b = (cx - nx * width, cy - ny * width)
    out = poly([tip, a, base, b], shade, INK, 1.6)
    out += poly([tip, a, base], lit, None)
    out += p("M%g,%g L%g,%g" % (cx + dx * length * 0.15 + nx * width * 0.3, cy + dy * length * 0.15 + ny * width * 0.3,
                                 cx + dx * length * 0.7, cy + dy * length * 0.7), "none", light, 1.2)
    return out


# --- Greatsword: a long, broad steel blade, gold cross guard, dark grip, blue pommel gem ---------------------
STEEL, STEEL_LO, STEEL_HI, EDGE = "#C9D6E3", "#8FA3B8", "#F2F7FC", "#E3EDF7"
GOLD, GOLD_LO, GOLD_HI = "#E1B24A", "#9A6A1E", "#FFE59A"
LEATHER, LEATHER_LO = "#4A3328", "#2E1F18"


def greatsword():
    b = ""
    b += poly([(-22, -4.5), (0, -4.5), (0, 4.5), (-22, 4.5)], LEATHER)          # grip
    for x in range(-19, 0, 4):
        b += p("M%d,-4 L%d,4" % (x, x - 2), "none", LEATHER_LO, 1.4)
    b += circle(-25, 0, 5.4, GOLD, INK, 1.8)                                     # pommel
    b += circle(-25, 0, 3.0, "#5AA8FF", INK, 1.0)
    b += circle(-26, -1, 1.0, "#E8F6FF")
    # blade: broad, a long fuller, an angled tip
    b += poly([(2, -8.5), (92, -8.5), (112, 0), (92, 8.5), (2, 8.5)], STEEL, INK, 2.4)
    b += poly([(2, 0), (112, 0), (92, 8.5), (2, 8.5)], STEEL_LO, None)          # shaded half
    b += p("M6,-7 L92,-7 L108,-0.5", "none", STEEL_HI, 1.6)                     # lit edge
    b += poly([(10, -2.2), (82, -2.2), (82, 2.2), (10, 2.2)], "#7E93A8", INK, 1.0)  # fuller
    b += p("M12,-1 L80,-1", "none", "#B5C6D6", 1.0)
    # cross guard with flared ends and a gem
    b += poly([(-3, -19), (4, -14), (4, 14), (-3, 19), (-6, 14), (-2, 0), (-6, -14)], GOLD, INK, 2.0)
    b += p("M-2,-15 L2,-12 M-2,15 L2,12", "none", GOLD_HI, 1.2)
    b += poly([(-3, -4), (1, -6), (5, 0), (1, 6), (-3, 4)], GOLD_LO, INK, 1.4)
    b += circle(1, 0, 2.6, "#5AA8FF", INK, 1.0)
    return b


# --- Dual Daggers: one curved violet dagger (the held sprite is drawn twice) --------------------------------
VIOLET, VIOLET_LO, VIOLET_HI = "#B9A6E8", "#7B62B8", "#F1EAFF"
CRIMSON, CRIMSON_LO = "#8E2A45", "#5A1A2C"


def dagger():
    """After the owner's reference (2026-12-15): a broad wavy (flame) blade with a pale inlay following the waves,
    a chunky crescent guard and a short grip with a round cap. Violet / pink as before."""
    GUARD, GUARD_LIT = "#8A5CD0", "#A985E6"
    PINK, PINK_HI = "#F29AD8", "#FFE0F6"
    b = ""
    # grip + round cap
    b += poly([(-13, -3.8), (0, -3.8), (0, 3.8), (-13, 3.8)], CRIMSON, INK, 2.0)
    for x in range(-10, 0, 4):
        b += p("M%d,-3.4 L%d,3.4" % (x, x - 2), "none", CRIMSON_LO, 1.2)
    b += ellipse(-15, 0, 4.2, 5.2, GUARD, INK, 2.0)
    b += p("M-17,-2.6 Q-16,-4 -14,-4", "none", GUARD_LIT, 1.2)
    # wavy blade: two big waves on each edge, a point slightly offset
    top = "M4,-7 Q12,-11.5 18,-8.2 Q24,-5 30,-8.8 Q37,-12 42,-6.4 Q48,-2.2 57,0"
    bottom = "Q48,4.2 42.5,6.4 Q36.5,9.6 31,5.6 Q25,2.4 19,6.4 Q13,9.8 4,7 Z"
    b += p(top + " " + bottom, VIOLET, INK, 2.6)
    b += p("M4,0.6 Q30,1.6 57,0 " + bottom, VIOLET_LO, None)              # shaded half
    b += p("M7,-8.2 Q12,-10.4 17,-7.8 M28,-8.6 Q35,-11 40,-6.6", "none", VIOLET_HI, 1.3)  # lit edge
    # pale inlay following the waves
    b += p("M8,-3.2 Q13,-6.2 18.5,-4.2 Q24,-1.6 30,-4.6 Q36,-6.4 41,-2.8 Q45,-0.6 50,0 "
           "Q45,2 40.5,2.6 Q35,4.2 30,2.2 Q24,0 18.5,2.6 Q13,4.8 8,3.2 Z", PINK, None)
    b += p("M10,-2.6 Q14,-4.6 18.5,-3.2 M30,-3.6 Q35,-5.2 39,-2.6", "none", PINK_HI, 1.1)
    # chunky crescent guard, horns reaching up the blade
    b += p("M7,-15.5 Q1,-16 -1.4,-10.5 Q-2.6,-5 1.6,-3.6 L1.6,3.6 Q-2.6,5 -1.4,10.5 Q1,16 7,15.5 "
           "Q10.4,13.4 8.2,9.4 Q6,6.4 8,4.2 L8,-4.2 Q6,-6.4 8.2,-9.4 Q10.4,-13.4 7,-15.5 Z", GUARD, INK, 2.4)
    b += p("M5.6,-13.4 Q1.6,-12.8 0.6,-9 Q0.4,-6.4 2.6,-5", "none", GUARD_LIT, 1.4)
    b += circle(4.8, 0, 2.2, "#D06BFF", INK, 1.0)
    return b


# --- Warhammer: dark haft with gold bands, a heavy brass head with an amber crystal ------------------------
WOOD, WOOD_LO, WOOD_HI = "#5A3B26", "#3A2618", "#7E5638"
BRASS, BRASS_LO, BRASS_HI = "#D9A441", "#8A5A1C", "#FFE08A"
STONE, STONE_LO = "#8C8378", "#5E564D"


def warhammer():
    b = ""
    b += poly([(-24, -3.6), (84, -3.6), (84, 3.6), (-24, 3.6)], WOOD)
    b += p("M-20,-1.6 L82,-1.6", "none", WOOD_HI, 1.2)
    b += poly([(-24, -3.6), (2, -3.6), (2, 3.6), (-24, 3.6)], LEATHER)            # grip wrap
    for x in range(-21, 2, 4):
        b += p("M%d,-3.2 L%d,3.2" % (x, x - 2), "none", LEATHER_LO, 1.2)
    for x in (6, 30, 56):
        b += band(x, 4.6, BRASS)
    b += poly([(-24, -5), (-30, 0), (-24, 5)], BRASS, INK, 1.6)                  # pommel spike
    # head: a stone block cased in brass, a flat face (+X) and a back spike
    b += poly([(70, -26), (104, -26), (108, -20), (108, 20), (104, 26), (70, 26), (66, 20), (66, -20)], STONE, INK, 2.6)
    b += poly([(70, -26), (104, -26), (108, -20), (66, -20)], "#A79E92", None)
    b += poly([(66, 8), (108, 8), (108, 20), (104, 26), (70, 26), (66, 20)], STONE_LO, None)
    b += poly([(64, -28), (110, -28), (110, -20), (64, -20)], BRASS, INK, 1.8)       # brass caps
    b += poly([(64, 20), (110, 20), (110, 28), (64, 28)], BRASS_LO, INK, 1.8)
    b += p("M66,-26 L108,-26", "none", BRASS_HI, 1.2)
    b += poly([(80, -10), (94, -10), (96, 0), (94, 10), (80, 10), (78, 0)], BRASS, INK, 1.8)  # medallion
    b += crystal(87, 0, 8, 5, (1, 0), "#FFC46B", "#E07A2A", "#FFF1D0")
    b += poly([(108, -12), (118, 0), (108, 12)], BRASS, INK, 1.8)                 # striking face cap
    b += poly([(66, -8), (52, 0), (66, 8)], BRASS_LO, INK, 1.6)                   # back spike
    return b


# --- Spear: a long dark haft with silver bands, a leaf-shaped steel head with a blue energy line -------------
def spear():
    b = ""
    b += poly([(-46, -3), (128, -3), (128, 3), (-46, 3)], WOOD)
    b += p("M-44,-1.4 L126,-1.4", "none", WOOD_HI, 1.1)
    b += poly([(-8, -3.4), (10, -3.4), (10, 3.4), (-8, 3.4)], LEATHER)
    for x in (-40, 30, 120):
        b += band(x, 4.0, "#C9D3DE")
    b += circle(-48, 0, 3.6, "#C9D3DE", INK, 1.4)
    # tassel
    b += p("M118,3 Q114,14 108,20 M120,3 Q118,15 114,22 M122,3 Q123,14 120,22", "none", "#3E8BE0", 2.0)
    # head
    b += poly([(126, -6), (134, -9), (150, -7), (172, 0), (150, 7), (134, 9), (126, 6)], "#DCE6F0", INK, 2.2)
    b += poly([(126, 0), (172, 0), (150, 7), (134, 9), (126, 6)], "#A9B8C8", None)
    b += p("M132,-6 L150,-5 L166,-1", "none", "#FFFFFF", 1.2)
    b += p("M134,0 L164,0", "none", "#6FC3FF", 1.8)
    b += poly([(122, -6), (128, -6), (128, 6), (122, 6)], "#C9D3DE", INK, 1.4)
    return b


# --- Heavy Crossbow: dark wood stock, gold fittings, steel limbs, a crank wheel, a loaded bolt --------------
def crossbow(loaded=True):
    b = ""
    # stock
    b += poly([(-26, -5), (-6, -6), (52, -4), (56, 0), (52, 4), (-6, 6), (-26, 5), (-30, 0)], WOOD, INK, 2.2)
    b += p("M-24,-2.6 L50,-1.6", "none", WOOD_HI, 1.2)
    b += poly([(-10, 4), (0, 4), (2, 14), (-6, 14)], WOOD_LO, INK, 1.6)            # grip under the stock
    b += poly([(-2, 4), (4, 4), (4, 9), (-2, 9)], GOLD, INK, 1.0)                  # trigger guard
    # limbs (recurved), steel with gold tips
    b += p("M40,-4 Q36,-22 26,-40 L31,-41 Q44,-24 46,-4 Z", "#9AA8B8", INK, 1.8)
    b += p("M40,4 Q36,22 26,40 L31,41 Q44,24 46,4 Z", "#7D8B9C", INK, 1.8)
    b += circle(28, -41, 2.6, GOLD, INK, 1.2)
    b += circle(28, 41, 2.6, GOLD, INK, 1.2)
    # string pulled back to the latch
    b += p("M28,-40 L8,0 L28,40", "none", "#EEF4FA", 1.4)
    # gold fittings and the crank wheel
    b += poly([(36, -7), (48, -7), (48, 7), (36, 7)], GOLD, INK, 1.6)
    b += circle(-14, 0, 6.5, GOLD, INK, 1.8)
    b += p("M-14,-6 L-14,6 M-20,0 L-8,0", "none", GOLD_LO, 1.4)
    b += circle(-14, 0, 2.2, GOLD_LO, INK, 1.0)
    if loaded:
        b += poly([(8, -1.4), (54, -1.4), (54, 1.4), (8, 1.4)], "#3B2A22", INK, 1.0)
        b += poly([(54, -3.4), (64, 0), (54, 3.4)], "#BFD8FF", INK, 1.2)
        b += circle(60, 0, 1.4, "#FFFFFF")
    return b


# --- Arcane Staff: a dark twisted shaft, gold spiral, a violet crystal held in gold prongs ------------------
STAFF, STAFF_LO = "#4A2F5A", "#2E1C38"


def staff():
    b = ""
    b += p("M-30,-3 Q20,-4.5 84,-3 L84,3 Q20,4.5 -30,3 Z", STAFF, INK, 2.0)
    for x in range(-24, 80, 12):                                                  # gold spiral wrap
        b += p("M%d,-3 L%d,3" % (x, x + 5), "none", GOLD, 1.6)
    b += circle(-32, 0, 4.0, GOLD, INK, 1.4)
    # prongs cradling the crystal
    b += p("M82,-4 Q92,-16 104,-14 Q96,-10 92,-4 Z", GOLD, INK, 1.6)
    b += p("M82,4 Q92,16 104,14 Q96,10 92,4 Z", GOLD_LO, INK, 1.6)
    b += poly([(80, -5), (90, -5), (90, 5), (80, 5)], GOLD, INK, 1.6)
    # the crystal (glowing)
    b += circle(100, 0, 16, "#B080FF", None)
    b += crystal(96, 0, 22, 9, (1, 0), "#E6D4FF", "#8A5CE6", "#FFFFFF")
    b += crystal(98, -4, 12, 4, (0.6, -0.8), "#D9C2FF", "#7A4CD6")
    b += crystal(98, 4, 12, 4, (0.6, 0.8), "#C9AEFF", "#6A3CC0")
    return b


# --- Crystal Launcher: a violet steel launcher wrapped in crystals with a glowing core -------------------------
LAUNCH, LAUNCH_LO, LAUNCH_HI = "#3A2C5A", "#231A3A", "#5C4A86"


def launcher():
    b = ""
    b += poly([(-30, -6), (-6, -8), (-6, 8), (-30, 6)], LAUNCH_LO, INK, 2.0)               # shoulder stock
    b += poly([(-8, 6), (4, 6), (6, 18), (-4, 18)], LAUNCH, INK, 1.6)                       # grip
    b += poly([(-6, -13), (66, -11), (74, -14), (74, 14), (66, 11), (-6, 13)], LAUNCH, INK, 2.4)  # barrel
    b += poly([(-6, 4), (66, 4), (74, 14), (66, 11), (-6, 13)], LAUNCH_LO, None)
    b += p("M-2,-10 L64,-8.5", "none", LAUNCH_HI, 1.6)
    for x in (8, 30, 52):
        b += poly([(x - 2, -13.5), (x + 2, -13.5), (x + 2, 13.5), (x - 2, 13.5)], GOLD, INK, 1.4)
    # glowing core window
    b += ellipse(30, 0, 14, 5.5, "#8FE3FF", INK, 1.4)
    b += ellipse(30, -1, 9, 2.6, "#E8F8FF")
    # muzzle ring + crystal crown round it
    b += poly([(72, -17), (80, -17), (80, 17), (72, 17)], GOLD, INK, 1.8)
    b += crystal(78, -14, 20, 5, (0.55, -0.83), "#C9B4FF", "#8A5CE6")
    b += crystal(78, 14, 20, 5, (0.55, 0.83), "#A4E9FF", "#4FA6D8")
    b += crystal(80, -6, 16, 4, (0.9, -0.4), "#D7F6FF", "#6BC8EE")
    b += crystal(80, 6, 16, 4, (0.9, 0.4), "#E1D2FF", "#9A6CF0")
    b += crystal(4, -12, 14, 4, (-0.3, -0.95), "#A4E9FF", "#4FA6D8")
    b += crystal(18, -12, 12, 3.5, (0.2, -0.98), "#C9B4FF", "#8A5CE6")
    return b


# Held sprites: local unit = world unit (scale 4 in SVG units), grip at local (0,0).
def held(name, body, x0, x1, half):
    pad = 6
    vx0, vx1 = (x0 - pad) * 4, (x1 + pad) * 4
    vy = (half + pad) * 4
    # The sprite centre is its viewBox centre; keep the viewBox symmetric round the grip so the bake stays tight.
    m = max(-vx0, vx1, vy)
    save(name + "_held", "%g %g %g %g" % (-m, -m, 2 * m, 2 * m), '<g transform="scale(4)">\n' + body + "</g>\n", pivot="0 0")


def icon(name, body, x0, x1, angle=-40, fill=128.0, thick=1.0):
    """Icon: the weapon on a diagonal, scaled so its length fills `fill` SVG units, its middle on the centre.
    `thick` widens long thin weapons so they read at hotbar size."""
    import math
    scale = fill / float(x1 - x0)
    mid = (x0 + x1) / 2.0
    a = math.radians(angle)
    dx, dy = -mid * scale * math.cos(a), -mid * scale * math.sin(a)
    save(name, "-50 -50 100 100",
         '<g transform="translate(%g,%g) rotate(%g) scale(%g,%g)">\n%s</g>\n' % (dx, dy, angle, scale, scale * thick, body))


W = [
    ("greatsword", greatsword(), -32, 114, 20, 0.62, -4, 6),
    ("warhammer", warhammer(), -32, 120, 30, 0.5, -8, 4),
    ("spear", spear(), -52, 174, 22, 0.41, -10, 6),
    ("heavy_crossbow", crossbow(), -32, 66, 43, 0.8, -6, 2),  # icon loaded; the held sprite below is empty
    ("arcane_staff", staff(), -38, 124, 18, 0.55, -10, 6),
    ("crystal_launcher", launcher(), -32, 100, 26, 0.62, -8, 6),
]
for name, body, x0, x1, half, sc, dx, dy in W:
    held(name, body, x0, x1, half)
    # Wide weapons (crossbow limbs) fill less length so their width still fits.
    thick = {"spear": 1.7, "arcane_staff": 1.6, "warhammer": 1.25, "greatsword": 1.2}.get(name, 1.0)
    icon(name, body, x0 + 6, x1 - 6, fill={"heavy_crossbow": 112.0, "crystal_launcher": 110.0}.get(name, 126.0), thick=thick)

# Dual Daggers: the icon shows both blades crossed; the held sprite is one dagger.
held("dual_daggers", dagger(), -22, 60, 17)
def dual_icon():
    """Two daggers side by side on the diagonal (the owner's reference shows the blade this way): a pink one
    behind, the violet one in front."""
    import math
    s, a = 1.5, -42.0
    ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a))
    px, py = -sa, ca  # perpendicular (towards the lower right)
    def place(off, scale, body):
        dx, dy = -19 * scale * ca + px * off, -19 * scale * sa + py * off
        return '<g transform="translate(%.2f,%.2f) rotate(%g) scale(%g)">\n%s</g>\n' % (dx, dy, a, scale, body)
    pink = dagger().replace("#B9A6E8", "#E7A6D8").replace("#7B62B8", "#B8628F")
    return place(9.0, s * 0.92, pink) + place(-6.0, s, dagger())


save("dual_daggers", "-50 -50 100 100", dual_icon())

# Projectiles (along +X, centred).
bolt = ""
bolt += poly([(-26, -2), (20, -2), (20, 2), (-26, 2)], "#3B2A22", INK, 1.2)
bolt += poly([(20, -5), (34, 0), (20, 5)], "#BFD8FF", INK, 1.4)
bolt += p("M21,-3 L31,0", "none", "#FFFFFF", 1.0)
bolt += poly([(-26, 0), (-34, -7), (-20, -2)], "#3E8BE0", INK, 1.0)
bolt += poly([(-26, 0), (-34, 7), (-20, 2)], "#2A64B0", INK, 1.0)
save("weapon_bolt", "-160 -40 320 80", '<g transform="scale(4)">\n' + bolt + "</g>\n")

shell = ""
shell += circle(0, 0, 13, "#8FE3FF", None)
shell += crystal(-6, 0, 26, 10, (1, 0), "#E8F8FF", "#6BC8EE")
shell += crystal(-2, -5, 16, 5, (0.7, -0.7), "#D9C8FF", "#8A5CE6")
shell += crystal(-2, 5, 16, 5, (0.7, 0.7), "#C2F0FF", "#4FA6D8")
shell += crystal(-8, -3, 12, 4, (-0.6, -0.8), "#C9B4FF", "#7A4CD6")
shell += crystal(-8, 3, 12, 4, (-0.6, 0.8), "#A4E9FF", "#4FA6D8")
save("weapon_crystal_shell", "-160 -160 320 320", '<g transform="scale(4)">\n' + shell + "</g>\n")

shard = crystal(-6, 0, 16, 5, (1, 0), "#E8F8FF", "#6BC8EE")
save("weapon_crystal_shard", "-100 -100 200 200", '<g transform="scale(4)">\n' + shard + "</g>\n")
print("ok")
# The held crossbow has no bolt: the game draws the bolt once the crank has reloaded it.
held("heavy_crossbow", crossbow(False), -32, 66, 43)
print("held crossbow unloaded")

# --- ElemenStaff (owner 2026-12-21, after the owner's staff picture): a wrapped shaft in the element's colour, gold
# fittings, a gold winged head round a big gem, three diamond crystals floating in a ring above it (the game draws
# those orbiting in the hand; the icon shows them still), a crystal pommel. One set of files per element.
ELEMENTS = {  # main, dark, light
    "nature": ("#5FCB4A", "#2E7A2A", "#C8F5A0"),
    "fire": ("#E8432E", "#8E1E16", "#FFC08A"),
    "ice": ("#9FDCFF", "#4C8FC8", "#E8F8FF"),
    "water": ("#2E6FE0", "#163C8C", "#9CC6FF"),
    "earth": ("#8E8E8A", "#4E4E4C", "#D6D6D0"),  # stone grey (owner 2026-12-21: brown-gold looked like Lightning)
    "lightning": ("#F5C431", "#9A7414", "#FFF2A8"),
    "poison": ("#2F8A45", "#17502A", "#9FE08A"),
}


def diamond(cx, cy, rx, ry, main, dark, light):
    b = poly([(cx, cy - ry), (cx + rx, cy), (cx, cy + ry), (cx - rx, cy)], dark, INK, 1.4)
    b += poly([(cx, cy - ry), (cx + rx, cy), (cx, cy)], main, None)
    b += poly([(cx, cy - ry), (cx - rx * 0.55, cy - ry * 0.45), (cx, cy)], light, None)
    return b


def elemen(main, dark, light, floating):
    b = ""
    # shaft, wrapped in two bands of the element colour
    b += p("M-34,-3.4 Q20,-4.8 84,-3.4 L84,3.4 Q20,4.8 -34,3.4 Z", dark, INK, 2.0)
    for x in range(-28, 80, 8):
        b += p("M%d,-3.2 L%d,3.2" % (x, x + 5), "none", main, 2.2)
        b += p("M%d,-3.2 L%d,-1" % (x + 1, x + 2), "none", light, 0.9)
    for x in (-26, 22, 78):                                                       # gold collars
        b += poly([(x - 2.2, -5), (x + 2.2, -5), (x + 2.2, 5), (x - 2.2, 5)], GOLD, INK, 1.3)
        b += p("M%g,-4 L%g,4" % (x - 1, x - 1), "none", GOLD_HI, 0.8)
    # crystal pommel and its gold cap
    b += poly([(-38, -5), (-34, -5), (-34, 5), (-38, 5)], GOLD, INK, 1.3)
    b += diamond(-44, 0, 7, 5.2, main, dark, light)
    # gold winged head: two swept wings (feathered back edge) cradling the gem
    for s in (-1, 1):
        pts = [(82, 3 * s), (90, 9 * s), (98, 15 * s), (104, 22 * s), (96, 21 * s), (99, 26 * s), (90, 22 * s),
               (91, 27 * s), (83, 20 * s), (84, 14 * s), (78, 8 * s)]
        b += poly(pts, GOLD if s < 0 else GOLD_LO, INK, 1.6)
        b += p("M84,%g Q92,%g 100,%g" % (6 * s, 12 * s, 21 * s), "none", GOLD_HI if s < 0 else GOLD, 1.1)
    b += poly([(80, -6), (92, -7), (96, 0), (92, 7), (80, 6)], GOLD, INK, 1.6)    # socket
    b += '<circle cx="99" cy="0" r="14" fill="%s" fill-opacity="0.3"/>\n' % light  # soft light behind the gem
    b += poly([(90, 0), (99, -10), (110, 0), (99, 10)], dark, INK, 1.8)          # the gem
    b += poly([(90, 0), (99, -10), (110, 0)], main, None)
    b += poly([(93, -1), (99, -7), (103, -2)], light, None)
    b += circle(97, -3, 1.6, "#FFFFFF")
    b += poly([(108, -2.5), (114, 0), (108, 2.5)], GOLD, INK, 1.2)               # gold tip under the ring
    if floating:  # the ring of three floating diamonds (icon only)
        b += p("M118,-16 Q132,0 118,16 Q104,0 118,-16 Z", "none", light, 1.0)
        b += diamond(118, -16, 4.6, 6.5, main, dark, light)
        b += diamond(132, 4, 4.6, 6.5, main, dark, light)
        b += diamond(108, 9, 4.6, 6.5, main, dark, light)
    return b


for key, (main, dark, light) in ELEMENTS.items():
    held("elemenstaff_" + key, elemen(main, dark, light, False), -52, 118, 28)
    icon("elemenstaff_" + key, elemen(main, dark, light, True), -46, 134, fill=124.0, thick=1.35)
    if key == "nature":  # the default files the item table loads
        held("elemenstaff", elemen(main, dark, light, False), -52, 118, 28)
        icon("elemenstaff", elemen(main, dark, light, True), -46, 134, fill=124.0, thick=1.35)
print("elemenstaff x7")


# --- Starfall Glaive (2026-12-22, Celestial endgame weapon) ------------------------------------------------------
# A long navy haft with a cyan energy vein and gold fittings, a big curved silver blade whose edge glows ice blue, a
# smaller counter-crescent, and one round Celestial crystal set in a gold four-point star. The floating crystals are
# drawn by the renderer in the hand (they count the stored Celestial Energy); the icon shows a few of them still.
NAVY, NAVY_LO, NAVY_HI = "#2C3E6E", "#18233F", "#5670B4"
CYAN, CYAN_LO, CYAN_HI = "#5CD6FF", "#1E7FC4", "#DDF8FF"


def glaive(floating):
    b = ""
    t = 36 if floating else 0  # the icon shortens the haft so the head stays big in a slot
    # pommel: gold cap, cyan crystal point
    b += '<g transform="translate(%d,0)">\n' % t
    b += poly([(-74, 0), (-64, -5), (-58, 0), (-64, 5)], CYAN_LO, INK, 1.6)
    b += poly([(-74, 0), (-64, -5), (-58, 0)], CYAN, None)
    b += p("M-69,-1.2 L-63,-3.2", "none", CYAN_HI, 1.0)
    b += poly([(-60, -4), (-54, -6.5), (-49, -4), (-49, 4), (-54, 6.5), (-60, 4)], GOLD, INK, 1.8)
    b += p("M-57,-3.6 L-53,-5 L-50,-3", "none", GOLD_HI, 1.1)
    b += "</g>\n"
    # haft
    b += p("M%d,-3.3 L70,-3.9 L70,3.9 L%d,3.3 Z" % (t - 50, t - 50), NAVY, INK, 2.0)
    b += p("M%d,1.4 L70,1.8 L70,3.2 L%d,2.6 Z" % (t - 49, t - 49), NAVY_LO, None)
    b += p("M%d,-2.1 L68,-2.6" % (t - 47), "none", NAVY_HI, 1.0)
    for x in (26, 38, 50) if floating else (-32, -20, 26, 38, 50):                                              # energy runes along the haft
        b += p("M%d,0 L%d,-1.6 L%d,0 L%d,1.6 Z" % (x, x + 4, x + 8, x + 4), CYAN, None)
        b += p("M%d,0 L%d,0" % (x + 2, x + 6), "none", CYAN_HI, 0.8)
    b += p("M-10,-3.7 L18,-3.9 L18,3.9 L-10,3.7 Z", "#3A2A4A", INK, 1.4)          # wrapped grip
    for x in range(-7, 18, 5):
        b += p("M%d,-3.5 L%d,3.5" % (x, x - 3), "none", "#6A5488", 1.3)
    for x in (-11, 19, 59) if floating else (-38, -11, 19, 59):                                                  # gold collars
        b += poly([(x - 2.4, -5.4), (x + 2.4, -5.4), (x + 2.4, 5.4), (x - 2.4, 5.4)], GOLD, INK, 1.4)
        b += p("M%g,-4.2 L%g,3" % (x - 1, x - 1), "none", GOLD_HI, 0.9)
    # counter-crescent on the far side, sweeping back
    b += p("M84,8 Q92,30 118,33 Q104,38 88,33 Q72,27 70,8 Z", STEEL_LO, INK, 2.2)
    b += p("M75,13 Q79,26 92,31 Q100,34 108,33.6 Q94,30 86,20 Q82,15 81,11 Z", STEEL, None)
    b += p("M74,16 Q79,28 91,32.4 Q102,36 113,33.4", "none", CYAN, 1.8)
    # the great blade: a broad crescent rising out of the head and curving forward to its point
    b += p("M72,-6 Q70,-30 92,-41 Q124,-52 158,-10 Q138,-24 120,-20 Q106,-16 102,-2 L96,4 Z", STEEL, INK, 2.6)
    b += p("M158,-10 Q138,-24 120,-20 Q106,-16 102,-2 L96,4 L90,0 Q96,-24 116,-28 Q138,-31 158,-10 Z", STEEL_LO, None)
    b += p("M73.6,-10 Q73,-29 93,-38.6 Q122,-48.5 152,-15.4 Q124,-40 98,-31 Q80,-24 79,-8 Z", CYAN, None)   # glowing edge
    b += p("M76,-14 Q77,-29 95,-36.6 Q118,-43.6 140,-25.6", "none", CYAN_HI, 2.0)
    b += p("M90,-12 Q95,-25 110,-28.6 Q124,-31 138,-24", "none", STEEL_HI, 1.4)
    b += p("M103,-6 Q107,-17 120,-20 Q134,-22.6 147,-16", "none", GOLD, 1.8)      # gold inlay on the back
    b += p("M94,-8 L98,-14 L104,-17 M108,-23 L114,-24.6 M120,-25.4 L126,-25", "none", CYAN, 1.4)  # engraved runes
    b += p("M72,-6 Q70,-30 92,-41 Q124,-52 158,-10 Q138,-24 120,-20 Q106,-16 102,-2", "none", INK, 2.6)
    # gold back spur, balancing the sweep
    b += poly([(74, -7), (64, -12), (52, -21), (57, -9), (66, -3)], GOLD, INK, 1.8)
    b += p("M58,-15 L65,-9.6 L71,-6.6", "none", GOLD_HI, 1.1)
    b += poly([(72, 7), (63, 11), (54, 17), (58, 8), (66, 3)], GOLD_LO, INK, 1.6)
    # gold four-point star frame and the Celestial core
    b += poly([(84, -19), (89, -6.5), (106, 0), (89, 6.5), (84, 19), (79, 6.5), (63, 0), (79, -6.5)], GOLD, INK, 2.2)
    b += poly([(84, 19), (89, 6.5), (106, 0), (84, 0)], GOLD_LO, None)
    b += p("M84,-16 L80.6,-6 L68,-0.8", "none", GOLD_HI, 1.3)
    b += circle(84, 0, 9.6, CYAN_LO, INK, 2.0)
    b += circle(84, 0, 7.6, CYAN)
    b += poly([(84, -6.6), (88.6, 0), (84, 6.6), (79.4, 0)], "#A9ECFF", None)
    b += poly([(84, -6.6), (84, 0), (79.4, 0)], "#FFFFFF", None)
    b += circle(87.4, 3.4, 1.2, CYAN_HI)
    if floating:
        for x, y, r in ((112, 14, 5.0), (132, 8, 4.0), (60, -31, 4.4), (124, 32, 3.4), (46, 18, 3.4)):
            b += diamond(x, y, r * 0.72, r * 1.2, CYAN, CYAN_LO, CYAN_HI)
    return b


held("starfall_glaive", glaive(False), -76, 160, 48)
icon("starfall_glaive", '<g transform="translate(0,6)">\n' + glaive(True) + '</g>\n', -38, 160, angle=-42, fill=128.0, thick=1.12)
print("starfall_glaive")
