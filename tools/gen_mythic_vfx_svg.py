"""Mythical Pets, MAGMA batch (2026-12-09): VFX sprites, assets/svg/vfx/mythic/<name>.svg.

Baked into the VFX atlas (render/VfxAtlas.cpp). Two groups as everywhere (ART_DIRECTION 9c):
molten lava / fire = flat tones, light core over a dark crimson rim, no ink; volcanic rock and
obsidian = cel shaded with the ink #2B1D1A. Owner rules kept: no generic rings, no upright
elongated shape ending in a bulb, no "one long spike between two short ones".

  lava_pillar    A lava eruption standing on the ground (foot at the bottom): a cracked crater rim,
                 a flared fountain of magma that breaks up at the top into flying gobbets (no tip).
  volcano_cone   A small volcano heaved out of the ground: basalt cone with ink, lava running down
                 its flanks, a glowing crater spraying gobbets (Volcanic Eruption).
  magma_crack    Top-down fissure: branching cracks glowing yellow-orange inside charred edges.
  lava_pool      Top-down molten pool: irregular, black crust plates floating on glowing seams.
  lava_blob      One molten gobbet in flight, pointing +X (thin tail behind).
  volcanic_rock  A red-hot basalt chunk: faceted, ink outline, glowing cracks (solid group).
  magma_feather  Phoenix basic: a molten flight feather pointing +X, white-hot shaft.
  phoenix_spirit Phoenix Rebirth: a firebird seen from above, wings spread, facing +X.
  hell_maw       Cerberus: three snarling hellhound heads of magma, front view (roar / Gates of Hell).
  magma_fang     Cerberus bite mark: two arcs of glowing fang punctures.
  molten_claw    Chimera maul: three claw rakes of magma with a charred crust edge.
  magma_serpent  Chimera Serpent Lash: the serpent head striking, jaws open on a molten throat.

Run:  python tools/gen_mythic_vfx_svg.py </dev/null
"""
import math
import os
import random

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "svg", "vfx", "mythic")
INK = "#2B1D1A"
WHITE_HOT = "#FFF6C8"
GOLD = "#FFD25A"
ORANGE = "#FF8A1E"
RED = "#E2401C"
CRIMSON = "#9A1E14"
DEEP = "#5A0E0C"
BASALT = "#3A2A2C"
BASALT_L = "#58403E"
BASALT_D = "#221618"


def write(name, body, view):
    os.makedirs(ROOT, exist_ok=True)
    with open(os.path.join(ROOT, name + ".svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{view}">\n{body}</svg>\n')


def poly(pts):
    return "M " + " L ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + " Z"


def blob(cx, cy, r, n, rng, wob=0.25, rot=0.0):
    """Closed smooth-ish blob as a polygon with many points (organic outline)."""
    pts = []
    k = rng.random() * 10
    for i in range(n):
        a = rot + i / n * math.tau
        rr = r * (1 + wob * (0.55 * math.sin(3 * a + k) + 0.45 * math.sin(5 * a + 2 * k)))
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
    return pts


def scale_pts(pts, cx, cy, s):
    return [(cx + (x - cx) * s, cy + (y - cy) * s) for x, y in pts]


def path(d, fill, extra=""):
    return f'  <path d="{d}" fill="{fill}"{extra}/>\n'


# ---------------------------------------------------------------------------------------------
def lava_pillar():
    rng = random.Random(7)
    W, H = 140, 220
    cx, foot = 70, 206
    out = ""
    # Glow pool on the ground under the eruption
    out += f'  <ellipse cx="{cx}" cy="{foot - 4}" rx="62" ry="13" fill="{RED}" opacity="0.45"/>\n'
    # Fountain body: flares wider toward the top, edges ragged, top breaks apart (no tip).
    def column(width_bottom, width_top, top, jag):
        left, right = [], []
        steps = 14
        for i in range(steps + 1):
            t = i / steps
            y = foot - 8 - t * (foot - 8 - top)
            w = width_bottom + (width_top - width_bottom) * (t ** 1.3)
            j = jag * (rng.random() - 0.5) * (0.4 + t)
            left.append((cx - w / 2 + j, y))
            right.append((cx + w / 2 + jag * (rng.random() - 0.5) * (0.4 + t), y))
        # ragged crown: a broken edge going back down between the two sides
        crown = []
        n = 7
        for i in range(n + 1):
            x = right[-1][0] + (left[-1][0] - right[-1][0]) * i / n
            crown.append((x, top + (10 if i % 2 else -2) + rng.random() * 8))
        return poly(left[::-1][:1] + left + crown + right[::-1])
    out += path(column(46, 92, 54, 10), CRIMSON)
    out += path(column(36, 76, 62, 8), RED)
    out += path(column(24, 54, 74, 6), ORANGE)
    out += path(column(12, 30, 88, 4), GOLD)
    out += path(column(5, 12, 104, 2), WHITE_HOT)
    # Gobbets thrown off the crown, falling outwards (separate drops, no bulb on top)
    for i in range(11):
        a = -math.pi / 2 + (i - 5) * 0.27 + (rng.random() - 0.5) * 0.15
        d = 34 + rng.random() * 26
        x = cx + math.cos(a) * d * 1.3
        y = 62 + math.sin(a) * d * 0.9 + abs(i - 5) * 6
        r = 5 + rng.random() * 5
        out += path(poly(blob(x, y, r, 10, rng, 0.2)), CRIMSON)
        out += path(poly(blob(x - 1, y - 1, r * 0.62, 10, rng, 0.15)), ORANGE)
        out += f'  <circle cx="{x - 1.5:.1f}" cy="{y - 1.5:.1f}" r="{r * 0.28:.1f}" fill="{WHITE_HOT}"/>\n'
    # Cracked crater rim at the foot (solid: basalt with ink)
    rim_l = poly([(cx - 64, foot), (cx - 54, foot - 16), (cx - 38, foot - 12), (cx - 26, foot - 20), (cx - 18, foot - 6), (cx - 30, foot + 6), (cx - 58, foot + 8)])
    rim_r = poly([(cx + 64, foot), (cx + 56, foot - 14), (cx + 42, foot - 18), (cx + 28, foot - 12), (cx + 20, foot - 4), (cx + 32, foot + 7), (cx + 58, foot + 8)])
    for rim in (rim_l, rim_r):
        out += path(rim, BASALT, f' stroke="{INK}" stroke-width="3.5" stroke-linejoin="round"')
    out += path(poly([(cx - 56, foot - 12), (cx - 40, foot - 9), (cx - 30, foot - 15), (cx - 36, foot - 5)]), BASALT_L)
    out += path(poly([(cx + 50, foot - 12), (cx + 40, foot - 15), (cx + 30, foot - 9), (cx + 40, foot - 6)]), BASALT_L)
    out += f'  <path d="M {cx - 50},{foot - 2} L {cx - 40},{foot + 2} L {cx - 34},{foot - 4}" fill="none" stroke="{ORANGE}" stroke-width="2.5"/>\n'
    out += f'  <path d="M {cx + 48},{foot - 4} L {cx + 38},{foot + 3}" fill="none" stroke="{ORANGE}" stroke-width="2.5"/>\n'
    write("lava_pillar", out, f"0 0 {W} {H}")


def volcano_cone():
    rng = random.Random(11)
    W, H = 220, 190
    cx, base = 110, 172
    out = f'  <ellipse cx="{cx}" cy="{base}" rx="100" ry="16" fill="{RED}" opacity="0.35"/>\n'
    # spray above the crater (drops, flaring outward)
    for i in range(16):
        a = -math.pi / 2 + (i - 7.5) * 0.17
        d = 26 + rng.random() * 44
        x = cx + math.cos(a) * d * 1.4
        y = 70 + math.sin(a) * d
        r = 4 + rng.random() * 5
        out += path(poly(blob(x, y, r, 10, rng, 0.2)), RED)
        out += path(poly(blob(x - 1, y - 1, r * 0.6, 10, rng, 0.15)), GOLD)
    out += path(poly([(cx - 26, 82), (cx - 40, 46), (cx - 12, 58), (cx, 24), (cx + 14, 56), (cx + 42, 42), (cx + 26, 82)]), ORANGE)
    out += path(poly([(cx - 14, 82), (cx - 18, 60), (cx - 4, 64), (cx + 2, 44), (cx + 10, 64), (cx + 20, 58), (cx + 14, 82)]), GOLD)
    # cone (solid)
    cone = [(cx - 96, base), (cx - 70, base - 30), (cx - 50, base - 62), (cx - 30, 84), (cx + 30, 84), (cx + 52, base - 60), (cx + 74, base - 28), (cx + 98, base)]
    out += path(poly(cone), BASALT, f' stroke="{INK}" stroke-width="4" stroke-linejoin="round"')
    out += path(poly([(cx - 30, 84), (cx - 6, 84), (cx - 26, base), (cx - 96, base), (cx - 70, base - 30), (cx - 50, base - 62)]), BASALT_D)
    out += path(poly([(cx + 6, 84), (cx + 30, 84), (cx + 52, base - 60), (cx + 74, base - 28), (cx + 40, base - 40)]), BASALT_L)
    # crater lip glow
    out += f'  <ellipse cx="{cx}" cy="86" rx="30" ry="7" fill="{RED}"/>\n  <ellipse cx="{cx}" cy="86" rx="20" ry="4" fill="{GOLD}"/>\n'
    # lava rivers down the flanks (liquid: no ink)
    for side, x0 in ((-1, cx - 12), (1, cx + 10), (-1, cx - 22)):
        pts = []
        x, y = x0, 88
        for i in range(8):
            pts.append((x, y))
            x += side * (6 + rng.random() * 6)
            y += 10
        wl = [(px - 4 - i * 0.6, py) for i, (px, py) in enumerate(pts)]
        wr = [(px + 4 + i * 0.6, py) for i, (px, py) in enumerate(pts)]
        out += path(poly(wl + wr[::-1]), RED)
        wl2 = [(px - 1.5, py) for px, py in pts[:-1]]
        wr2 = [(px + 1.5, py) for px, py in pts[:-1]]
        out += path(poly(wl2 + wr2[::-1]), GOLD)
    write("volcano_cone", out, f"0 0 {W} {H}")


def magma_crack():
    """A fissure split in the ground: one jagged zig-zag crack with a few short spurs, charred edges and
    lava glowing inside (reads as split rock, not as branches)."""
    rng = random.Random(3)
    lines = []
    main = []
    x, y = 8, 64 + (rng.random() - 0.5) * 10
    drift = 0.0
    for i in range(11):
        main.append((x, y))
        x += 7 + rng.random() * 9
        drift = drift * 0.5 + (rng.random() - 0.5) * 2.0  # wandering, uneven turns (not a sawtooth)
        y += drift * 9 + (rng.random() - 0.5) * 6
        y = max(36, min(92, y))
    main.append((120, 64 + (rng.random() - 0.5) * 8))
    lines.append((main, 6.5))
    for k in (2, 5, 8):  # short spurs off a few corners
        px, py = main[k]
        ang = (-1 if k % 2 == 0 else 1) * (1.0 + rng.random() * 0.6)
        ln = 12 + rng.random() * 12
        spur = [(px, py), (px + math.cos(ang) * ln * 0.55 + rng.random() * 3, py + math.sin(ang) * ln * 0.55),
                (px + math.cos(ang + 0.3) * ln, py + math.sin(ang + 0.3) * ln)]
        lines.append((spur, 3.6))

    def stroke(color, w):
        s_ = ""
        for pts, width in lines:
            d = "M " + " L ".join(f"{px:.1f},{py:.1f}" for px, py in pts)
            s_ += f'  <path d="{d}" fill="none" stroke="{color}" stroke-width="{width * w:.1f}" stroke-linecap="round" stroke-linejoin="miter" stroke-miterlimit="3"/>\n'
        return s_
    out = stroke(BASALT_D, 1.8)
    out += stroke(CRIMSON, 1.1)
    out += stroke(ORANGE, 0.62)
    out += stroke(GOLD, 0.3)
    write("magma_crack", out, "0 0 128 128")


def lava_pool():
    """A small spill of lava cooling over: dark crust plates cover most of it, molten seams glow between
    them, the outline lobed and uneven (never a flat round disc)."""
    rng = random.Random(5)
    out = path(poly(blob(64, 64, 56, 48, rng, 0.3)), DEEP)
    out += path(poly(blob(64, 64, 50, 48, rng, 0.26)), RED)
    out += path(poly(blob(63, 64, 38, 40, rng, 0.3)), ORANGE)
    out += path(poly(blob(62, 63, 20, 30, rng, 0.35)), GOLD)
    plates = [(64, 64, 13)]
    for i in range(7):
        a = i / 7 * math.tau + rng.random() * 0.5
        plates.append((64 + math.cos(a) * 26, 64 + math.sin(a) * 24, 11 + rng.random() * 5))
    for i in range(9):
        a = i / 9 * math.tau + 0.3 + rng.random() * 0.4
        plates.append((64 + math.cos(a) * 44, 64 + math.sin(a) * 40, 8 + rng.random() * 4))
    for (x, y, r) in plates:
        plate = blob(x, y, r, 7, rng, 0.3, rng.random())
        out += path(poly(plate), BASALT, f' stroke="{INK}" stroke-width="1.4" stroke-linejoin="round"')
        out += path(poly(scale_pts(plate, x - r * 0.25, y - r * 0.25, 0.5)), BASALT_L)
    write("lava_pool", out, "0 0 128 128")


def lava_blob():
    rng = random.Random(9)
    # Tail behind (to the left), round head at the right
    tail = [(8, 32), (40, 22), (70, 16), (96, 18), (108, 32), (96, 46), (70, 48), (40, 42)]
    out = path(poly(tail), CRIMSON)
    out += path(poly(blob(92, 32, 22, 20, rng, 0.08)), CRIMSON)
    out += path(poly(blob(90, 31, 17, 20, rng, 0.08)), RED)
    out += path(poly([(30, 32), (60, 25), (84, 24), (84, 40), (60, 39)]), ORANGE)
    out += path(poly(blob(90, 30, 11, 16, rng, 0.08)), GOLD)
    out += f'  <circle cx="92" cy="27" r="5" fill="{WHITE_HOT}"/>\n'
    write("lava_blob", out, "0 0 120 64")


def volcanic_rock():
    out = path(poly([(14, 58), (8, 34), (24, 12), (54, 6), (78, 18), (88, 44), (72, 70), (38, 76)]), BASALT,
               f' stroke="{INK}" stroke-width="5" stroke-linejoin="round"')
    out += path(poly([(24, 12), (54, 6), (78, 18), (56, 30), (34, 28)]), BASALT_L)
    out += path(poly([(14, 58), (38, 76), (72, 70), (60, 56), (30, 50)]), BASALT_D)
    for d, w in (("M 30,30 L 44,44 L 40,60", 5), ("M 56,30 L 62,46 L 78,52", 4.5), ("M 44,44 L 60,46", 3.5)):
        out += f'  <path d="{d}" fill="none" stroke="{RED}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>\n'
        out += f'  <path d="{d}" fill="none" stroke="{GOLD}" stroke-width="{w * 0.45}" stroke-linecap="round" stroke-linejoin="round"/>\n'
    write("volcanic_rock", out, "0 0 96 84")


def magma_feather():
    up = [(14, 30), (30, 20), (52, 12), (74, 10), (80, 14), (86, 8), (110, 8), (132, 14), (140, 10), (156, 22), (166, 30)]
    lo = [(154, 38), (138, 46), (128, 42), (108, 50), (84, 50), (64, 47), (56, 42), (40, 44), (24, 38)]
    out = path(poly(up + lo), CRIMSON)
    out += path(poly([(22, 30), (34, 22), (54, 15), (76, 13), (110, 12), (140, 17), (160, 28), (140, 40), (108, 46), (80, 46), (54, 42), (34, 38)]), RED)
    out += path(poly([(34, 30), (56, 21), (80, 18), (112, 18), (148, 27), (112, 38), (80, 40), (56, 38)]), ORANGE)
    out += path(poly([(60, 30), (84, 24), (116, 24), (148, 28), (116, 33), (84, 35)]), GOLD)
    out += f'  <path d="M 6,30 L 160,29" fill="none" stroke="{WHITE_HOT}" stroke-width="3.2" stroke-linecap="round"/>\n'
    # ember notches (dark cooled barbs)
    for x in (48, 74, 100, 126):
        out += f'  <path d="M {x},{14 + (x % 3)} L {x + 8},{22}" fill="none" stroke="{DEEP}" stroke-width="2.2"/>\n'
        out += f'  <path d="M {x + 4},{46} L {x + 10},{38}" fill="none" stroke="{DEEP}" stroke-width="2.2"/>\n'
    write("magma_feather", out, "0 0 170 60")


def phoenix_spirit():
    rng = random.Random(21)
    out = ""
    cx, cy = 128, 128

    def wing(sign):
        # Wing from the shoulder out to the side, flame-feather tips swept back (to -X).
        pts = [(cx + 18, cy + sign * 14)]
        tips = 7
        for i in range(tips):
            t = i / (tips - 1)
            ang = sign * (math.pi / 2 - 0.15) - sign * t * 1.25 * 0 + (math.pi * 0.0)
            x = cx + 30 - t * 118 - 10 * math.sin(t * math.pi)
            y = cy + sign * (40 + 78 * math.sin(t * math.pi * 0.9 + 0.35))
            pts.append((x + 10, y))
            pts.append((x - 6, y - sign * (14 + 6 * rng.random())))
        pts.append((cx - 40, cy + sign * 14))
        return pts

    for sign in (-1, 1):
        w = wing(sign)
        out += path(poly(w), CRIMSON)
        out += path(poly(scale_pts(w, cx - 10, cy + sign * 30, 0.82)), RED)
        out += path(poly(scale_pts(w, cx - 4, cy + sign * 26, 0.6)), ORANGE)
        out += path(poly(scale_pts(w, cx + 4, cy + sign * 20, 0.36)), GOLD)
    # Tail streamers (three long flames to -X)
    for k, (dy, ln) in enumerate(((-16, 96), (0, 116), (16, 96))):
        tail = [(cx - 30, cy + dy - 8), (cx - 30 - ln * 0.6, cy + dy - 12 + 6 * math.sin(k)), (cx - 30 - ln, cy + dy * 2.2),
                (cx - 30 - ln * 0.6, cy + dy + 10), (cx - 30, cy + dy + 8)]
        out += path(poly(tail), RED)
        out += path(poly(scale_pts(tail, cx - 30, cy + dy, 0.6)), GOLD)
    # Body + head with a crest
    body = blob(cx, cy, 26, 24, rng, 0.05)
    body = [(cx + (x - cx) * 1.5, y) for x, y in body]
    out += path(poly(body), RED)
    out += path(poly(scale_pts(body, cx + 6, cy, 0.62)), ORANGE)
    out += path(poly(blob(cx + 46, cy, 15, 18, rng, 0.05)), RED)
    out += path(poly([(cx + 58, cy - 6), (cx + 80, cy), (cx + 58, cy + 6)]), GOLD)  # beak
    out += path(poly([(cx + 40, cy - 6), (cx + 26, cy - 26), (cx + 34, cy - 10), (cx + 22, cy - 34), (cx + 44, cy - 8)]), ORANGE)
    out += path(poly([(cx + 40, cy + 6), (cx + 26, cy + 26), (cx + 34, cy + 10), (cx + 22, cy + 34), (cx + 44, cy + 8)]), ORANGE)
    out += path(poly(blob(cx + 8, cy, 12, 14, rng, 0.05)), GOLD)
    out += f'  <circle cx="{cx + 8}" cy="{cy}" r="6" fill="{WHITE_HOT}"/>\n'
    out += f'  <circle cx="{cx + 50}" cy="{cy - 6}" r="3.2" fill="{WHITE_HOT}"/>\n  <circle cx="{cx + 50}" cy="{cy + 6}" r="3.2" fill="{WHITE_HOT}"/>\n'
    write("phoenix_spirit", out, "0 0 256 256")


def hell_maw():
    """Three snarling hound heads, front view: the middle one big, the side ones turned out."""
    out = ""

    def head(cx, cy, s, tilt):
        def T(x, y):
            a = math.radians(tilt)
            x, y = x * s, y * s
            return (cx + x * math.cos(a) - y * math.sin(a), cy + x * math.sin(a) + y * math.cos(a))
        skull = [(-30, -10), (-38, -46), (-22, -30), (-12, -40), (0, -38), (12, -40), (22, -30), (38, -46), (30, -10),
                 (34, 14), (20, 34), (10, 46), (0, 50), (-10, 46), (-20, 34), (-34, 14)]
        s_ = ""
        s_ += path(poly([T(x, y) for x, y in skull]), DEEP)
        s_ += path(poly([T(x * 0.86, y * 0.86 + 2) for x, y in skull]), CRIMSON)
        # horns curling up and out
        for sg in (-1, 1):
            horn = [(sg * 18, -34), (sg * 34, -60), (sg * 54, -66), (sg * 44, -56), (sg * 30, -40)]
            s_ += path(poly([T(x, y) for x, y in horn]), BASALT, f' stroke="{INK}" stroke-width="{2.4 * s:.1f}" stroke-linejoin="round"')
        # flaming brow and snout bridge
        s_ += path(poly([T(x, y) for x, y in [(-26, -14), (0, -24), (26, -14), (14, -4), (0, -10), (-14, -4)]]), RED)
        s_ += path(poly([T(x, y) for x, y in [(-8, -6), (8, -6), (10, 22), (-10, 22)]]), RED)
        # open jaw: glowing throat, upper and lower fangs
        jaw = [(-20, 18), (20, 18), (16, 40), (0, 46), (-16, 40)]
        s_ += path(poly([T(x, y) for x, y in jaw]), GOLD)
        s_ += path(poly([T(x, y) for x, y in [(-12, 24), (12, 24), (8, 38), (-8, 38)]]), WHITE_HOT)
        for fx in (-16, -8, 8, 16):
            s_ += path(poly([T(x, y) for x, y in [(fx - 3, 18), (fx + 3, 18), (fx, 28)]]), "#FFF2E0")
            s_ += path(poly([T(x, y) for x, y in [(fx * 0.8 - 3, 42), (fx * 0.8 + 3, 42), (fx * 0.8, 33)]]), "#FFF2E0")
        # furious slanted eyes
        for sg in (-1, 1):
            eye = [(sg * 8, -12), (sg * 24, -20), (sg * 22, -10)]
            s_ += path(poly([T(x, y) for x, y in eye]), WHITE_HOT)
        return s_
    out += head(60, 116, 1.05, -22)
    out += head(196, 116, 1.05, 22)
    out += head(128, 104, 1.45, 0)
    write("hell_maw", out, "0 0 256 200")


def magma_fang():
    out = ""
    for row, (cy, flip) in enumerate(((34, 1), (90, -1))):
        for i in range(5):
            t = (i - 2) / 2
            x = 64 + t * 44
            y = cy + flip * (abs(t) ** 2) * 10
            h = 18 - abs(t) * 5
            tri = [(x - 6, y - flip * h * 0.3), (x + 6, y - flip * h * 0.3), (x, y + flip * h)]
            out += path(poly([(px + (px - x) * 0.6, py) for px, py in tri]), CRIMSON)
            out += path(poly(tri), ORANGE)
            out += path(poly([(x - 2, y), (x + 2, y), (x, y + flip * h * 0.6)]), WHITE_HOT)
    write("magma_fang", out, "0 0 128 124")


def molten_claw():
    out = ""
    for k, off in enumerate((-46, 0, 46)):
        # each rake: a tapered crescent from top-left to bottom-right
        pts_top, pts_bot = [], []
        for i in range(13):
            t = i / 12
            x = 40 + t * 176
            y = 128 + off + (t - 0.5) * 120 - 30 * math.sin(t * math.pi)
            w = 13 * math.sin(t * math.pi) ** 0.8 + 1
            pts_top.append((x, y - w))
            pts_bot.append((x, y + w))
        rake = pts_top + pts_bot[::-1]
        out += path(poly(rake), BASALT_D)
        inner = [(x, y + (2 if j < 13 else -2)) for j, (x, y) in enumerate(rake)]
        out += path(poly(scale_pts(inner, 128, 128 + off, 0.97)), CRIMSON)
        mid = []
        for i in range(13):
            t = i / 12
            x = 46 + t * 164
            y = 128 + off + (t - 0.5) * 112 - 28 * math.sin(t * math.pi)
            w = 6 * math.sin(t * math.pi) ** 0.8 + 0.5
            mid.append((x, y, w))
        out += path(poly([(x, y - w) for x, y, w in mid] + [(x, y + w) for x, y, w in mid[::-1]]), ORANGE)
        out += path(poly([(x, y - w * 0.4) for x, y, w in mid[2:-2]] + [(x, y + w * 0.4) for x, y, w in mid[2:-2][::-1]]), GOLD)
    write("molten_claw", out, "0 0 256 256")


def magma_serpent():
    """Chimera Serpent Lash: the serpent tail's head striking (top-down, facing +X): obsidian scales cel shaded
    with ink and lava seams, jaws wide open on a molten throat, pale fangs, glowing eyes, brow horns."""
    out = ""
    W, H = 256, 200
    cy = 100
    def mir(pts):
        return [(x, 2 * cy - y) for x, y in pts]
    # neck behind the head, with a lava seam between two scale rows
    neck = [(0, 76), (36, 64), (74, 66), (74, 134), (36, 136), (0, 124)]
    out += path(poly(neck), BASALT, f' stroke="{INK}" stroke-width="4" stroke-linejoin="round"')
    out += path(poly([(0, 84), (36, 74), (70, 76), (70, 92), (36, 90), (0, 96)]), BASALT_L)
    for x in (18, 46):
        out += path(poly([(x - 4, 70), (x + 6, 100), (x - 4, 130), (x, 100)]), ORANGE, ' opacity="0.9"')
    # the molten throat between the jaws (energy: flat tones, no ink)
    mouth = [(82, cy), (128, cy - 16), (176, cy - 26), (224, cy - 30), (232, cy), (224, cy + 30), (176, cy + 26), (128, cy + 16)]
    out += path(poly(mouth), CRIMSON)
    out += path(poly(scale_pts(mouth, 160, cy, 0.8)), RED)
    out += path(poly([(100, cy), (140, cy - 10), (196, cy - 14), (214, cy), (196, cy + 14), (140, cy + 10)]), ORANGE)
    out += path(poly([(112, cy), (146, cy - 5), (186, cy - 6), (196, cy), (186, cy + 6), (146, cy + 5)]), GOLD)
    out += path(poly([(124, cy), (150, cy - 2), (172, cy), (150, cy + 2)]), WHITE_HOT)
    # fangs (solid, inked) curving into the throat
    for (bx, by, d) in ((196, cy - 30, 1), (172, cy - 26, 1), (196, cy + 30, -1), (172, cy + 26, -1)):
        f = [(bx - 7, by), (bx + 7, by + 1 * d), (bx + 3, by + 24 * d), (bx - 1, by + 20 * d)]
        out += path(poly(f), "#F2E4CC", f' stroke="{INK}" stroke-width="2.4" stroke-linejoin="round"')
    # upper and lower jaw (lower a little shorter), each a wedge of obsidian scales
    upper = [(56, cy - 2), (62, 64), (92, 44), (140, 40), (190, 48), (236, 66), (244, 76), (226, 74), (178, 72), (128, 80), (82, cy - 4)]
    lower = [(x - (8 if x > 200 else 0), y) for x, y in mir(upper)]
    for jaw, top in ((lower, False), (upper, True)):
        out += path(poly(jaw), BASALT)
        # overhead light on the ridge of each jaw, shade toward the mouth
        ridge = [(70, 70), (100, 52), (150, 48), (200, 56), (232, 68), (196, 62), (150, 58), (104, 62)]
        if not top:
            ridge = [(x - (8 if x > 200 else 0), y) for x, y in mir(ridge)]
        out += path(poly(ridge), BASALT_L)
        # lava seams between scales: short chevrons
        for k, x in enumerate((96, 126, 156, 186)):
            y0 = 56 if top else 2 * cy - 56
            dy = 12 if top else -12
            out += path(poly([(x - 6, y0 - dy * 0.2), (x + 6, y0 + dy * 0.5), (x - 4, y0 + dy * 1.1), (x, y0 + dy * 0.5)]), ORANGE, ' opacity="0.85"')
        out += path(poly(jaw), "none", f' stroke="{INK}" stroke-width="4" stroke-linejoin="round"')
    # brow horns (solid) sweeping back off each side of the skull
    for sgn in (1, -1):
        horn = [(78, cy - sgn * 44), (46, cy - sgn * 84), (68, cy - sgn * 72), (110, cy - sgn * 44)]
        out += path(poly(horn), BASALT_D, f' stroke="{INK}" stroke-width="3" stroke-linejoin="round"')
        out += path(poly([(86, cy - sgn * 47), (56, cy - sgn * 78), (96, cy - sgn * 46)]), BASALT_L)
        horn2 = [(118, cy - sgn * 40), (100, cy - sgn * 66), (116, cy - sgn * 58), (140, cy - sgn * 41)]
        out += path(poly(horn2), BASALT_D, f' stroke="{INK}" stroke-width="2.6" stroke-linejoin="round"')
    # glowing eyes with a slit
    for sgn in (1, -1):
        ex, ey = 122, cy - sgn * 54
        out += f'  <ellipse cx="{ex}" cy="{ey}" rx="11" ry="7" fill="{ORANGE}" stroke="{INK}" stroke-width="2.4"/>\n'
        out += f'  <ellipse cx="{ex}" cy="{ey}" rx="7" ry="4" fill="{GOLD}"/>\n'
        out += path(poly([(ex - 1.5, ey - 6), (ex + 1.5, ey - 6), (ex + 1.5, ey + 6), (ex - 1.5, ey + 6)]), DEEP)
    write("magma_serpent", out, f"0 0 {W} {H}")


def main():
    for f in (lava_pillar, volcano_cone, magma_crack, lava_pool, lava_blob, volcanic_rock, magma_feather, phoenix_spirit,
              hell_maw, magma_fang, molten_claw, magma_serpent):
        f()
    print("mythic vfx sprites written to", ROOT)


if __name__ == "__main__":
    main()
