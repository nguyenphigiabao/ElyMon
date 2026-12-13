"""Skill icons of the Base Pet Expansion (the 144 skills whose skills.json entry has an "fx").

Same language as tools/gen_skill_icons.py (ART_DIRECTION 9b): 128x128, one illustrated subject per
skill on the element plate, flat cel tones (dark, base, light) plus one bright accent, one ink outline
(#2B1D1A), a few outlined sparks. The subject comes from the skill's "fx" (claw, bite, horn, web,
tentacle...), the colours from its element, and each icon gets a small element sigil plus its own
angle and spark layout so two skills with the same fx still read apart. Ultimates (slot R) sit on a
radiant burst; passives (round plate) get a halo ring.

Run:  python tools/gen_base_pet_icons.py </dev/null   (writes assets/svg/icons/skills/<id>.svg)
"""
import json
import math
import os
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
OUT = os.path.join(ROOT, "assets", "svg", "icons", "skills")
INK = "#2B1D1A"

PAL = {
    "Fire": dict(dark="#B8361C", base="#F26A2A", light="#FFB15A", core="#FFF0B0", accent="#FFE27A"),
    "Ice": dict(dark="#2A64A8", base="#7FD0F5", light="#C6F1FF", core="#FFFFFF", accent="#E2FAFF"),
    "Water": dict(dark="#1C4FA0", base="#3FA8EC", light="#9FE4FA", core="#F2FFFF", accent="#CFF6FF"),
    "Earth": dict(dark="#6A4426", base="#B07E48", light="#E0BE86", core="#F6E2B4", accent="#8CCB52"),
    "Lightning": dict(dark="#D09018", base="#FFD23A", light="#FFF0A0", core="#FFFFFF", accent="#8AE6FF"),
    "Poison": dict(dark="#4E2488", base="#8E4FD8", light="#C49AF0", core="#EAFFB0", accent="#A6E04A"),
    # Mythical Magma (2026-12-09): molten lava over obsidian
    "Magma": dict(dark="#8E1A10", base="#E2401C", light="#FF9A3A", core="#FFF2B0", accent="#FFD25A"),
    # Mythical Glacial (2026-12-10): glacier ice with cold cyan light
    "Glacial": dict(dark="#2E5EA8", base="#8FCDF0", light="#D4F2FF", core="#FFFFFF", accent="#7FF0FF"),
    # Mythical Tidal (2026-12-10): deep sea blue, turquoise water, white foam
    "Tidal": dict(dark="#0E3C7A", base="#2E9AD8", light="#8EE4F2", core="#F2FFFF", accent="#4FE6D6"),
    # Mythical Thunder (2026-12-10): storm-cloud navy, electric blue lightning, white-hot core, gold
    "Thunder": dict(dark="#1A2660", base="#4FA8FF", light="#B4DEFF", core="#FFFFFF", accent="#FFD24A"),
    # Mythical Quake (2026-12-11): slate and sandstone, amber seismic light, teal mineral crystal
    "Quake": dict(dark="#4A3A2A", base="#A08460", light="#D8C29A", core="#FFE2A0", accent="#FF9A2E"),
    # Mythical Venom (2026-12-13): venom violet with acid green, dark chitin
    "Venom": dict(dark="#3E1856", base="#8ED23A", light="#D4FF8A", core="#F2FFD8", accent="#B070E6"),
}
STONE = dict(dark="#4C463E", base="#7E766A", light="#B0A894")
OBSIDIAN = dict(dark="#1C1416", base="#3A2A2C", light="#6E565A")
# Bone / horn / tooth tones shared by every element (subjects that are not energy).
BONE = dict(dark="#B8A27E", base="#F2E6CC", light="#FFFFFF")


def f(v):
    return f"{v:.1f}"


def path(d, fill, sw=4.0, extra=""):
    stroke = f' stroke="{INK}" stroke-width="{sw}" stroke-linejoin="round" stroke-linecap="round"' if sw > 0 else ""
    return f'<path d="{d}" fill="{fill}"{stroke}{extra}/>'


def line(d, color, w):
    return f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'


def inked_line(d, color, w):
    return line(d, INK, w + 5) + line(d, color, w)


def circle(cx, cy, r, fill, sw=3.0):
    stroke = f' stroke="{INK}" stroke-width="{sw}"' if sw > 0 else ""
    return f'<circle cx="{f(cx)}" cy="{f(cy)}" r="{f(r)}" fill="{fill}"{stroke}/>'


def ellipse(cx, cy, rx, ry, fill, sw=0.0, extra=""):
    stroke = f' stroke="{INK}" stroke-width="{sw}"' if sw > 0 else ""
    return f'<ellipse cx="{f(cx)}" cy="{f(cy)}" rx="{f(rx)}" ry="{f(ry)}" fill="{fill}"{stroke}{extra}/>'


def star(cx, cy, s, fill, sw=2.4):
    k = 0.2 * s
    return (f'<path d="M {f(cx)},{f(cy - s)} Q {f(cx + k)},{f(cy - k)} {f(cx + s)},{f(cy)} Q {f(cx + k)},{f(cy + k)} {f(cx)},{f(cy + s)} '
            f'Q {f(cx - k)},{f(cy + k)} {f(cx - s)},{f(cy)} Q {f(cx - k)},{f(cy - k)} {f(cx)},{f(cy - s)} Z" fill="{fill}" stroke="{INK}" stroke-width="{sw}"/>')


def poly(points, fill, sw=4.0):
    d = "M " + " L ".join(f"{f(x)},{f(y)}" for x, y in points) + " Z"
    return path(d, fill, sw)


# ---------------------------------------------------------------------------------------------
# Subjects. Each returns SVG elements in a 128 box centred on (64, 64), facing up-right.
# ---------------------------------------------------------------------------------------------

def claw(P, n=3):
    out = []
    for i in range(n):
        o = (i - (n - 1) / 2) * 22
        d = (f"M {f(30 + o)},{f(104 + o * 0.2)} C {f(46 + o)},{f(76 + o * 0.1)} {f(70 + o)},{f(44 - o * 0.1)} {f(100 + o)},{f(20 - o * 0.2)} "
             f"C {f(82 + o)},{f(50)} {f(60 + o)},{f(80)} {f(30 + o)},{f(104 + o * 0.2)} Z")
        out.append(path(d, P["base"]))
        out.append(line(f"M {f(40 + o)},{f(92)} C {f(54 + o)},{f(70)} {f(72 + o)},{f(46)} {f(92 + o)},{f(28)}", P["light"], 3))
    return out


def jaw(P):
    up = "M 14,58 C 24,26 58,12 92,18 C 108,22 118,32 118,42 C 96,36 66,38 40,52 C 30,58 20,60 14,58 Z"
    lo = "M 14,70 C 26,72 40,78 50,88 C 70,96 96,96 116,88 C 110,104 86,116 58,112 C 34,108 18,92 14,70 Z"
    out = [path(up, P["base"]), path(lo, P["base"])]
    for x in (44, 60, 76, 92):
        out.append(poly([(x - 6, 42 - (x - 44) * 0.12), (x + 6, 40 - (x - 44) * 0.12), (x + 1, 60 - (x - 44) * 0.1)], BONE["base"], 3))
    for x in (52, 70, 88):
        out.append(poly([(x - 6, 92), (x + 6, 92), (x, 76)], BONE["base"], 3))
    out.append(line("M 30,40 C 46,28 70,22 96,26", P["light"], 3))
    return out


def horn(P):
    out = [path("M 22,108 C 30,82 52,52 104,14 C 92,48 76,80 54,110 C 44,116 30,116 22,108 Z", BONE["base"]),
           path("M 30,104 C 44,86 60,64 92,30 C 78,58 66,80 50,104 Z", BONE["light"], 0)]
    for y in (96, 84, 72):
        out.append(line(f"M {f(28 + (100 - y) * 0.5)},{f(y + 4)} C {f(40 + (100 - y) * 0.5)},{f(y)} {f(48 + (100 - y) * 0.5)},{f(y + 2)} {f(54 + (100 - y) * 0.5)},{f(y + 8)}", BONE["dark"], 2.5))
    for i, y in enumerate((30, 50, 70)):
        out.append(inked_line(f"M {f(10 + i * 4)},{f(y + 30)} L {f(34 + i * 4)},{f(y + 10)}", P["base"], 4))
    return out


def paw(P):
    out = [path("M 64,116 C 36,116 26,98 32,84 C 38,70 52,66 64,66 C 76,66 90,70 96,84 C 102,98 92,116 64,116 Z", P["base"])]
    for x, y, r in [(30, 58, 11), (50, 40, 12), (78, 40, 12), (98, 58, 11)]:
        out.append(circle(x, y, r, P["base"], 4))
        out.append(poly([(x - 5, y - r + 2), (x + 5, y - r + 2), (x, y - r - 14)], BONE["base"], 3))
    out.append(ellipse(56, 84, 14, 8, P["light"]))
    return out


def stomp(P):
    out = [path("M 6,96 L 40,86 L 64,94 L 88,84 L 122,96 L 112,118 L 16,118 Z", "#7A5A3A"),
           line("M 22,106 L 40,98 L 54,108 M 70,104 L 86,96 L 104,106", "#FFE1A3", 3)]
    out.append(path("M 64,82 C 40,82 34,66 38,52 C 42,34 52,22 64,22 C 76,22 86,34 90,52 C 94,66 88,82 64,82 Z", P["base"]))
    out.append(path("M 46,76 C 54,80 74,80 82,76 C 84,70 82,66 78,64 C 70,68 58,68 50,64 C 46,66 44,70 46,76 Z", P["dark"], 0))
    out.append(ellipse(56, 40, 10, 8, P["light"]))
    return out


def quake(P):
    out = [path("M 4,74 L 34,62 L 50,72 L 70,58 L 96,70 L 124,60 L 124,124 L 4,124 Z", "#7A5A3A")]
    out.append(line("M 14,90 L 34,80 L 46,96 L 62,84 L 80,100 L 96,86 L 114,98", INK, 6))
    out.append(line("M 14,90 L 34,80 L 46,96 L 62,84 L 80,100 L 96,86 L 114,98", P["light"], 3))
    for x, h in [(30, 40), (62, 56), (94, 44)]:
        out.append(poly([(x - 12, 74), (x - 6, 74 - h), (x + 4, 70 - h), (x + 12, 72)], P["base"], 3.5))
        out.append(poly([(x - 6, 74 - h), (x + 4, 70 - h), (x, 72)], P["light"], 0))
    return out


def trunk(P):
    out = [path("M 20,30 C 40,18 64,24 70,46 C 76,66 74,84 88,92 C 98,98 108,92 106,82 C 116,86 118,100 106,108 C 88,118 64,108 58,88 C 52,68 54,50 40,44 C 32,40 24,42 20,30 Z", "#9A948E"),
           line("M 46,40 C 60,48 62,64 64,80 C 66,96 80,108 96,104", "#C8C2BA", 3)]
    for i, r in enumerate((14, 24, 34)):
        out.append(inked_line(f"M {f(104 + r * 0.2)},{f(40 - r)} C {f(110 + r * 0.6)},{f(46 - r * 0.6)} {f(112 + r * 0.7)},{f(58)} {f(104 + r * 0.5)},{f(70 + r * 0.3)}", P["base"] if i % 2 == 0 else P["light"], 4))
    return out


def tail(P):
    out = [path("M 18,110 C 18,70 40,40 76,30 C 96,24 112,30 116,40 C 104,38 88,40 74,48 C 50,62 38,84 34,110 Z", P["base"]),
           line("M 26,104 C 30,76 48,54 74,40", P["light"], 3)]
    for r in (40, 52):
        out.append(inked_line(f"M {f(64 + r * 0.3)},{f(110)} C {f(86 + r * 0.3)},{f(104)} {f(100 + r * 0.2)},{f(90)} {f(106 + r * 0.1)},{f(74)}", P["accent"], 3.5))
    return out


def pincer(P):
    out = [path("M 20,112 C 26,92 42,78 58,72 L 66,86 C 52,92 40,102 34,116 Z", P["dark"]),
           path("M 56,66 C 62,40 84,18 110,16 C 104,30 92,42 80,50 C 94,52 106,60 114,74 C 96,82 74,84 62,80 Z", P["base"]),
           path("M 80,50 C 92,42 102,30 108,20 C 104,36 96,44 86,50 Z", P["light"], 0)]
    for x, y in [(84, 56), (94, 60), (102, 66)]:
        out.append(poly([(x - 4, y), (x + 4, y), (x, y + 8)], BONE["base"], 2.4))
    return out


def stinger(P):
    out = []
    for i, (x, y) in enumerate([(20, 110), (34, 92), (50, 78), (68, 70)]):
        out.append(circle(x, y, 13 - i, P["base"], 4))
        out.append(ellipse(x - 3, y - 4, 5 - i * 0.5, 3, P["light"]))
    out.append(path("M 76,60 C 92,52 108,40 110,22 C 116,40 106,62 86,72 Z", P["dark"]))
    out.append(path("M 106,24 C 112,14 118,10 122,8 C 118,16 114,24 110,30 Z", BONE["base"], 3))
    out.append(path("M 112,40 C 118,48 118,56 112,58 C 106,56 106,48 112,40 Z", P["accent"], 3))
    return out


def waves(P, kind):
    out = []
    mouth = {"roar": 0, "howl": 1, "trumpet": 2, "screech": 3, "croak": 4}.get(kind, 0)
    for i, r in enumerate((22, 36, 50)):
        a0, a1 = -55, 55
        pts = [(28 + r * math.cos(math.radians(a)), 64 + r * math.sin(math.radians(a))) for a in range(a0, a1 + 1, 11)]
        d = "M " + " L ".join(f"{f(x)},{f(y)}" for x, y in pts)
        out.append(inked_line(d, P["light"] if i % 2 else P["base"], 6 - i))
    if mouth == 4:  # croak: a puffed throat sac
        out.append(circle(40, 64, 20, P["light"], 4))
        out.append(ellipse(34, 58, 7, 5, "#FFFFFF", extra=' opacity="0.6"'))
    else:
        out.append(path("M 10,44 C 30,40 44,50 46,64 C 44,78 30,88 10,84 C 20,74 22,54 10,44 Z", P["dark"]))
        for y in (52, 74):
            out.append(poly([(18, y - 4), (28, y), (18, y + 4)], BONE["base"], 2.4))
    out.append(star(104, 30, 9, P["accent"]))
    return out


def blob(P, dark=False):
    c = "#2A2440" if dark else P["base"]
    out = [path("M 64,20 C 82,20 90,36 98,44 C 112,48 118,62 108,74 C 116,90 100,108 82,102 C 72,116 50,114 44,100 C 26,104 12,88 22,74 "
                "C 10,62 18,44 34,44 C 38,30 50,20 64,20 Z", c)]
    out.append(ellipse(52, 48, 14, 9, "#FFFFFF" if not dark else "#5A4C80", extra=' opacity="0.45"'))
    for x, y, r in [(16, 24, 6), (112, 22, 5), (110, 112, 7), (14, 108, 5)]:
        out.append(circle(x, y, r, c, 2.6))
    return out


def web(P):
    out = []
    for a in range(0, 360, 45):
        x, y = 64 + 52 * math.cos(math.radians(a)), 64 + 52 * math.sin(math.radians(a))
        out.append(inked_line(f"M 64,64 L {f(x)},{f(y)}", "#F2F0FF", 2.5))
    for r in (16, 30, 44):
        pts = [(64 + r * math.cos(math.radians(a)), 64 + r * math.sin(math.radians(a))) for a in range(0, 361, 45)]
        d = "M " + " ".join(f"Q {f(64 + r * 0.8 * math.cos(math.radians(a - 22.5)))},{f(64 + r * 0.8 * math.sin(math.radians(a - 22.5)))} {f(x)},{f(y)}"
                            if i else f"{f(x)},{f(y)}" for i, (x, y, a) in enumerate([(p[0], p[1], a) for p, a in zip(pts, range(0, 361, 45))]))
        out.append(inked_line(d, "#F2F0FF", 2.5))
    out.append(circle(64, 64, 9, P["base"], 3))
    return out


def droplets(P):
    out = []
    for i, (x, y, s) in enumerate([(84, 44, 22), (52, 76, 15), (30, 98, 10)]):
        d = f"M {f(x + s)},{f(y - s)} C {f(x + s * 0.4)},{f(y - s * 0.2)} {f(x + s * 0.6)},{f(y + s * 0.8)} {f(x)},{f(y + s * 0.8)} C {f(x - s * 0.8)},{f(y + s * 0.8)} {f(x - s * 0.8)},{f(y)} {f(x - s * 0.4)},{f(y - s * 0.4)} C {f(x)},{f(y - s * 0.8)} {f(x + s * 0.6)},{f(y - s * 0.7)} {f(x + s)},{f(y - s)} Z"
        out.append(path(d, P["base"]))
        out.append(ellipse(x - s * 0.25, y + s * 0.1, s * 0.25, s * 0.18, P["light"]))
    out.append(line("M 100,28 L 114,14 M 96,20 L 104,10", P["light"], 3))
    return out


def feather(P):
    out = [path("M 20,110 C 30,74 56,36 104,18 C 98,58 70,92 30,106 Z", P["base"]),
           path("M 30,104 C 52,78 74,52 100,24 C 92,54 70,84 34,104 Z", P["light"], 0),
           line("M 16,114 C 40,84 66,52 102,20", INK, 4)]
    for i in range(5):
        x, y = 40 + i * 12, 92 - i * 14
        out.append(line(f"M {f(x)},{f(y)} L {f(x + 14)},{f(y + 6)}", P["dark"], 2.2))
    return out


def bolt(P):
    d = "M 70,8 L 34,68 L 58,68 L 44,120 L 96,52 L 70,52 L 86,8 Z"
    return [path(d, P["base"] if P is not PAL["Lightning"] else "#FFE87A"), path("M 70,14 L 42,62 L 56,62 Z", "#FFFFFF", 0, ' opacity="0.7"')]


def shell(P):
    d = "M 64,10 C 82,18 100,20 112,22 C 114,62 98,98 64,118 C 30,98 14,62 16,22 C 28,20 46,18 64,10 Z"
    out = [path(d, P["base"])]
    for x, y in [(64, 40), (46, 64), (82, 64), (64, 88)]:
        hexagon = [(x + 12 * math.cos(math.radians(a)), y + 12 * math.sin(math.radians(a))) for a in range(30, 390, 60)]
        out.append(poly(hexagon, P["light"], 2.5))
    out.append(path("M 22,28 C 34,26 48,22 62,16 C 50,30 34,44 26,70 C 22,56 22,42 22,28 Z", "#FFFFFF", 0, ' opacity="0.35"'))
    return out


def mound(P):
    out = [path("M 6,112 C 20,76 44,62 64,62 C 86,62 108,76 122,112 Z", "#8A6A44"),
           path("M 40,74 C 50,66 60,64 70,66 C 58,70 50,78 44,90 Z", "#B8966A", 0)]
    for x, y, r in [(30, 44, 7), (52, 30, 6), (84, 28, 8), (104, 46, 6), (70, 46, 5)]:
        out.append(circle(x, y, r, "#A4805A", 2.6))
    out.append(path("M 56,96 C 58,84 66,78 74,80 C 70,88 66,94 64,104 Z", P["base"], 3))
    out.append(path("M 66,98 C 70,86 78,82 86,86 C 80,92 76,98 74,106 Z", P["base"], 3))
    return out


def wing(P, dive=False):
    out = [path("M 16,92 C 28,52 64,24 116,14 C 106,30 96,40 84,46 C 98,46 108,48 116,50 C 102,62 86,68 70,70 C 80,74 88,80 94,88 C 70,92 40,96 16,92 Z", P["base"]),
           path("M 26,86 C 40,58 70,36 104,24 C 84,40 60,58 40,82 Z", P["light"], 0)]
    if dive:
        for i in range(3):
            out.append(inked_line(f"M {f(60 + i * 16)},{f(96 + i * 4)} L {f(46 + i * 16)},{f(118)}", P["accent"], 4))
    return out


def tentacle(P):
    out = [path("M 20,116 C 16,80 36,52 68,40 C 92,32 112,42 110,62 C 108,78 90,82 82,72 C 76,62 86,54 94,58 C 92,48 76,46 66,54 C 46,68 40,92 44,116 Z", P["base"])]
    for x, y, r in [(32, 100, 5), (34, 82, 5), (44, 66, 4.5), (60, 54, 4), (78, 48, 3.5), (96, 50, 3)]:
        out.append(circle(x, y, r, P["light"], 2.2))
    return out


def tongue(P):
    out = [path("M 8,72 C 20,58 34,56 46,62 C 40,68 40,76 46,82 C 34,88 20,86 8,72 Z", P["dark"]),
           path("M 42,66 C 66,60 90,58 104,44 C 108,40 114,40 116,46 C 110,48 108,54 112,60 C 104,72 80,78 44,78 Z", "#F26A8A")]
    out.append(line("M 50,72 C 70,70 88,66 102,56", "#FFB0C4", 3))
    return out


def pounce(P):
    out = [inked_line("M 12,112 C 24,60 64,26 108,30", P["accent"], 5)]
    for x, y in [(30, 78), (54, 50)]:
        out.append(circle(x, y, 5, P["light"], 2))
    out += paw_small(P, 92, 52)
    return out


def paw_small(P, cx, cy):
    out = [path(f"M {cx},{cy + 26} C {cx - 18},{cy + 26} {cx - 24},{cy + 14} {cx - 20},{cy + 4} C {cx - 14},{cy - 6} {cx - 6},{cy - 6} {cx},{cy - 6} C {cx + 6},{cy - 6} {cx + 14},{cy - 6} {cx + 20},{cy + 4} C {cx + 24},{cy + 14} {cx + 18},{cy + 26} {cx},{cy + 26} Z", P["base"])]
    for dx, dy in [(-20, -14), (-7, -24), (7, -24), (20, -14)]:
        out.append(circle(cx + dx, cy + dy, 7, P["base"], 3.2))
    return out


def talon(P):
    out = [path("M 54,10 C 60,10 66,14 66,22 L 64,62 L 52,62 L 48,22 C 48,14 50,10 54,10 Z", "#E8B83A")]
    for x2, y2 in [(22, 104), (56, 116), (92, 104)]:
        out.append(inked_line(f"M 58,60 C {f((58 + x2) / 2)},{f(70)} {f(x2)},{f(80)} {f(x2)},{f(y2 - 12)}", "#E8B83A", 8))
        out.append(path(f"M {f(x2 - 6)},{f(y2 - 14)} C {f(x2 - 4)},{f(y2 - 2)} {f(x2 + 2)},{f(y2 + 4)} {f(x2 + 8)},{f(y2 + 2)} C {f(x2 + 4)},{f(y2 - 4)} {f(x2 + 4)},{f(y2 - 10)} {f(x2 + 4)},{f(y2 - 14)} Z", BONE["dark"], 2.6))
    out.append(star(104, 28, 9, P["base"]))
    return out


def frenzy(P):
    out = claw(P, 2)
    out += [inked_line("M 20,30 C 50,50 80,76 108,104", P["accent"], 5)]
    out.append(ellipse(96, 30, 14, 9, "#FFF2A0", 3.5))
    out.append(ellipse(96, 30, 4, 8, INK))
    return out


def storm(P):
    out = [path("M 20,58 C 4,46 16,28 32,30 C 34,12 60,10 70,28 C 86,16 106,28 102,44 C 122,44 126,62 110,68 L 26,68 Z", "#516C9C"),
           path("M 22,44 C 26,34 38,38 44,34 C 46,22 64,22 68,36 C 80,30 94,34 94,44 Z", "#8CAEDB", 0)]
    out.append(path("M 56,60 L 40,90 L 56,88 L 44,122 L 82,78 L 64,80 L 76,60 Z", "#F1FFFF", 3))
    return out


def aurora(P):
    out = []
    for i in range(8):
        a = math.radians(i * 45 + 22.5)
        out.append(poly([(64 + 18 * math.cos(a - 0.25), 64 + 18 * math.sin(a - 0.25)), (64 + 54 * math.cos(a), 64 + 54 * math.sin(a)),
                         (64 + 18 * math.cos(a + 0.25), 64 + 18 * math.sin(a + 0.25))], P["light"], 3))
    out.append(circle(64, 64, 24, P["base"], 4))
    out.append(path("M 64,48 C 70,58 70,58 80,64 C 70,70 70,70 64,80 C 58,70 58,70 48,64 C 58,58 58,58 64,48 Z", P["core"], 2.4))
    return out


def charge(P):
    return horn(P)


def orb(P):
    out = []
    for a0 in (20, 140, 260):
        pts = [(64 + 50 * math.cos(math.radians(a)), 64 + 22 * math.sin(math.radians(a))) for a in range(a0, a0 + 100, 10)]
        out.append(inked_line("M " + " L ".join(f"{f(x)},{f(y)}" for x, y in pts), P["light"], 4))
    out.append(circle(64, 64, 30, P["base"], 4))
    out.append(circle(64, 64, 18, P["light"], 0))
    out.append(circle(64, 64, 8, P["core"], 0))
    out.append(ellipse(54, 52, 8, 5, "#FFFFFF", extra=' opacity="0.6"'))
    return out


def arc(P):
    pts = [(14, 104), (30, 86), (26, 72), (46, 62), (44, 48), (66, 42), (68, 28), (90, 26), (98, 14)]
    d = "M " + " L ".join(f"{x},{y}" for x, y in pts)
    out = [inked_line(d, P["dark"], 13), inked_line(d, P["light"], 6)]
    out.append(path("M 8,112 C 8,102 14,96 22,98 C 26,104 20,114 8,112 Z", BONE["base"], 3))
    out.append(star(104, 12, 8, P["core"]))
    return out


def nova(P):
    pts = []
    for i in range(16):
        r = 56 if i % 2 == 0 else 30
        a = math.radians(i * 22.5 + 11)
        pts.append((64 + r * math.cos(a), 64 + r * math.sin(a)))
    return [poly(pts, P["base"], 4), circle(64, 64, 22, P["light"], 3), circle(64, 64, 10, P["core"], 0)]


def coil(P):
    pts = []
    for i in range(46):
        t = i / 45.0
        a = t * 4.4 * math.pi
        r = 8 + 44 * t
        pts.append((64 + r * math.cos(a), 64 + r * math.sin(a)))
    d = "M " + " L ".join(f"{f(x)},{f(y)}" for x, y in pts)
    x, y = pts[-1]
    return [inked_line(d, P["base"], 11), line(d, P["light"], 3), circle(x, y, 9, P["base"], 3), circle(64, 64, 6, P["core"], 2)]


def eye(P):
    out = [path("M 8,64 C 30,30 98,30 120,64 C 98,98 30,98 8,64 Z", "#F4F0E6"),
           circle(64, 64, 24, P["base"], 3), circle(64, 64, 14, P["light"], 0),
           path("M 64,46 C 70,56 70,72 64,82 C 58,72 58,56 64,46 Z", INK, 0),
           ellipse(56, 56, 5, 4, "#FFFFFF")]
    for x in (34, 52, 76, 94):
        out.append(line(f"M {x},{38 if x in (52, 76) else 44} L {x + (x - 64) * 0.18},{26 if x in (52, 76) else 32}", INK, 3))
    return out


def guard(P):
    out = [circle(64, 64, 50, P["base"], 4.5), circle(64, 64, 34, P["light"], 3), circle(64, 64, 12, BONE["base"], 3)]
    for a in range(0, 360, 60):
        x, y = 64 + 42 * math.cos(math.radians(a)), 64 + 42 * math.sin(math.radians(a))
        out.append(circle(x, y, 4, BONE["light"], 2))
    out.append(path("M 26,44 C 34,28 50,18 66,16 C 52,24 40,34 34,50 Z", "#FFFFFF", 0, ' opacity="0.4"'))
    return out


def dash(P):
    out = []
    for i, (y, x0) in enumerate([(38, 10), (64, 4), (90, 10)]):
        out.append(inked_line(f"M {x0},{y} L {64 - i % 2 * 6},{y}", P["light"] if i % 2 else P["base"], 7 - i % 2))
    out.append(poly([(58, 26), (120, 64), (58, 102), (76, 64)], P["base"], 4))
    out.append(poly([(68, 40), (102, 64), (78, 64)], P["light"], 0))
    return out


def mark(P):
    out = [inked_line("M 64,14 C 92,14 114,36 114,64 C 114,92 92,114 64,114 C 36,114 14,92 14,64 C 14,36 36,14 64,14 Z", P["base"], 7)]
    for d in ("M 64,4 L 64,40", "M 64,88 L 64,124", "M 4,64 L 40,64", "M 88,64 L 124,64"):
        out.append(inked_line(d, P["light"], 6))
    out.append(circle(64, 64, 11, P["accent"], 3))
    out.append(line("M 44,44 L 84,84", P["dark"], 5))
    return out


def volcano(P):
    """A volcano erupting: inked basalt cone, lava rivers, a fountain of gobbets (Volcanic Eruption, Eruption)."""
    out = [poly([(10, 112), (40, 58), (52, 50), (76, 50), (88, 58), (118, 112)], OBSIDIAN["base"], 4),
           poly([(10, 112), (40, 58), (52, 50), (60, 54), (40, 112)], OBSIDIAN["dark"], 0),
           poly([(76, 50), (88, 58), (118, 112), (96, 112)], OBSIDIAN["light"], 0)]
    out.append(line("M 58,54 C 54,70 48,84 46,108", P["base"], 6) + line("M 72,54 C 78,72 86,88 92,108", P["base"], 5))
    out.append(line("M 58,56 C 55,70 50,84 48,104", P["accent"], 2) + line("M 72,56 C 77,72 84,88 90,104", P["accent"], 2))
    out.append(path("M 48,52 C 44,36 52,22 64,10 C 76,22 84,36 80,52 Z", P["base"], 3.5))
    out.append(path("M 56,52 C 54,40 58,30 64,22 C 70,30 74,40 72,52 Z", P["accent"], 0))
    for (x, y, r) in ((32, 30, 6), (96, 26, 5), (24, 52, 4), (106, 48, 5)):
        out.append(circle(x, y, r, P["base"], 2.6))
        out.append(circle(x - 1.5, y - 1.5, r * 0.45, P["core"], 0))
    return out


def jaw3(P):
    """Three molten jaws snapping at once, fanned out (Triple Bite)."""
    out = []
    for (cx, cy, k, rot) in ((34, 40, 0.5, -24), (94, 40, 0.5, 24), (64, 76, 0.62, 0)):
        c, s_ = math.cos(math.radians(rot)), math.sin(math.radians(rot))

        def T(x, y):
            x, y = (x - 64) * k, (y - 64) * k
            return (cx + x * c - y * s_, cy + x * s_ + y * c)
        up = [T(10, 56), T(22, 26), T(64, 12), T(104, 22), T(118, 46), T(84, 40), T(44, 50)]
        lo = [T(10, 70), T(44, 80), T(86, 86), T(118, 84), T(100, 110), T(58, 116), T(24, 98)]
        out.append(poly(up, P["base"], 3.4))
        out.append(poly(lo, P["dark"], 3.4))
        out.append(poly([T(30, 30), T(64, 20), T(96, 26), T(64, 30)], P["light"], 0))
        for x in (38, 60, 82):
            out.append(poly([T(x - 8, 46), T(x + 8, 44), T(x, 66)], BONE["base"], 2.2))
        for x in (50, 72, 94):
            out.append(poly([T(x - 7, 86), T(x + 7, 86), T(x, 70)], BONE["base"], 2.2))
        ex, ey = T(78, 28)
        out.append(circle(ex, ey, 6 * k + 1.5, P["accent"], 2))
    return out


def fissure(P):
    """The ground torn open (Gates of Hell): a cracked stone slab, lava glaring out of the cracks and
    ragged tongues of fire leaning out of them at different heights and angles."""
    out = [poly([(8, 76), (26, 58), (60, 52), (98, 56), (122, 74), (112, 106), (70, 118), (22, 108)], OBSIDIAN["base"], 4),
           poly([(26, 58), (60, 52), (98, 56), (90, 62), (54, 60)], OBSIDIAN["light"], 0)]
    for d, w in (("M 18,90 L 36,82 L 50,90 L 66,80 L 84,88 L 106,78", 7), ("M 50,90 L 44,108", 5),
                 ("M 84,88 L 94,106", 5), ("M 66,80 L 70,64", 4)):
        out.append(line(d, P["dark"], w + 3) + line(d, P["base"], w) + line(d, P["core"], 2))
    # tongues of fire: curved, leaning, uneven (no upright pillars)
    for (bx, by, lean, h, wid) in ((34, 84, -22, 46, 12), (58, 86, -6, 62, 15), (78, 84, 14, 38, 11), (98, 80, 28, 52, 12)):
        tx, ty = bx + lean, by - h
        out.append(path(f"M {bx - wid},{by} C {bx - wid},{by - h * 0.5} {tx - wid * 0.6 - lean * 0.2},{ty + h * 0.35} {tx},{ty} "
                        f"C {tx + wid * 0.2},{ty + h * 0.3} {bx + wid * 1.1},{by - h * 0.4} {bx + wid * 0.8},{by} Z", P["base"], 3))
        out.append(path(f"M {bx - wid * 0.45},{by} C {bx - wid * 0.4},{by - h * 0.4} {tx - lean * 0.25},{ty + h * 0.45} {tx - lean * 0.15},{ty + h * 0.3} "
                        f"C {bx + wid * 0.5},{by - h * 0.3} {bx + wid * 0.5},{by - 4} {bx + wid * 0.3},{by} Z", P["accent"], 0))
    for (x, y, r) in ((20, 46, 4), (108, 38, 5), (46, 24, 3.5)):
        out.append(circle(x, y, r, P["base"], 2.4))
    return out


# --- Mythical Glacial (2026-12-10) ---------------------------------------------------------------
def ice_shard(P, x, y, h, w, rot, sw=3.0):
    """A wide-based ice crystal with a chipped slanted top (owner rule), inked, lit facet."""
    c, s_ = math.cos(math.radians(rot)), math.sin(math.radians(rot))

    def T(px, py):
        return (x + px * c - py * s_, y + px * s_ + py * c)
    body = [T(-w / 2, 0), T(-w * 0.42, -h * 0.74), T(-w * 0.05, -h), T(w * 0.36, -h * 0.84), T(w / 2, 0)]
    facet = [T(-w / 2, 0), T(-w * 0.42, -h * 0.74), T(-w * 0.05, -h), T(0, -h * 0.3)]
    return [poly(body, P["base"], sw), poly(facet, P["light"], 0), line(f"M {f(T(0, -h * 0.15)[0])},{f(T(0, -h * 0.15)[1])} L {f(T(-w * 0.12, -h * 0.7)[0])},{f(T(-w * 0.12, -h * 0.7)[1])}", P["core"], 1.6)]


def glacier(P):
    """Giant ice blocks heaving up out of cracked ground one after another (Glacial Cataclysm)."""
    out = [poly([(6, 104), (36, 92), (92, 92), (122, 104), (110, 120), (18, 120)], "#E8F4FA", 3.4),
           line("M 24,108 L 44,100 L 60,110 L 80,98 L 104,108", P["dark"], 3)]
    for (x, y, h, w, r) in ((30, 102, 40, 30, -10), (98, 100, 46, 32, 12), (64, 98, 70, 40, 0)):
        out += ice_shard(P, x, y, h, w, r, 3.4)
    for (x, y, r) in ((18, 40, 4), (110, 34, 5), (62, 18, 3.5)):
        out.append(poly([(x, y - r), (x + r * 0.7, y), (x, y + r), (x - r * 0.7, y)], P["light"], 2))
    return out


def lance(P):
    """A great spear of ice flying diagonally, frost streaming behind (Frost Lance)."""
    out = [line("M 18,110 L 52,76", P["light"], 9), line("M 26,112 L 54,84", P["accent"], 3)]
    out.append(poly([(36, 96), (98, 28), (116, 12), (104, 34), (44, 102)], P["base"], 3.4))
    out.append(poly([(36, 96), (98, 28), (116, 12), (70, 66)], P["light"], 0))
    for k in range(4):
        x, y = 54 + k * 14, 80 - k * 15
        out.append(line(f"M {x - 4},{y - 4} L {x + 4},{y + 4}", P["dark"], 2))
    return out


def prison(P):
    """Crystals closing round a trapped silhouette (Crystal Prison)."""
    out = [ellipse(64, 104, 46, 10, P["dark"], 0, ' opacity="0.5"'), circle(64, 70, 16, "#3A4A66", 3)]
    for (x, h, r) in ((24, 50, 18), (42, 74, 8), (86, 70, -8), (104, 54, -18), (64, 40, 0)):
        out += ice_shard(P, x, 108 if x != 64 else 112, h, 24 if x != 64 else 18, r, 3.2)
    return out


def spears(P):
    """Ice spears raining down slantwise into a storm-dark ground (Eternal Winter)."""
    out = [path("M 8,30 C 30,10 98,8 120,30 C 104,40 24,40 8,30 Z", "#5A6C90", 3), line("M 20,30 C 44,22 84,22 108,30", "#8A9CC0", 3)]
    for (x, y, ln) in ((30, 98, 40), (62, 112, 52), (96, 100, 42)):
        out.append(poly([(x - 5, y - ln), (x + 5, y - ln), (x + 2, y - 6), (x, y), (x - 2, y - 6)], P["base"], 3))
        out.append(poly([(x - 5, y - ln), (x, y - ln), (x, y)], P["light"], 0))
        out.append(line(f"M {x - 10},{y - 2} L {x - 16},{y + 4} M {x + 10},{y - 2} L {x + 16},{y + 4}", P["light"], 2.4))
    for (x, y) in ((44, 56), (82, 60), (110, 70), (20, 66)):
        out.append(inked_line(f"M {x - 4},{y} L {x + 4},{y} M {x},{y - 4} L {x},{y + 4}", "#FFFFFF", 1.6))
    return out


def beam(P):
    """A column of cold light driving down onto ground that freezes, pillars rising (Absolute Zero)."""
    out = [path("M 46,6 L 82,6 L 76,96 L 52,96 Z", P["accent"], 0, ' opacity="0.55"'),
           path("M 56,6 L 72,6 L 68,96 L 60,96 Z", P["core"], 0),
           ellipse(64, 100, 50, 14, P["light"], 3)]
    for (x, h, w, r) in ((20, 34, 18, -12), (108, 40, 20, 12), (38, 22, 14, -4), (90, 26, 14, 6)):
        out += ice_shard(P, x, 104, h, w, r, 3)
    return out


def spikes(P):
    """A row of great ice spikes bursting up one after another into the distance (Ice Spikes)."""
    out = [line("M 10,112 L 120,64", P["dark"], 4)]
    for i, (x, y) in enumerate(((22, 114), (46, 104), (72, 92), (98, 80), (118, 70))):
        k = 1.0 - i * 0.14
        out += ice_shard(P, x, y, 46 * k + (8 if i % 2 else 0), 26 * k, -8 + i * 4, 3)
    return out


def snowball(P):
    """The Yeti curled into a rolling avalanche, snow spraying behind (Avalanche Charge)."""
    out = [circle(74, 64, 38, "#EEF6FB", 4), path("M 50,40 C 70,30 96,40 104,58 C 90,48 68,44 50,52 Z", "#FFFFFF", 0),
           path("M 46,86 C 62,100 92,100 106,82 C 96,96 66,104 46,86 Z", P["base"], 0)]
    out += ice_shard(P, 60, 46, 18, 14, -40, 2.6) + ice_shard(P, 92, 52, 16, 12, 30, 2.6)
    for (x, y, r) in ((24, 50, 6), (16, 70, 8), (28, 88, 5), (10, 92, 4)):
        out.append(circle(x, y, r, "#FFFFFF", 2.4))
    return out


def breath(P):
    """A dragon's jaws pouring a widening stream of freezing breath (Frost Breath)."""
    out = [path("M 44,58 C 70,40 100,22 122,14 L 122,110 C 100,98 70,82 44,70 Z", P["light"], 0, ' opacity="0.8"'),
           path("M 44,60 C 70,50 96,40 122,36 L 122,88 C 96,80 70,74 44,68 Z", P["accent"], 0, ' opacity="0.7"')]
    out.append(poly([(4, 54), (34, 46), (50, 56), (30, 60)], "#3E5A7E", 3.2))
    out.append(poly([(4, 72), (32, 80), (50, 70), (30, 66)], "#263A58", 3.2))
    for x in (18, 30, 40):
        out.append(poly([(x - 3, 54), (x + 3, 54), (x, 62)], "#F2F6FA", 1.8))
    for (x, y) in ((80, 40), (100, 70), (110, 30), (90, 92)):
        out.append(inked_line(f"M {x - 4},{y} L {x + 4},{y} M {x},{y - 4} L {x},{y + 4}", "#FFFFFF", 1.6))
    return out


def shard(P):
    """A bolt of rime: a slim crystal with frost trailing (Rime Bolt)."""
    out = [line("M 18,104 C 36,90 50,80 62,70", P["light"], 7)]
    out += ice_shard(P, 66, 66, 52, 22, 48, 3.2)
    return out


# --- Mythical Tidal (2026-12-10) -----------------------------------------------------------------
def crest(P, x, y, w, h, sw=3.4):
    """A curling wave crest breaking to the right, foam on the lip."""
    out = [path(f"M {x},{y} C {x + w * 0.1},{y - h * 0.6} {x + w * 0.5},{y - h * 1.05} {x + w * 0.86},{y - h * 0.92} "
                f"C {x + w * 1.02},{y - h * 0.86} {x + w * 1.02},{y - h * 0.62} {x + w * 0.88},{y - h * 0.56} "
                f"C {x + w * 0.78},{y - h * 0.66} {x + w * 0.66},{y - h * 0.62} {x + w * 0.7},{y - h * 0.46} "
                f"C {x + w * 0.8},{y - h * 0.2} {x + w},{y - h * 0.1} {x + w},{y} Z", P["base"], sw),
           path(f"M {x + w * 0.12},{y - h * 0.2} C {x + w * 0.2},{y - h * 0.62} {x + w * 0.5},{y - h * 0.92} {x + w * 0.8},{y - h * 0.86} "
                f"C {x + w * 0.5},{y - h * 0.72} {x + w * 0.3},{y - h * 0.5} {x + w * 0.24},{y - h * 0.1} Z", P["light"], 0),
           path(f"M {x + w * 0.62},{y - h * 0.98} C {x + w * 0.8},{y - h * 1.06} {x + w * 1.02},{y - h * 0.9} {x + w * 0.96},{y - h * 0.66} "
                f"C {x + w * 0.9},{y - h * 0.82} {x + w * 0.76},{y - h * 0.9} {x + w * 0.62},{y - h * 0.98} Z", P["core"], 2.2)]
    return out


def tsunami(P):
    """A towering wave curling over to break (Tidal Surge, Tsunami Breaker)."""
    out = [path("M 4,118 L 4,104 C 30,96 60,98 90,104 L 124,108 L 124,118 Z", P["dark"], 3)]
    out += crest(P, 8, 110, 112, 96, 3.6)
    for (x, y, r) in ((112, 26, 4), (104, 14, 3), (120, 40, 3)):
        out.append(circle(x, y, r, P["core"], 2))
    return out


def whirlpool(P):
    """A whirlpool spiralling down, foam arms dragged round (Maelstrom, Tidal Prison, Whirlpool Kick)."""
    out = [ellipse(64, 70, 56, 40, P["dark"], 3.4)]
    for i, (rx, ry, col) in enumerate(((46, 32, P["base"]), (32, 22, P["light"]), (18, 12, P["dark"]))):
        out.append(ellipse(64, 70, rx, ry, col, 0))
    for k in range(4):
        a0 = k * 90
        pts = []
        for j in range(9):
            t = j / 8
            a = math.radians(a0 + t * 200)
            r = 52 - t * 42
            pts.append((64 + math.cos(a) * r, 70 + math.sin(a) * r * 0.7))
        out.append(line("M " + " L ".join(f"{f(x)},{f(y)}" for x, y in pts), P["core"], 3.6 - k * 0.3))
    return out


def column(P):
    """A great twisting column of water bursting up, spray at the top (Wrath of the Deep)."""
    out = [ellipse(64, 108, 50, 12, P["dark"], 3)]
    out.append(path("M 46,108 C 40,80 54,60 46,34 C 42,22 50,10 64,8 C 78,10 86,22 82,34 C 74,60 88,80 82,108 Z", P["base"], 3.6))
    out.append(path("M 56,104 C 52,80 62,60 56,36 C 54,26 58,18 64,16 C 60,30 66,60 64,104 Z", P["light"], 0))
    for k in range(4):
        y = 92 - k * 20
        out.append(line(f"M {48 + k},{y} C 58,{y - 8} 70,{y - 4} {80 - k},{y - 12}", P["core"], 2.4))
    for (x, y, r) in ((30, 30, 5), (98, 24, 6), (20, 54, 4), (108, 50, 4), (44, 12, 3)):
        out.append(circle(x, y, r, P["light"], 2.2))
    return out


def fangs(P):
    """The Leviathan's jaw from the side: a row of great fangs over dark water (Abyssal Fang)."""
    out = [path("M 6,48 C 34,30 84,28 122,40 L 122,60 C 84,52 40,54 8,66 Z", "#1E4C6E", 3.4),
           path("M 6,90 C 40,80 88,80 122,86 L 122,104 C 84,100 40,102 8,112 Z", "#13334E", 3.4)]
    for i, x in enumerate((24, 46, 68, 90, 110)):
        h = 26 - abs(i - 2) * 4
        out.append(poly([(x - 7, 54 - i * 0.4), (x + 7, 54 - i * 0.6), (x + 1, 54 + h)], BONE["base"], 2.6))
        out.append(poly([(x - 6, 88), (x + 6, 88), (x, 88 - h * 0.7)], BONE["base"], 2.6))
    out.append(line("M 10,74 C 40,70 80,70 120,72", P["accent"], 3))
    return out


def pressure(P):
    """A crushing weight of deep water pressing down (Crushing Depths)."""
    out = [path("M 64,10 C 80,34 96,52 96,72 C 96,92 82,108 64,108 C 46,108 32,92 32,72 C 32,52 48,34 64,10 Z", P["dark"], 3.6),
           path("M 64,30 C 74,46 84,58 84,72 C 84,86 76,96 64,96 C 52,96 44,86 44,72 C 44,58 54,46 64,30 Z", P["base"], 0),
           path("M 56,52 C 50,62 50,74 54,82 C 50,72 52,60 60,48 Z", P["core"], 0)]
    for x in (16, 112):
        out.append(inked_line(f"M {x},30 L {x},70 M {x - 7},62 L {x},72 L {x + 7},62", P["light"], 3))
    out.append(ellipse(64, 114, 44, 7, P["light"], 2.4))
    return out


def slam(P):
    """A great spiked arm slamming down into a burst of water (Crushing Grip)."""
    out = [path("M 6,116 C 30,104 60,104 90,110 L 122,116 Z", P["dark"], 3)]
    out.append(path("M 116,12 C 92,20 70,44 56,70 C 48,86 40,98 24,104 C 40,108 56,100 66,86 C 80,62 98,38 120,28 Z", "#6E4C8A", 3.6))
    for (x, y) in ((96, 26), (80, 42), (66, 62), (54, 82)):
        out.append(poly([(x - 4, y - 2), (x + 4, y - 4), (x + 10, y - 14)], "#D8E4EE", 2.2))
    for (x, y, r) in ((70, 76, 4), (82, 56, 4), (96, 38, 3.5)):
        out.append(circle(x + 8, y + 6, r, "#EED2E2", 2))
    for k in range(5):
        a = math.radians(200 + k * 30)
        out.append(line(f"M {f(28 + math.cos(a) * 10)},{f(102 + math.sin(a) * 10)} L {f(28 + math.cos(a) * 26)},{f(102 + math.sin(a) * 22)}", P["core"], 3.4))
    return out


def kraken(P):
    """Arms rising out of a stormy sea all round (Kraken's Wrath)."""
    out = [path("M 4,96 C 24,88 40,100 64,94 C 88,88 104,100 124,92 L 124,124 L 4,124 Z", P["dark"], 3)]
    for (x, lean, h) in ((22, -10, 64), (50, 6, 84), (82, -6, 76), (108, 12, 58)):
        tip_x = x + lean
        out.append(path(f"M {x - 9},100 C {x - 10},{100 - h * 0.5} {tip_x - 10},{100 - h * 0.8} {tip_x},{100 - h} "
                        f"C {tip_x + 10},{100 - h * 0.9} {tip_x + 2},{100 - h * 0.7} {tip_x - 2},{100 - h * 0.72} "
                        f"C {x + 8},{100 - h * 0.5} {x + 9},{100 - h * 0.3} {x + 8},100 Z", "#6E4C8A", 3.2))
        for j in range(3):
            out.append(circle(x + 4 + lean * j * 0.2, 92 - j * h * 0.22, 3, "#EED2E2", 1.6))
    out += crest(P, 10, 104, 40, 20, 2.6)
    return out


def hoof(P):
    """A sea-armoured hoof striking water into spray (Tide Hoof)."""
    out = [ellipse(60, 106, 46, 10, P["light"], 2.6)]
    out.append(path("M 44,24 C 60,20 74,22 82,30 L 86,74 C 70,70 54,70 42,74 Z", "#1D6F82", 3.4))
    out.append(path("M 38,72 C 54,66 76,66 92,72 L 96,94 C 76,90 52,90 34,94 Z", "#2A3A44", 3.4))
    out.append(path("M 50,30 C 60,28 70,30 76,34 L 78,64 C 66,62 56,62 48,64 Z", "#74D2CC", 0))
    for (x, y, r) in ((20, 92, 5), (104, 88, 6), (14, 72, 4), (112, 68, 4), (28, 64, 3)):
        out.append(circle(x, y, r, P["core"], 2))
    return out


def tspear(P):
    """A spear of pressurised sea water flying diagonally, spiral of spray (Tidal Spear)."""
    out = [line("M 14,114 C 30,100 40,90 52,78", P["light"], 8)]
    out.append(path("M 30,100 C 52,76 82,46 112,14 C 104,40 76,72 42,108 Z", P["base"], 3.4))
    out.append(path("M 40,96 C 62,72 86,46 108,20 C 90,46 68,72 46,100 Z", P["core"], 0))
    for k in range(4):
        x, y = 46 + k * 15, 88 - k * 17
        out.append(line(f"M {x - 10},{y + 2} C {x - 4},{y - 10} {x + 8},{y - 6} {x + 6},{y + 6}", P["accent"], 2.6))
    return out


# --- Mythical Thunder (2026-12-10) ---------------------------------------------------------------
def thunder_cloud(P, cx, cy, s):
    """A dark storm cloud (puffs), lit along the top."""
    out = [path(f"M {cx - 40 * s},{cy + 10 * s} C {cx - 50 * s},{cy - 4 * s} {cx - 34 * s},{cy - 18 * s} {cx - 22 * s},{cy - 12 * s} "
                f"C {cx - 18 * s},{cy - 30 * s} {cx + 6 * s},{cy - 34 * s} {cx + 14 * s},{cy - 18 * s} "
                f"C {cx + 30 * s},{cy - 26 * s} {cx + 48 * s},{cy - 10 * s} {cx + 40 * s},{cy + 10 * s} Z", "#3A4466", 3.2),
           path(f"M {cx - 30 * s},{cy - 8 * s} C {cx - 22 * s},{cy - 22 * s} {cx - 2 * s},{cy - 28 * s} {cx + 10 * s},{cy - 16 * s} "
                f"C {cx - 4 * s},{cy - 18 * s} {cx - 18 * s},{cy - 14 * s} {cx - 30 * s},{cy - 8 * s} Z", "#8A96B8", 0)]
    return out


def skybolt(P):
    """A giant bolt from a storm cloud striking the ground in a burst (Wrath of the Storm, Heaven's Thunder)."""
    out = thunder_cloud(P, 64, 34, 1.15)
    out.append(path("M 66,40 L 50,70 L 62,70 L 46,108 L 84,62 L 70,62 L 82,40 Z", P["base"], 3.4))
    out.append(path("M 68,44 L 56,68 L 66,68 L 56,96 L 78,64 L 66,64 L 76,44 Z", P["core"], 0))
    out.append(line("M 30,112 L 44,104 M 98,112 L 82,104 M 64,118 L 60,108", P["light"], 3))
    return out


def cyclone(P):
    """A storm cyclone funnel with a bolt inside (Cyclone Wings)."""
    out = []
    for i, (y, w) in enumerate(((26, 46), (44, 38), (62, 30), (80, 22), (96, 14))):
        x = 64 + (i % 2) * 4 - 2
        out.append(path(f"M {x - w},{y} C {x - w},{y - 9} {x + w},{y - 9} {x + w},{y} C {x + w},{y + 9} {x - w},{y + 9} {x - w},{y} Z",
                        P["light"] if i % 2 else "#8A96B8", 3))
    out.append(path("M 64,22 L 54,50 L 64,50 L 56,84 L 76,46 L 66,46 L 72,22 Z", P["base"], 2.6))
    out.append(line("M 60,108 C 62,112 66,112 68,108", P["light"], 3))
    return out


# --- Mythical Quake (2026-12-11) ----------------------------------------------------------------
def rock_chunk(x, y, r, tone=None, sw=3.0):
    t = tone or STONE
    pts = [(x + r, y - r * 0.2), (x + r * 0.4, y - r * 0.9), (x - r * 0.6, y - r * 0.8), (x - r, y + r * 0.1), (x - r * 0.4, y + r * 0.8), (x + r * 0.7, y + r * 0.6)]
    return [poly(pts, t["base"], sw), poly([(x + r * 0.9, y - r * 0.2), (x + r * 0.35, y - r * 0.75), (x - r * 0.5, y - r * 0.66), (x - r * 0.1, y - r * 0.1)], t["light"], 0)]


def ground_crack(P, y=108):
    return [path(f"M 4,{y} C 30,{y - 6} 50,{y + 2} 64,{y - 4} C 80,{y - 10} 100,{y} 124,{y - 4} L 124,128 L 4,128 Z", "#3A2E24", 3),
            line(f"M 30,{y + 2} L 44,{y + 10} L 52,{y + 4} L 66,{y + 14} M 84,{y} L 96,{y + 10}", P["accent"], 3)]


def boulders(P):
    """Giant boulders bursting up out of a split ground (Worldbreaker)."""
    out = ground_crack(P, 100)
    out += rock_chunk(64, 50, 28) + rock_chunk(28, 74, 15) + rock_chunk(100, 70, 18)
    out.append(line("M 52,62 L 60,56 L 58,48 M 70,40 L 76,48", P["accent"], 3))
    for (x, y) in ((40, 30), (88, 26), (18, 50), (112, 44)):
        out.append(poly([(x - 4, y + 3), (x, y - 5), (x + 5, y + 2)], STONE["light"], 2))
    return out


def strata(P):
    """Plates of layered strata heaving up at slants (Continental Collapse)."""
    out = ground_crack(P, 104)
    for (x0, lean, h, w) in ((18, -8, 56, 26), (52, 6, 80, 30), (90, -4, 62, 28)):
        top = 104 - h
        pts = [(x0, 104), (x0 + lean, top + 8), (x0 + lean + w * 0.5, top), (x0 + lean + w, top + 10), (x0 + w, 104)]
        out.append(poly(pts, P["base"], 3.4))
        for k in range(1, 4):
            yy = top + 10 + k * (h - 10) / 4
            out.append(line(f"M {f(x0 + 2)},{f(yy + 3)} L {f(x0 + w - 2)},{f(yy - 2)}", P["dark"], 2.6))
        out.append(poly([(x0 + lean + 2, top + 9), (x0 + lean + w * 0.5, top + 2), (x0 + lean + w - 2, top + 10), (x0 + lean + w * 0.5, top + 14)], "#6E9A3E", 0))
    return out


def pillars(P):
    """Giant stone pillars erupting in a row from the ground (Colossus Awakening)."""
    out = ground_crack(P, 110)
    for (x, h, w) in ((26, 58, 16), (62, 90, 22), (100, 70, 18)):
        top = 110 - h
        out.append(poly([(x - w, 110), (x - w + 3, top + 10), (x - 4, top), (x + 6, top + 8), (x + w - 2, top + 4), (x + w, 110)], STONE["base"], 3.4))
        out.append(poly([(x - w + 4, 108), (x - w + 6, top + 12), (x - 4, top + 3), (x - 2, 108)], STONE["light"], 0))
        out.append(line(f"M {x + 2},{top + 14} L {x - 2},{top + 34} L {x + 4},{top + 50}", P["accent"], 2.6))
    return out


def wall(P):
    """A ring of stone walls rising round a shelter (Earth Guardian)."""
    out = [ellipse(64, 100, 52, 14, "#3A2E24", 3)]
    for (x, y, h, w) in ((22, 86, 40, 22), (106, 86, 40, 22), (44, 104, 46, 26), (84, 104, 46, 26)):
        out.append(poly([(x - w / 2, y), (x - w / 2, y - h), (x - w / 4, y - h - 5), (x + w / 4, y - h - 2), (x + w / 2, y - h - 6), (x + w / 2, y)], STONE["base"], 3.2))
        for k in range(1, 3):
            out.append(line(f"M {f(x - w / 2 + 2)},{f(y - h * k / 3)} L {f(x + w / 2 - 2)},{f(y - h * k / 3)}", STONE["dark"], 2.2))
        out.append(line(f"M {f(x)},{f(y - h)} L {f(x)},{f(y - h * 2 / 3)} M {f(x - w / 4)},{f(y - h * 2 / 3)} L {f(x - w / 4)},{f(y - h / 3)}", STONE["dark"], 2))
    out.append(circle(64, 70, 10, P["accent"], 2.4))
    return out


# --- Mythical Venom (2026-12-13) ----------------------------------------------------------------
def serpent_head(x, y, s, ang, P, frill=True):
    """One serpent head (jaws open, fangs) at (x, y) pointing `ang` degrees, size `s`."""
    import math as _m
    a = _m.radians(ang)
    c, sn = _m.cos(a), _m.sin(a)

    def T(px, py):
        return (x + (px * c - py * sn) * s, y + (px * sn + py * c) * s)
    out = []
    if frill:
        for k in (-1, 0, 1):
            out.append(poly([T(-6, k * 4), T(-16, k * 12 - 2), T(-2, k * 8)], "#34402A", 2))
    out.append(poly([T(0, -9), T(14, -10), T(24, -4), T(20, 0), T(24, 4), T(14, 10), T(0, 9), T(-4, 0)], "#5E7048", 3))
    out.append(poly([T(18, -2), T(26, -5), T(26, 5), T(18, 2)], "#B02A2A", 0))
    out.append(poly([T(22, -4), T(26, -1), T(23, -1)], BONE["base"], 1.4))
    out.append(poly([T(22, 4), T(26, 1), T(23, 1)], BONE["base"], 1.4))
    out.append(circle(*T(12, -5), 2.2 * s, "#F2D23A", 1.4))
    out.append(circle(*T(12, 5), 2.2 * s, "#F2D23A", 1.4))
    return out


def heads(P):
    """Serpent heads striking out in every direction from one body (Serpent Barrage)."""
    out = [ellipse(64, 106, 30, 14, "#46533A", 3.5)]
    for (ex, ey, ang, sz) in ((22, 40, -130, 1.3), (64, 22, -90, 1.5), (106, 40, -50, 1.3), (16, 82, 180, 1.1), (112, 82, 0, 1.1)):
        out.append(line(f"M 64,100 C {f((64 + ex) / 2)},{f(96)} {f(ex)},{f(ey + 30)} {f(ex)},{f(ey + 8)}", INK, 15))
        out.append(line(f"M 64,100 C {f((64 + ex) / 2)},{f(96)} {f(ex)},{f(ey + 30)} {f(ex)},{f(ey + 8)}", "#5E7048", 9))
        out += serpent_head(ex, ey + 6, sz, ang, P, False)
    return out


def toxstorm(P):
    """A toxic storm: a churning cloud of venom gas pouring a torrent onto a bubbling pool (Eternal Venom)."""
    out = [ellipse(64, 108, 54, 14, P["dark"], 3.5), ellipse(64, 106, 42, 9, P["base"])]
    for (x, y, r) in ((36, 40, 22), (64, 30, 26), (94, 42, 22), (50, 54, 18), (80, 56, 18)):
        out.append(circle(x, y, r, "#6A2C92", 3.5))
    for (x, y, r) in ((40, 36, 12), (66, 24, 14), (92, 38, 11)):
        out.append(circle(x, y, r, P["accent"], 0))
    for x in (40, 58, 76, 92):
        out.append(path(f"M {x},64 C {x - 4},78 {x + 2},90 {x - 2},100 L {x + 6},100 C {x + 8},88 {x + 4},76 {x + 6},64 Z", P["base"], 2.4))
    for (x, y) in ((30, 104), (98, 102), (64, 110)):
        out.append(circle(x, y, 4, P["light"], 1.6))
    return out


def stare(P):
    """The Basilisk's stare: a huge serpent eye blazing green, beams pouring down on a stone-grey ground."""
    out = [path("M 6,48 C 28,14 100,14 122,48 C 100,82 28,82 6,48 Z", "#1A2A12", 3.5),
           path("M 14,48 C 32,22 96,22 114,48 C 96,74 32,74 14,48 Z", P["base"], 0),
           path("M 26,48 C 40,30 88,30 102,48 C 88,66 40,66 26,48 Z", P["light"], 0),
           path("M 64,22 C 72,36 72,60 64,74 C 56,60 56,36 64,22 Z", INK, 0)]
    for x0 in (30, 64, 98):
        out.append(path(f"M {x0 - 6},70 L {x0 + 6},70 L {x0 + 16},118 L {x0 - 16},118 Z", P["base"], 0, ' opacity="0.45"'))
    out.append(path("M 4,112 C 30,104 98,104 124,112 L 124,128 L 4,128 Z", "#8A8478", 3))
    out.append(line("M 30,114 L 40,120 L 52,114 M 78,116 L 90,121", "#4A463E", 2.4))
    return out


def plague(P):
    """A giant scorpion stinger plunging down into an eruption of venom (Plague Execution)."""
    out = [path("M 6,116 C 20,92 40,100 50,84 C 58,96 70,96 78,84 C 88,100 108,92 122,116 Z", P["base"], 3.5),
           path("M 22,114 C 34,100 46,106 52,96 C 60,104 68,104 76,96 C 82,106 96,100 106,114 Z", P["light"], 0)]
    for i, (x, y) in enumerate(((106, 12), (96, 22), (86, 32), (76, 42))):
        out.append(circle(x, y, 12 - i, "#2C2434", 3.5))
        out.append(ellipse(x - 3, y - 3, 4, 2.5, "#6E5A7C"))
    out.append(path("M 70,46 C 58,54 60,70 64,86 C 72,70 78,60 80,52 Z", "#18121E", 3.4))
    out.append(path("M 64,86 L 58,98 L 70,92 Z", BONE["base"], 2.4))
    for (x, y) in ((34, 72), (94, 70), (20, 92), (110, 92)):
        out.append(circle(x, y, 5, P["accent"], 2))
    return out


SUBJECTS = {
    "claw": lambda P: claw(P), "maul": lambda P: paw(P), "bite": jaw, "gore": horn, "charge": charge, "stomp": stomp,
    "quake": quake, "trunk": trunk, "trumpet": lambda P: waves(P, "trumpet"), "tail": tail, "pincer": pincer, "sting": stinger,
    "roar": lambda P: waves(P, "roar"), "howl": lambda P: waves(P, "howl"), "screech": lambda P: waves(P, "screech"),
    "croak": lambda P: waves(P, "croak"), "hiss": lambda P: waves(P, "roar"), "ink": lambda P: blob(P, True), "web": web,
    "spit": droplets, "feather": feather, "shock": bolt, "shell": shell, "burrow": mound, "wing": lambda P: wing(P),
    "dive": lambda P: wing(P, True), "tentacle": tentacle, "tongue": tongue, "pounce": pounce, "frenzy": frenzy,
    "storm": storm, "aurora": aurora, "talon": talon,
    "orb": orb, "arc": arc, "nova": nova, "coil": coil, "eye": eye, "guard": guard, "dash": dash, "mark": mark,
    "paw": lambda P: paw(P), "drops": droplets,
    "volcano": volcano, "jaw3": jaw3, "fissure": fissure,
    "glacier": glacier, "lance": lance, "prison": prison, "spears": spears, "beam": beam, "spikes": spikes,
    "snowball": snowball, "breath": breath, "shard": shard,
    "tsunami": tsunami, "whirlpool": whirlpool, "column": column, "fangs": fangs, "pressure": pressure, "slam": slam,
    "kraken": kraken, "hoof": hoof, "tspear": tspear,
    "skybolt": skybolt, "cyclone": cyclone,
    "boulders": boulders, "strata": strata, "pillars": pillars, "wall": wall,
    "heads": heads, "toxstorm": toxstorm, "stare": stare, "plague": plague,
}

# Subject from the skill name first (most specific phrase first), then its fx, then its behavior, so the six
# icons of one pet never repeat a subject (pick_subjects). The fx alone often repeats inside a kit.
# Mythical Thunder (2026-12-10): only for Thunder skills (the Peregrine Falcon also has a "Storm Dive").
THUNDER_KEYWORDS = [
    ("wrath of the storm", "skybolt"), ("lightning barrage", "storm"), ("storm dive", "dive"), ("thunder talons", "talon"),
    ("sky's judgement", "eye"), ("thunder quill", "feather"), ("thunder god rampage", "frenzy"), ("chain thunder", "arc"),
    ("flashstep", "dash"), ("lightning claw", "claw"), ("static charge", "shock"), ("thunder rake", "paw"),
    ("heaven's thunder", "skybolt"), ("cyclone wings", "cyclone"), ("tempest flight", "wing"), ("storm hooves", "stomp"),
    ("sky current", "feather"), ("storm hoof", "hoof"),
]

# Mythical Quake (2026-12-11): only for Quake skills.
QUAKE_KEYWORDS = [
    ("worldbreaker", "boulders"), ("titan slam", "quake"), ("mountain charge", "charge"), ("stone fortress", "guard"),
    ("living bedrock", "shell"), ("crag tusks", "gore"),
    ("continental collapse", "strata"), ("tectonic stomp", "stomp"), ("fortress shell", "shell"), ("earth guardian", "wall"),
    ("ancient bulwark", "guard"), ("strata jaws", "bite"),
    ("colossus awakening", "pillars"), ("stone talons", "talon"), ("ruinous dive", "dive"), ("earthen wings", "wing"),
    ("statue's vigil", "eye"), ("granite claw", "claw"),
]

# Mythical Venom (2026-12-13): only for Venom skills.
VENOM_KEYWORDS = [
    ("eternal venom", "toxstorm"), ("toxic spit", "spit"), ("serpent barrage", "heads"), ("venom bite", "bite"),
    ("many-fanged", "drops"), ("hydra fangs", "fangs"),
    ("death stare", "stare"), ("corrosive tail", "tail"), ("venom strike", "pounce"), ("petrifying gaze", "eye"),
    ("baleful", "mark"), ("basilisk fang", "fangs"),
    ("plague execution", "plague"), ("toxic spikes", "spikes"), ("scorpion rush", "dash"), ("venom claw", "paw"),
    ("scorpion's sting", "sting"), ("manticore claws", "claw"),
]

KEYWORDS = [
    # Mythical Tidal (2026-12-10)
    ("wrath of the deep", "column"), ("maelstrom", "whirlpool"), ("tidal surge", "tsunami"), ("abyssal bite", "bite"),
    ("abyssal fang", "fangs"), ("crushing depths", "pressure"), ("kraken's wrath", "kraken"), ("tidal prison", "whirlpool"),
    ("abyssal grasp", "coil"), ("crushing tentacles", "tentacle"), ("crushing grip", "slam"), ("abyssal ink", "ink"),
    ("tsunami breaker", "tsunami"), ("whirlpool kick", "whirlpool"), ("oceanic rush", "dash"), ("tidal spear", "tspear"),
    ("riptide", "drops"), ("tide hoof", "hoof"),
    # Mythical Glacial (2026-12-10)
    ("cataclysm", "glacier"), ("absolute zero", "beam"), ("eternal winter", "spears"), ("crystal prison", "prison"),
    ("ice spikes", "spikes"), ("frost lance", "lance"), ("avalanche charge", "snowball"), ("frost breath", "breath"),
    ("rime bolt", "shard"), ("blizzard wings", "wing"), ("absolute frost", "roar"), ("frozen smash", "quake"),
    ("frost fist", "paw"), ("glacier hide", "shell"), ("rime scales", "shell"), ("frostbite", "eye"), ("frost orb", "orb"),
    ("glacial dash", "dash"),
    # Mythical Magma (2026-12-09)
    ("triple", "jaw3"), ("gates", "fissure"), ("volcanic eruption", "volcano"), ("eruption", "volcano"),
    ("rebirth", "nova"), ("hellfang", "bite"), ("hunger", "eye"), ("eternal", "aurora"), ("goat", "gore"),
    ("skull", "bite"), ("tongue lash", "tongue"), ("death roll", "coil"), ("ink jet", "drops"), ("snow dive", "burrow"), ("tide slam", "stomp"), ("sticky", "mark"),
    ("embrace", "coil"), ("cocoon", "coil"), ("arc", "arc"), ("coil", "coil"), ("megavolt", "storm"), ("monsoon", "storm"),
    ("storm", "storm"), ("thunder", "storm"), ("tempest", "wing"), ("discharge", "nova"), ("eruption", "nova"),
    ("sunfall", "nova"), ("tide", "nova"), ("quake", "quake"), ("earthshaker", "quake"), ("avalanche", "quake"),
    ("stomp", "stomp"), ("trample", "stomp"), ("slam", "stomp"), ("glacier crush", "quake"), ("pincer", "pincer"),
    ("snip", "pincer"), ("grip", "pincer"), ("sidestep", "dash"), ("stampede", "dash"), ("rampage", "dash"),
    ("charge", "dash"), ("blitz", "dash"), ("roll", "dash"), ("escape", "dash"), ("tailwind", "dash"),
    ("updraft", "wing"), ("gale", "feather"), ("wings", "wing"), ("dive", "dive"), ("stoop", "dive"),
    ("pounce", "pounce"), ("lunge", "pounce"), ("leap", "pounce"), ("hop", "pounce"), ("roar", "roar"),
    ("howl", "howl"), ("trumpet", "trumpet"), ("secretion", "croak"), ("tail", "tail"), ("whip", "tail"),
    ("lash", "tail"), ("fortress", "guard"), ("guard", "guard"), ("coat", "guard"), ("shell", "shell"),
    ("plated", "shell"), ("hide", "shell"), ("armor", "shell"), ("iron", "shell"), ("permafrost", "shell"),
    ("web", "web"), ("silk", "web"), ("ink", "ink"), ("tongue", "tongue"), ("sting", "sting"), ("trunk", "trunk"),
    ("talon", "talon"), ("frenzy", "frenzy"), ("fury", "frenzy"), ("bristle", "frenzy"), ("horn", "gore"),
    ("tusk", "gore"), ("antler", "gore"), ("gore", "gore"), ("bite", "bite"), ("chomp", "bite"), ("nip", "bite"),
    ("fang", "bite"), ("maul", "paw"), ("claw", "claw"), ("rake", "claw"), ("claw", "paw"), ("rake", "paw"), ("swipe", "claw"), ("rend", "claw"),
    ("burrow", "burrow"), ("mud", "burrow"), ("dust", "burrow"), ("sand", "burrow"), ("dig", "burrow"),
    ("aurora", "aurora"), ("northern", "aurora"), ("glow", "aurora"), ("mane", "aurora"), ("solar", "aurora"),
    ("feather", "feather"), ("hair", "feather"), ("heal", "drops"), ("regrowth", "drops"), ("current", "drops"),
    ("spit", "spit"), ("spray", "screech"), ("glob", "orb"), ("dart", "spit"), ("toxin", "spit"), ("flood", "nova"),
    ("bubble", "drops"), ("shock", "shock"), ("volt", "orb"), ("static", "shock"), ("pulse", "shock"),
    ("hamstring", "mark"), ("septic", "mark"), ("tear", "mark"), ("curse", "mark"), ("blind", "eye"),
    ("whiteout", "eye"), ("veil", "eye"), ("ambush", "eye"), ("instinct", "eye"), ("eye", "eye"), ("hunt", "eye"),
    ("blood", "eye"), ("cinder", "orb"), ("skin", "orb"), ("venom", "drops"), ("gland", "drops"), ("rally", "howl"),
    ("grab", "tentacle"), ("tentacle", "tentacle"),
]

BEHAVIOR_FALLBACK = {
    "dash": ["dash", "pounce"], "cone": ["nova", "claw"], "selfPulse": ["nova", "stomp"], "nova": ["nova", "storm"],
    "selfBuff": ["orb", "aurora", "eye"], "shieldAllies": ["guard", "shell"], "healAllies": ["drops", "aurora"],
    "targetDebuff": ["mark", "eye"], "chainLightning": ["arc", "storm"], "groundZone": ["nova", "storm"],
    "projectile": ["orb", "drops"], "basicRanged": ["drops", "orb"], "basicMelee": ["claw", "bite"],
    "passive": ["eye", "orb", "aurora", "guard"],
}


def candidates(skill):
    name = skill["name"].lower()
    words = (THUNDER_KEYWORDS if skill.get("element") == "Thunder" else []) + (QUAKE_KEYWORDS if skill.get("element") == "Quake" else []) + (VENOM_KEYWORDS if skill.get("element") == "Venom" else []) + KEYWORDS
    out = [subj for key, subj in words if key in name]
    out.append(skill["fx"])
    out += BEHAVIOR_FALLBACK.get(skill.get("behavior", ""), [])
    out += ["orb", "nova", "mark", "eye", "dash", "guard"]
    return out


def pick_subjects(pets, by_id):
    """skill id -> subject key, distinct inside each pet's kit (Basic, Passive, Q, E, F, R)."""
    chosen = {}
    for pet in pets:
        kit = [pet.get("basicAttack"), pet.get("passive")] + [pet.get("skills", {}).get(k) for k in ("Q", "E", "F", "R")]
        used = set()
        # The Ultimate and Q pick first so the strongest skills keep their most literal subject.
        for sid in sorted([s for s in kit if s in by_id and by_id[s].get("fx")],
                          key=lambda s: {"R": 0, "Q": 1, "E": 2, "F": 3, "Basic": 4, "Passive": 5}.get(by_id[s].get("slot"), 6)):
            for subj in candidates(by_id[sid]):
                if subj in SUBJECTS and subj not in used:
                    chosen[sid] = subj
                    used.add(subj)
                    break
    return chosen


# Element sigil in the lower-left corner.
def sigil(element, P):
    x, y = 22, 106
    if element == "Fire":
        return [path(f"M {x},{y - 14} C {x + 8},{y - 4} {x + 10},{y + 2} {x + 6},{y + 8} C {x + 2},{y + 12} {x - 6},{y + 12} {x - 8},{y + 6} C {x - 10},{y} {x - 4},{y - 4} {x},{y - 14} Z", P["accent"], 2.6)]
    if element == "Ice":
        return [inked_line(f"M {x - 10},{y} L {x + 10},{y} M {x - 5},{y - 9} L {x + 5},{y + 9} M {x - 5},{y + 9} L {x + 5},{y - 9}", "#FFFFFF", 2.4)]
    if element == "Water":
        return [path(f"M {x},{y - 13} C {x + 6},{y - 4} {x + 10},{y + 2} {x + 8},{y + 7} C {x + 6},{y + 12} {x - 6},{y + 12} {x - 8},{y + 7} C {x - 10},{y + 2} {x - 6},{y - 4} {x},{y - 13} Z", P["accent"], 2.6)]
    if element == "Earth":
        return [poly([(x - 10, y + 8), (x - 8, y - 4), (x + 2, y - 10), (x + 10, y - 2), (x + 8, y + 8)], "#B08A5A", 2.6)]
    if element == "Lightning":
        return [path(f"M {x + 2},{y - 13} L {x - 8},{y + 2} L {x},{y + 2} L {x - 4},{y + 13} L {x + 8},{y - 3} L {x},{y - 3} L {x + 6},{y - 13} Z", P["accent"], 2.2)]
    if element == "Thunder":
        return [path(f"M {x - 11},{y - 1} C {x - 13},{y - 8} {x - 6},{y - 12} {x - 2},{y - 9} C {x},{y - 15} {x + 9},{y - 15} {x + 10},{y - 8} "
                     f"C {x + 14},{y - 8} {x + 14},{y - 1} {x + 10},{y - 1} Z", "#4A5478", 2.2),
                path(f"M {x + 1},{y - 2} L {x - 5},{y + 7} L {x},{y + 7} L {x - 3},{y + 14} L {x + 6},{y + 4} L {x + 1},{y + 4} L {x + 4},{y - 2} Z", P["accent"], 1.8)]
    if element == "Tidal":
        return [path(f"M {x - 11},{y + 8} C {x - 10},{y - 2} {x - 2},{y - 12} {x + 8},{y - 10} C {x + 12},{y - 9} {x + 12},{y - 3} {x + 7},{y - 3} "
                     f"C {x + 3},{y - 3} {x + 1},{y + 1} {x + 4},{y + 4} C {x + 7},{y + 7} {x + 11},{y + 8} {x + 11},{y + 8} Z", P["base"], 2.4)]
    if element == "Glacial":
        return [poly([(x - 10, y + 8), (x - 7, y - 6), (x, y - 13), (x + 6, y - 4), (x + 10, y + 8)], P["base"], 2.4),
                poly([(x - 7, y - 6), (x, y - 13), (x, y + 8), (x - 10, y + 8)], P["light"], 0)]
    if element == "Quake":
        return [poly([(x - 11, y + 8), (x - 8, y - 4), (x + 1, y - 11), (x + 10, y - 3), (x + 9, y + 8)], "#8A8070", 2.4),
                line(f"M {x - 6},{y - 3} L {x},{y + 2} L {x - 2},{y + 8} M {x},{y + 2} L {x + 6},{y - 4}", P["accent"], 2.2)]
    if element == "Venom":
        return [path(f"M {x},{y - 13} C {x + 7},{y - 4} {x + 10},{y + 2} {x + 8},{y + 7} C {x + 6},{y + 12} {x - 6},{y + 12} {x - 8},{y + 7} "
                     f"C {x - 10},{y + 2} {x - 7},{y - 4} {x},{y - 13} Z", P["base"], 2.4),
                circle(x - 2, y + 3, 3, P["accent"], 0), circle(x + 4, y - 1, 2, P["accent"], 0)]
    if element == "Magma":
        return [poly([(x - 11, y + 9), (x - 3, y - 6), (x + 3, y - 6), (x + 11, y + 9)], OBSIDIAN["base"], 2.4),
                path(f"M {x - 3},{y - 6} C {x - 4},{y - 12} {x},{y - 16} {x},{y - 16} C {x},{y - 16} {x + 4},{y - 12} {x + 3},{y - 6} Z", P["accent"], 2)]
    return [circle(x, y + 2, 8, P["accent"], 2.6), circle(x + 8, y - 8, 4, P["accent"], 2)]


def burst(P):
    pts = []
    for i in range(24):
        r = 60 if i % 2 == 0 else 40
        a = math.radians(i * 15)
        pts.append((64 + r * math.cos(a), 64 + r * math.sin(a)))
    return [poly(pts, P["dark"], 0).replace("/>", ' opacity="0.55"/>')]


def icon_svg(skill, element, subject_key=None):
    P = PAL.get(element, PAL["Fire"])
    fx = subject_key or skill["fx"]
    subject = SUBJECTS.get(fx, claw)(P)
    h = zlib.crc32(skill["id"].encode())
    angle = ((h % 5) - 2) * 6
    slot = skill.get("slot", "")
    scale = 0.86 if slot == "Passive" else (0.92 if slot == "R" else 0.9)
    under = burst(P) if slot == "R" else []
    halo = []
    if slot == "Passive":
        halo = [line("M 64,10 C 94,10 118,34 118,64 C 118,94 94,118 64,118 C 34,118 10,94 10,64 C 10,34 34,10 64,10 Z", P["light"], 2.4)]
    sparks = []
    rng = h
    for i in range(3):
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        x = 16 + (rng % 96)
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        y = 14 + (rng % 30)
        sparks.append(star(x if i else 108, y if i else 20, 4 + (rng % 4), P["core"] if i == 0 else P["light"], 1.6))
    body = "\n  ".join(under + halo + [f'<g transform="translate(64 64) rotate({angle}) scale({scale}) translate(-64 -64)">'] +
                       ["  " + s for s in subject] + ["</g>"] + sigil(element, P) + sparks)
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128">\n'
            f'  <!-- ELYMON skill icon - {skill["name"]} ({element}, {slot}, fx {fx}).\n'
            f'       Generated by tools/gen_base_pet_icons.py (edit there, then re-run). -->\n'
            f'  {body}\n</svg>\n')


def main():
    with open(os.path.join(ROOT, "data", "skills.json"), encoding="utf-8") as fh:
        data = json.load(fh)
    skills = data["skills"] if isinstance(data, dict) else data
    with open(os.path.join(ROOT, "data", "pets.json"), encoding="utf-8") as fh:
        pdata = json.load(fh)
    pets = pdata["pets"] if isinstance(pdata, dict) else pdata
    by_id = {s["id"]: s for s in skills}
    subjects = pick_subjects(pets, by_id)
    os.makedirs(OUT, exist_ok=True)
    n = 0
    for s in skills:
        if not s.get("fx"):
            continue
        element = s.get("element", "Fire")
        with open(os.path.join(OUT, s["id"] + ".svg"), "w", encoding="utf-8", newline="\n") as fh:
            fh.write(icon_svg(s, element, subjects.get(s["id"])))
        n += 1
    if "--list" in sys.argv:
        for pet in pets:
            kit = [pet.get("basicAttack"), pet.get("passive")] + [pet.get("skills", {}).get(k) for k in ("Q", "E", "F", "R")]
            if all(k in subjects for k in kit):
                print(f"{pet['id']:18} " + " | ".join(f"{by_id[k]['name']}={subjects[k]}" for k in kit))
    print(f"wrote {n} Base Pet skill icons")


if __name__ == "__main__":
    main()
